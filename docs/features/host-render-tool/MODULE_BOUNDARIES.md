# Host build unit and public boundaries

Owner: native fork producer. Consumers: foundation agents/tests. Status: planned, no target exists.
Proposed GN label `//skottie_player/wskottie_render_tool:wmotion_render`, output `wmotion-render`.
The directory and independent GN-root strategy are owner-accepted; source/target declarations are pending.

## Code placement

| Location | Owns | May depend on | Must not own/depend on |
|---|---|---|---|
| `wskottie_render_tool/src/` | CLI/job validation, file IO, CPU render, metrics, sheets/reports | Shared core and upstream public/module APIs | JNI, Android UI, system-font fallback, product template compiler |
| `wskottie_render_tool/tests/` | Acceptance runner and focused fixtures | Built executable and captured samples | Claims of device acceptance without device evidence |
| `wskottie_render_tool/args/`, `build.py` | Reproducible host generation/build/copy | Pinned Skia build and vendored dependencies | Android output tree, moving upstream refs |
| Future `wmotion_core/` | Shared resource/text/observer semantics | Skia/Skottie/SkResources/SkShaper/SkUnicode | CLI flags, report layout, JNI/EGL/GLES headers, product policy |
| Existing `wmotion/` and `SkottiePlayer/` | Android build and JNI/GL adapter | Shared core plus Android/Ganesh | Host report/PNG/sheet policy |

Maintain cohesive files ≤500 physical lines. Do not create empty abstraction packages ahead of actual
extraction. New shared unit gets a full guide when its concrete API/build target exists.

## Consumer surface

| Surface | Semantics |
|---|---|
| State | No daemon state. Immutable job/document/resource inputs; process-local load/render state |
| Actions | `version`, `render`, `measure` with exact source-contract arguments |
| Results | Exit status + JSON report/measure and optional PNGs; stdout only for version |
| Configuration | Job schema v1, output directory; executable location chosen by caller (`WMOTION_RENDER` recommended) |
| Lifecycle/cancellation | Start process, wait for terminal exit, inspect artifacts; process kill is not success; no resume contract |
| Typed failures | Exit 1 document, 2 caller/input/output, 3 internal; item-level `ok:false` need not fail a measure command |

Stable identity: frame request index, asset ID, font `fName`, measure item ID. Preserve request order.
Public results contain semantic numbers and file references, never native pointers/renderer objects.
Job paths resolve relative to the job; output cleanup must preserve unrelated files.

Source contract wins on wire formats. Owner must approve material changes to baseline, supported
platform/backend, CLI/schema, Android behavior, or delivery expectations. Already accepted layout
and phase order do not need repeated approval.

Verification: [ACCEPTANCE.md](ACCEPTANCE.md); build prerequisites: [BUILD_TOOLING.md](../../BUILD_TOOLING.md).
