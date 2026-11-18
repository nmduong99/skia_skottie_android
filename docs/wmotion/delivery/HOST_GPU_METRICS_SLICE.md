# Host metrics/buffer optimization — 2026-11-18

Owner authorized the next slice after the Android FBO/performance audit, reaffirming CPU for
GPU-free CI/CD and GPU as a useful local execution path. Work remains on `host-gpu-evaluation`.
Baseline source/artifacts: `811cc955eb4c037c53cc0bf680a46591b5a43f77`, preserved in
`out/gpu-evaluation/artifacts/{cpu,gpu}/`. The earlier [P1000 evaluation](HOST_GPU_P1000_EVALUATION.md)
describes that baseline, not a performance ceiling for GPU.

## Implementation scope

- `Metrics.cpp`: fused coverage/previous-frame traversal, SSE2 four-pixel operations, scalar tails
  and portable fallback. No AVX/POPCNT requirement or machine-specific compilation. Coverage and
  changed-pixel counts remain exact; difference sums use 64-bit lanes. Final division/rounding,
  byte comparison and the `>2` threshold are unchanged.
- `RenderCommand.cpp` consumes fused results and delegates retaining the previous frame to the
  surface. GPU swaps two reusable CPU readback buffers after metrics/PNG/sheet consumption,
  removing the per-frame previous-image memcpy. Raster retains its copy; no redundant final
  retention is performed. First/last loop snapshots are separate owned copies.
- Readback remains synchronous, EGL/Ganesh stay on one thread, resource lifetime is unchanged.
  No render algorithm, PNG filters/compression, public CLI/job/report schema, shared core,
  Android or upstream source changed. Consumer adoption and async/output pipelining are separate.

## Verification plan and initial result

Initial CPU acceptance: 25 passed, zero failed; AC-19 clean-container and AC-20 Android rebuild
not run for this host-only slice. Native tests pass 4,450 exact cases each in SSE2 and forced-scalar
builds: random/sparse/dense backgrounds, every channel and threshold, different row strides,
unaligned pointers, zero sizes, SIMD tail widths, protected page boundaries and 4096x4096 sums
exceeding 32 bits. Targeted ASan/UBSan instrumentation of metrics/tests also passes all 4,450;
the linked Skia archive is not instrumented. LeakSanitizer requires execution outside this agent's
process-isolating sandbox; no sanitizer check was disabled.

Clean-source build identities, final acceptance, exact per-backend output checks and interleaved
timings will be recorded after the full evaluation. No final performance claim at this checkpoint.

## Reproduction

Build CPU and GPU with the existing `build.py --backend cpu|gpu --jobs 6` commands. Native checks:

```sh
third_party/ninja/ninja -C out/wskottie_render_tool/linux-x64 -j 4 \
  wmotion-metrics-test wmotion-metrics-scalar-test
out/wskottie_render_tool/linux-x64/wmotion-metrics-test
out/wskottie_render_tool/linux-x64/wmotion-metrics-scalar-test
```

Use `tests/evaluate_optimization.py` under `skottie_player/wskottie_render_tool/` with:

```sh
python3 skottie_player/wskottie_render_tool/tests/evaluate_optimization.py \
  --baseline-cpu out/gpu-evaluation/artifacts/cpu/wmotion-render \
  --baseline-gpu out/gpu-evaluation/artifacts/gpu/wmotion-render-gpu \
  --cpu skottie_player/wskottie_render_tool/dist/linux-x64/cpu/wmotion-render \
  --gpu skottie_player/wskottie_render_tool/dist/linux-x64/gpu/wmotion-render-gpu \
  --renderer 'Quadro P1000' --corpus out/gpu-evaluation/corpus-final \
  --baseline-results out/gpu-evaluation/results --out out/gpu-metrics-slice/evaluation --repeats 5
```

The verifier freezes input hashes and checks both before binaries against the retained baseline.
For each of 117 jobs it compares each new backend to its own baseline: PNG SHA-256 must match,
and reports must match after removing only `tool` and `timings`. This is stricter than the earlier
CPU-vs-GPU image tolerance observation. It then measures twelve workloads with four variants
(before/after CPU/GPU), one warmup and five fresh-process runs each, rotating execution order.
Run outside GPU device isolation, with builds/functional checks finished before timing. Whole-job
wall includes readback, metrics, output and exit; OS/driver caches are retained, no fsync requested.
Peak RSS is process memory, not GPU VRAM. Full raw evidence stays under `out/gpu-metrics-slice/`.
