# Current repository state

Read this file, [DOC_ROUTING.md](DOC_ROUTING.md), then [AGENT_CONTRACT.md](AGENT_CONTRACT.md).
Replace stale facts; chronology belongs in `SESSION_LOG.md`.

## Baseline and authority

- Build/runtime evidence: 2026-11-17, on the agent's Mint 22.3 machine. No Gradle build, no device.
  Git/upstream audit: 2026-11-18; no new product build.
- Working branch: `host-render-tool` = live `origin/host-render-tool` =
  `bad97296f9b71a115e233386004c7315fc1a3881`, nine commits above `main` = live `origin/main` =
  `a46b40d2b35052b850b9aea55ca9f383d8cc8d1e`. Branch is pushed, not merged into `main`.
- Android reference: `a46b40d2b3`, Skia m151, the library bundled by the foundation. The branch
  changes how that library's sources are organized (shared `wmotion_core`), not its exports.
- Verified upstream ancestor: `76941bbcaf48f2927878038412a6a69db0f45449` (2026-06-28). On the
  branch, the diff against it outside `skottie_player/`, `docs/` and `AGENTS.md` is empty.
- Fork-authored harness docs are repository-owner-controlled; upstream retains `docs/examples/`.
  The harness/templates are committed on the branch; the latest audit is a working-tree addition.
- Template source: local `mobile-agent-doc-templates` snapshot; selected profile: Android,
  extended for native GN/C++ and Linux host tooling, no iOS profile. Materialized 2026-11-17.
  Exact selected-template hashes: [agents/PROVENANCE.json](agents/PROVENANCE.json).
- External work-order inputs are byte-preserved snapshots, with authority and dirty-source
  provenance in [contracts/README.md](contracts/README.md).

## Active tracks

| Track | Current truth | Next gate |
|---|---|---|
| Android native runtime v1 | Sources split and sharing `wmotion_core` on the branch; three ABIs build on Linux with the same 30 exports; device checks pending | Device run with the rebuilt libraries before the foundation takes them |
| Host CPU render tool | Implemented on the branch; 23 of 24 producer checks passed, AC-19 deferred; hand-over folder `skottie_player/wskottie_render_tool/handoff/` ready | [Feature state](features/host-render-tool/STATE.md) |
| Newer Skia | Owner accepted upgrade **after** host CPU m151; m160 candidate audited, no conflicts on either branch | [Audit and remaining compatibility gates](delivery/UPSTREAM_AUDIT_2026-11-18.md); paired validation on separate branch/worktree |
| GPU host evaluation | Owner accepted evaluation **after** paired upgrade | Benchmark actual Debian/K620 environment; separate CPU artifact |
| Android demo/wrapper project | Four Gradle modules present; build health not established | Narrow build/device evidence if changed |

## Ownership and direction

- Upstream owns Skia engine, modules, dependencies, toolchains and `docs/examples/`. The fork owns
  additive `skottie_player/`, harness docs and `AGENTS.md`; check for path collisions on each sync.
- Android build root: `//skottie_player/wmotion`. Host build root:
  `//skottie_player/wskottie_render_tool`, executable `wmotion-render`. Both compile
  `//skottie_player/wmotion_core`.
- Deliver Android libraries and host binary into platform/ABI-separated output folders. CI is
  future work; build outputs must be isolated per worktree.
- Durable rationale: [DECISIONS.md](DECISIONS.md); detailed layout: [proposal](proposals/OVERLAY_LAYOUT.md).

## Current risks

| ID | Fact / impact | Next evidence |
|---|---|---|
| G2 | The captured host contract still describes SkResources debug edits and `wmotion_host/` | Reconciliation in [contracts/README.md](contracts/README.md) and the producer notes; snapshot stays unchanged |
| G4 | Android behavioral checks 1–15 have never run, and the runtime was reorganized since | Device run; build and export equality are not behavior evidence |
| G6 | The host executable needs glibc 2.38 and was only run on this Mint machine | Run it on the owner's Debian server or a clean container (AC-19) |
| G8 | Rebuilt Android libraries (`1b5ae1fa6a`) differ from the bundled ones in three behaviors (real line count; `\n` accepted as a line break; vertex array 0 and divisor 0 after `nDraw`, foundation hand-off H1), never run on a device | Device checks before the foundation replaces its bundled libraries |
| G9 | The font fixture (Noto Serif 2.004) may differ from the phone's system font | Compare with the device font if text differences matter |
| G10 | Branch `host-render-tool` is pushed but unmerged into `main` | Review/integrate the accepted host contents; base the paired upgrade on those contents |
| G11 | m160 candidate merges cleanly and overlay syntax passes, but no candidate full build or runtime evidence exists | New DEPS/GN build, ABI/producer checks, text and Android GL regression comparison |

## Verification baseline

On 2026-11-17, this machine (Mint 22.3, glibc 2.39, 12 cores; Ubuntu clang 18.1.3 for the host,
NDK 28.2.13676358 for Android; gn 2175, ninja 1.12.1):

- Android library built for three ABIs before and after the extraction: identical exported-name
  sets (30), identical `args.gn`, 16 KB alignment reported ok by the build script.
- Host tool built from commit `cbad77aa3c`; acceptance runner: 23 passed, 0 failed, 1 not run
  (AC-19, deferred by the owner until the Debian server exists). Details and limits: [feature state](features/host-render-tool/STATE.md).
- Foundation audit (read-only): its player and export call `nDraw` with 8 stencil bits and a
  transparent clear; it ships no font file.

Not claimed: device behavior or performance, clean-container or Debian execution, GPU, Gradle
build health, visual equality between the host and a phone.

On 2026-11-18, Googlesource and GitHub `google/skia` main both resolved to
`90f942bba5b7b919aedfa3ea05dcfe9c571325b1` (m160), 2,111 upstream commits beyond the common base.
Isolated `merge-tree` trials against both fork branches had zero conflicts; syntax-only checks
passed for 18 host and 11 Android arm64 source units using candidate headers and old build flags.
No candidate GN generation, dependency sync, full build or execution. Only `origin` remains
configured in this checkout. Details: [upstream audit](delivery/UPSTREAM_AUDIT_2026-11-18.md).

The agent environment reports Mint 22.3 and P1000/UHD630; `nvidia-smi` could not reach a driver.
The owner describes a Debian/K620 target machine. These are separate evidence contexts.
