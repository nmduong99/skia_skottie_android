# Native releases for Foundation

The shared directory on the owner's machine is
`/home/dw/DevSpace/RND/skia_skottie_android/skottie_player/releases/`.
Read the single line in `recommended.txt` for the CPU release ID. Copy or lock that
whole directory by ID. Each build of a new binary gets a fresh ID when published.

## Use the bundle

From inside the directory named by the release ID:

```sh
./linux-x64/cpu/wmotion-render version
./linux-x64/cpu/wmotion-render render --job samples/job-product-card.json --out /tmp/product-card
./linux-x64/cpu/wmotion-render measure --job samples/job-measure.json --out /tmp/card-measure
```

| Path inside the bundle | Contents |
|---|---|
| `release.json` | Host and Android provenance, comparison results, change note, SHA-256 and byte count of every payload file |
| `linux-x64/cpu/` | Host executable for Linux x86_64 with glibc 2.38+, plus its original build-info.json |
| `android/<abi>/libskottie_android.so` | Stripped JNI library for arm64-v8a, armeabi-v7a, x86_64 |
| `symbols/android/<abi>/libskottie_android.so` | Corresponding unstripped library |
| `samples/` | Six contract jobs with documents, images, pinned Noto Serif font and OFL license under `fonts/`, plus the native runtime sample |
| `SUPPORTED_FEATURES.md`, `supported-features.json`, `acceptance-results.txt` | Feature inventory and producer checks (historical checks in the first release) |

The recommended H40 release builds the CPU host and three ABIs from `3afc3e02da`.
[H40 coordinator note, declarations and lock hashes](releases/m160-20261122-01/H40-RESULT.md).

The previous H35A release builds the CPU host and three Android ABIs from `3d55b3e317`.
Its bundle includes the sid template at `samples/runtime-hooks.json`.
[H35B signatures, hashes and verification](releases/m160-20261121-01/H35A-RESULT.md).

The earlier H26 release shipped the CPU timestamp fix and carried its Android libraries.
[H26 handoff](releases/m160-20261120-02/H26-RESULT.md).

[First release manifest](releases/m160-20261119-01/release.json).
That host comes from `022ce17832`. All six Android files retain their hashes from
the paired `40615ba147` handoff. Foundation verifies the release files it uses against its lock.
The handoff directory holds a pointer, and local builds stage under `dist/`.

## Publish a CPU bundle

Build into the checkout's ordinary staging directories. Review the release ID,
build info, both source revisions, hash inventory, change note and pairing evidence
in `docs/wmotion/delivery/releases/<id>/release.json`. For a host-only release
compare every carried Android hash with the previous manifest. For a new Android
build assemble its stripped and unstripped files into the layout above.

Publication copies the reviewed inputs, verifies the exact inventory and live host
identity, then renames the complete directory into place. An existing ID is refused.
The published directory is ignored by Git. The matching manifest under
`docs/wmotion/delivery/releases/` is the version-controlled record.

For a host-only update, set `id` to the fresh ID in the reviewed manifest. Use the
previous release named by that manifest for the Android inputs. For example, to
carry the Android files from the first release:

```sh
: "${id:?Set id to the new release ID}"
python3 skottie_player/wskottie_render_tool/publish_release.py \
  "docs/wmotion/delivery/releases/$id/release.json" \
  --host-dir skottie_player/wskottie_render_tool/dist/linux-x64/cpu \
  --android-dir skottie_player/releases/m160-20261119-01
```

Pass `--acceptance-results <runner-output>` to bundle acceptance output from the clean CPU
executable. Its hash belongs in the reviewed manifest.

After checking the published copy, select it for Foundation from the primary checkout:

```sh
store=skottie_player/releases
test -x "$store/$id/linux-x64/cpu/wmotion-render" &&
  pointer=$(mktemp "$store/.recommended.XXXXXX") &&
  printf '%s\n' "$id" > "$pointer" &&
  chmod 644 "$pointer" &&
  mv -T "$pointer" "$store/recommended.txt"
```

The recommended pointer selects only CPU releases. The Ganesh host remains a local
experiment. Any future published GPU bundles belong under `experimental-gpu/<id>/`
with their own manifests. [GPU experiment](../../../skottie_player/wskottie_render_tool/GPU_EXPERIMENT.md).
