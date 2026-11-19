# Host metrics/buffer optimization — 2026-11-18

Owner authorized the next slice after the Android FBO/performance audit, reaffirming CPU for
GPU-free CI/CD and GPU as a useful local execution path. The slice was developed on `host-gpu-evaluation`.
Baseline source: `811cc955eb4c037c53cc0bf680a46591b5a43f77`. The earlier [P1000 evaluation](HOST_GPU_P1000_EVALUATION.md)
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

## Verification

The optimized build passed all 27 GPU checks on P1000 and 25 CPU checks. AC-19 (clean container)
and AC-20 (Android rebuild) remain outside this host-only run. Native tests pass 4,450 exact cases each in SSE2 and forced-scalar
builds: random/sparse/dense backgrounds, every channel and threshold, different row strides,
unaligned pointers, zero sizes, SIMD tail widths, protected page boundaries and 4096x4096 sums
exceeding 32 bits. Targeted ASan/UBSan instrumentation of metrics/tests also passes all 4,450;
the linked Skia archive is not instrumented. LeakSanitizer requires execution outside this agent's
process-isolating sandbox; no sanitizer check was disabled.

Both builds embed `022ce17832cf4dddb71c4af42506808125c639b7`. All 117 jobs matched their
respective `811cc955eb` backend for every report field except build identity and timings.
Each backend reproduced all 1,128 PNGs byte for byte. The comparison includes the measure job,
the 540-frame metrics jobs, contact sheets and transparent content.

The local experiment copies have been retired. For local rendering, run the following from the repository root with a job and its output directory.

```sh
WMOTION_GPU_RENDERER='Quadro P1000' skottie_player/wskottie_render_tool/dist/linux-x64/gpu/wmotion-render-gpu \
  render --job path/to/job.json --out path/to/output
```


On the 540-frame, full-size job, median time spent on metrics and frame retention fell from
4.61 s to 1.13 s on the CPU executable and from 4.65 s to 0.90 s on the GPU executable.
GPU readback still took 0.77 s after the change. This accounts for the improvement in the P1000
result while drawing and readback continued to run synchronously.

## End-to-end timings

Each cell gives the median whole-job time for five fresh processes on the i5-10400 and Quadro
P1000 with driver 580.173.02. The baseline and optimized builds ran interleaved. The final column
divides optimized CPU time by optimized GPU time.

| Workload | CPU before → after (ms) | P1000 before → after (ms) | Optimized CPU / GPU |
|---|---:|---:|---:|
| contract-film-fashion-numbers-0.25 | 550.5 → 331.5 | 568.4 → 321.0 | 1.03x |
| contract-film-fashion-numbers-0.5 | 2149.1 → 1252.4 | 1595.3 → 634.7 | 1.97x |
| contract-film-fashion-numbers-1 | 8564.8 → 5037.1 | 5559.2 → 1789.4 | 2.82x |
| contract-film-fashion-0.25 | 277.1 → 266.3 | 341.6 → 333.0 | 0.80x |
| contract-film-fashion-0.5 | 875.7 → 829.8 | 922.6 → 865.3 | 0.96x |
| contract-film-fashion-1 | 2565.6 → 2405.5 | 2484.3 → 2306.1 | 1.04x |
| foundation-diversity-study-editorial-collection-default | 566.3 → 554.0 | 635.0 → 605.0 | 0.92x |
| foundation-diversity-study-editorial-collection-default-1 | 1514.7 → 1395.1 | 1538.1 → 1425.0 | 0.98x |
| foundation-product-promo-default | 803.9 → 779.7 | 773.2 → 734.0 | 1.06x |
| foundation-product-promo-default-1 | 2111.7 → 2036.3 | 1834.6 → 1736.2 | 1.17x |
| large-gaussian-blur-effect | 1742.2 → 1632.1 | 1741.7 → 1628.9 | 1.00x |
| large-outer-glow-style-supported-keys | 1767.4 → 1676.4 | 1687.0 → 1585.3 | 1.06x |

For local jobs that compute metrics over hundreds of frames at half or full resolution, select
the P1000 executable. CPU is a suitable default for CI and small previews. At full size, product
promo gains 1.17x on P1000. The two backends spend about the same time on the 30-PNG blur job.
The results describe this machine and driver. [Build identities, timings and validation](HOST_GPU_METRICS_RESULTS.json).

## Reproduction

Build CPU and GPU with the existing `build.py --backend cpu|gpu --jobs 6` commands. Native checks:

```sh
third_party/ninja/ninja -C out/wskottie_render_tool/linux-x64 -j 4 \
  wmotion-metrics-test wmotion-metrics-scalar-test
out/wskottie_render_tool/linux-x64/wmotion-metrics-test
out/wskottie_render_tool/linux-x64/wmotion-metrics-scalar-test
```

To reproduce the original run, first recreate the baseline CPU/GPU builds at `811cc955eb`
and the frozen corpus and results using the [P1000 evaluation](HOST_GPU_P1000_EVALUATION.md).
Stage these inputs at the paths below, then run the following command from the fork root:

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
Peak RSS is process memory, not GPU VRAM. The [per-run results](gpu-p1000/metrics-results.json.gz) decompress to the raw-result SHA-256 in the versioned metrics summary.
