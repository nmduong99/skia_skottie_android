# Host acceptance and delivery

Acceptance owner: repository owner. Producer runs host/build checks; owner supplies device comparison.
Definition: captured [contract v1 acceptance table](../../contracts/skottie-host-render-tool/README.md#acceptance-checks).
Summaries below preserve check IDs; full source-contract conditions and thresholds still apply.
Current evidence belongs in [STATE.md](STATE.md).

| ID | Check | Required evidence |
|---|---|---|
| AC-01 | Version | JSON: contract 1, milestone 160 (ADR-007; captured work order remains m151), actual fork build SHA, unicode backend |
| AC-02 | Headless | All checks with DISPLAY unset and no GPU visible |
| AC-03 | Load only | Sample facts 1080×1920/30fps/3s/90 frames; empty times, no images |
| AC-04 | Fonts | Registered Vietnamese title draws; measure has no missing glyphs and fits box |
| AC-05 | No system fonts | Missing font produces no title, shapes still draw, missing registry/log evidence |
| AC-06 | Images | Correct upright marked product at 2s; missing-image behavior preserved |
| AC-07 | Time | Expected sample states at 0, 0.3, 2 seconds |
| AC-08 | Determinism | Byte-identical PNG/report except timings across runs and worker counts if supported |
| AC-09 | Scale | Quarter size 270×480 with whole composition |
| AC-10 | Sheets | 12-frame labels/gutters/maxEdge; overflow continues on second sheet |
| AC-11 | Frame differences | Known still/moving/loop/nonloop fixture statistics |
| AC-12 | Coverage/bounds | Known transparent rectangle within one output pixel |
| AC-13 | Four compiler documents | Load OK, no Skottie logs, resources registered, 90/270/409/540 frames, complete layer names |
| AC-14 | Mattes | No picture pixel outside product clip at sampled times |
| AC-15 | Numbers only | 540 report entries, no image files |
| AC-16 | Unsupported content | Expression and unsupported-effect fixtures; diagnostic or documented silent limitation |
| AC-17 | Bad input | Truncated/empty/non-Lottie JSON, unknown field, bad font file, unwritable output; specified exits, no crash |
| AC-18 | Measure agreement | Text render bounds contained within one-pixel tolerance; only unknown-font measure item fails |
| AC-19 | Packaging | Only permitted C/C++ runtime linkage; clean recorded-distribution execution; glibc floor |
| AC-20 | Android untouched | Same-branch Android builds, exact exported-symbol set unchanged; behavior preservation evidence |

Runner prints a pass/fail line per check and identifies build/environment. Missing prerequisites are
not passes. Capture logs and failed fixtures; do not omit a check to achieve a green summary.
Add focused failure/cleanup/path-limit cases needed to establish the stated hard rules, including an
unrelated sentinel file in the output directory. These complement, not replace, the 20 checks.

## Deliverables

| ID | Artifact | Completion condition |
|---|---|---|
| D1 | Sources, build script/args, branch and commit | Reproducible source, actual immutable build identity |
| D2 | Linux `wmotion-render` | Runnable artifact and SHA-256 |
| D3 | `HOST_TOOL_NOTES.md` | Five decisions, engine/fork pins, distro/compiler/glibc, commands/args, size/ldd, unicode and all deviations |
| D4 | `SUPPORTED_FEATURES.md` + `supported-features.json` | Same inventory with source file and full/partial/none plus logged/silent behavior |
| D5 | Acceptance runner + fixtures | All check results with machine/build context |
| D6 | Sample job outputs | Reports/sheets/measure outputs for the four compiler documents and supplied jobs |

D4 covers layer/shape types, fills/strokes/gradients, masks/mattes/blends, effects by match name,
layer styles, text animators/selectors/boxes/resize/per-character 3D, time remapping, precomps,
slots, markers and expressions. It is not filled from general Lottie support claims.

Device gate: owner compares the same sample/time/size with Android output and accepts normal filtering
tolerance. Record backend differences, build/device identifiers and retained images. Host/build
acceptance does not prove Android behavior or device performance. Compilation alone, a successful
request, a directory of unversioned binaries, or images from another renderer is not acceptance.
