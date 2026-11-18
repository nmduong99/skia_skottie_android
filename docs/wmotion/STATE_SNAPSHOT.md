# Current repository state

Read this file, [DOC_ROUTING.md](DOC_ROUTING.md), then [AGENT_CONTRACT.md](AGENT_CONTRACT.md).
Replace stale facts; chronology belongs in `SESSION_LOG.md`.

## Baseline and authority

- Updated 2026-11-18 for the owner-requested paired Skia upgrade (ADR-007).
- Working branch: `main`, fast-forwarded from the owner-accepted `integration/skia-m160` on
  2026-11-18; owner authorized publication to `origin`. Product build source:
  `40615ba14709bb190e89300c1f0b19ecb08798be`; later commits record docs/evidence.
- Worktree: `/home/dw/DevSpace/RND/skia_skottie_android/out/worktrees/skia-m160`. Build outputs
  and dependency checkouts are independent of the original m151 checkout.
- Upstream pin: `90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, milestone 160. Merged with no conflicts.
  `origin` is the fork; `upstream` is `https://skia.googlesource.com/skia.git`.
- Retained m151 references: upstream `76941bbcaf`, fork host branch `bad97296f9`, original host
  binary `cbad77aa3c`, Android H1 binaries `1b5ae1fa6a`. Foundation has staged both m160 ARM
  libraries and validated host output; its m160 device gate remains pending.
  [Reference hashes](delivery/SKIA_M151_REFERENCE.json), [consumer review](delivery/SKIA_M160_CONSUMER_REVIEW.md).
- Owner selected `docs/wmotion/` for all fork docs (ADR-006). Upstream retains other docs,
  including `docs/examples/` and `docs/architecture/CPU.*`. Root `AGENTS.md` routes here.
- Templates and captured contract files retain their bytes/hashes; sources and authority are in
  [template provenance](agents/PROVENANCE.json) and [contract reconciliation](contracts/README.md).

## Active tracks

| Track | Current truth | Next gate |
|---|---|---|
| Android native runtime v1 | m160 builds for all three ABIs; exact 30 exports and 16 KB alignment; shared core/JNI source unchanged | Foundation M-N1 device checks; both ARM binaries staged |
| Host CPU render tool | m160 producer checks 26/27 passed; AC-19 owner-deferred; six-job baseline comparison passes | Clean Debian/device gates |
| Paired Skia upgrade | Merged into main after owner accepted consumer output; source/host review complete | [Consumer acceptance and remaining gates](delivery/SKIA_M160_CONSUMER_REVIEW.md) |
| GPU host evaluation | Next planned phase; no GPU host backend added | [Phase 3 overview](proposals/HOST_GPU_EVALUATION.md): actual Debian/K620 environment and CPU baseline first |
| Android Gradle demos | Four modules unchanged; build health not established | Narrow build/device evidence if changed |

## Ownership and direction

- First-party code: `skottie_player/`. First-party docs: `docs/wmotion/` and root `AGENTS.md`.
  The diff against the upstream pin outside these paths is empty. Recheck collisions every sync.
- Android GN root `//skottie_player/wmotion`; host root `//skottie_player/wskottie_render_tool`,
  executable `wmotion-render`; both compile `//skottie_player/wmotion_core`.
- Public CLI/JNI/job/report schemas remain v1. Renderer document `tr` now works on m160;
  `measure` and `nMeasureText` remain zero-tracking APIs with no new parameter.
- CPU binary stays free of GL/EGL/Vulkan/fontconfig dependencies. Stage artifacts separately by
  platform/ABI under the integration worktree's `skottie_player/wskottie_render_tool/handoff/`.
- Owner authorized main merge/publication after foundation validated output. Both ARM binaries
  are staged in the consumer; device and target-Linux checks remain separate evidence.
  Build/handoff: [upgrade](delivery/SKIA_M160_UPGRADE.md), [consumer review](delivery/SKIA_M160_CONSUMER_REVIEW.md).

## Current risks and open gates

| ID | Fact / impact | Next evidence |
|---|---|---|
| G4 | Android device checks after extraction/H1 and m160 have not run in this fork | Device tests with the new libraries |
| G6 | Host needs glibc 2.38; only run on Mint 22.3 | Owner-deferred AC-19 on Debian/server or clean container |
| G8 | Consumer has staged m160 ARM binaries; current APK/device behavior is not yet verified | Foundation M-N1 with the new APK and retained GL guard |
| G9 | Noto Serif 2.004 fixture may differ from a phone's system font | Compare with exactly the same font bytes |
| G12 | Foundation has two existing placeholder-warning test failures, reproduced on m151 and m160 | Foundation M-N2 fixes generator metadata/pixels; keep assertions intact |
| G11 | Nonzero document tracking changes render layout; measure API has no tracking field | Keep its zero-tracking scope explicit; any API extension is separate work |

## Verified evidence

Host source `40615ba147`, clang 18.1.3, GN 2175, Ninja 1.12.1, Mint 22.3 / glibc 2.39:

- Executable builds/links, reports m160 and retains CPU-only runtime linkage; glibc floor 2.38.
- Three focused upgrade cases pass: document tracking, Color Overlay and zero-glyph bidi content.
- Six supplied jobs: all 70 PNGs byte-identical to m151; reports equal except tool identity/timing,
  measure output identical. [Comparison](delivery/SKIA_M160_COMPARISON.json).
- Android three ABIs build, export exactly the 30 baseline names and pass 16 KB alignment checks.
- Full acceptance: 26 passed, 0 failed, AC-19 NOT-RUN (runner exit 3). Device, Debian/container,
  GPU and Gradle validation have not run. [Artifact hashes](delivery/SKIA_M160_ARTIFACTS.json).

Consumer evidence (2026-11-18): all hashes/ABI checks pass; 40 app-bound variants produce 614
byte-identical PNG pairs between m151 and m160. Foundation tests: 49 passed, two existing
placeholder failures. Both ARM staging hashes were independently verified here. No m160 APK/device
or clean Debian run is claimed. [Review scope](delivery/SKIA_M160_CONSUMER_REVIEW.md).

The agent machine's Mint/P1000 observations are separate from the owner's Debian/K620 target.
