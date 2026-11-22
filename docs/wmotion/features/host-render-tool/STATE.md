# Host tool current state

- Recommended H40 CPU release [m160-20261122-01](../../delivery/releases/m160-20261122-01/H40-RESULT.md) adds slot jobs, marker reports, explicit character fallback and decorators. 35 passed, 0 failed, AC-19 deferred. Six jobs preserved all 70 PNGs.
- Previous Foundation CPU release [m160-20261121-01](../../delivery/releases/m160-20261121-01/H35A-RESULT.md)
  builds host and Android at `3d55b3e317`. Host hook tests cover all five slot types, fixed-time pixel
  changes and marker metadata. Acceptance recorded 30 passes, zero failures and AC-19 deferred.
  All six regression jobs match H26, including 70 PNGs. Earlier builds are documented below.
- Verified 2026-11-18 on Mint 22.3: paired m160 integration, **26/27 producer checks passed,
  zero failed; AC-19 owner-deferred**. No device comparison or Debian execution.
- The original paired m160 source is on `main`; build source `40615ba14709bb190e89300c1f0b19ecb08798be`.
  Upstream `90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, milestone 160.
- Original paired host SHA-256 `da1fdaf83fe6dcc49a5989d4295c2bde788568224ffdba793e369b78f0863acf`,
  19,571,928 bytes, glibc 2.38+. [Build notes](../../../../skottie_player/wskottie_render_tool/HOST_TOOL_NOTES.md).
- Owner-approved sequence: CPU m151 reference → paired upgrade → optional GPU evaluation.
  Versioned manifests identify m151 and the original m160 pair. Development continues on `main`.
- Host `dist/` holds local CPU/GPU builds. Clean GPU source `811cc955eb` passes 27/27 checks;
  branch CPU passes 25, zero failed, AC-19/20 not run. Accepted CPU vs branch CPU preserves all
  70 PNG bytes across six jobs. GPU evaluation covers 117 jobs/1,128 PNG pairs; 53/53 graphics
  probes meet the existing opaque RGB criteria. Whole-job benefit is workload-dependent;
  recommend CPU default and selective optional GPU. [Evidence](../../delivery/HOST_GPU_P1000_EVALUATION.md).

The optimized candidate from `022ce17832` passed 27 GPU and 25 CPU checks. For each backend,
117 jobs reproduced all 1,128 baseline PNGs and the report metrics. [Slice evidence](../../delivery/HOST_GPU_METRICS_SLICE.md).

## Implementation

`wmotion-render` provides version/render/measure with CPU surfaces, registered resources and no
system font fallback. Host and Android share `wmotion_core` and have independent GN roots.
The upgrade removes obsolete build args; no C++ adapter change is needed. Public schemas remain v1.
Document tracking and Color Overlay now follow m160. Measurement still has zero tracking.

## Evidence

[Full acceptance output](../../../../skottie_player/wskottie_render_tool/acceptance-results.txt):

| Checks | Result |
|---|---|
| AC-01 to AC-18 | Passed, including m160 version, headless/determinism, compiler documents, input handling and measure/render agreement at zero tracking |
| AC-19 | NOT-RUN: permitted local runtime linkage and glibc floor verified; no clean container or Debian run |
| AC-20 | All three Android ABIs build with the exact 30 baseline JNI names; 16 KB alignment passes |
| Four existing rule cases | Passed: output cleanup, limits, strict jobs, text lines |
| Three m160 upgrade cases | Passed: document tracking, Color Overlay opacity/alpha, zero-glyph bidi controls |

[Six-job comparison](../../delivery/SKIA_M160_COMPARISON.json): all 70 PNGs byte-identical to
m151; reports equal excluding only tool identity and timings; measure output identical. The new
tracking and Color Overlay tests fail for the expected missing behavior on m151 and pass on m160.
This is not a rerun of every historical capability probe or proof of Android GPU behavior.

[Artifact manifest](../../delivery/SKIA_M160_ARTIFACTS.json) identifies host, three JNI libraries,
three symbol files and build args. [Upgrade record](../../delivery/SKIA_M160_UPGRADE.md) records
source/dependency identities, limits and reproduction. Sample reports/sheets now come from m160.

## Open gates

- AC-19 on the owner's Debian server or a clean recorded-distribution container, deferred by owner.
- Android device contract checks and CPU/device comparison with matching fonts, including H1
  vertex/divisor state after trimmed-stroke drawing. Keep the consumer workaround until verified.
- Foundation consumed the host bundle and staged both ARM libraries. Owner accepted output and
  authorized main publication; [review](../../delivery/SKIA_M160_CONSUMER_REVIEW.md) records the
  additional 614 identical PNG pairs and two existing placeholder test failures. M-N1 is pending.
- Optional GPU host evaluation: [overview](../../proposals/HOST_GPU_EVALUATION.md). It does not
  replace CPU maintenance or the outstanding foundation/native work in [TASKS.md](TASKS.md).
