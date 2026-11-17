# Host architecture (planned)

No components below are implemented. Accepted source root is `skottie_player/wskottie_render_tool/`.

```text
CLI -> strict job validation -> job-relative explicit file inputs
    -> shared resources/font manager/shaper/logger/observer
    -> Skottie animation -> CPU raster frame(s)
    -> pixel statistics -> deterministic report
                        -> optional PNG frames / contact sheets

measure job -> same registered typeface + shared measurement -> measure.json
version    -> embedded build identity -> stdout JSON
```

## Responsibility split

| Component | Responsibility | Ownership/lifetime |
|---|---|---|
| CLI/job validator | Parse known fields, finite values/limits, required commands and paths | One invocation |
| Host IO/resource adapter | Read only explicit files; decode at requested stored size; expose registry facts | Job |
| Shared core | Resource lookup/live-image semantics, font manager, text shaping/measure, observer and logger seam | Resources and animation scopes |
| Raster renderer | Seek in seconds, clear premultiplied surface, render scaled whole composition | Single worker initially |
| Metrics | Coverage/bounds, previous/loop comparisons in exact units | Current/previous/first-frame buffers |
| Output writer | Fixed PNG, sheets, deterministic JSON, controlled cleanup | Job output directory |
| Android adapter (existing) | JNI values, Bitmap/texture registration, GL engines/FBOs | Android caller/context |

Extract existing code from `SkottieRuntime.cpp`, not from the old copied BUILD file or Windows
renderer. Use upstream `SkottieTool.cpp` as reference for raster/encoding, not as the public CLI.
The host must not inherit its system-font or directory resource lookup.

## Execution, state and failure

Jobs are single-process invocations. Caller chooses distinct output directories for concurrent jobs;
concurrent writers to one directory are not promised. Request index/asset ID/font name/measure item
ID are stable identities. If workers are added, keep each mutable animation separate and assemble
results in request order. Do not share a seekable animation across workers.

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
