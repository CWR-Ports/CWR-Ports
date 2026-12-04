#!/usr/bin/env python3
"""
Lightweight static/consistency checks for the Android ARM64 port.
Run after every upstream merge/rebase burst to catch regressions early.
"""

from __future__ import annotations

import json
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def read_text(rel: str) -> str:
    return (ROOT / rel).read_text(encoding="utf-8", errors="replace")


def check_conflict_markers(errors: list[str]) -> None:
    files = subprocess.check_output(
        ["git", "ls-files"], cwd=ROOT, text=True
    ).splitlines()
    marker_re = re.compile(r"^(<{7} |={7}$|>{7} )")
    for rel in files:
        p = ROOT / rel
        if not p.is_file() or p.suffix in {".png", ".ico", ".paa", ".pbo", ".bin"}:
            continue
        try:
            for idx, line in enumerate(p.read_text(encoding="utf-8").splitlines(), 1):
                if marker_re.match(line):
                    errors.append(f"Conflict marker in {rel}:{idx}: {line[:40]}")
                    break
        except UnicodeDecodeError:
            continue


def check_android_targets(errors: list[str]) -> None:
    manifest = read_text("android/app/src/main/AndroidManifest.xml")
    if 'android:value="PoseidonGame"' not in manifest:
        errors.append("AndroidManifest.xml: expected android:value=\"PoseidonGame\"")

    sdl_act = read_text("android/app/src/main/java/org/libsdl/app/SDLActivity.java")
    if '"PoseidonGame"' not in sdl_act:
        errors.append("SDLActivity.java: expected \"PoseidonGame\" in getLibraries()")

    game_cmake = read_text("apps/cwr/Game/CMakeLists.txt")
    if "add_library(PoseidonGame SHARED" not in game_cmake:
        errors.append("apps/cwr/Game/CMakeLists.txt: missing Android SHARED target")
    if "PoseidonGLES32" not in game_cmake:
        errors.append("apps/cwr/Game/CMakeLists.txt: missing PoseidonGLES32 link")


def check_android_guards(errors: list[str]) -> None:
    root_cmake = read_text("CMakeLists.txt")
    for flag in ("-fsigned-char", "-fno-strict-aliasing"):
        if flag not in root_cmake:
            errors.append(f"CMakeLists.txt: missing critical Android/ARM64 flag {flag}")
    if "PoseidonGLES32" not in root_cmake:
        errors.append("CMakeLists.txt: missing PoseidonGLES32 subdirectory")

    winmain = read_text("apps/cwr/Game/WinMain.cpp")
    for token in ("__ANDROID__", "SDL_GetPrefPath", "TMPDIR"):
        if token not in winmain:
            errors.append(f"apps/cwr/Game/WinMain.cpp: missing {token} handling")

    logging_cpp = read_text("engine/Poseidon/Foundation/Logging/Logging.cpp")
    if "android_sink" not in logging_cpp:
        errors.append("Logging.cpp: missing spdlog android_sink")


def check_vcpkg(errors: list[str]) -> None:
    try:
        data = json.loads(read_text("vcpkg.json"))
    except json.JSONDecodeError as exc:
        errors.append(f"vcpkg.json: invalid JSON ({exc})")
        return

    deps = data.get("dependencies", [])
    catch2_ok = any(
        isinstance(d, dict) and d.get("name") == "catch2" and d.get("platform") == "!android"
        for d in deps
    )
    if not catch2_ok:
        errors.append("vcpkg.json: catch2 must be gated with '\"platform\": \"!android\"'")

    curl_ok = any(
        isinstance(d, dict) and d.get("name") == "curl" and "mbedtls" in d.get("features", [])
        for d in deps
    )
    if not curl_ok:
        errors.append("vcpkg.json: curl should use mbedtls for Android cross-compilation")


def check_touch_odr(warnings: list[str]) -> None:
    touch_files = [
        "engine/Poseidon/Input/InputProcessingSdl.cpp",
        "engine/PoseidonGLES32/SDLEventWindow.hpp",
        "engine/Poseidon/Dev/Debug/DebugOverlay.cpp",
    ]
    defs: dict[str, str] = {}
    struct_re = re.compile(r"struct VirtualButtonDef\s*\{(.*?)\};", re.S)
    for rel in touch_files:
        m = struct_re.search(read_text(rel))
        if m:
            norm = " ".join(m.group(1).split())
            defs[rel] = norm
    if len(set(defs.values())) > 1:
        warnings.append(
            "ODR mismatch: VirtualButtonDef differs across "
            + ", ".join(defs.keys())
        )


def main() -> int:
    errors: list[str] = []
    warnings: list[str] = []

    check_conflict_markers(errors)
    check_android_targets(errors)
    check_android_guards(errors)
    check_vcpkg(errors)
    check_touch_odr(warnings)

    for w in warnings:
        print(f"[WARN] {w}")
    for e in errors:
        print(f"[FAIL] {e}")

    if errors:
        print(f"\nResult: {len(errors)} error(s), {len(warnings)} warning(s)")
        return 1

    print(f"Result: PASS (0 errors, {len(warnings)} warning(s))")
    return 0


if __name__ == "__main__":
    sys.exit(main())
