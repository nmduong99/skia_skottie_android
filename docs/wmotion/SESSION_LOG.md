# Session log

Append-only meaningful-work history. Not a default preread and not current-state authority.

## 2026-11-17 — Agent harness and next-phase decisions

- Request: materialize repo-specific docs from supplied templates, inspect foundation host contract,
  and propose an overlay/upstream strategy before implementation.
- Environment/baseline: working `main` at `26ae5b827f`; local `origin/main` at `a46b40d2b3`.
- Outcome: added root entry and core harness, build-unit/lifecycle/build/source-size guides, host
  feature package, snapshot contracts/samples with hashes, and upstream runbook. Created only a
  README in the accepted `skottie_player/wskottie_render_tool/` folder.
- Verified that `a46b40d2b3` already adds the runtime/independent GN root and restores all
  upstream-owned files against `76941bbcaf`. Identified stale external debug-patch wording and
  logger-sharing risk. Preserved user-supplied templates and external dirty working files.
- Owner decisions: nested overlay; Linux/folder delivery; CPU host m151 first, then paired
  Android/host upgrade on isolated branch/worktree, then GPU evaluation. Recorded ADR-001–005
  and feature H-ADR-001; source contract snapshots remain byte-preserved.
- Evidence: source/config/ref/diff inspection; template and source SHA-256 manifests; documentation
  link/anchor, JSON fixture, routing/ADR and file-size validation. No native/Gradle build, device,
  visual, runtime/GPU or clean-container acceptance was run for this docs-only change.
- Upstream web observation: main m160, commit `41fd196d73e0b50ab25a24f3a825d01994c5a54e`;
  not fetched or selected for integration. Owner's Debian/K620 environment differs from this
  session's Mint/P1000 observations; GPU usability remains unverified.
- Follow-up: incorporate existing m151 fork commits when native implementation begins; obtain
  pinned licensed sample font, implement host and all producer gates, record target Debian/glibc
  before delivery. No commit, remote update, source move or upstream sync was performed.

## 2026-11-17: host tool readiness review

- Owner fast-forwarded `main` to `a46b40d2b3` (former T1). Docs stay uncommitted.
- Pinned dependencies, gn and ninja fetched; owner installed clang 18.1.3. Probe CPU config built
  the Skia/Skottie static libraries in 268 s. No tool source, Android build or acceptance check.
- Source review of `SkottieRuntime.cpp`: resources, observer and measure bodies move to a shared
  core unchanged; the logger needs a structured seam with an Android sink that keeps the 512-char
  line and 64 KB caps. Three contract/source differences recorded as snapshot risk G7.
- Foundation audit: no font file in that repository; `nDraw` uses 8 stencil bits and a transparent
  clear in player/export. Owner: build on this Mint machine, Debian server later.

## 2026-11-17: host render tool implemented

- Branch `host-render-tool` created from `a46b40d2b3`; docs harness committed first.
- Extracted `wmotion_core` from `SkottieRuntime.cpp` and split the Android runtime into three
  units. Android rebuilt on Linux for three ABIs: same 30 exports and args as the baseline build
  made the same day.
- Implemented `wmotion-render` (version, render, measure) with its own GN root, tracked args,
  `build.py`, acceptance runner, fixtures and pinned OFL font. Clean build from `02f556b08c`:
  22 checks passed, AC-19 not run (no container runtime; Debian server not available).
- Findings: contract sketch sets a font manager the device does not (tool follows the device);
  `nMeasureText` line count is always 1 (preserved, owner decision pending); measure and render
  bounds agree within a pixel; the four compiler documents load with no Skottie log entries.
- Not done: device comparison, hand-over to the foundation, merge and push.

## 2026-11-17: text line audit and hand-over folder

- Owner: AC-19 waits for the Debian server; host frames look close to the Android build; commit
  identity `Duong Nguyen <nmd99.uet@gmail.com>` confirmed; hand-over through a folder in this
  repository.
- Audited text line behavior against m151 and upstream `main`: line count needs
  `kFragmentGlyphs` (one-flag fix measured on 160 cases, no other value changes, not applied);
  only `\r` breaks a line, `\n` draws a missing-glyph box; shrink-to-fit re-wraps.
- Added `skottie_player/wskottie_render_tool/handoff/` with `HANDOFF.md`; executable copied
  there, git-ignored.

## 2026-11-17: line count and line break fixes

- Owner approved both proposals. `cbad77aa3c`: `MeasureText` shapes with `kFragmentGlyphs`
  (real line count); `nSetLayerText`/`nMeasureText` and `measure` normalize `\n` to `\r`.
- Rebuilt three Android ABIs and the host tool from that commit: 30 exports unchanged;
  acceptance 23 passed, AC-19 not run. Sample outputs regenerated: sheets byte-identical,
  `title-long` now reports 3 lines.
- `handoff/` holds the new executable and the three Android libraries (not committed, not
  device-verified).

## 2026-11-17: foundation hand-off H1, GL vertex state

- Foundation reported a black preview on SM-A566B after a trimmed stroke: Ganesh left a vertex
  attribute divisor of 1. Confirmed in `GrGLVertexArray.cpp` (divisor set per attribute, on the
  default vertex array when Ganesh binds none of its own).
- `1b5ae1fa6a`: `nDraw` binds vertex array 0 and zeroes all divisors on return, then invalidates
  Ganesh's vertex state. Three ABIs build, 30 exports; host acceptance unchanged (23 passed).
- Device check not run in the fork (no harness); libraries staged in `handoff/android/`.

## 2026-11-18: upstream sync audit

- Owner requested a conflict/update audit against Googlesource and GitHub Google Skia. Live main
  refs matched at `90f942bba5b7b919aedfa3ea05dcfe9c571325b1` (m160); origin confirms the host branch
  is already pushed at `bad97296f9`, nine commits above main `a46b40d2b3`.
- Fetched the exact candidate into a temporary bare shared clone. Merge-tree trials against both
  branches exit 0 with no conflicts or overlapping changed paths. Incoming history: 2,111 commits,
  2,793 changed files since upstream base `76941bbcaf` (2026-06-28).
- Candidate-header syntax checks pass for 18 host and 11 Android arm64 overlay source units using
  existing build defines/options. No candidate GN generation, DEPS sync, full build/link or runtime
  test. No change to primary Git refs/remotes, native source, dependencies or delivered binaries.
- Recorded useful Skottie fixes/features and migration items (obsolete libavif arg, version gate,
  text tracking/measure scope, dependency/build and GL regression checks) in the
  [audit](delivery/UPSTREAM_AUDIT_2026-11-18.md). Recommend canonical Googlesource for future upstream;
  retain overlay layout and paired integration in an isolated worktree.
- Corrected stale branch status and docs ownership: upstream owns `docs/examples/`; harness paths
  are additive. Updated routing, runbook, state, constraints and historical proposal pointers.

## 2026-11-18: paired m160 integration and documentation namespace

- Owner requested phase 2 and selected `docs/wmotion/` for all fork documentation. Created
  `integration/skia-m160` in `out/worktrees/skia-m160`, starting from `bad97296f9`; added canonical
  Googlesource `upstream`, fetched and merged `90f942bba5` with no conflict. Original checkout,
  m151 binaries and foundation consumer files retained.
- Moved fork harness/contracts/templates/evidence and updated root entry/live links/test paths.
  Preserved upstream `docs/examples/` and `docs/architecture/CPU.*`; all 17 captured contract hashes
  and 33 selected template hashes remain unchanged. Final upstream-owned diff is empty.
- Synced and verified 45 DEPS pins independently in the worktree. Removed obsolete libavif args,
  updated the version gate to 160 and refreshed the 249-entry capability inventory. No adapter
  C++ changes; schemas stay v1. Document tracking works in render; measurement remains zero-tracking.
- Build source `40615ba14709bb190e89300c1f0b19ecb08798be`: host builds/runs; all three Android ABIs
  build with exactly 30 JNI exports and 16 KB alignment. Acceptance: 26 passed, 0 failed,
  AC-19 NOT-RUN (exit 3), still owner-deferred. Device/GPU/Gradle checks not run.
- Six supplied jobs compared with the retained m151 binary: 70 PNGs byte-identical, reports equal
  except tool/timing, measure identical. Three new regression cases pass; tracking and Color Overlay
  negative controls fail on m151 as expected.
- Staged host, three stripped JNI libraries and three unstripped symbol files in this worktree's
  handoff folder. Durable hashes, comparison, dependency pins and limits are linked from
  [upgrade evidence](delivery/SKIA_M160_UPGRADE.md). No push, main merge or consumer replacement.

## 2026-11-18: owner-accepted m160 main integration and phase 3 overview

- Owner reports valid foundation output and explicitly authorizes commit, merge and push.
  Read and hash-pinned foundation's consumer review; both staged ARM hashes independently match.
  Additional evidence: 40 variants / 614 PNG pairs identical, 49 passing foundation tests and two
  pre-existing placeholder failures reproduced on m151. M-N1 device and AC-19 remain pending.
- Fetched origin; main had no divergent commits. Fast-forwarded main from `a46b40d2b3` to the
  reviewed integration `5c4795012d` in the existing m160 worktree, preserving its artifact paths
  and the original m151 checkout's uncommitted audit docs. Artifact build source stays `40615ba147`.
- Recorded consumer acceptance and a phase 3 overview: actual Debian/K620 environment and CPU
  baseline, separate headless Ganesh/GL experiment, correctness/end-to-end benchmark, adoption
  decision. No GPU code, driver change or new benchmark in this publication task.
- Publication is owner-authorized; origin/main is checked against the resulting commit after push.

## 2026-11-18: primary development branch synchronized to m160

- Owner requested syncing the existing `host-render-tool` branch with accepted main and cleaning
  obsolete docs. Fetched origin and fast-forwarded `bad97296f9` to `5a15a02871` without conflicts.
  Main and its worktree remain the accepted baseline; ongoing host/native work uses the primary
  checkout, with GPU as a separate optional workstream.
- Compared all eight local docs with namespaced main documents. Audit/layout content is already
  represented; old state/routing was superseded. Backed up exact bytes, hashes and the local patch
  under `out/references/host-render-tool-sync-20261118/` before removing the duplicate copies.
  Retained captured contracts/templates and dated evidence. Condensed the old layout proposal,
  removed resolved bootstrap questions and corrected stale build/branch instructions.
- Archived m151 staging, handoff binaries and GN trees under `out/references/m151/`, preserving
  relative paths and verifying all four reference artifact hashes. No old branch is needed to
  preserve that reference. The foundation's accepted m160 worktree bundle and paths are unchanged.
- Synced primary dependencies to the 45 m160 DEPS pins, all clean. Generated fresh host and
  three-ABI Android GN graphs with strict unused-argument checks. Copied accepted m160 artifacts
  into primary staging/handoff; seven handoff and four staging hashes match. No native rebuild.
- Primary host acceptance rerun: 25 passed, 0 failed, AC-19 and AC-20 NOT-RUN (exit 3).
  This does not replace the earlier producer's 26-pass record, which includes the Android rebuild.
  Local logs are in `out/checkout-sync-20261118/`; device, Debian and GPU checks remain open.
- Reconciled current foundation requirements: host v1 is implemented; M-B2b native device test
  project remains pending alongside M-N1 and CPU/device comparison. M-N2 belongs to foundation.
  Further host contract extensions are separate consumer requests, not automatically GPU work.

## 2026-11-18: local GPU environment and optional Proxmox LXC target

- Owner permits using the current machine for GPU development and identifies a possible remote
  Proxmox LXC target: dual E5-2678 v3, 32 GiB RAM, Quadro K620. No remote connection/configuration.
- Outside the agent sandbox, NVIDIA-SMI reports P1000 4096 MiB / driver 580.173.02. EGLDevice
  provides NVIDIA EGL 1.5 / OpenGL 4.6 with DISPLAY and WAYLAND_DISPLAY unset. Earlier failures
  inside the sandbox were caused by unavailable device nodes, not an established driver defect.
- Ran a small EGLDevice/pbuffer clear/readback probe on the P1000; all 4x4 pixels match within
  one byte. Probe/results are in `out/gpu-environment/`. No Skia GPU code or benchmark ran.
- Updated the GPU plan to use local development first and treat remote LXC deployment as an
  optional operational choice. Its GPU device/library setup and guest glibc must be verified
  separately; CPU AC-19 remains open and does not require the physical Debian server.

## 2026-11-18 — Local GPU prototype implementation

Owner authorized proceeding after selecting local P1000 development and optional Proxmox LXC
deployment. Created `host-gpu-evaluation` from `host-render-tool` at `5bf73b1fdc9b`. Added an
isolated EGLDevice/Ganesh target, synchronous readback and stderr profiling, with a shared host
render loop and CPU raster implementation. No upstream, Android or shared-core edits.
Initial builds pass; GPU checks 27/27 on physical P1000, CPU 25 passed/0 failed/AC-19+20 not run.
Frozen corpus contains 117 jobs and 12 repeated timing workloads. Clean-source artifacts and
comparison/performance evidence follow separately; accepted CPU handoff remains unchanged.

## 2026-11-18 — P1000 GPU comparison and timing evidence

Clean source `811cc955eb4c037c53cc0bf680a46591b5a43f77` builds independent CPU/GPU binaries.
GPU checks pass 27/27; CPU 25 passed, zero failed, AC-19/20 not rerun. Accepted CPU vs current
CPU preserves 70 PNG bytes across six jobs and reports except identity/timing. Both accepted
CPU handoffs remain unchanged; no upstream, Android or shared-core code changed.

Frozen CPU/GPU comparison completed 117 jobs and 1,128 PNG pairs. All 53 opaque graphics probes
meet foundation's existing RGB criteria; report differences are exclusively pixel-derived after
excluding identity/timing. Visual review covered worst type-poster text edges, glow, matte and
image filtering. GPU output is not byte-identical to CPU and is not consumer/device acceptance.

Twelve workloads measured five times each, including setup/readback/metrics/PNG and teardown.
Numbers-only 540-frame jobs gain 1.35x at half scale and 1.54x at full scale; PNG reviews range
from regressions to modest gains. Recommend CPU default, optional GPU for measured workloads.
P3.1/P3.2 local work is complete; P3.3 adoption/selection/tolerances remain a foundation/owner
review. Debian/K620/LXC deployment remains optional and untested. See
[versioned results and hashes](delivery/HOST_GPU_P1000_EVALUATION.md). Stable local experiment
binaries are in `out/gpu-evaluation/artifacts/{cpu,gpu}/`; full raw results stay under that root.

## 2026-11-18 — GPU performance source audit against Android FBO paths

Owner asked whether Android's proven texture/FBO integration could improve host rendering.
Compared runtime direct-stencil FBO and legacy borrowed-texture/blit code with foundation target
ownership and current host Ganesh surface. Host already caches its target/context/readback per job
and has no extra caller-FBO blit. Its synchronous full-frame readback and serial CPU metrics/PNG
remain optimization opportunities. Current binary disassembly confirms scalar pixel loops in
coverage/difference metrics; the recorded 540-frame full-size GPU profile spends ~4.71 s in
metrics/copies against ~0.88 s in draw/readback. Recorded prioritized candidates in the
[evaluation follow-up](delivery/HOST_GPU_P1000_EVALUATION.md#technical-follow-up-android-fbo-reuse-and-remaining-optimization).
No implementation, new benchmark, device check or adoption decision in this audit. CPU-default
recommendation describes current measured performance, not an optimized GPU upper bound.

## 2026-11-18 — First metrics/buffer performance slice implementation

Owner authorized the next slice and reaffirmed local GPU usefulness alongside CPU CI/CD.
Implemented fused SSE2 coverage/difference with exact integer semantics and scalar fallback,
plus GPU readback buffer exchange to avoid previous-frame memcpy. CPU retains its raster copy;
last-request retention is skipped. No CLI/schema, PNG encoder, render backend, Android, shared-core
or upstream changes. Native 4,450-case SSE2/scalar differential tests and targeted ASan/UBSan pass;
initial CPU acceptance is 25 passed/0 failed/AC-19+20 not run. Clean-source per-backend image/report
verification and interleaved before/after CPU/GPU timing follow. See
[slice record](delivery/HOST_GPU_METRICS_SLICE.md).

## 2026-11-18 — Metrics slice verification on CPU and P1000

Source `022ce17832` passed 27 GPU checks and 25 CPU checks, with AC-19 and AC-20 deferred.
Each backend reproduced the report metrics and all 1,128 PNGs across the 117 frozen jobs.
The full-size 540-frame metrics job took 5.04 s on the optimized CPU build and 1.79 s on P1000.
The optimized copies and manifests are in `out/gpu-metrics-slice/artifacts/{cpu,gpu}/`.
[Performance and reproduction](delivery/HOST_GPU_METRICS_SLICE.md).

## 2026-11-18 — Consolidate m160 and GPU branches

Retain `host-render-tool` in the primary checkout and `main` in the existing m160 worktree.
Both branch histories include integration tip `5c4795012d` and GPU evaluation tip `73ab24ec94`.
CPU remains the default. GPU adoption and the existing device and packaging gates remain open.

## 2026-11-19 — H17 local native release for Foundation

Published CPU release `m160-20261119-01` from the verified host `022ce17832` and
the six Android binary/symbol files from `40615ba147`. All 27 payload hashes and
sizes and the live version matched after copying the bundle to a temporary path.
All six bundled jobs ran there, producing 70 byte-identical PNGs versus the old
handoff and matching reports excluding identity/timing and matching measurements.
A Ninja CPU rebuild compiled six host sources and relinked; all 28 published files
including the manifest retained their SHA-256. Foundation H13 supplies the limited
ARMv7 readback evidence. No new device or clean-container run. Existing handoff
copies are retained during consumer migration. [Layout and lock](delivery/NATIVE_RELEASES.md).

## 2026-11-19 — Retire staging after the Foundation lock cutover

Fast-forwarded local `main` through H17 (`a8dac51d5b`) and made it the sole checkout.
Removed the integration worktree, m151 archive, two GPU experiment trees and legacy
handoff payloads. Those paths occupied 10,413,551,104 bytes of allocated space before
cleanup. Kept the published releases, local build staging and host GN tree.
The [baseline](delivery/HOST_GPU_P1000_EVALUATION.md) and [metrics](delivery/HOST_GPU_METRICS_SLICE.md)
records link to compressed per-run results verified against their recorded SHA-256.
Verified the release manifest and all 27 payloads and ran Foundation's lock verifier
with `--libs` against both staged ARM libraries.

## 2026-11-20 — H26 exact host times

Published `m160-20261120-02` from clean CPU source `6fc1068922` on `main`. The exhaustive
sweep passed all 240,012 labels. The H23 probe corrected three labels and restored the layer
at frame 672. The existing CPU suite retained its pixels, and all six Android payloads match
the prior release. Acceptance recorded 28 passed, zero failed, AC-19/20 not run.
[Foundation handoff and contract patch](delivery/releases/m160-20261120-02/H26-RESULT.md).

## 2026-11-21 — H35A runtime hooks and paired release

Foundation handoff `8477b7f`, fork base `8ff5c75ee7`. Implemented typed slot edits and marker
metadata in the shared builder and seven additive JNI methods. Deleted the fork Kotlin copy.
Published local CPU release `m160-20261121-01` from `3d55b3e317` on main. Verified all three
ABIs, 30 prior plus seven new exports, alignment, fixed-time live-edit pixels and all 28 payload
hashes. Six regression jobs matched H26. Acceptance 30 passed, zero failed, AC-19 deferred.
Foundation owns adoption and H35A device checks. [Result and signatures](delivery/releases/m160-20261121-01/H35A-RESULT.md).

## 2026-11-22 — H40 runtime API delivery

Published `m160-20261122-01` from `3afc3e02da` with five new JNI calls, host live edits, guarded DstOver highlights, underline and karaoke. All 70 regression PNGs matched. 35 checks passed, AC-19 deferred. Standalone EGL/JNI probes passed on SM-G988B and SM-A115F. [Result, timing samples and lock hashes](delivery/releases/m160-20261122-01/H40-RESULT.md).
