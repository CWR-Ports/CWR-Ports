# AGENTS.md

Project guide for AI agents and contributors working on **Ixee-CWR-Ports** (`port/android-arm64` and `port/poseidonvk`).

## 1. Repository & Branches

- **`origin`**: `git@github.com:Ixee24/Ixee-CWR-Ports.git` (default branch: **`port/android-arm64`**; there is no `main` branch on `origin`).
- **`port/poseidonvk`**: Experimental Vulkan (`PoseidonVK`) bring-up branch on `origin`, forked from `port/android-arm64`.
- **`upstream`**: `https://github.com/BohemiaInteractive/CWR.git` (`upstream/main`) — `port/android-arm64` tracks upstream CWR `3.05` plus the Android port layer.
- Work on `port/android-arm64` for GLES32/port changes, and `port/poseidonvk` for Vulkan backend bring-up, unless explicitly asked otherwise.

## 2. Build & Verification

- **No local Android toolchain:** Android NDK, vcpkg, and Gradle are not installed on this host. Do not attempt local Android builds.
- **Pre-commit check (mandatory):** Run before every commit/push:
  ```bash
  python3 scripts/check_android_port.py
  ```
- **CI verification:** All Android builds run via `.github/workflows/android-build.yml` (`Android CI`), building `PoseidonGame` (`targets "PoseidonGame"` in `android/app/build.gradle`) with `ccache`. Pushes to `port/android-arm64` publish `app-debug.apk` to the `android-latest` GitHub Release (`prerelease: false`, `make_latest: true`); pushes to `port/poseidonvk` upload `poseidonvk-debug-apk` as a workflow artifact.
  - Inspect runs with `gh run list -R Ixee24/Ixee-CWR-Ports`, `gh run watch <id> -R Ixee24/Ixee-CWR-Ports --exit-status`, and `gh run view <id> -R Ixee24/Ixee-CWR-Ports --log`.

## 3. Git, Cadence & Code Quality Rules

- **Monolithic, cohesive commits:** Avoid micro-commits. Batch related fixes, refactors, and docs into cohesive, well-scoped commits so git history stays clean like a human-maintained repository.
- **Burst workflow:** Work in focused, verifiable bursts — implement a coherent slice, run the pre-commit check, push and verify via CI logs, then move to the next slice.
- **Clean, bugless builds:**
  - Fix root causes (lifecycles, state invalidation, JNI/thread safety, edge cases) rather than masking symptoms.
  - Introduce zero new compiler/linker warnings in touched files; inspect CI build logs after every push.
- **Formatting & human-readable code:** Follow `.clang-format` and `.clang-tidy` (`PoseidonGLES32` targets `CXX_STANDARD 20`). Use clear names, concise docstrings on new functions/classes, and comments explaining the non-obvious *why* (not the *what*); preserve existing unrelated comments and docstrings.
- **Anti-slop & strict accuracy:**
  - Do not duplicate logic, add speculative abstractions, or leave dead/unused code.
  - Keep functions small and single-purpose with shallow nesting and early returns.
  - Never claim local NDK/Gradle builds passed or extrapolate unprinted CI/test results; only state file paths, symbols, and CI outcomes you directly observed.

## 4. Current Plans & Priorities

1. **GLES32 performance & particle lag (active):** Use `--dev` (`PERF:` frame breakdown exported via Launcher `.zip` log bundle) on target Android devices to isolate CPU draw/buffer-upload vs GPU fragment overdraw bottlenecks—specifically **particle lag** (smoke, dust, explosions) on `port/android-arm64`.
2. **Touch & controller customization / de-hardcoding (planned):**
   - Add **touch controls customization** (per-layout button position, scale, and visibility).
   - Add **gyroscope aim support** for touch/handheld play (sensitivity, deadzone, ADS/always-on toggle, axis inversion).
   - **Expose more controller actions/thresholds to in-game rebinding** and **remove hardcoded controller chords/buttons/radial wheel bindings** from `InputProcessingSdl.cpp` into the shared profile/GUI rebinding system.
3. **Vulkan (`PoseidonVK`) bring-up (active on `port/poseidonvk`):**
   - `PrepareTriangle()` fixed notebook/sky/object text issues, but **mud-like textures in sky and terrain except at specific camera angles** remain—investigate `VkSampler` LOD/mip bias, `TextBankVK` mip selection, and `PrepareTriangle`/`DrawSection` shader/depth-bias state.
   - **Wire/expose on-screen touch controls** in `PoseidonVK` (currently only wired in `PoseidonGLES32`).
4. **Multiplayer / Master Server on Android (planned):** Configure Android TLS CA certificate paths (`CURLOPT_CAPATH` or bundled CA) for `libcurl` so HTTPS requests to `https://papa-bear.cz` verify cleanly.

## 5. Key Architecture & File Map

| Area | Path(s) | Notes |
| --- | --- | --- |
| CI workflow | `.github/workflows/android-build.yml` | Android SDK/NDK, vcpkg, ccache, keystore restore, APK build & `android-latest` release |
| Gradle / APK config | `android/app/build.gradle`, `android/app/src/main/AndroidManifest.xml` | `PoseidonGame` native build, `signingConfigs.debug` |
| Android launcher UI | `android/app/src/main/java/com/cwr/poseidon/LauncherActivity.java`, `PoseidonSDLActivity.java` | Game-data directory checks, launch flags (`--dev`, etc.), `Export .txt` log export |
| Game entry & boot/perf logs | `apps/cwr/Game/WinMain.cpp` | Android JNI bridge, boot logging, `--dev` `PERF:` frame-time logging |
| OpenGL ES 3.2 backend | `engine/PoseidonGLES32/` | `EngineGLES32*.cpp`, `GLES32BindCache.*`, `Texture*GLES32*` |
| Vulkan backend (`port/poseidonvk`) | `engine/PoseidonVK/` | `EngineVK*.cpp`, `TextBankVK.*`, `Shader*VK*`, VMA + `glslang` |
| Touch input | `engine/Poseidon/Input/AndroidTouch.hpp` | Shared virtual button definitions & touch state |
| Port consistency check | `scripts/check_android_port.py` | Validates Android port invariants before push |

## 6. Known Pitfalls & Rules

1. **Signing consistency:** CI restores the persistent debug keystore from `ANDROID_DEBUG_KEYSTORE_B64`. Never alter `signingConfigs.debug` in `android/app/build.gradle` or overwrite that secret unless intentionally rotating keys (rotating breaks in-place APK updates).
2. **Case sensitivity:** Original CWR Windows assets use mixed casing (e.g. `Fonts/` vs `fonts/`). Keep case-fallback logic intact when touching file/font/texture loaders.
3. **GLES32 state & offscreen rendering:** Be careful with `InvalidatePipelineCache()`, UBO/state caching, and offscreen FBO usage on mobile GPUs in `engine/PoseidonGLES32/`.
