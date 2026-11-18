# P1000 host GPU evaluation — 2026-11-18

Experimental source: `811cc955eb4c037c53cc0bf680a46591b5a43f77` on `host-gpu-evaluation`,
based on synced m160 `host-render-tool` at `5bf73b1fdc9b`. Upstream remains
`90f942bba5b7b919aedfa3ea05dcfe9c571325b1`. No upstream, Android or `wmotion_core` edits.
Owner authorized local implementation/evaluation; production GPU adoption is a separate decision.

P3.1/P3.2 are complete for this machine/corpus. Recommendation: retain CPU as the default and
keep GPU as an optional experiment for larger numbers-only jobs or measured workloads. PNG-heavy
review jobs generally gain little, and some regress. No remote Debian/LXC deployment is needed
to act on these results. P3.3 consumer/backend adoption remains open.

## Artifacts and environment

| Artifact | SHA-256 |
|---|---|
| Experimental-branch CPU `wmotion-render` | `0674b7e461cfbc5105d6f4fd24e80418fbf0be6692cad94cfbf02c0b29467cb8` |
| Experimental `wmotion-render-gpu` | `2cd8b89a8428fca0e748eaf0c635099ab71f11dac1e11a82147e0224c24cbfaa` |
| Preserved accepted CPU handoff | `da1fdaf83fe6dcc49a5989d4295c2bde788568224ffdba793e369b78f0863acf` |

Both experiment binaries were built from clean source and embed the source SHA above. Artifact
directories are `skottie_player/wskottie_render_tool/dist/linux-x64/{cpu,gpu}/`; their
`build-info.json` records flags/toolchain/hash. Accepted primary and `main` worktree handoffs
retain the accepted CPU hash; foundation's `WMOTION_RENDER` path was not changed.

Machine: Mint 22.3, glibc 2.39, i5-10400, Quadro P1000 4096 MiB, NVIDIA 580.173.02.
Hardware renderer: `Quadro P1000/PCIe/SSE2`, EGL 1.5/OpenGL 4.6. GPU checks/benchmarks ran outside
the device-isolating agent sandbox, with DISPLAY, WAYLAND_DISPLAY and XAUTHORITY absent.
Compiler clang 18.1.3, GN 2175, Ninja 1.12.1. The CPU build remains free of graphics/fontconfig
linkage. GPU dynamically loads vendor EGL/OpenGL; its `ldd` list alone is not its runtime closure.

## Functional checks and CPU preservation

- GPU: **27 passed, 0 failed**. Four GPU identity/error/lazy-init checks, unchanged AC-03..18,
  four rule cases and three m160 upgrade cases. AC-08 verifies repeat image/report determinism
  on this hardware/driver; it does not promise equality across GPUs/drivers.
- CPU: **25 passed, 0 failed, 2 not run**. AC-19 lacks a clean target container; AC-20 was not
  rebuilt for this host-only change. Earlier m160 three-ABI/export/alignment evidence remains
  tied to its accepted source. No new Android device or ABI acceptance is claimed.
- Accepted CPU vs current CPU: **6 jobs, 70 PNGs byte-identical**; reports equal excluding only
  `tool` and `timings`, measure output equal. CPU profiling/surface separation did not alter
  those outputs. This preserves the reviewed sample corpus, not a proof for every document.
- All 17 captured contract hashes and 33 template hashes unchanged. Changed implementation
  files remain below 500 lines. Diff outside the accepted overlay/fork-doc ownership is empty.

## Corpus and measurement method

Frozen corpus: 117 jobs, same document/font/image bytes and job paths for both executables:

- Five render contract jobs at scales 0.25, 0.5 and 1.0, plus the measure job (16).
- All 40 existing foundation review variants and five default variants at scale 1.0 (45).
- The 53 existing foundation graphics probes, three sample times each (53).
- Two synthetic 1080x1080 blur/glow stress jobs, wrapping the original probe in a 3x
  precomposition, all 30 frames with PNG output (2).
- Transparent rectangle at two times for explicit alpha comparison (1).

Twelve workloads have a first observed run plus five reruns. Each invocation creates a fresh
process/context; CPU/GPU order alternates for reruns. OS/driver caches remain warm. These are
not cold-driver measurements or a persistent-context design. Builds/function checks finished
before timings. Whole-process wall time includes setup, readback, metrics, PNG/report and exit;
normal file writes do not request fsync. Median and maximum are reported; five samples do not
establish a production p95. Process peak RSS excludes GPU VRAM/driver memory.

Image stats compare unmodified full RGBA outputs. Report comparisons ignore only identity and
timings; pixel-derived coverage/bounds/previous/loop metrics can differ. No general CPU/GPU
tolerance is adopted. The graphics probes additionally use foundation's existing opaque RGB
diagnostic criteria: mean <=2/255 and fraction with any RGB difference >32 <=2%. Those criteria
are not alpha, whole-template, Android or consumer acceptance.

## Measured outcomes

All 117 jobs complete on both backends. There are **1,128 PNG pairs** with matching paths and
dimensions; **11 pairs are byte-identical**, so GPU is not a drop-in pixel baseline replacement.
All report differences outside `tool`/`timings` are pixel-derived coverage/bounds/previous/loop
metrics. Document facts, frame indices/times, resource diagnostics and measure results match.
Every GPU render profile identifies P1000; no additional stderr warnings were emitted.

| Group | Jobs | PNG pairs | Largest per-image mean RGBA difference (0..255) |
|---|---:|---:|---:|
| Contract scales + measure | 16 | 216 | 0.1465 |
| Foundation variants | 45 | 691 | 0.2836 |
| Graphics probes | 53 | 159 | 0.1446 |
| Synthetic large blur/glow | 2 | 60 | 0.1605 |
| Transparent rectangle | 1 | 2 | 0 |

All **53/53 opaque graphics probes** meet the pre-existing RGB diagnostic criteria. Their worst
per-image mean RGB difference is 0.1927/255; worst fraction above 32 is 0.1914%. No alpha bytes
differ in this corpus, but most jobs have opaque backgrounds; the transparent-rectangle check
and existing GPU semantic probes do not establish parity for arbitrary translucent content.

Visual inspection covered the largest-difference full-size type poster, outer glow, luma matte
and image filtering, at full-frame and magnified crop views. Layout/content/orientation match in
these reviewed frames; differences concentrate on glyph/shape edges and glow falloff. Type-poster
edge pixels reach a 216/255 channel difference despite the small whole-image average, so averages
alone must not decide visual acceptance. Retained comparisons (CPU / GPU / absolute RGB diff x4):
[type poster](gpu-p1000/visual-type-poster.png), [glow](gpu-p1000/visual-glow.png),
[matte](gpu-p1000/visual-matte.png), [image](gpu-p1000/visual-image.png).

Five-rerun median wall times below include all output work. Speedup is CPU/GPU time; values below
1 mean GPU was slower. First observed runs, maxima, all profiles and peak RSS are retained in
the [machine-readable summary](gpu-p1000/summary.json) and raw local results.

| Workload | CPU ms | GPU ms | Speedup |
|---|---:|---:|---:|
| 540 frames, numbers only, scale 0.25 | 556.9 | 573.1 | 0.97x |
| 540 frames, numbers only, scale 0.5 | 2170.5 | 1609.0 | 1.35x |
| 540 frames, numbers only, scale 1 | 8706.5 | 5658.4 | 1.54x |
| Film-fashion PNG + sheets, scale 0.25 | 281.4 | 352.1 | 0.80x |
| Film-fashion PNG + sheets, scale 0.5 | 869.2 | 916.2 | 0.95x |
| Film-fashion PNG + sheets, scale 1 | 2599.1 | 2503.4 | 1.04x |
| Editorial collection, scale 0.5 | 581.1 | 641.6 | 0.91x |
| Editorial collection, scale 1 | 1506.4 | 1570.4 | 0.96x |
| Product promo, scale 0.5 | 825.2 | 790.0 | 1.04x |
| Product promo, scale 1 | 2181.7 | 1880.9 | 1.16x |
| 1080x1080 blur, all 30 PNGs | 1789.3 | 1760.2 | 1.02x |
| 1080x1080 glow, all 30 PNGs | 1802.7 | 1732.9 | 1.04x |

Interpretation: context setup costs about 40–47 ms in these measured reruns. At 540 full-size
frames, GPU metrics take about 4.7 s of the 5.7 s whole job; accelerating draw alone cannot remove
that CPU work. In the large effect PNG jobs, output takes roughly 1.3–1.5 s. Differences of only
a few percent are not compelling adoption evidence from five runs. Peak host RSS across the
12 measured workloads is approximately 15–121 MiB for CPU and 118–163 MiB for GPU; these are
process memory observations, not GPU VRAM totals.

The next useful review is with foundation: decide whether the measured larger-workload benefit
justifies a separately selected GPU artifact and accepted visual/metric differences. Keep the
accepted CPU path for default/CI. A later optimization study could target pixel metrics or PNG
cost; persistent contexts/batching would be a new execution contract, not an assumed speedup.

## Technical follow-up: Android FBO reuse and remaining optimization

Reviewed after the owner asked whether the proven Android texture/FBO path could improve this
host. The implementation is a tested synchronous baseline, not a fully optimized GPU pipeline.
The recommendation to retain CPU as default applies to the measured implementation; it is not
an upper bound on GPU performance.

There are two Android paths in the current sources:

- `SkottieRuntime.cpp:nDraw` wraps a caller FBO with 8/16 stencil bits and draws directly when
  wrapping succeeds. This avoids the adapter's intermediate final-image blit.
- Its fallback and legacy `glSkottie.cpp:nDrawFrameToCurrentFbo` render into a cached Ganesh
  surface, borrow its texture without a pixel copy, then `drawImage` into the caller FBO.
  Borrowing is zero-copy; that final GPU blit still exists. Foundation's `SkottieContentTarget`
  creates/caches the texture/FBO and optionally stencil. Prior device evidence belongs to its
  recorded binaries; current m160 device acceptance remains a separate gate.

Host `GpuSurface.cpp` already reuses one Ganesh target, context and readback bitmap per job.
It draws into that target and reads it directly; there is no adapter-owned second destination
FBO or final texture-to-FBO blit to remove. Skia/driver internal resolves, conversions or copies
have not been characterized with a GPU trace, so this is not a claim of zero internal GPU copies.
Android's consumer can keep using the texture on the GPU. The current host consumes CPU pixels
for metrics, PNG and sheets; replacing its target with a caller-owned FBO alone cannot eliminate
that transfer. No redundant explicit flush/finish is added before `SkSurface::readPixels`, which
flushes/submits through pinned Ganesh's `SurfaceContext` implementation.

Optimization opportunities identified at that audit checkpoint are below. The owner subsequently
authorized the first metrics/buffer slice; its implementation and before/after evidence are tracked
in [the slice record](HOST_GPU_METRICS_SLICE.md). The original benchmark above stays unchanged.

1. CPU metrics and buffer traffic first. `MeasureCoverage` and `MeasureDifference` traverse the
   pixels separately and `Snapshot::store` copies the previous frame. Inspection of the actual
   `811cc955eb` GPU binary shows scalar pixel loops in both metrics functions (SSE instructions
   outside those loops handle final numeric conversions). SIMD, fused passes and reusable
   ping-pong pixel buffers are candidates while preserving exact counts, bounds, `>2` difference
   threshold and final rounding. This can help both CPU and GPU modes. Disassembly retained in
   local `out/gpu-evaluation/performance-audit/`.
2. Overlap stages with a bounded queue: GPU render/readback, then CPU metrics/PNG work, retaining
   request order and explicit buffer/context lifetimes. Pinned `SkSurface.h` exposes
   `asyncRescaleAndReadPixels`; asynchronous transfer depends on backend support and can fall
   back to synchronous reads. Submit/callback servicing is required. It is a candidate to measure,
   not a guaranteed speedup or zero-copy path. See [Skia API](https://api.skia.org/classSkSurface.html).
   PNG encoding is currently serial with all filters and zlib level 6. Changing lossless compression
   or filter settings can change PNG bytes; evaluate that separately from optimizations that
   preserve the existing encoded output.
3. A separate numbers-only experiment could compute reductions on GPU and transfer only metrics,
   avoiding full-frame readback. It must match the existing RGBA byte/alpha/color-space and integer
   metric semantics, including loop comparisons. PNG output still needs its encoder's pixel data.

Reusing a context across jobs would reduce the observed ~40–47 ms setup, but the context is already
reused across frames within each job. Cross-job reuse requires a batch/session execution design
and remains separate scope. No implementation, build or benchmark changed in this source audit.

## Evidence and reproduction

The implementation/commands and provisional interface are in
[GPU_EXPERIMENT.md](../../../skottie_player/wskottie_render_tool/GPU_EXPERIMENT.md).
Full local evidence is retained under `out/gpu-evaluation/`: `corpus-final/corpus.json`,
`results/results.json`, CPU/GPU images/reports, per-run stderr/profile/RSS, acceptance logs,
`cpu-regression/comparison.json`, `environment.json` and stable experiment copies in
`artifacts/{cpu,gpu}/`. Build logs are in `out/gpu-environment/`.

Versioned evidence: [summary/hashes](gpu-p1000/summary.json), [GPU checks](gpu-p1000/gpu-checks.txt),
[CPU checks](gpu-p1000/cpu-checks.txt), [CPU regression](gpu-p1000/cpu-regression.json),
[CPU build](gpu-p1000/cpu-build-info.json), [GPU build](gpu-p1000/gpu-build-info.json),
[environment](gpu-p1000/environment.json). Both executables require glibc 2.38+ on this build;
vendor graphics runtime compatibility is an additional GPU requirement. No K620, Proxmox/LXC,
SSH deployment, clean-container packaging or Android-device checks are included.
