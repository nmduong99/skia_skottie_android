# Contract authority and input snapshots

Owner: repository owner, shared with the foundation consumer. Captured 2026-11-17.

## What is preserved here

- [Host work order v1](skottie-host-render-tool/README.md), its four compiler documents,
  six job files, three image fixtures and font instructions.
- [Android native runtime v1](skottie-native-runtime.md) and its
  [sample document](samples/skottie-native-runtime-sample.json).
- [SOURCE_MANIFEST.json](SOURCE_MANIFEST.json): SHA-256 for every captured file, source path,
  source repository HEAD and dirty-worktree warning.

The external source is `/home/dw/DevSpace/RND/editor-foundation/docs/contracts/`.
Its HEAD was `23aeed502d9c79e9ce090e9ef8456733be5bedfc`, but the host contract was renamed/edited
and samples untracked. **That commit alone does not identify these inputs.** File hashes do.
The source files were copied byte-for-byte; external working files were not edited.

These are read-only input snapshots for portable agent work. The foundation-owned contract plus
explicit owner decisions is semantic authority. Local feature docs map implementation/evidence and
record reconciliations; they do not silently fork schema semantics. Refresh snapshots deliberately,
review diffs and update the manifest. Do not claim the captured proposal was already implemented.

## Resolved baseline differences

| Source wording | Verified fact / accepted direction |
|---|---|
| Host tool not started; suggests `wmotion_host/` | Still unimplemented; owner selected `skottie_player/wskottie_render_tool/` |
| May modify root `BUILD.gn` | Separate GN root already used for Android; owner selected it for host too, with no root edit |
| SkResources carries debug edits and smaller nearest-sampled decode cap | True at old checkout, false at selected `a46b40d2b3`; restoration uses upstream 2048² cap and linear filtering |
| Android producer described as HEAD `26ae5b827f` in an older paragraph | Delivered runtime is documented at `a46b40d2b3`; local checkout still happens to be the earlier HEAD |
| CPU/Linux and baseline recommendations open | Owner selected CPU m151 first, paired upgrade next, GPU evaluation last; Linux and folder delivery accepted |

The table above records the original bootstrap reconciliation. Current implementation/build facts
are in `HOST_TOOL_NOTES.md` and the state docs.
The original snapshot remains unchanged to make the reconciliation auditable.

## Paired m160 upgrade, approved 2026-11-18

Owner explicitly requested phase 2 after the upstream audit (ADR-007): both native products use
`90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, milestone 160. This supersedes the captured work order's
m151-only phase restriction and AC-01 milestone value for the paired upgrade. CLI/JNI/job/report
schemas remain v1. The captured inputs keep their original bytes and hashes under `docs/wmotion/`.

Document `tr` now affects rendered text. `measure` and `nMeasureText` still have no tracking
argument and measure at zero tracking; their existing agreement check applies to that scope.
No consumer library replacement or new GPU backend follows automatically from the source upgrade.

## Implementation questions to resolve at their owning step

- Android logger drops JSON detail and caps/truncates text; host needs complete structured Skottie
  messages with detail and ordered folding. Preserve Android output through separate adapters/sinks.
- Host says read only job-named files, while permitting embedded data URIs. Embedded data is input
  bytes, not permission to fetch filesystem/network paths from a Lottie resource URL.
- `measure` specifies `measure.json`, while bad-job wording refers to `report.json` generally.
  Resolve the failure-file rule before wiring the consumer's error reader.
- Very small `maxEdge`/large columns can make the ≥160px sheet-cell requirement impossible.
  Specify rejection and limits rather than silently violate it. Fixtures should include this case.
- Finite numeric validation, duplicate registry keys, output symlinks and interrupted-job cleanup
  need implementation-level handling consistent with path limits and existing-file preservation.
  Ask only if a choice changes the public contract; routine safe handling needs no new approval.
- `forkCommit` must identify the actual tool build, with the Android reference/base separately
  recorded in build notes/manifest; do not label modified code as the unmodified baseline commit.

The missing NotoSerif font is deliberate in the source sample folder. Pin licensed font bytes and
their checksum for acceptance; no successful font/render check can be claimed from the JSON alone.
