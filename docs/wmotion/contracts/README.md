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

These files preserve the supplied inputs apart from explicit producer amendments listed in the manifest. The foundation-owned contract plus
explicit owner decisions is semantic authority. Local feature docs map implementation/evidence and
record reconciliations; they do not silently fork schema semantics. Refresh snapshots deliberately,
review diffs and update the manifest. Do not claim the captured proposal was already implemented.

## Reconciled implementation differences

The captured work order preserves pre-implementation wording. Current producer decisions are in
[HOST_TOOL_NOTES.md](../../../skottie_player/wskottie_render_tool/HOST_TOOL_NOTES.md), and
[feature state](../features/host-render-tool/STATE.md) records verification.

| Captured wording | Current reconciliation |
|---|---|
| Tool not started; suggests `wmotion_host/` | V1 is implemented under `skottie_player/wskottie_render_tool/` |
| May modify root `BUILD.gn` | Android and host use separate GN roots; no upstream build-file edit |
| SkResources has debug edits and a smaller decode cap | Those edits were removed at `a46b40d2b3`; embedded-data decoding uses upstream semantics |
| Earlier Android SHA / m151 baseline | Accepted paired m160 source is `40615ba147`; retain the historical m151 artifact identities |
| Bad `measure` jobs and impossible sheets are ambiguous | Producer notes record `report.json` for unusable jobs and explicit rejection of impossible sheet geometry |
| Host needs richer logs than Android | Host has its own structured sink; shared core preserves Android adapter behavior |

## Paired m160 upgrade, approved 2026-11-18

Owner explicitly requested phase 2 after the upstream audit (ADR-007): both native products use
`90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, milestone 160. This supersedes the captured work order's
m151-only phase restriction and AC-01 milestone value for the paired upgrade. CLI/JNI/job/report
schemas remain v1. The manifest records the original capture hashes.

Document `tr` now affects rendered text. `measure` and `nMeasureText` still have no tracking
argument and measure at zero tracking; their existing agreement check applies to that scope.
No consumer library replacement or new GPU backend follows automatically from the source upgrade.

## Consumer follow-up and future changes

The current foundation host contract was compared with this capture on 2026-11-18. Its changes
record implementation status, the m160 source and acceptance limits; the v1 CLI/job/report schema
is unchanged. Its M-B4 host task is marked done, with clean-machine check 19 deferred. No new
host v2 work order was found. Pending native/device work is tracked in
[feature tasks](../features/host-render-tool/TASKS.md), including M-B2b and M-N1.

Per-layer metrics, slot/edit jobs, image sequences, image comparison, GPU and long-running mode
remain future scope. Reconcile concrete additions with the consumer contract when requested;
do not infer them from old bootstrap questions or delete the captured inputs during docs cleanup.

The supplied sample omits the font intentionally. Acceptance uses the pinned Noto Serif fixture
and records its identity; input JSON alone is not evidence of a successful font/render check.

## H26 host precision clarification

On 2026-11-20 Foundation requested a producer amendment to the v1 host contract. The
`frames` and report number rules now specify binary64 timestamps and labels derived from
Skottie's sampled position. The manifest records both hashes for the amended README.
The Foundation coordinator owns adoption of the corresponding contract patch.

## H35A runtime hooks

Foundation handoff `8477b7f` adds seven JNI functions and assigns Kotlin declarations to the consumer.
The historical capture above retains the original requirements. [Producer extension and hook decisions](H35A-runtime-hooks.md).

## H40 producer extension

Foundation order `304deb0` and the owner's isolated-highlight refinement authorize the [H40 extension](H40-runtime-api.md). This supersedes the slot-job deferral and bundled-only device fallback for H40 onwards. The original captured contracts retain their provenance.
