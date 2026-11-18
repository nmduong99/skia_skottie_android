# Paired Skia m160 upgrade — 2026-11-18

Owner requested phase 2 after the upstream audit and selected `docs/wmotion/` for fork docs.
Integration branch: `integration/skia-m160`. Upstream pin:
`90f942bba5b7b919aedfa3ea05dcfe9c571325b1`. Product source/build commit:
`40615ba14709bb190e89300c1f0b19ecb08798be`; later commits record evidence only.

## Scope and ownership

- `upstream` now uses `https://skia.googlesource.com/skia.git`; `origin` remains the fork.
- Integrated in an isolated worktree based on `bad97296f9`, retaining shared `wmotion_core`, the
  host tool, line-count/newline changes and Android H1 vertex-state cleanup.
- No product edits to upstream source/build files. The final upstream diff is confined to
  `skottie_player/`, `docs/wmotion/` and root `AGENTS.md`.
- Fork harness/contracts/templates/evidence moved to `docs/wmotion/`; root entry and live links,
  including acceptance fixture lookup, updated. Upstream `docs/examples/` and
  `docs/architecture/CPU.*` stay in place with upstream bytes.
- All 17 captured contract files and 33 selected template hashes are unchanged. The original
  work orders remain m151 snapshots; ADR-007 and contract reconciliation record the approved
  engine upgrade. Public CLI/JNI/job/report schemas stay v1.

## Build adaptation and changed behavior

Removed obsolete `skia_use_libavif = false` from host and all Android configurations and the
Android args generator. No C++ adapter change was needed. Both product GN roots remain independent.
All 45 DEPS repositories resolve to the specified pins (annotated tag pins are dereferenced for
commit comparison): [dependency record](SKIA_M160_DEPS.json).

Version acceptance now requires m160. Updated the 249-entry Markdown/JSON capability inventory
and source references. New behavior includes document tracking (`tr`) and Color Overlay style;
zero-glyph shaping is fixed upstream. The current `measure`/`nMeasureText` API still measures zero
tracking and has no new argument. Renderer tracking does not imply measure parity for nonzero `tr`.

Three new regression cases cover tracking, Color Overlay opacity/alpha and invisible bidi controls.
The first two fail against m151 for the expected missing behavior and pass on m160. Tracking 250
adds exactly 63 px to the four-glyph fixture; a fully opaque green overlay recolors the rectangle
without changing its alpha/bounds, and opacity 0 leaves the original pixels intact.

## Baseline comparison

[Reference identities](SKIA_M151_REFERENCE.json) retain the original m151 host and Android hashes.
The host baseline is `cbad77aa3c`; the H1 Android artifacts are from `1b5ae1fa6a`. They were retained
in the original checkout during integration. After the primary branch sync, they are archived
under that checkout's `out/references/m151/`, with the original relative paths preserved.

[Comparison results](SKIA_M160_COMPARISON.json) cover all six supplied jobs with identical input
and font bytes. **All 70 PNGs are byte-identical**, including frames and contact sheets. Reports
have zero differences after excluding only `tool` identity and `timings`; measurement output is
identical. This covers the four compiler documents, the 540-frame numbers-only job and the measure
job. It is fixture evidence, not a claim that every Lottie document or Android GPU output is unchanged.

Reproduce with `skottie_player/wskottie_render_tool/tests/compare_revisions.py --baseline <m151>
--candidate <m160> --out <new-directory>`. It retains both outputs and input hashes. Timing is not
used as a performance benchmark while builds are running.

## Build and acceptance evidence

Both product GN roots generated and built. Android arm64-v8a, armeabi-v7a and x86_64 each export
exactly the same 30 JNI names and pass 16 KB segment/RELRO alignment checks. No adapter C++ changes
were needed. The complete acceptance runner reports **26 passed, 0 failed, 1 not run**: original
20 contract checks, four rule cases and three upgrade cases. AC-19 clean-container execution is
the sole NOT-RUN; the runner returns 3 to retain that distinction. [Full results](../../../skottie_player/wskottie_render_tool/acceptance-results.txt).

[Artifact manifest](SKIA_M160_ARTIFACTS.json) records host/JNI/symbol hashes, sizes, exact exports,
source pins, toolchain and args hashes. Stripped Android sizes: 17,973,520 bytes arm64-v8a;
15,146,908 bytes armeabi-v7a; 18,409,784 bytes x86_64.
Host: clang 18.1.3, GN 2175, Ninja 1.12.1, Mint 22.3 / glibc 2.39. The executable is 19,571,928
bytes, needs glibc 2.38 and links only the C/C++ runtime. Android uses NDK 28.2.13676358 / API 24.

## Delivery and remaining gates

Artifacts remain in `out/worktrees/skia-m160/skottie_player/wskottie_render_tool/handoff/`.
The primary checkout now also uses m160 and has hash-identical copies in its staging/handoff
folders. This relocation does not change the original build identity or acceptance evidence.
Foundation subsequently staged both m160 ARM libraries and validated host output; the owner
authorized main publication. [Consumer review](SKIA_M160_CONSUMER_REVIEW.md) records that later step.

- AC-19 clean Debian/container execution remains owner-deferred; local runtime linkage is verified.
- Android device checks, CPU/device visual comparison and H1 GL state verification remain open.
- GPU host evaluation remains phase 3 and no GPU backend was added.
- Source was subsequently fast-forwarded into `main` for owner-authorized publication. The
  artifact source/hash identity above is unchanged; no new binary build was needed.

Session logs and complete build/comparison outputs are in this worktree's
`out/upgrade-evidence/`; durable summaries are linked above and from the handoff.
