# Build and tooling guide

Verified from source on 2026-11-17. Commands below were **not executed** in the docs bootstrap.
Use the selected revision's build scripts rather than guessing GN flags from current web docs.

## Native Android producer

Prerequisite: incorporate baseline `a46b40d2b3`; `skottie_player/wmotion/` is absent at current
working HEAD. Python 3, GN, Ninja and NDK r28+ are required by its existing build notes.

From repository root, once that baseline is present:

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
- Configuration: release, static vendored dependencies, Ganesh GL, FreeType custom-empty font
  manager, HarfBuzz, ICU, PNG/JPEG/GIF/WebP decoders, API 24, 16 KB segment requirements.
- Prior recorded build: Windows, NDK 28.2.13676358, clang 19.0.1, GN 2175, Ninja 1.11.1.
  This is producer-note evidence, not a verified current Linux build.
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

## Future Linux host

`wskottie_render_tool/` currently has only a README. No working host command is advertised.
The implementation must supply a committed args file and reproducible build/copy script.

- Separate GN output tree, no Android output reuse; release CPU raster build.
- Disable Ganesh, Graphite, GL/EGL/Vulkan/Dawn, fontconfig and window systems.
- Enable PNG encoding in addition to required codecs. Do not copy Android args unchanged:
  Android currently disables PNG encoding and enables GL.
- Explicitly disable system FreeType/HarfBuzz/ICU/png/jpeg/webp/zlib. Official-build defaults
  can select system dependencies; check final GN args and `ldd`.
- Record compiler, Linux distribution, required glibc, args, source SHA, binary size and hash.
  Choose/test the Debian floor before release; no assumption of portability from a Mint build.

[Skia build documentation](https://skia.org/docs/user/build/) describes official-build/system-library
defaults; local pinned `gn/skia.gni` and dependency BUILD files determine the actual names/behavior.
The [GN reference](https://gn.googlesource.com/gn/+/main/docs/reference.md#dotfile) documents the
root override used by the existing product build.
