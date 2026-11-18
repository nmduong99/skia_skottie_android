# Module boundaries

Repository owner owns overlay products and their compatibility with external foundation consumers.
Upstream Skia owns renderer internals. Product choices stay in apps/host jobs; shared runtime code
owns rendering/resource semantics without product navigation, analytics or business policy.

## Build-unit coverage

| Build unit | Status / ownership | Guide |
|---|---|---|
| `:app` | Included first-party Android demo | [app](modules/app.md) |
| `:DwSkottie` | Included wrapper/library with bundled JNI files | [dwskottie](modules/dwskottie.md) |
| `:democompose` | Included Compose demo | [democompose](modules/democompose.md) |
| `:androidGpuImage`, CMake `yuv-decoder` | Included imported library with local Gradle integration; full guide retained | [android-gpu-image](modules/android-gpu-image.md) |
| `//skottie_player/wmotion:libskottie_android` | Android producer target | [native-runtime](modules/native-runtime.md) |
| Legacy root `skottie_android`, overlay copied BUILD.gn, Visual Studio project | Historical/current-checkout paths; unsuitable for the next phase | [legacy-native](modules/legacy-native.md) |
| `//skottie_player/wskottie_render_tool:wmotion_render` | Linux host executable `wmotion-render`, own GN root | [host guide](features/host-render-tool/MODULE_BOUNDARIES.md) |
| `//skottie_player/wskottie_render_tool:wmotion_render_gpu` | Experimental Linux EGL/Ganesh executable, separate args/tree/artifact | [experiment](../../skottie_player/wskottie_render_tool/GPU_EXPERIMENT.md) |
| `//skottie_player/wmotion_core` | Source set compiled by both native products | [wmotion-core](modules/wmotion-core.md) |

There is no overlay convention-plugin/build-logic module or version catalog in the inspected
Gradle settings. Do not infer modules from source directories.

## Upstream/vendor exemptions

| Units | Owner | Reason for short form | Authoritative contract |
|---|---|---|---|
| Skia GN/Bazel engine, modules, tests, upstream platform apps | Google Skia | Imported engine tree, not fork-authored application modules | Their BUILD files, `include/`, module headers, upstream docs |
| `third_party/` and fetched externals | Upstream dependency owners | Vendor/generated dependencies | `DEPS`, dependency manifests/licenses and BUILD definitions |
| Bundled JNI `.so` files | Native artifact producer | Binary outputs, not authored build units | Artifact provenance and native API/build contract; provenance of older bundled files unverified |
| json11, GPUImage imported source | Original vendors with fork integration | Do not split vendor code merely for line-count policy | License headers, existing API and [source inventory](SOURCE_SIZE.md) |

## Dependency and boundary rules

- Android JNI/GL adapters may use the shared core and engine; host code must not depend on JNI,
  Android Bitmap APIs, EGL or Ganesh in the CPU build.
- Shared code must not depend on host CLI/file-layout/report policy or application UI.
- Keep upstream engine files unchanged by ordinary overlay features (C2). Any required engine
  patch is a separately recorded exception with an upstreaming/removal condition.
- Across public seams document all six surfaces: state, actions, results, configuration,
  lifecycle/cancellation and failures. [JNI contract](contracts/skottie-native-runtime.md) and
  [host boundary](features/host-render-tool/MODULE_BOUNDARIES.md) own concrete semantics.
- Pass stable document/asset/layer/job identities across async work. Native handles are transient
  implementation references, not persistent document identity.
- New abstractions and responsibility moves follow settled decisions; materially different
  ownership requires owner clarification and updates to the affected guides/ADR.
