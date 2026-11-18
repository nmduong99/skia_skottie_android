# Architecture

This is a full upstream Skia source fork, not a Gradle-first application repository.
Fork-owned code is additive under `skottie_player/`; fork docs are under `docs/wmotion/`.
Upstream retains the rest of `docs/`, including `examples/` and `architecture/CPU.*`.

## Build and consumption graph

```text
Current Gradle settings: skottie_player/SkottieAndroid/
  :app -----------\
  :democompose ----> :DwSkottie -> bundled jniLibs -> legacy SkottieNative GL API
  :androidGpuImage -> CMake yuv-decoder (included module; no app dependency found)

Native products, shared structure retained through the paired m160 upgrade (m151 reference a46b40d2b3):
  //skottie_player/wmotion:libskottie_android            (Android, Ganesh GL)
    -> SkottieRuntime*.cpp (22 JNI functions) + glSkottie.cpp (8 legacy functions)
    -> //skottie_player/wmotion_core
  //skottie_player/wskottie_render_tool:wmotion_render   (Linux x86_64, CPU raster)
    -> src/ (job, render loop, numbers, sheets, report, measure)
    -> //skottie_player/wmotion_core
  //skottie_player/wskottie_render_tool:wmotion_render_gpu (experimental, separate GN args/tree)
    -> same host flow + src/gpu/ (EGLDevice, Ganesh GL, synchronous CPU readback)
    -> //skottie_player/wmotion_core
  //skottie_player/wmotion_core                          (JNI-free, GL-free source set)
    -> Skia / Skottie / SkResources / SkShaper / SkUnicode / vendored codecs
  external editor-foundation :wskottie -> delivered libskottie_android.so
  external foundation agents/tests -> wmotion-render process -> JSON + PNG outputs
```

Resource lookup, the log seam, the layer observer, text measurement and animation construction
exist once, in `wmotion_core`; both products compile it. See [wmotion-core](modules/wmotion-core.md).

## Entry points and completion

| Entry | Owner | Completion boundary |
|---|---|---|
| Demo launcher `com.dw.skottieandroid.MainActivity` | `:app` | Frame rendered by the GL owner; an Activity launch is not playback evidence |
| Demo launcher `com.bstech.democompose.MainActivity` | `:democompose` | Pick/parse/replace input reaches rendered output |
| Eight `SkottieNative` JNI calls | Legacy native GL adapter | Drawing and resource release on caller's GL context |
| 22 `SkottieRuntimeNative` JNI calls | Runtime at selected baseline | Documented result/log, drawing flush/submit, or terminal resource action |
| `wmotion-render` `version`, `render`, `measure` | Host process | Exit code plus completed contract outputs |

No Service/Receiver/Provider/deep-link component appears in the four overlay source manifests.
Merged manifests were not built. Old Java `SkottieRunner`/`SkottieAnimation` expose another JNI
surface; do not assume the modern 30-symbol library implements it.

## State ownership

| State | Owner | Lifetime / persistence |
|---|---|---|
| Selected JSON/images and demo UI state | Demo screen/ViewModel | In-memory; durable editing/restore promise not established |
| GL context, FBO and legacy animation | Wrapper and its GL renderer | Context/session; never persisted |
| Runtime resources and animation handles | JNI runtime, caller-serialized | Explicit native lifetime; semantic assets rebuild them |
| Host job/resources/frames/report | Host job/process | Inputs and outputs durable; runtime objects job-local |
| Skia/dependency revisions | Git commit + DEPS | Versioned; change through upstream runbook |

Detailed resource lifecycle is in [ANDROID_LIFECYCLE.md](ANDROID_LIFECYCLE.md); the host flow
is in [feature architecture](features/host-render-tool/ARCHITECTURE.md).
