# Accepted overlay layout

The owner selected the nested overlay on 2026-11-17 and `docs/wmotion/` on 2026-11-18.
Implementation is complete. This page retains the layout rationale; current branch/artifact facts
live in [STATE_SNAPSHOT.md](../STATE_SNAPSHOT.md), and future upstream updates follow the
[sync runbook](../delivery/UPSTREAM_SYNC.md).

## Layout and ownership

```text
AGENTS.md                            agent entry point
docs/wmotion/                        fork harness, contracts and evidence
docs/examples/, docs/architecture/   upstream-owned documentation
skottie_player/
  SkottiePlayer/                     existing JNI/legacy sources
  SkottieAndroid/                    existing Android demo/wrapper project
  wmotion/                           Android GN root and build script
  wmotion_core/                      shared JNI-free runtime semantics
  wskottie_render_tool/              host GN root, CLI, tests and capability inventory
out/                                 ignored outputs, isolated by product/worktree
```

Both products compile `wmotion_core`; Android retains JNI, borrowed GL textures, context/FBO
ownership, while the host owns job validation, CPU surfaces, metrics, PNGs and reports.
The public host executable remains `wmotion-render`. Product builds use their independent GN
roots; upstream `BUILD.gn`, engine, modules and dependency definitions stay upstream-owned.
See [ADR-002](../DECISIONS.md#adr-002-nested-overlay-and-independent-gn-roots) and
[ADR-006](../DECISIONS.md#adr-006-namespace-fork-documentation).

## Retained alternatives and rationale

| Choice | Reason |
|---|---|
| Keep the nested overlay | Preserves existing Android paths and the agreed contract placement, with no product edits to upstream build files |
| Separate top-level host folder | Similar conflict isolation, but splits ownership across roots and changes the agreed path without a current need |
| Rename the whole overlay | Adds path/configuration churn without improving this sync |
| Separate product repository | Revisit if independent release ownership justifies migrating the existing full-fork workflow |

## Delivery and development

Use `origin` for the fork and canonical Googlesource `upstream` for reviewed, pinned Skia merges.
The CPU m151 reference and paired m160 upgrade are complete. Host maintenance for foundation
continues on the synced `host-render-tool` branch; optional GPU work has its own scope in
[the GPU proposal](HOST_GPU_EVALUATION.md).

Deliver host and Android artifacts in platform/ABI folders, with source/configuration identities
and hashes. Keep unstripped Android symbols. Foundation selects the host through `WMOTION_RENDER`.
Do not share mutable build output directories across worktrees or treat open device gates as a
requirement to keep an old branch checked out. Preserve reference artifacts and evidence instead.
Build commands and packaging limits live in [BUILD_TOOLING.md](../BUILD_TOOLING.md).

Earlier candidate SHAs, pre-implementation questions and proposed commands are preserved in Git
history and the [dated upstream audit](../delivery/UPSTREAM_AUDIT_2026-11-18.md); they are not
current setup instructions.
