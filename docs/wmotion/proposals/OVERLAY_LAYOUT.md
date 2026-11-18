# Overlay and upstream synchronization proposal

Status: **historical proposal; direction accepted and host layout subsequently implemented**.
Prepared 2026-11-17. Baseline/pre-implementation statements below describe the proposal's original
checkout, not current state. Read [STATE_SNAPSHOT.md](../STATE_SNAPSHOT.md) for implementation and
[2026-11-18 upstream audit](../delivery/UPSTREAM_AUDIT_2026-11-18.md) for current sync evidence.
This proposal itself authorizes no Git update or new implementation.

## Evidence that changes the recommendation

- Working tree HEAD: `26ae5b827f03db45daadaefcc8561e3c82821f6d`.
- Locally available `origin/main`: `a46b40d2b35052b850b9aea55ca9f383d8cc8d1e`, two commits ahead.
  This is also the host contract's recommended Android baseline. No fetch was performed.
- The intervening commits add the runtime and restore upstream files. At `a46b40d2b3`,
  `git diff 76941bbcaf origin/main -- . ':!skottie_player'` is empty.
- `skottie_player/wmotion/BUILD.gn` at that revision already uses a separate GN root:
  `--root-target=//skottie_player/wmotion`. It does not need a root `BUILD.gn` edit.
- Local HEAD still has the older upstream modifications and lacks `wmotion/`. Do not recreate
  the runtime or manually revert those modifications: the existing two commits already do it.
- The host contract's note about debug edits in `SkResources.cpp` is stale at `a46b40d2b3`.
  Its restored data-URI decode path uses the upstream 2048² area cap and linear filtering.

## Options

| Option | Upstream conflict surface | Cost / compatibility | Recommendation |
|---|---|---|---|
| Keep `skottie_player/`; add `wskottie_render_tool/` beneath it | New overlay files only; no upstream build edit | Retains Android paths; satisfies host contract's directory rule | **Choose now** |
| Add top-level `wskottie_render_tool/` beside `skottie_player/` | Also avoids existing upstream file edits | Requires changing the contract's placement rule; splits fork-owned code across two roots | Valid if separate top-level product ownership is desired |
| Rename the whole overlay | Similar eventual isolation | Churns GN, scripts, project paths and consumer references with little sync benefit | Defer |
| Separate product repo with Skia pinned as a dependency | Strongest repository ownership separation | Migrates existing full-fork history/build/release workflows; may require adapting Skia-root-relative GN paths | Revisit if independently released products justify it |

## Recommended layout

```text
AGENTS.md                         small session entry, additive fork file
docs/                             added harness/contracts/evidence; preserve upstream examples/
skottie_player/
  SkottiePlayer/                  existing JNI/legacy sources, preserve paths
  SkottieAndroid/                 existing four-module demo/wrapper project
  wmotion/                       existing Android GN root and build script at a46b40d2b3
  wmotion_core/                  proposed JNI/GL-free shared runtime semantics
  wskottie_render_tool/           proposed Linux host GN root
    BUILD.gn                     default -> wmotion_render; output_name = "wmotion-render"
    build.py                     dependency bootstrap, generate, build, copy
    args/linux-x64.gn             release CPU config, vendored dependencies
    src/                         job, resources adapter, rendering, metrics, sheet, report
    tests/                       acceptance runner and small fixtures
    HOST_TOOL_NOTES.md            actual build/provenance/deviation evidence
    SUPPORTED_FEATURES.md         source-backed capability inventory
    supported-features.json       same inventory for consumers
    dist/                        ignored local staging output
out/wskottie_render_tool/         ignored GN/Ninja output, separate from Android
```

The external executable name stays **`wmotion-render`** regardless of folder name.
`wmotion_core/` is created only when extracting real shared responsibilities; no speculative
framework or independent product API is needed.

The intended host command, after implementation, is:

```sh
bin/gn gen out/wskottie_render_tool/linux-x64 --root-target=//skottie_player/wskottie_render_tool
```

This is a proposed command, not a working target today. GN supports overriding the root target;
root Skia targets can still be dependencies and their build files may be evaluated, but need
no edits. See the [GN root setting reference](https://gn.googlesource.com/gn/+/main/docs/reference.md#dotfile).

## Android sharing boundary

Extract cohesive JNI-free semantics from `SkottieRuntime.cpp`: font/image lookup, logger,
property observer and text measurement. Both builds compile the same implementation. Keep
JNI conversion, borrowed GL textures, engine/context ownership and FBO drawing Android-only.
The host owns job validation, file IO, CPU surfaces, metrics, PNGs and sheets.

Preserve all 30 JNI exports (22 runtime + 8 legacy), resources lifetime, shaping and image
behavior. Capture an Android baseline before extraction, then compare exports and behavior.
An unchanged symbol list alone does not prove unchanged behavior. If extraction changes the
Android contract, stop that dependent step and resolve it with the owner.

## Upstream maintenance model

- Preserve the full Skia fork and merge ancestry. Use `origin` for this fork. The later audit
  recommends canonical `https://skia.googlesource.com/skia.git` for `upstream`; the originally
  proposed `https://github.com/google/skia.git` is its mirror and remains a valid fallback.
- Isolate an upstream update on an integration branch, pinned to a reviewed upstream SHA.
  Keep update commits separate from overlay feature commits. Prefer merge over rewriting
  shared `main` history; private feature branches can be rebased under the owner's normal policy.
- Treat `AGENTS.md`, fork-authored harness docs and `skottie_player/` as fork-owned additions.
  Preserve upstream `docs/examples/`. Check for new collisions before every merge; path
  separation reduces conflicts, not API drift.
- Keep upstream-owned `BUILD.gn`, `.gn`, `gn/`, `DEPS`, `include/`, `src/`, `modules/`,
  `platform_tools/`, `tools/` and `third_party/` unchanged by product features. If an engine patch
  becomes necessary, record a narrow exception and its retirement condition.
- Record the accepted upstream SHA, fork build SHA, args and artifact hashes per release. A
  milestone number alone is insufficient.
- Updating pinned dependencies through `tools/git-sync-deps` is different from fetching/merging
  a newer Skia revision. Host v1 may bootstrap dependencies at its fixed source revision;
  upgrading Skia is outside that phase.
- The first host phase stays on the Android baseline. Do not combine it with an upstream upgrade.

## Decisions requested

| ID | Recommended decision | Effect |
|---|---|---|
| D1 | **Accepted by owner 2026-11-17:** nested `skottie_player/wskottie_render_tool/` and a separate GN root | No root build-file change; retain Android paths |
| D2 | **Accepted:** m151 reference matching Android at `a46b40d2b3` first | Incorporate the two already available fork commits before native work; no upstream update in phase P1 |
| D3 | **Accepted:** Linux CPU reference, then paired upgrade, then GPU evaluation; preserve ICU + HarfBuzz + custom-empty FreeType | GPU evaluation is later work, not a v1 dependency or already approved production backend |
| D4 | Extract shared JNI-free code into `wmotion_core/` | Avoid duplicate semantics, with Android regression gates |
| D5 | **Output-folder delivery accepted**; `WMOTION_RENDER` discovery recommended | Android JNI libraries and host executable have separate platform/ABI paths; CI/worktrees remain future work |

The source contract is a proposal; only the decisions explicitly marked accepted above are settled.
Approving the layout/defaults does not by itself request implementing the entire executable now.
The present deliverable is the documentation harness and this reviewable proposal.

## Contract reconciliation before implementation

The external host contract suggests `wmotion_host/`, permits a root `BUILD.gn` edit, and refers
to the old SkResources debug patch. Record the agreed folder/GN-root choice and corrected baseline
facts explicitly in producer notes and the contract handoff. Do not silently rewrite external docs.
If the owner chooses a top-level folder, amend the hard placement rule first.

Also resolve logging detail preservation when extracting the Android logger, the `measure`
bad-job output-file rule, and impossible sheet geometries before implementing those parts.
The source contract remains authoritative for CLI/schema/exit codes and all 20 checks.

## Owner follow-up: GPU, newer Skia, and artifact folders

Owner confirms Linux, requests output-folder delivery, and is considering newer Skia and use of a
Debian machine with a Quadro K620. These are planning inputs, not approval to merge upstream now.

Recommended sequence:

1. Preserve `a46b40d2b3` as the reference matching the foundation's bundled Android library.
2. Establish the CPU host acceptance path against that reference.
3. Evaluate a newer pinned Skia revision on an isolated integration branch/worktree. Rebuild both
   Android and host, run the same fixtures, and review changes in pixels, logs and capabilities.
4. Adopt the newer Android/host pair only after those gates. Update the external contract's
   milestone/baseline and the foundation's bundled libraries together.
5. Evaluate a separate optional Ganesh/GL host target on the actual GPU machine after the CPU
   baseline exists. Measure end-to-end time including readback, metrics and encoding. Keep the
   CPU executable free of GL/EGL dependencies. No promise that a desktop NVIDIA GPU reproduces
   an Android device's rendering exactly.

Alternative considered but not selected: upgrade first, then implement host on the new paired baseline. This makes the new
renderer available sooner, but mixes API/build migration with a new tool before a reference
renderer/report harness exists. It explicitly changes the current host work order's prohibition
on Skia upgrades and its milestone-151 acceptance check. Owner explicitly selected the recommended
CPU m151 → paired upgrade → GPU evaluation order on 2026-11-17; root ADR-003 owns this decision.

On 2026-11-17 the upstream web view showed `main` at
`41fd196d73e0b50ab25a24f3a825d01994c5a54e` (committed 2026-11-16), milestone 160.
This is a candidate observation, not a selected build pin or a local fetch. Verify again when
an upgrade is actually authorized. Sources: [commit](https://skia.googlesource.com/skia/+/41fd196d73e0b50ab25a24f3a825d01994c5a54e),
[milestone](https://skia.googlesource.com/skia/+/refs/heads/main/include/core/SkMilestone.h).

The K620's [NVIDIA datasheet](https://images.nvidia.com/content/pdf/quadro/data-sheets/75509_DS_NV_Quadro_K620_US_NV_HR.pdf)
lists OpenGL support. Driver/EGL availability, headless operation, Skia compatibility and speed
on the owner's Debian host have not been tested. The current agent environment reports Linux
Mint 22.3, P1000 + Intel UHD 630 in `lspci`, and `nvidia-smi` cannot reach the NVIDIA driver.
Do not confuse those observations with the owner's Debian/K620 machine or diagnose that machine
from this environment.

Proposed release bundle (built inside each worktree; copied to a chosen output directory):

```text
<output>/<fork-build-sha>/
  manifest.json                  source SHA, upstream SHA, args hashes, toolchains, artifact hashes
  android/arm64-v8a/libskottie_android.so
  android/armeabi-v7a/libskottie_android.so
  android/x86_64/libskottie_android.so
  symbols/android/<abi>/libskottie_android.so
  host/linux-x64/cpu/wmotion-render
  evidence/                      reports, sheets, acceptance output, build notes, capabilities
```

No mutable shared `out/` directory across worktrees. Preserve the existing Android script's local
output paths; package from them. The eventual producer script can accept an output path without
hardcoding a foundation checkout. The consumer may point `WMOTION_RENDER` at the host executable.
For Debian portability, choose an explicit container/distro build floor and record required glibc;
do not call a Mint-built binary Debian-compatible without executing it on the target distribution.
