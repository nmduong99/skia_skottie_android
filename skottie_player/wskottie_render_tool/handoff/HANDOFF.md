# wmotion-render: hand-over to the foundation repository

Start here if you work in `editor-foundation` and want to render or measure Lottie on the
development machine. This folder is the hand-over point of the host render tool
([contract v1](../../../docs/contracts/skottie-host-render-tool/README.md)).

## The executable

| | |
|---|---|
| Path | `skottie_player/wskottie_render_tool/handoff/linux-x64/cpu/wmotion-render` in this repository |
| Absolute path on the owner's machine | `/home/dw/DevSpace/RND/skia_skottie_android/skottie_player/wskottie_render_tool/handoff/linux-x64/cpu/wmotion-render` |
| Platform | Linux x86_64, CPU only, needs glibc 2.38 or newer, no display or GPU |
| Built from | branch `host-render-tool`, commit `02f556b08c4abf389cd5bab37ff1585aad67ddbf` (Skia m151) |
| SHA-256 | `c7b8202b2b60ab63fe5df859a4d1ea6c70e4c4f3e1c9c9983b86d869e80a73ba` |
| Build facts | `linux-x64/cpu/build-info.json` next to it |

The executable is not committed (it is 19 MB and reproducible). If the file is missing, build it
from the repository root and copy it here:

```sh
python3 skottie_player/wskottie_render_tool/build.py --out skottie_player/wskottie_render_tool/handoff/linux-x64/cpu
```

A rebuild from a later commit reports that commit in `version` and has another SHA-256; trust
`build-info.json` and `wmotion-render version` over the table above.

## Using it from the foundation side

```sh
export WMOTION_RENDER=/home/dw/DevSpace/RND/skia_skottie_android/skottie_player/wskottie_render_tool/handoff/linux-x64/cpu/wmotion-render
"$WMOTION_RENDER" version
"$WMOTION_RENDER" render  --job job.json --out out/
"$WMOTION_RENDER" measure --job job.json --out out/
```

- Check `version` first: `contract` must be 1 and `skiaMilestone` 151.
- Job and report formats are in the contract. Ready jobs and their real outputs:
  `docs/contracts/skottie-host-render-tool/samples/` and [`../sample-outputs/`](../sample-outputs/README.md).
- Fonts are never taken from the system. Register every font the document names. The acceptance
  checks use [`../tests/fixtures/fonts/NotoSerif-Regular.ttf`](../tests/fixtures/fonts/README.md) (OFL).
- Exit codes: 0 ran, 1 document could not be loaded, 2 bad job/input/limit/output, 3 internal.
  `report.json` is written for 0, 1 and, when the output directory is writable, 2.

## Read before writing Lottie by hand

- [`../SUPPORTED_FEATURES.md`](../SUPPORTED_FEATURES.md) and [`../supported-features.json`](../supported-features.json):
  what Skottie renders at this revision, and which unsupported constructs it drops without a log
  entry. Stay inside the rows marked `full`.
- [`../HOST_TOOL_NOTES.md`](../HOST_TOOL_NOTES.md): decisions, deviations from the contract and
  things an author should know.

## Known limits of this build

- **Lines in text.** Only `\r` breaks a line in Skottie. A `\n` inside a text value is drawn as
  a missing-glyph box on the same line, and Skottie logs "Missing 1 glyphs for …". `measure`
  converts `\n` and `\r\n` to `\r` for you; a document's text and the Android `nSetLayerText`
  and `nMeasureText` do not. The compiler already writes `\r`.
- **`lineCount` in `measure.json` is always 1** (same defect as Android `nMeasureText`). Bounds,
  `scale` and `missingGlyphs` are correct. Do not build checks on `lineCount` until this is fixed.
- **Shrink-to-fit (`rs: 2`) re-wraps.** Skottie picks the largest size whose wrapped text fits
  the box height, so a text that needs shrinking can end up on more lines than at full size, and
  a single word wider than the box shrinks the whole text until that word fits.
- **Not checked yet:** a run on a clean machine or the Debian server (contract check 19), and
  any comparison with a phone. CPU and GL output can differ in blur and edge treatment.
- [`../acceptance-results.txt`](../acceptance-results.txt): 22 checks passed, check 19 not run.

## Reporting back

Problems with the tool, the contract or the feature list go to the owner of this repository with
the job file, the `report.json` and the output of `wmotion-render version`.
