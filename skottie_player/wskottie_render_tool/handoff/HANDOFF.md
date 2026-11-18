# wmotion-render: hand-over to the foundation repository

Start here if you work in `editor-foundation` and want to render or measure Lottie on the
development machine. This folder is the hand-over point of the host render tool
([contract v1](../../../docs/wmotion/contracts/skottie-host-render-tool/README.md)).

## The executable

| | |
|---|---|
| Path | `skottie_player/wskottie_render_tool/handoff/linux-x64/cpu/wmotion-render` in this repository |
| Absolute path on the owner's machine | `/home/dw/DevSpace/RND/skia_skottie_android/skottie_player/wskottie_render_tool/handoff/linux-x64/cpu/wmotion-render` |
| Platform | Linux x86_64, CPU only, needs glibc 2.38 or newer, no display or GPU |
| Built from | branch `host-render-tool`, commit `cbad77aa3cfb6b333a6b1a6c15456c70177da279` (Skia m151) |
| SHA-256 | `235149a8877368d3da48e429b60dcc06eca52a12b47ae56ee80fbdc1f981598a` |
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
  `docs/wmotion/contracts/skottie-host-render-tool/samples/` and [`../sample-outputs/`](../sample-outputs/README.md).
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

- **Lines in text.** Only `\r` breaks a line in Skottie. A `\n` inside a document's text is
  drawn as a missing-glyph box on the same line, and Skottie logs "Missing 1 glyphs for …". The
  compiler already writes `\r`; hand-written Lottie must too. `measure` and, in the libraries
  below, `nSetLayerText` and `nMeasureText` accept `\n` and `\r\n` and convert them.
- **`lineCount` in `measure.json` is the real number of lines** in this build. An executable
  built before commit `cbad77aa3c`, and the Android library bundled in `:wskottie` today, always
  answer 1.
- **Shrink-to-fit (`rs: 2`) re-wraps.** Skottie picks the largest size whose wrapped text fits
  the box height, so a text that needs shrinking can end up on more lines than at full size, and
  a single word wider than the box shrinks the whole text until that word fits.
- **Not checked yet:** a run on a clean machine or the Debian server (contract check 19), and
  any comparison with a phone. CPU and GL output can differ in blur and edge treatment.
- [`../acceptance-results.txt`](../acceptance-results.txt): 23 checks passed, check 19 not run.

## Android libraries

`android/<abi>/libskottie_android.so` (arm64-v8a, armeabi-v7a, x86_64; stripped, not committed),
built from commit `1b5ae1fa6a1d` of branch `host-render-tool` with NDK 28.2.13676358. The host
executable above is from `cbad77aa3c`; the one commit between them touches only Android files.

| ABI | SHA-256 |
|---|---|
| arm64-v8a | `c5d404bcf8917c836ce896bb704573b9f60e6a39d46815ad8c8afb1105d8779d` |
| armeabi-v7a | `55a1240434c9967c00eca6f5e0bd805e68e72808105b42209af7a5d2d7d08751` |
| x86_64 | `bdc34a3a1218d8d3d51688a9a3dc5e8e30a950fa9ca24448049fe0d64c2c1420` |

Compared with the library bundled in `:wskottie` (`a46b40d2b3`) they export the same 30 JNI
names with the same signatures and differ in three behaviors:

1. `nMeasureText` returns the real line count (was always 1).
2. `nSetLayerText` and `nMeasureText` treat `\n` and `\r\n` as a line break (a `\n` used to
   draw a missing-glyph box).
3. **Hand-off H1, GL vertex state.** On every return after its first GL call, `nDraw` leaves
   vertex array object 0 bound and a divisor of 0 on every vertex attribute index up to
   `GL_MAX_VERTEX_ATTRIBS` (capped at 64), where the context has vertex array objects and
   instancing. It uses the `GrGLInterface` the engine's context was made with, so it does
   nothing on a context without those functions. Afterwards it calls
   `resetContext(kVertex_GrGLBackendState)`, so Ganesh does not trust its cached vertex state;
   the full `resetContext()` at the start of every `nDraw` is still there. Enabled attribute
   arrays, buffers, program, blend, scissor and everything else are left as Skia left them.
   The legacy `SkottieNative` surface is unchanged.

**None of this has run on a device.** H1's check 2 (divisor 0 and vertex array binding 0 after
drawing a trimmed stroke) was not run in the fork: it has no app or GL test harness of its own,
so the foundation's GPU bench has to confirm it. Checks 1 and 3 were run: three ABIs build and
export the 30 baseline names, and the acceptance runner passes what it passed before (23, check
19 not run). `wmotion-demo`'s `pieces/underline.json` loads in the host tool with no log entry
and draws. Keep the consumer-side divisor reset until the new library has run on a device.

Rebuild: `python3 skottie_player/wmotion/build.py --ndk <NDK>` with `bin/` and
`third_party/ninja/` on PATH; output in `skottie_player/wmotion/dist/<abi>/`.

## Reporting back

Problems with the tool, the contract or the feature list go to the owner of this repository with
the job file, the `report.json` and the output of `wmotion-render version`.
