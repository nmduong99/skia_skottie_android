# Architecture

This is a full upstream Skia source fork, not a Gradle-first application repository.
Fork-owned code is additive under `skottie_player/`; agent docs are additive under `docs/`.

## Build and consumption graph

```text
Current Gradle settings: skottie_player/SkottieAndroid/
  :app -----------\
  :democompose ----> :DwSkottie -> bundled jniLibs -> legacy SkottieNative GL API
  :androidGpuImage -> CMake yuv-decoder (included module; no app dependency found)

Selected native baseline a46b40d2b3 (not yet checked out):
  //skottie_player/wmotion:libskottie_android
    -> SkottieRuntime.cpp (22 JNI functions) + glSkottie.cpp (8 legacy functions)
    -> Skia / Skottie / SkResources / SkShaper / SkUnicode / vendored codecs
  external editor-foundation :wskottie -> delivered libskottie_android.so

Accepted future host structure (no implementation):
  wskottie_render_tool -> wmotion_core (JNI/GL-free shared semantics) -> same Skia base
  Android JNI adapter -> wmotion_core + Android-only Ganesh/GL integration
  external foundation agents/tests -> wmotion-render process -> JSON + PNG outputs
```

The baseline runtime still contains its JNI-free responsibilities in one translation unit.
The shared-core extraction is planned; it is not an existing module.

## Entry points and completion

| Entry | Owner | Completion boundary |
|---|---|---|
| Demo launcher `com.dw.skottieandroid.MainActivity` | `:app` | Frame rendered by the GL owner; an Activity launch is not playback evidence |
| Demo launcher `com.bstech.democompose.MainActivity` | `:democompose` | Pick/parse/replace input reaches rendered output |
| Eight `SkottieNative` JNI calls | Legacy native GL adapter | Drawing and resource release on caller's GL context |
| 22 `SkottieRuntimeNative` JNI calls | Runtime at selected baseline | Documented result/log, drawing flush/submit, or terminal resource action |
| Future `version`, `render`, `measure` CLI | Host process | Exit code plus completed contract outputs |

No Service/Receiver/Provider/deep-link component appears in the four overlay source manifests.
Merged manifests were not built. Old Java `SkottieRunner`/`SkottieAnimation` expose another JNI
surface; do not assume the modern 30-symbol library implements it.

## State ownership

| State | Owner | Lifetime / persistence |
|---|---|---|
| Selected JSON/images and demo UI state | Demo screen/ViewModel | In-memory; durable editing/restore promise not established |
| GL context, FBO and legacy animation | Wrapper and its GL renderer | Context/session; never persisted |
| Runtime resources and animation handles | JNI runtime, caller-serialized | Explicit native lifetime; semantic assets rebuild them |
| Future job/resources/frames/report | Host job/process | Inputs and outputs durable; runtime objects job-local |
| Skia/dependency revisions | Git commit + DEPS | Versioned; change through upstream runbook |

Detailed resource lifecycle is in [ANDROID_LIFECYCLE.md](ANDROID_LIFECYCLE.md); future host flow
is in [feature architecture](features/host-render-tool/ARCHITECTURE.md).
