# Upstream audit — 2026-11-18

Result: the inspected upstream revision merges into both current fork branches with **zero Git
conflicts**. The existing overlay layout is effective; no folder move is needed for this sync.
There are useful Skottie fixes/features, but build and rendering compatibility still need a paired
Android/host integration run. This audit does not adopt a new baseline.

## Sources and exact revisions

Live refs were queried from the fork and both Google endpoints. Only a temporary audit repository
received upstream objects. The primary checkout's branches, remotes, dependencies and binaries
were unchanged; documentation is the only primary-worktree edit.

| Item | Observed revision |
|---|---|
| Fork `main` and live `origin/main` | `a46b40d2b35052b850b9aea55ca9f383d8cc8d1e` |
| Fork `host-render-tool`, HEAD and live origin branch | `bad97296f9b71a115e233386004c7315fc1a3881` |
| Common upstream ancestor of either fork branch and candidate | `76941bbcaf48f2927878038412a6a69db0f45449`, 2026-06-28, m151 |
| Googlesource `refs/heads/main` | `90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, m160 |
| GitHub `google/skia` `refs/heads/main` | Same `90f942bba5b7b919aedfa3ea05dcfe9c571325b1` |
| Candidate commit time | 2026-11-17 16:48:02 -08:00; 2026-11-18 in the owner's timezone |

`host-render-tool` has nine commits beyond `main` and is already pushed. Older snapshot wording
that called it local-only was stale. The fork currently has only `origin` configured.

Recommended remote arrangement:

- `origin`: `https://github.com/nmduong99/skia_skottie_android.git`, fork publication.
- `upstream`: `https://skia.googlesource.com/skia.git`, canonical source for future fetches.
- GitHub `https://github.com/google/skia.git` is a valid mirror/fallback. It explicitly identifies
  itself as a [mirror of Googlesource](https://github.com/google/skia); the official
  [download instructions](https://skia.org/docs/user/download/) use Googlesource.

At the same SHA, changing transport does not change merge conflicts. Mirror refs can move at
different times, so record immutable SHAs. A remote addition/fetch does not merge source or push
anything to `origin`; those are separate operations. There is no need for two routine upstream
remotes or a separate host repository to solve the present sync problem.

## Git merge evidence

Both trials used `git merge-tree --write-tree <fork-tip> <candidate>` in a bare shared clone under
`/tmp`, without checking out or updating either primary branch.

| Check | `main` | `host-render-tool` |
|---|---:|---:|
| Incoming upstream commits not in branch | 2,111 | 2,111 |
| Net fork-changed paths since common ancestor | 285 | 467 |
| Paths changed on both sides | 0 | 0 |
| Trial merge exit status | 0 | 0 |
| Conflicting paths | 0 | 0 |

Incoming diff: **2,793 changed files, 142,658 insertions, 79,704 deletions**, approximately five
months of development. These totals include infrastructure, tests and backends unused by these
products; they are not a measure of product-specific migration effort.

Trial result trees:

- `main`: `4f06e10c9bcc7ad7c33d7d52e474810a93f3c3d2`.
- `host-render-tool`: `919c4f9f16c6e6a6f442b903c428c943c63c8ee9`.

In each resulting tree the diff against the candidate is empty outside `skottie_player/`,
`docs/` and `AGENTS.md`. Collision inspection inside those paths also found no overlapping edits.
**`docs/` is not wholly fork-owned:** upstream owns `docs/examples/`, including all 60 incoming
documentation changes. The fork owns its added harness/contracts/evidence paths. Preserve both.
Upstream also moves its `agents/` content to `_agents/`; this is distinct from `docs/wmotion/agents/`
and the environment's `.agents/` directory.

## Updates that matter to this product

The interval contains 25 commits touching Skottie (37 changed paths), six touching SkShaper and
seven touching SkUnicode. `modules/skresources/` is unchanged. Selected changes confirmed in the
candidate's source, rather than inferred from milestone numbers:

| Change | Product relevance | Upstream evidence |
|---|---|---|
| Gradient count overflow fix on 32-bit builds | Directly relevant to `armeabi-v7a` and malformed gradient input | [36e509ddad](https://skia.googlesource.com/skia/+/36e509ddad66569e1a604816c1e47845950eee77) |
| Color Overlay layer style | Additional supported Lottie appearance; update the feature inventory after validation | [8f54ee3142](https://skia.googlesource.com/skia/+/8f54ee31423f0fe3dc452f81c2da982fd7d0522f) |
| Text document tracking / letter spacing (`tr`) | Previously ignored by m151; changes layout, wrapping and bounds for affected documents | [c67d061a91](https://skia.googlesource.com/skia/+/c67d061a9101254b0eef53d7eaa0b403dda326ec) |
| Zero-glyph runs from SkShaper | Handles empty shaping output, including default-ignorable characters and fonts without a space glyph | [ea6781c5b6](https://skia.googlesource.com/skia/+/ea6781c5b6d191758958676cd8d0a4574e665c17) |
| Malformed SkSL child names and gradient NaN comparisons | Input validation and correctness fixes; no CVE classification inferred | [9b31d99ec4](https://skia.googlesource.com/skia/+/9b31d99ec45e22d415af708c880d1539f5f62b89), [0825f860e0](https://skia.googlesource.com/skia/+/0825f860e03dd44f16fef8b96979304a5bbdea83) |
| Fewer repeated ICU queries per code point | Text-processing optimization; no local speedup measured | [4a09b7aac5](https://skia.googlesource.com/skia/+/4a09b7aac543649ba599e6456a982e1c54fc4a88) |
| NVIDIA MSAA FBO consistency fix | Relevant to future NVIDIA GL evaluation, conditional on the affected render path; no K620 verification | [3647cccc1c](https://skia.googlesource.com/skia/+/3647cccc1c7ac55a20fddaf40ffabd9ecf9be749) |

Ganesh has 139 touching commits / 324 changed paths; Graphite has 264 / 296. These counts overlap
other areas. Graphite changes alone do not benefit the current CPU/Ganesh products. Ganesh also
contains ARM/Imagination workarounds and buffer-management changes, so Android GL regression
coverage remains necessary. A dynamic-scissor change was relanded and reverted again in November;
do not assume every commit subject describes behavior retained at the candidate.

FreeType's DEPS pin changes from `264b5fbf5b912b39f98d038bf75d39be0a73f21b` to
`d68990db70d9066096c2a6af805af631a6af9ab2`. HarfBuzz, ICU, libpng, libjpeg-turbo and libwebp pins
are unchanged in this interval. Angle/Dawn and several other optional dependencies also move.
This is not a uniform refresh of all dependencies. Font output still needs comparison with the
same font bytes after the FreeType and Skia text changes.

## Compatibility findings and remaining work

| Area | Finding / required integration action |
|---|---|
| Included APIs | Of 50 directly included upstream headers inspected, none is removed; 18 changed. Skottie resource APIs remain available. |
| Overlay syntax probe | **18/18 host and 11/11 Android arm64 translation units pass** against the merged candidate headers/source. Includes shared core, host CLI and Android JNI/legacy GL adapters. `json11.cpp` emits unqualified `std::move` warnings. |
| Build arguments | `skia_use_libavif` was removed upstream. Remove the obsolete false assignment from host args, all three Android args files and Android `build.py`'s `COMMON_ARGS` during migration. GN normally warns for an unused arg; strict unused-arg mode can fail. No fresh candidate GN generation was run here. |
| Build/dependencies | Regenerate both GN roots and sync candidate DEPS in the integration worktree. GN target configuration and `raw_ptr` dependencies changed; the old build graph is not proof of the new one. |
| API semantics | Ganesh flush returns now use `FlushResult`; current adapters ignore those returns and passed the syntax probe. PNG HDR options changed representation, but the host's current option usage passed. Still link and run both products. |
| Text measurement | New `TextDesc.fTextTracking` defaults to zero, so the existing aggregate initializer compiles. The current measure API has no tracking input; do not promise measure/render parity for nonzero document `tr` without a scoped contract decision. |
| Version acceptance | `tests/checks_core.py` explicitly requires milestone 151. A future candidate build would fail this old assertion; revise the baseline expectation with the approved upgrade, preserving version checks. |
| Capability claims | Current `SUPPORTED_FEATURES.md` says document `tr` is ignored. Regenerate both human/machine inventories and evidence after upgrade; do not change m151 claims in this audit. |
| Android GL behavior | Recheck trim/stroke rendering, FBO/MSAA, context lifecycle, texture replacement and the existing H1 vertex/divisor reset on a device. The upstream NVIDIA fix does not prove H1 resolved. |

The syntax probe uses existing m151 compile commands from Ninja, retaining their defines/options
and replacing source/include roots with the candidate's merged tree, then replacing object
generation with `-fsyntax-only`. Host compiler: clang 18.1.3; Android: NDK 28.2.13676358,
arm64/API 24; C++20. It does **not** compile the engine, link, regenerate GN, sync candidate
dependencies, or cover the other two Android ABIs. It is narrower than a candidate build.

No candidate executable was produced, and no candidate acceptance, pixel comparison, performance,
device, Debian, clean-container or GPU test was run. Existing m151 producer evidence and its
open device/packaging gates remain as recorded in [current state](../STATE_SNAPSHOT.md).

## Recommended next integration

Keep the nested overlay and independent GN roots. Use Googlesource for `upstream`; retain GitHub
for `origin`. Prefer an explicit merge on an isolated branch over rebasing shared fork history.
Base the next candidate on the accepted host branch contents, including `wmotion_core` and the H1
fix, rather than on `origin/main` alone, which lacks those nine commits.

`90f942bba5b7b919aedfa3ea05dcfe9c571325b1` is a reasonable **integration candidate**, not a verified
release pin. If main moves before implementation, either retain this exact SHA or audit the
additional delta. `chrome/m159` exists, but was not merge/build-audited here; its name alone does
not establish better stability for this product.

Follow [UPSTREAM_SYNC.md](UPSTREAM_SYNC.md): retain the m151 reference pair, merge the selected SHA
in a separate worktree, address the known args/version/capability changes, build the host and all
three Android ABIs, compare 30 JNI exports, run all producer checks and before/after fixtures,
then review device behavior and target-Linux packaging before publishing the pair. Keep GPU
evaluation as a separate later change. The current device gates and owner-deferred AC-19 must
remain visible; this audit does not waive them.

## Evidence and reproduction

Portable results: [UPSTREAM_AUDIT_2026-11-18.json](UPSTREAM_AUDIT_2026-11-18.json). Session-local raw
outputs, compile commands, logs and bare objects are under
`/tmp/skia-upstream-audit-20261118-g06Nsj/`; these temporary files are not durable build artifacts.

Essential read-only ref/merge checks (the fetch and merge-tree writes go to a disposable audit
repository; normal environment approval rules apply):

```sh
git ls-remote https://skia.googlesource.com/skia.git refs/heads/main
git ls-remote https://github.com/google/skia.git refs/heads/main
git ls-remote https://github.com/nmduong99/skia_skottie_android.git refs/heads/main refs/heads/host-render-tool
# Choose a new unused AUDIT_REPO path, outside the product checkout.
: "${AUDIT_REPO:?Set an unused path for a disposable bare repository}"
git clone --bare --shared --no-hardlinks . "$AUDIT_REPO"
git --git-dir="$AUDIT_REPO" fetch --no-tags --no-write-fetch-head --no-auto-maintenance https://skia.googlesource.com/skia.git 90f942bba5b7b919aedfa3ea05dcfe9c571325b1:refs/audit/upstream-main
git --git-dir="$AUDIT_REPO" merge-tree --write-tree a46b40d2b35052b850b9aea55ca9f383d8cc8d1e refs/audit/upstream-main
git --git-dir="$AUDIT_REPO" merge-tree --write-tree bad97296f9b71a115e233386004c7315fc1a3881 refs/audit/upstream-main
```

A shared audit clone borrows local objects and should remain temporary. Do not prune the source
object store while using it. Its successful merge result is specific to the pinned fork tips and
candidate above, not a guarantee for future commits.
