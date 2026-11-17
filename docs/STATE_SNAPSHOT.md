# Current repository state

Read this file, [DOC_ROUTING.md](DOC_ROUTING.md), then [AGENT_CONTRACT.md](AGENT_CONTRACT.md).
Replace stale facts; chronology belongs in `SESSION_LOG.md`.

## Baseline and authority

- Verified: 2026-11-17, source/configuration inspection plus one host toolchain probe build
  (below). No tool executable, Android or Gradle build.
- Working HEAD: `a46b40d2b35052b850b9aea55ca9f383d8cc8d1e`, branch `main`, equal to `origin/main`
  after the owner's fast-forward pull on 2026-11-17.
- Accepted host-v1 native baseline: `a46b40d2b3`, Skia m151, matching the foundation's Android
  library. Its `wmotion/` target and `SkottieRuntime.cpp` are present in the working tree.
- Verified upstream ancestor: `76941bbcaf48f2927878038412a6a69db0f45449` (2026-06-28).
  At `a46b40d2b3`, the diff outside `skottie_player/` against that ancestor is empty.
  That statement does not apply to working HEAD or to the newly added harness files.
- Docs are repository-owner-controlled, intended for version control, committed on branch `host-render-tool`.
  The user-supplied `docs/agents/templates/` was already untracked and is preserved.
- Template source: local `mobile-agent-doc-templates` snapshot; selected profile: Android,
  extended for native GN/C++ and Linux host tooling, no iOS profile. Materialized 2026-11-17.
  Exact selected-template hashes: [agents/PROVENANCE.json](agents/PROVENANCE.json).
- External work-order inputs are byte-preserved snapshots, with authority and dirty-source
  provenance in [contracts/README.md](contracts/README.md).

## Active tracks

| Track | Current truth | Next gate |
|---|---|---|
| Android native runtime v1 | Implemented at `a46b40d2b3`; prior build notes report packaging checks, device checks pending | Incorporate baseline before native work; preserve ABI and behavior |
| Host CPU render tool | Documentation and source-folder entry only; no executable/build target | [Feature state](features/host-render-tool/STATE.md) |
| Newer Skia | Owner accepted upgrade **after** host CPU m151 | Paired Android/host validation on separate branch/worktree |
| GPU host evaluation | Owner accepted evaluation **after** paired upgrade | Benchmark actual Debian/K620 environment; separate CPU artifact |
| Android demo/wrapper project | Four Gradle modules present; build health not established | Narrow build/device evidence if changed |

## Ownership and direction

- Upstream owns Skia engine, modules, dependencies and toolchains. The fork owns additive
  `skottie_player/`, `docs/` and `AGENTS.md`; check for upstream path collisions on each sync.
- Android build root at the selected baseline: `//skottie_player/wmotion`.
- Accepted future host root: `//skottie_player/wskottie_render_tool`; executable `wmotion-render`.
- Deliver Android libraries and host binary into platform/ABI-separated output folders. CI is
  future work; build outputs must be isolated per worktree.
- Durable rationale: [DECISIONS.md](DECISIONS.md); detailed layout: [proposal](proposals/OVERLAY_LAYOUT.md).

## Current risks

| ID | Fact / impact | Next evidence |
|---|---|---|
| G2 | Host contract still contains stale SkResources debug-patch wording | Use [contract reconciliation](contracts/README.md), preserve original snapshot |
| G3 | Android logger drops JSON detail and caps text; host requires structured complete build log | Review extraction before coding; preserve Android-visible behavior |
| G4 | Android behavioral checks 1–15 are pending in producer notes | Device acceptance is not implied by packaging |
| G5 | Sample font not yet in fixtures. Foundation ships none (demo reads the phone's `/system/fonts`). Local OFL `NotoSerif-Regular.ttf` v2.004, SHA-256 `9d7583b7dc9e812afd32a14280c5cac3160012efe50c8d08938f4fea266ff67f`, covers the samples' Vietnamese and `₫` | Copy into tool fixtures with checksum; note that the device's font version may differ |
| G6 | Host portability untested. Owner: build on this Mint machine (glibc 2.39); the Debian server is a later migration, believed to be the latest release | Run `ldd --version` and the binary on that server; no container runtime is installed here for AC-19 |
| G7 | Contract pseudo-code differs from Android source: it sets a font manager on the builder (Android does not); `nMeasureText` passes ascent 0 while documents carry 75; layer list order/completeness comes from observer visit order | Share Android's builder call; check with fixtures (AC-13/18); record deviations in producer notes |

## Verification baseline

Source inspection verified refs, diff isolation, build-unit inventory and source-size inventory.
Documentation validation passed: 37 Markdown files (links/anchors/whitespace), 17 snapshot hashes,
33 selected-template hashes, contract JSON and all 20 host acceptance IDs. Entry/routing and
ADR references were reviewed; `git diff --check` passed (new files are also checked separately).
No renderer, APK, device, performance, glibc or GPU acceptance is claimed.

Host toolchain probe, 2026-11-17, this machine: `tools/git-sync-deps` (emsdk skipped) and
`bin/fetch-ninja` populated pinned dependencies; gn 2175, ninja 1.12.1, Ubuntu clang 18.1.3.
A throwaway CPU config in `out/wskottie_render_tool/probe-linux-x64` (official build, no
Ganesh/GL/fontconfig, vendored FreeType/HarfBuzz/ICU/codecs, PNG encode on) built `skia`,
`skottie`, `skresources`, `skshaper`, `skunicode` static libraries: 1543 steps, 268 s, 12 cores.
This proves the compiler and args compile the engine; it is not the tool's committed args or target.
`skia_use_system_expat` is not a GN arg at this revision. Foundation audit: player/export call
`nDraw` with 8 stencil bits (direct path) and a transparent clear by default.

The agent environment reports Mint 22.3 and P1000/UHD630; `nvidia-smi` could not reach a driver.
The owner describes a Debian/K620 target machine. These are separate evidence contexts.
