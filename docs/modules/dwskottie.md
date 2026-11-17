# Gradle unit: :DwSkottie

Owner: Android wrapper maintainer. Root: `skottie_player/SkottieAndroid/DwSkottie/`.
Included Android library; consumers `:app` and `:democompose`. Source inspected 2026-11-17.

- Plugins: Android library, Kotlin Android, parcelize. Namespace `com.example.dwskottie`;
  code includes `com.dw.skottie` and `com.dw.skottie.gl`. debug/release, minify disabled.
- Dependency scope: implementation AndroidX/Material/ExoPlayer; no `api` dependency declaration
  observed. Does not compile the new `wmotion/SkottieRuntimeNative.kt` automatically.
- `gl/`: current `SkottieGLSurfaceView` → `SkottieGLRenderer` → eight-function `SkottieNative`.
  State is playback progress/duration and native handles; actions load/play/pause/seek/release;
  completion is render-thread work. No comprehensive typed failure/event API is established.
- `SkottieView`, `SkottieRunner`, `SkottieAnimation`: older Java proxy/render path, different JNI
  symbols and blocking GL handoff. Do not conflate with runtime v1.
- `utils/`: Lottie asset parsing and bitmap processing. Keep document policy with caller.
- Manifest has no components. `src/main/jniLibs` has four ABI folders, including x86; provenance
  is not established and these are not automatically replaced by the separate native build.
- Source loading happens partly on caller thread; GL commands/release use the GL queue.
  See [lifecycle](../ANDROID_LIFECYCLE.md) for invalidation, eviction and known risks.
- Build commands/SDK/R8/packaging: [build guide](../BUILD_TOOLING.md). Narrow compile:
  `./gradlew :DwSkottie:compileDebugKotlin` from the Gradle root.
- Manual evidence when changed: selected build/device, load/seek/replace, pause/resume and
  context recreation, render result, release. No such test ran during bootstrap.
- Over-limit first-party file: `SkottieAnimation.java` 525 lines; cohesive split/debt tracked in
  [source inventory](../SOURCE_SIZE.md). Other authored wrapper files are below the threshold.
