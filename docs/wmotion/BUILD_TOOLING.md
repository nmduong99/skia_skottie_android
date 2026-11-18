# Build and tooling guide

Baseline commands verified 2026-11-17; the paired m160 integration is recorded in
[upgrade evidence](delivery/SKIA_M160_UPGRADE.md). The Gradle commands were not executed.
Use the selected revision's build scripts rather than guessing GN flags from current web docs.

## Local workspace after the m160 branch sync

- CPU maintenance uses `host-render-tool`; primary checkout is currently on the separate
  `host-gpu-evaluation` experiment, based on that branch's accepted m160 baseline.
- `out/worktrees/skia-m160` stays on `main` and retains the bundle selected by foundation.
  Do not move or overwrite that handoff as part of routine development builds.
- The primary checkout's 45 DEPS repositories match m160 and fresh host/three-ABI GN graphs
  generate with `--fail-on-unused-args`. Normal build commands below regenerate the graphs with
  the current source identity before compiling. No new native binary was built during this sync.
- Primary CPU `handoff/` preserves accepted m160 from source `40615ba147`. Current host `dist/`
  contains experimental-branch builds; it is not the accepted bundle. Android staging is unchanged.
- GPU build: `python3 skottie_player/wskottie_render_tool/build.py --backend gpu --jobs 6`.
  Separate target/tree/artifact and runtime prerequisites are in
  [GPU_EXPERIMENT.md](../../skottie_player/wskottie_render_tool/GPU_EXPERIMENT.md).
- Previous m151 build trees, staging and handoff binaries are under `out/references/m151/`,
  preserving their former repository-relative paths. Their hashes are in
  [SKIA_M151_REFERENCE.json](delivery/SKIA_M151_REFERENCE.json). Moved GN trees are historical
  evidence only; use fresh product output directories for builds.

Local sync logs and pin verification are in `out/checkout-sync-20261118/`. The acceptance rerun
against the copied host passed 25 checks, failed none, and did not rerun AC-19 (clean container)
or AC-20 (Android rebuild). The earlier paired build's AC-20 pass remains recorded separately.

## Native Android producer

Prerequisites: Python 3, GN, Ninja and NDK r28+. `build.py` looks for `gn` and `ninja` in
`bin/` or on PATH; after `--sync` ninja is in `third_party/ninja/`, so put that directory on PATH.

From repository root:

```sh
python3 skottie_player/wmotion/build.py --abi arm64-v8a --ndk /absolute/path/to/ndk
python3 skottie_player/wmotion/build.py --ndk /absolute/path/to/ndk
```

The second command builds arm64-v8a, armeabi-v7a and x86_64. `--abi` is repeatable. `--sync`
additionally runs `tools/git-sync-deps` and `bin/fetch-ninja`, bootstrapping pinned dependencies;
it does not update the Skia source revision. It requires network and may take substantial time.
The script searches `bin/gn` or PATH and bundled Ninja or PATH.

- Root target: `//skottie_player/wmotion`; target/output name `libskottie_android`/`.so`.
- Build output: `out/wmotion/<abi>/libskottie_android.so` (unstripped).
- Staging: `skottie_player/wmotion/dist/<abi>/libskottie_android.so` (stripped, ignored).
- Source of args: `COMMON_ARGS` in `build.py`; it rewrites tracked `args/<abi>.gn` excluding
  machine-specific NDK paths. Review resulting diffs; never commit local NDK paths.
- m160 removes `skia_use_libavif`; both product configs and Android `COMMON_ARGS` omit it.
- Configuration: release, static vendored dependencies, Ganesh GL, FreeType custom-empty font
  manager, HarfBuzz, ICU, PNG/JPEG/GIF/WebP decoders, API 24, 16 KB segment requirements.
- Recorded builds: Windows (2026-11-13) and Linux Mint 22.3 (2026-11-17), both NDK 28.2.13676358,
  clang 19.0.1, GN 2175. Sources now include `SkottieRuntimeEdits.cpp`, `SkottieRuntimeJni.cpp`
  and the `wmotion_core` source set.
- Existing script checks alignment and non-JNI exports. Host extraction additionally needs an
  **exact before/after exported-name comparison**, not merely an equal count of 30.

See [native guide](modules/native-runtime.md). Root `BUILD.gn`'s `skottie_android` is not this
product at the selected baseline. The old copied overlay `BUILD.gn` is not the production root.

## Android Gradle demos

Working directory: `skottie_player/SkottieAndroid/`.

| Concern | Observed configuration |
|---|---|
| Wrapper | Gradle 8.7 |
| Plugins | AGP 8.5.0; Kotlin 2.1.0; Compose compiler plugin 2.1.0 in `democompose` |
| Build JDK | No repository pin found; AGP 8.5 documents JDK 17 as minimum/default; installed runtime not verified |
| SDK | Root compile/target 35, min 23; `democompose` explicitly min 24 |
| JVM bytecode | Java/Kotlin 1.8 for app/library/GPUImage; 11 for Compose demo |
| Gradle properties | Parallel, configure-on-demand, caching, AndroidX, Jetifier; properties min 24 differs from root ext min 23 actually used by most modules |
| Dependency declarations | Inline Groovy, no version catalog/convention plugin; settings uses PREFER_SETTINGS |
| Repositories | Google/Maven Central plus declared third-party repositories; existence does not prove runtime SDK use |
| Variants | debug/release, no product flavors seen |
| R8 | app/DwSkottie minify false; democompose release true; GPUImage release false |
| Code generation | ViewBinding in apps, Compose in democompose; no KSP/KAPT configuration seen |
| Native packaging | DwSkottie packages existing `src/main/jniLibs`; GPUImage uses CMake `yuv-decoder` |
| Signing/publishing | No custom signing/publishing task identified in the four build files |
| CI | No fork `.github` workflow directory observed; upstream infra is not evidence of overlay CI |

Narrow checks when touching those modules:

```sh
./gradlew :DwSkottie:compileDebugKotlin
./gradlew :app:compileDebugKotlin
./gradlew :democompose:compileDebugKotlin
./gradlew :androidGpuImage:compileDebugJavaWithJavac
```

Run the relevant command only. Task availability/build compatibility is not yet verified. GPUImage
native changes require its native build; JNI updates require the producer build, not these compile
tasks. Use `:app:assembleDebug` or `:democompose:assembleDebug` when a device artifact is needed.

Potential configuration risks, not fixes performed: Compose BOM is declared as ordinary
`implementation` rather than a `platform(...)`; GPUImage applies Kotlin Android twice by plugin
alias; old bytecode/API settings do not establish compatibility with new native outputs.
The configured compileSdk 35 also exceeds AGP 8.5's documented maximum API 34. Its Gradle/JDK
requirements and support envelope are in the
[official AGP 8.5 compatibility table](https://developer.android.com/build/releases/agp-8-5-0-release-notes#compatibility).
These are build risks to investigate if a Gradle task fails, not permission to upgrade plugins in
the host phase.

## Linux host tool

From the repository root:

```sh
python3 skottie_player/wskottie_render_tool/build.py           # generate, build, copy
python3 skottie_player/wskottie_render_tool/build.py --sync    # fresh clone: fetch deps first
python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py --ndk /absolute/path/to/ndk
```

- Prerequisites: Python 3, `clang`/`clang++` on PATH (built with Ubuntu clang 18.1.3), `bin/gn`
  and ninja. `--sync` runs `tools/git-sync-deps` without emsdk and `bin/fetch-ninja`; it needs
  network, may hit HTTP 429 from the dependency host (run it again), and never changes the Skia
  revision. The acceptance runner also needs Pillow.
- Root target `//skottie_player/wskottie_render_tool`, executable `wmotion-render`.
- Build tree `out/wskottie_render_tool/linux-x64/`; staging
  `skottie_player/wskottie_render_tool/dist/linux-x64/cpu/` (ignored) with `build-info.json`:
  SHA-256, size, commit, `version` output, compiler, `ldd`, arguments. `--out <dir>` also copies
  the executable there.
- Arguments: tracked `args/linux-x64.gn`. Release, no Ganesh/Graphite/GL/Vulkan/Dawn/X11, no
  fontconfig, custom empty FreeType font manager, vendored FreeType/HarfBuzz/ICU/codecs, PNG
  encoding on. `build.py` adds `wmotion_fork_commit` (HEAD, with `-dirty` when the tree has
  uncommitted changes); a handed-over executable must be built from a clean commit.
- A first build compiles about 1560 steps, roughly five minutes on 12 cores.
- The runner prints PASS, FAIL or NOT-RUN per check. `--ndk` makes check 20 rebuild the three
  Android ABIs and compare exports; `--clean-image <image>` with docker or podman runs check 19's
  clean-container part. Without them those checks are NOT-RUN, not passes.
- m160 adds three focused upgrade cases after the original 20 checks and four rule cases.
  `tests/compare_revisions.py --baseline <m151> --candidate <m160> --out <new-directory>`
  compares all six supplied jobs with identical inputs and retains before/after outputs.
- Built on Mint 22.3 (glibc 2.39); the executable needs glibc 2.38 or newer. It has not been
  executed on the owner's Debian server.

[Skia build documentation](https://skia.org/docs/user/build/) describes official-build/system-library
defaults; local pinned `gn/skia.gni` and dependency BUILD files determine the actual names/behavior.
The [GN reference](https://gn.googlesource.com/gn/+/main/docs/reference.md#dotfile) documents the
root override used by the existing product build.
