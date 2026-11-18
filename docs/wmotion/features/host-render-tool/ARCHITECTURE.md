# Host architecture

Implemented in `skottie_player/wskottie_render_tool/src/` with shared semantics in
`skottie_player/wmotion_core/`. Evidence and open gates are in [STATE.md](STATE.md).

```text
CLI -> strict job validation -> job-relative explicit file inputs
    -> shared resources/font manager/shaper/logger/observer
    -> Skottie animation -> RenderSurface: CPU raster or experimental EGL/Ganesh + readback
    -> pixel statistics -> deterministic report
                        -> optional PNG frames / contact sheets

measure job -> same registered typeface + shared measurement -> measure.json
version    -> embedded build identity -> stdout JSON
```

## Responsibility split

| Component | Files | Responsibility | Ownership/lifetime |
|---|---|---|---|
| CLI | `main.cpp`, `Commands.h` | Arguments, command dispatch, exit codes | One invocation |
| Job validator | `Job.*` | Known fields only, no repeats, finite values, limits, job-relative paths | One invocation |
| File access | `Files.*` | Read named inputs; prepare/clean the output directory; atomic writes | Job |
| Resource adapter | `Inputs.*` | Register fonts/images as the device does; record lookups; describe resources | Job |
| Document scan | `DocumentScan.*` | Declared fonts, image sizes, text-layer fonts from the JSON | Job |
| Shared core | `wmotion_core/` | Lookup order, font manager, shaping/measure, observer, builder, log seam | Resources and animation scopes |
| Log | `HostLog.*` | Structured entries with detail, consecutive folding | Job |
| Renderer | `RenderCommand.cpp` | Seek in seconds, clear, draw the whole composition scaled; frame plan; loop frames | Single worker |
| Surface backend | `RenderSurface.h`, `RasterSurface.cpp`, `gpu/` | CPU pixels or hardware EGLDevice/Ganesh surface + synchronous readback | One thread/job; animation/resources released before GPU context |
| Metrics | `Metrics.*` | Coverage/bounds, previous/loop comparisons | Current/previous/first/last buffers |
| Output | `Png.*`, `Sheet.*`, `Report.*`, `Json.*` | Fixed PNG options, sheets with shape-drawn labels, deterministic JSON | Output directory |
| Measure | `MeasureCommand.cpp` | Batch text measurement through the shared core | One invocation |
| Android adapter | `SkottiePlayer/SkottieRuntime*.cpp` | JNI values, Bitmap/texture registration, GL engines/FBOs | Android caller/context |

The render loop follows `nDraw`'s direct path: clear to the background, seek, draw into a
destination rectangle of the output size. The foundation's player and export call `nDraw` with
8 stencil bits (direct path) and a transparent clear, for which both device paths agree.
Upstream `SkottieTool.cpp` was a reference only; none of its system-font or directory lookup is used.

Implementation choices where the contract left room (also in `HOST_TOOL_NOTES.md`):

- A job that cannot be used writes `report.json` for both `render` and `measure`.
- A sheet whose columns cannot hold cells of `min(160, frame width)` pixels inside `maxEdge` is
  rejected with exit 2. `columns` is limited to 1..64 and `maxEdge` to 64..16384.
- A job field written twice, a font name or asset id registered twice, and a measure id used
  twice are errors.
- Cleaning removes `frames/NNNN.png` and `sheet-NN.png` only; `frames/` is removed when that
  leaves it empty. The contract says the directory is removed; other files in it are kept.
- Shared runtime messages (missing resource, duplicate layer name) are log entries with source
  `tool`. Resources no layer refers to get the same message from the tool.
- Transparent frames are shown on flat mid grey in sheets.
- One worker; frames are rendered and reported in request order.

The first performance slice fuses coverage and previous-frame difference into one traversal,
using SSE2 (x86_64 baseline) plus scalar tails/fallback. Counts and channel sums stay integer;
normalization/thresholds are unchanged. Difference sums use 64 bits, including SIMD lanes.
`RenderSurface::retainPixels` retains the previous frame after all synchronous pixel consumers
finish. GPU swaps two CPU readback bitmaps; raster copies into a retained bitmap. Neither retains
an unused previous frame after the last request. First/last loop snapshots remain independent.
The render surface/context stays on the same thread; no async pipeline or worker was added.
See [metrics-slice evidence](../../delivery/HOST_GPU_METRICS_SLICE.md).

## Execution, state and failure

Jobs are single-process invocations. Caller chooses distinct output directories for concurrent jobs;
concurrent writers to one directory are not promised. Request index/asset ID/font name/measure item
ID are stable identities. If workers are added, keep each mutable animation separate and assemble
results in request order. Do not share a seekable animation across workers.

The experimental GPU target compiles its own `RenderSurface` implementation and reports
`ganesh-gl-experimental`. CPU compiles only raster. EGL/GL stay in the host adapter; shared core
has no GPU context dependency. Setup/readback/context failures terminate with exit 3; no fallback.
GPU diagnostics stay on stderr. [Lifecycle and timing details](../../../../skottie_player/wskottie_render_tool/GPU_EXPERIMENT.md).

Exit 0 means command completed, including missing optional resources/unmeasurable individual items.
Exit 1 is an existing document that cannot load; exit 2 is invalid job/arguments/file/limit/output;
exit 3 is internal failure. Report-write failure still returns a documented error; do not promise
a report in an unwritable directory. See source contract for the full failure output schema.

Only input bytes and output files are durable. Resources/surfaces/Skia handles are released at job
end. A killed process may leave partial output; callers must wait for exit before treating it as
delivery. Restart cleanup is limited to owned output names. No transactional resume is promised.

Layer/feature capability discovery is a separate source-audit deliverable, not guessed from whether
one sample renders. Android and host compile against the same engine revision, with backend-specific
build args and known CPU/GL differences recorded in producer notes.
