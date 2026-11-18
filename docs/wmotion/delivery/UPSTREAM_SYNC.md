# Upstream synchronization runbook

Owner/operator: fork maintainer. Status: **paired m160 producer integration verified; device/packaging gates open**; current results are in
[upgrade evidence](SKIA_M160_UPGRADE.md).
The [2026-11-18 audit](UPSTREAM_AUDIT_2026-11-18.md) fetched into a temporary repository and found
no merge conflicts. Trigger for the integration below: an explicitly scoped Skia update after the
CPU reference, with current open acceptance gates retained. The initial audit did not upgrade the checkout; the owner subsequently requested this integration.
Authority: [ADR-002/003](../DECISIONS.md), [layout](../proposals/OVERLAY_LAYOUT.md).

## Distinguish three operations

| Operation | Meaning | Current applicability |
|---|---|---|
| Incorporate `origin/main` through `a46b40d2b3` | Two fork commits added runtime and restored upstream paths | Completed; both current branches include them |
| Run `tools/git-sync-deps` | Materialize dependencies pinned by current DEPS | Build bootstrap when needed; not permission to upgrade engine |
| Fetch and integrate Google Skia | Change source baseline and possibly APIs/output | Phase P2 only, after CPU reference |

As of the upgrade on 2026-11-18, `origin` points at `nmduong99/skia_skottie_android` and
`upstream` at `https://skia.googlesource.com/skia.git`. GitHub
`https://github.com/google/skia.git` is its mirror/fallback. Both main refs were identical in the
audit. Fetch/add-remote alone does not merge source or publish changes to `origin`.

## Baseline preparation

Inspect `git status`, current refs and live origin before starting. Preserve user work. At the
audit, `main` = `origin/main` = `a46b40d2b3`, while `host-render-tool` = its origin branch =
`bad97296f9`; the latter includes the shared core, host and subsequent Android fixes. Use the
accepted host contents as the paired-upgrade starting point; starting only from `origin/main`
would omit those nine commits.

```sh
git status --short --branch
git log --oneline main..host-render-tool
git diff --stat main host-render-tool
```

Do not reset/rewrite shared history to force a fast-forward. The historical upstream ancestor is
`76941bbcaf...`, independent of the latest fork build SHA. Record both in build evidence.

## Inputs required for a later upstream update

- Accepted current Android/host pair and retained CPU reference jobs/reports/PNGs/capabilities.
- Reviewed immutable upstream SHA and update purpose. Current `90f942bba5...` (m160) has paired
  build/host evidence and owner acceptance for main publication; device and target-Linux gates
  remain recorded separately in [consumer review](SKIA_M160_CONSUMER_REVIEW.md).
- Clean integration branch/worktree, preserved user changes, available dependencies/toolchain and
  baseline build configuration/Android symbol lists. Check output folder separation.
- Awareness of any upstream-owned patch exceptions. Expected product patch budget is zero at the
  accepted m151 baseline; additive harness/overlay files are not engine patches.

## Integration procedure

1. Inspect remotes; add `upstream` only if missing, or verify existing URL before use. Fetch its
   refs for the authorized update. Do not fetch from a guessed similarly named repository.
2. Record the reviewed SHA as `SKIA_UPSTREAM_TARGET`; verify it names a commit and its milestone.
3. Create an isolated integration branch/worktree from the accepted fork baseline including its
   committed harness. Use a new unused path; never share mutable GN/Gradle/native output trees.
4. Inspect incoming paths for `AGENTS.md`, fork-authored docs and `skottie_player/` collisions.
   Fork docs now live in `docs/wmotion/`. Preserve upstream `docs/examples/` and `docs/architecture/`;
   inspect consumed APIs, `DEPS`, toolchain, codec and text configuration.
5. Merge that exact upstream SHA into the integration branch. Preserve upstream ancestry; this
   runbook recommends merge rather than rewriting shared fork history. Resolve API changes in
   overlay adapters first, keeping engine patches explicit and narrow if unavoidable.
6. Sync pinned dependencies for the new commit; regenerate GN output using committed product args.
   Build Android and host from the same integrated source revision.
7. Run the verification matrix below. Keep upstream-integration, overlay adaptation and artifact/
   documentation changes reviewable as separate commits where practical.
8. Update baseline records/contracts/consumer artifacts only after gates pass. A source merge with
   passing compilation is not sufficient to publish the new rendering pair.

Example commands for steps 1–5, **only during a scoped update**:

```sh
git remote -v
git remote add upstream https://skia.googlesource.com/skia.git
git fetch upstream
# Set SKIA_UPSTREAM_TARGET to the reviewed immutable commit, not a moving branch name.
: "${SKIA_UPSTREAM_TARGET:?Set the reviewed upstream commit SHA}"
git show -s --format=fuller "$SKIA_UPSTREAM_TARGET"
# FORK_BASE must include the accepted host/core/Android fixes and committed harness.
: "${FORK_BASE:?Set the accepted fork commit SHA}"
git worktree add -b integration/skia-upgrade /tmp/skia-upgrade "$FORK_BASE"
git -C /tmp/skia-upgrade merge --no-commit --no-ff "$SKIA_UPSTREAM_TARGET"
```

Skip `remote add` if already configured correctly; choose another unused branch/path if occupied.
Finish the merge only after review. Commands modifying Git metadata may need the environment's
normal filesystem approval; follow it rather than bypassing protected metadata.

## Verification matrix

| Check | Expected evidence |
|---|---|
| Upstream-owned diff | Empty outside agreed additive paths, or explicit reviewed patch ledger |
| Build graph | Both independent GN roots generate/build without product edits in upstream build files |
| Android ABI/package | Exact JNI symbol names/signatures, required ABIs, alignment, sizes, preserved lifecycle semantics |
| Host behavior | All 20 contract checks, four rule cases and three m160 upgrade cases; preserve explicit deferred gates; deterministic repeats and same input/font/args hashes |
| Pixel/log/capability drift | Before/after samples reviewed; intended changes explained; inventory regenerated from new sources |
| Device comparison | Owner acceptance on named Android device/build, especially text/mattes/blur/resource replacement |
| Linux packaging | Runtime-only linkage, recorded compiler/glibc floor and clean target-distribution execution |
| Consumer handoff | Foundation uses paired artifacts; contract milestone/base updated explicitly |

Example audit on the integrated branch after choosing the target:

```sh
git diff --name-status "$SKIA_UPSTREAM_TARGET" HEAD -- . ':!skottie_player' ':!docs/wmotion' ':!AGENTS.md'
```

Exclusions are an **ownership allowance**, not proof that upstream never owns files in those paths.
Review collisions inside excluded paths separately. Keep upstream engine changes out of the overlay
feature diff; inspect all newly required patch exceptions.

For the audited m160 candidate, account for removed `skia_use_libavif` args, new dependency/GN
configuration, the m151-specific version assertion, text document tracking/measurement semantics,
updated capabilities and Android GL regressions. See the audit for exact findings. Syntax-only
success must not replace regenerating GN, building/linking and running the paired artifacts.

## Failure and recovery

- Before merge completion, abort a failed/conflicting merge in the isolated worktree if necessary;
  do not force-update/reset the accepted branch or delete user changes.
- If compatibility gates fail, keep the accepted m151 pair and its artifacts active; fix on the
  integration branch or reject the candidate. Preserve failure evidence.
- After a candidate has been merged/shared, rollback through an explicit reviewed revert/release
  selection, not history rewriting. Restore Android/host artifacts as a pair.
- Do not enable GPU, switch Unicode backends or loosen tests to make an unrelated upgrade pass.

Handoff records old/new upstream and fork SHAs, dependency/args/toolchain identities, modified
overlay APIs, patch exceptions, all gate results, artifact hashes, and remaining owner evidence.
