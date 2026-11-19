# Experimental headless GPU renderer

The owner authorized the phase-3 prototype on local Quadro P1000. This is an evaluation artifact,
not an adopted consumer backend. `wmotion-render` remains CPU v1; Foundation's [release pointer](handoff/HANDOFF.md) selects the CPU executable. No upstream, Android or `wmotion_core` changes are needed.

From the repository root:

```sh
python3 skottie_player/wskottie_render_tool/build.py --backend gpu --jobs 6
skottie_player/wskottie_render_tool/dist/linux-x64/gpu/wmotion-render-gpu version
env -u DISPLAY -u WAYLAND_DISPLAY WMOTION_GPU_RENDERER='Quadro P1000' \
  skottie_player/wskottie_render_tool/dist/linux-x64/gpu/wmotion-render-gpu \
  render --job /absolute/job.json --out /absolute/output
python3 skottie_player/wskottie_render_tool/tests/run_gpu_checks.py \
  --tool skottie_player/wskottie_render_tool/dist/linux-x64/gpu/wmotion-render-gpu \
  --renderer 'Quadro P1000'
```

Build inputs: pinned m160, `args/linux-x64-gpu.gn`, own GN root selecting target
`:wmotion_render_gpu`. Build tree `out/wskottie_render_tool/linux-x64-gpu/`; artifact and
`build-info.json` in `dist/linux-x64/gpu/`. CPU uses its existing separate target/arguments/tree.
Pinned EGL registry headers supply declarations. The adapter loads `libEGL.so.1` with `dlopen`
and gets GL entry points through EGL, so no system EGL development SDK is necessary. `ldd`
alone cannot prove the GPU binary's runtime graphics requirements. A usable vendor EGL/OpenGL
runtime and permissions on its GPU devices are required; no X11, Wayland or monitor is needed.

## Experimental interface

Commands and job fields mirror v1 for comparison. Version and render report `tool.backend` are
`ganesh-gl-experimental`; the numeric `contract:1` describes the reused job/report shape, not
conformance to CPU v1's no-GPU promise. This metadata and selection mechanism are provisional.
Adoption requires a separate explicit consumer/backend contract decision (ADR-003).

`WMOTION_GPU_RENDERER` optionally requires a case-sensitive substring of `GL_RENDERER`. With
no selector the first usable hardware EGLDevice is chosen; benchmarks must set the selector.
Software EGL devices and known software renderer strings are rejected. No CPU fallback exists.
Device/context/surface/readback failure returns exit 3 and `report.ok:false` with an explanation
when the output directory is writable. A later failure may leave earlier frames; consumers must
wait for exit and inspect the report. `version`, `measure` and load-only jobs initialize no GPU.

One thread/context handles the job, in requested frame order. EGLDevice creates a 1x1 RGBA8
pbuffer only to host the context. Ganesh owns an offscreen RGBA8888 premultiplied sRGB render
target, top-left origin, requested sample count 0. Synchronous `readPixels` submits work and
completes transfer to a CPU buffer before metrics, PNG and sheet code runs. Image resources and
animation die before the surface/context; Ganesh dies before EGL. Context loss ends the job;
no recovery, persistent worker, asynchronous readback or multi-GPU scheduling is promised.

Each GPU render invocation emits one `wmotion-profile {json}` line on stderr; CPU emits it only
when `WMOTION_RENDER_PROFILE=1`. Fields identify backend/renderer and count frames, including
extra loop-comparison renders. Times are milliseconds:

- `loadMs`: input/resource loading and animation construction.
- `setupMs`: context, surface and initial background readback.
- `drawMs`: clear/seek/draw calls; GPU submission is not completed GPU execution.
- `readbackMs`: synchronous transfer, including outstanding GPU execution.
- `metricsMs`: statistics and most retained frame copies.
- `outputMs`: sheet composition, PNG encoding/writes, report write.
- `jobMs`: render-command lifetime through resource/context teardown.

These are diagnostic intervals, not an exhaustive additive accounting. Whole-process wall time
also includes startup/exit. PNG writes use normal filesystem caching, without fsync.

## Reproduce evaluation

The foundation checkout is read-only input. Its existing review jobs and graphics probes must
be available. The preparation script freezes documents/fonts/images, hashes them, and creates
identical CPU/GPU jobs. Output directories must be new.

```sh
python3 skottie_player/wskottie_render_tool/tests/prepare_gpu_corpus.py \
  --foundation /path/to/editor-foundation --out out/gpu-evaluation/corpus
python3 skottie_player/wskottie_render_tool/tests/benchmark_gpu.py \
  --cpu skottie_player/wskottie_render_tool/dist/linux-x64/cpu/wmotion-render \
  --gpu skottie_player/wskottie_render_tool/dist/linux-x64/gpu/wmotion-render-gpu \
  --renderer 'Quadro P1000' --corpus out/gpu-evaluation/corpus \
  --out out/gpu-evaluation/results --repeats 5
```

Python needs Pillow/numpy and GNU `/usr/bin/time`. Use hardware access outside any sandbox that
hides GPU devices. Run timings after builds and other heavy work stop. The first observed run
is retained separately; five reruns alternate CPU/GPU order with new processes and contexts.
OS/driver caches are retained. These are not guaranteed cold-driver or persistent-context runs.
Peak process RSS excludes GPU VRAM and driver memory. Reports/images remain available for review.

Image differences are observations. The 53 opaque graphics probes additionally report
foundation's existing RGB criteria (mean difference <=2/255, fraction with any RGB channel
difference >32 <=2%); that is not a general alpha/template or consumer acceptance threshold.
CPU acceptance assertions are unchanged. Device parity, K620/LXC and clean-container packaging
are separate gates. See [phase plan](../../docs/wmotion/proposals/HOST_GPU_EVALUATION.md).

The completed local [P1000 evaluation](../../docs/wmotion/delivery/HOST_GPU_P1000_EVALUATION.md)
records 27 GPU checks, 117 paired jobs/1,128 PNG pairs, and five-rerun timings for twelve workloads.
It recommends retaining CPU as default; GPU adoption/consumer tolerances remain undecided.
Clean-source binaries and build facts are retained in `out/gpu-evaluation/artifacts/{cpu,gpu}/`
for that baseline. The optimized build uses `out/gpu-metrics-slice/artifacts/{cpu,gpu}/`. See the [metrics optimization evaluation](../../docs/wmotion/delivery/HOST_GPU_METRICS_SLICE.md).
