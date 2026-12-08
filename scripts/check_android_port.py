#!/usr/bin/env python3
"""
Lightweight static/consistency checks for the Android ARM64 port.
Run after every upstream merge/rebase burst to catch regressions early.
"""

from __future__ import annotations

import json
import math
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
    if "if(ANDROID)" not in root_cmake or "if(TRUE)" in root_cmake:
        errors.append("CMakeLists.txt: expected if(ANDROID) (not if(TRUE)) for PoseidonGLES32")
    if "\nadd_subdirectory(tests/unit/apps/Studio)" in root_cmake:
        errors.append("CMakeLists.txt: tests/unit/apps/Studio must be guarded by if(BUILD_TESTING)")

    gles_cmake = read_text("engine/PoseidonGLES32/CMakeLists.txt")
    if "CXX_STANDARD 20" not in gles_cmake:
        errors.append("engine/PoseidonGLES32/CMakeLists.txt: expected CXX_STANDARD 20")

    winmain = read_text("apps/cwr/Game/WinMain.cpp")
    for token in ("__ANDROID__", "SDL_GetPrefPath", "TMPDIR", "std::atomic", "std::mutex"):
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


def check_touch_odr(errors: list[str]) -> None:
    if not (ROOT / "engine/Poseidon/Input/AndroidTouch.hpp").is_file():
        errors.append("Missing shared header engine/Poseidon/Input/AndroidTouch.hpp")
        return

    touch_files = [
        "engine/Poseidon/Input/InputProcessingSdl.cpp",
        "engine/PoseidonGLES32/SDLEventWindow.hpp",
        "engine/Poseidon/Dev/Debug/DebugOverlay.cpp",
    ]
    struct_re = re.compile(r"struct VirtualButtonDef\s*\{")
    for rel in touch_files:
        text = read_text(rel)
        if "Poseidon/Input/AndroidTouch.hpp" not in text:
            errors.append(f"{rel}: must include <Poseidon/Input/AndroidTouch.hpp>")
        if struct_re.search(text):
            errors.append(f"ODR violation: duplicate VirtualButtonDef definition in {rel}")

    # Verify each touch layout's bounds, array capacity (<= 32), and zero overlaps at 16:9 & 20:9
    input_sdl = read_text("engine/Poseidon/Input/InputProcessingSdl.cpp")
    layout_re = re.compile(
        r'VirtualButtonDef\s+(\w+)\s*\[\s*\]\s*=\s*\{(.*?)\};',
        re.DOTALL,
    )
    btn_re = re.compile(
        r'\{\s*"([^"]+)"\s*,\s*([0-9.]+)f\s*,\s*([0-9.]+)f\s*,\s*([0-9.]+)f\s*,',
    )
    layouts = list(layout_re.finditer(input_sdl))
    if not layouts:
        errors.append("InputProcessingSdl.cpp: failed to parse VirtualButtonDef[] layouts")
        return

    for lm in layouts:
        layout_name = lm.group(1)
        buttons = [
            (m.group(1), float(m.group(2)), float(m.group(3)), float(m.group(4)))
            for m in btn_re.finditer(lm.group(2))
        ]
        if not buttons:
            errors.append(f"InputProcessingSdl.cpp: empty layout {layout_name}[]")
            continue
        if len(buttons) > 32:
            errors.append(f"InputProcessingSdl.cpp: {layout_name} ({len(buttons)}) exceeds g_mobileRenderState[32]")

        for aspect in (16.0 / 9.0, 20.0 / 9.0):
            for i, (n1, x1, y1, r1) in enumerate(buttons):
                if not (0.0 < x1 < 1.0 and 0.0 < y1 < 1.0):
                    errors.append(f"{layout_name}: touch button '{n1}' out of bounds: ({x1}, {y1})")
                for n2, x2, y2, r2 in buttons[i + 1 :]:
                    dist = math.hypot((x1 - x2) * aspect, y1 - y2)
                    if dist < (r1 + r2) * 0.98:
                        errors.append(
                            f"{layout_name}: touch button overlap at aspect {aspect:.2f}: '{n1}' and '{n2}' (dist={dist:.3f} < {r1 + r2:.3f})"
                        )


def main() -> int:
    errors: list[str] = []
    warnings: list[str] = []

    check_conflict_markers(errors)
    check_android_targets(errors)
    check_android_guards(errors)
    check_vcpkg(errors)
    check_touch_odr(errors)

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
