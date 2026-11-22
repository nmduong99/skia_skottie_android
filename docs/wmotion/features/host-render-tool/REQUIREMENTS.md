# Host tool requirements

Authority: [captured v1 work order](../../contracts/skottie-host-render-tool/README.md), reconciled
with explicit owner decisions in root ADR-002/003/004. Summaries here do not replace its schema.

## Outcomes and scope

| ID | Requirement | Completion evidence |
|---|---|---|
| H-R1 | Review one authored Lottie piece through report, sheet, then selected full-size frames | CLI outputs from real Skottie |
| H-R2 | Inspect full motion documents numerically without writing images | 540-entry film report and no image files |
| H-R3 | Measure batches of text using Android-equivalent shaping | `measure.json` and render/measure bounds checks |
| H-R4 | Expose unsupported/partial/silent features from pinned Skottie sources | Matching Markdown/JSON capability inventory with source references |
| H-R5 | Deterministic headless execution without system fonts or runtime network | Repeat-run bytes, environment and missing-resource checks |
| H-R6 | Preserve current Android API and behavior | Same-source Android rebuild, symbol comparison and behavioral evidence |

Public commands stay `wmotion-render version`, `render --job ... --out ...`, and
`measure --job ... --out ...`. Contract version is 1, initial Skia milestone 151. Unknown job fields
are errors; relative input paths resolve from the job directory; stdout is reserved for `version`.
The paired upgrade approved in ADR-007 moves the engine milestone to 160 while keeping schema v1.
Text measurement remains zero-tracking; rendered Lottie document `tr` is supported by m160.

Outputs: `report.json`, optional `frames/NNNN.png`, `sheet-NN.png`, or `measure.json`. Reports include
document facts, resources, diagnostics, optional layer list, coverage/bounds, previous-frame/loop
differences and timings. Preserve exact units, rounding, ordering, thresholds and exit codes from
the source contract. Missing resources do not automatically fail document load.

Resources use registered identifiers → allowed embedded data → missing, with no file-path/system-font
fallback. CPU surface: premultiplied RGBA8 sRGB; composition scale/time behavior matches the contract.
Limits: scale in (0,1], output ≤4096 per side, request ≤20000 frames. Encoding is fixed and repeatable.

Platform: Linux x86_64 CPU, no display/GPU dependency. Statically link Skia and its vendored text/image
dependencies; record allowed runtime linkage, glibc floor and toolchain. Deliver the six source-contract
deliverable groups, including executable SHA-256, acceptance runner and sample outputs.

Speed guidance is informational, not a hard gate. CPU/GPU/device images are not promised byte-equal.
GPU, Windows, long-running service, animated output, audio, video replacement, per-layer pixel metrics,
and image-reference comparison are outside v1. H40 adds [slot edit jobs and marker reports](../../contracts/H40-runtime-api.md). Later phases are [ROADMAP.md](ROADMAP.md).

Owner-authorized phase-3 evaluation (ADR-008) adds a separate experimental GPU executable on
local P1000. Compare frozen inputs, explicit hardware identity, errors and full-job cost; preserve
CPU output/acceptance and accepted handoff. This does not extend the shipped v1 backend promise.
