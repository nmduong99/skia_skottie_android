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
