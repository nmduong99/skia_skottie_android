# Skottie Host Render Tool Contract (v1)

This is a self-contained work order for a command-line tool that renders a Lottie document to
images on a development machine, using the same Skottie the Android library ships. It is written
to be handed to an engineer or agent working in the native fork, who is assumed to know nothing
about the foundation repository. The foundation repository consumes the result; it does not
build native code.

Contents: authority; background; open questions; how the tool will be used; hard rules; command
line; report; text measurement; exit codes; the Lottie content to expect; existing tools and
references; implementation guidance; build; samples; deliverables; acceptance checks; handing
the result back; what is left for later.

## Authority and Scope

- Status: proposed on 2026-11-16, detailed on 2026-11-17. Not started. No part of it exists.
- Contract owner: main developer / repository owner.
- Producer: the native fork `skia_skottie_android` (`github.com/nmduong99/skia_skottie_android`),
  Skia milestone 151. The commit to build from is question 3 below.
- Consumer: agents and tests working in the foundation repository on a development machine. No
  Android module depends on the tool and nothing from it is packaged into an APK.
- In scope: one new host executable, its command line, its output files, build rules,
  deliverables and acceptance checks.
- Out of scope: any change to `libskottie_android.so` or to its contract
  (`docs/contracts/skottie-native-runtime.md`), Kotlin or Gradle work in the foundation
  repository, video or GIF encoding, audio, performance measurement for devices, and upgrading
  the Skia base.

## What To Read

Everything for this work is in the folder holding this file,
`docs/contracts/skottie-host-render-tool/` in the foundation repository
(`github.com/HDD-OS/editor-foundation`):

| Path | Content |
|---|---|
| `README.md` | This contract |
| `samples/` | Four compiled documents, test pictures, ready job files; described under "Samples" |

Two files outside the folder are needed as well:

| Path | Why |
|---|---|
| `docs/contracts/skottie-native-runtime.md` | The Android surface this tool must match. Its Kotlin declaration and "Behavior" section are referred to below by function name (`nDraw`, `nSetFont`, `nMeasureText`, …) |
| `docs/contracts/samples/skottie-native-runtime-sample.json` | The sample document several acceptance checks use |

In the fork, read `skottie_player/wmotion/BUILD_NOTES.md` for how the Android library is built.
Nothing else in the foundation repository is needed; its other documents describe Android
modules the producer does not touch.

## Background For A New Reader

The foundation repository is an Android lab. One of its tracks turns a seller's photos and a few
text fields into a short 9:16 promotional video on the phone. The pipeline is:

```text
design (Kotlin code) -> MotionDocument -> Lottie JSON -> Skottie (libskottie_android.so) -> preview / MP4
```

- A *design* is Kotlin code that builds a *document* (layers, keyframes) from the user's text,
  pictures and colors. A *template* is a design plus sample text and a palette.
- The document is compiled to Lottie JSON by `LottieCompiler` in module `:wmotion`.
- The JSON is drawn by Skottie through the fork's library, wrapped by module `:wskottie`. Fonts
  and images are not embedded in the JSON; they are registered by name through the runtime
  (`nSetFont`, `nSetImageBitmap`, `nSetImageTexture`) and the JSON refers to them.
- Canvas: 1080x1920, 30 frames per second. Documents run from 3 to 18 seconds.

Designs are written by coding agents and checked by the owner on two phones (SM-S908E and
SM-A115F). The next step in the project is to let agents also write Lottie JSON by hand for
decorative pieces, to reach Skottie features the document model does not have. Both kinds of
authoring have the same gap: the author cannot see the result.

1. An agent cannot review its own output. The checks that exist run on boxes computed without a
   renderer; they cannot see glyphs, colors, mattes or anything Skottie decides at draw time.
2. Skottie skips what it does not understand. A wrong or unsupported construct usually produces
   a missing element, not an error.

This tool closes that loop on the development machine: load a document exactly as the device
would, write frames an agent can read as images, and write a text report of everything that can
be stated as a number or a message. An agent reads images well at moderate size and reads
numbers and messages better than images, so the report carries as much as the pictures.

It does not replace device runs. Speed on a phone and how motion feels are judged on a device.

## Questions The Owner Decides In The Fork

These are open. The owner settles them with the producer in the fork; the foundation side does
not need to be asked. Each has a recommended answer, and the rest of this document is written as
if the recommendation holds. Record each decision in `HOST_TOOL_NOTES.md`.

| # | Question | Recommended | Why it is a question |
|---|---|---|---|
| 1 | Which platforms besides Linux x86_64? | None for now; keep sources portable (no POSIX-only calls where the C++ standard library has an equivalent) | The owner also works on Windows |
| 2 | CPU or GPU rendering? | CPU | CPU runs anywhere and repeats exactly; a GL backend would match the device's pixels more closely (blur, text edges) |
| 3 | Which fork commit to build from? | `a46b40d2b3`, the commit of the library bundled in `:wskottie` | A newer head may differ from what the app draws |
| 4 | Start from Skia's own `SkottieTool.cpp` or from the Android runtime's sources? | Share the Android runtime's JNI-free code for resources, logging and text; take the render loop and PNG writing from `SkottieTool.cpp` | See "Existing Tools And References" for what that tool has and lacks |
| 5 | Where is the executable kept and how is it handed over? | Outside the foundation repository; the consumer finds it through the `WMOTION_RENDER` environment variable | A binary in a source repository needs an owner decision |

Fixed whatever is decided, because the consumer depends on it:

- The command line, the output files and the report schema below, unchanged.
- The executable runs on Linux x86_64 with no display, inside a sandbox.
- Fonts and images are found as on the device, with no system font fallback.
- Two runs on one machine give the same images.

If a decision makes one of the hard rules or checks below impossible as written (for example a
GPU backend against "no GL"), change that rule in this document with the decision next to it
rather than dropping it silently.

## How The Tool Will Be Used

Three uses, in the order they will arrive. They explain why the outputs look the way they do.

**A. Reviewing one piece while writing it.** An agent writes or edits a Lottie file, then runs:

```text
wmotion-render render --job job.json --out out/
```

with `frames: {"count": 12}` and `scale: 0.25`. It reads `report.json` first (did it load, what
did Skottie complain about, is anything missing, is any frame empty), then looks at
`sheet-01.png` for layout and order of appearance, then asks for one or two frames at
`scale: 1` by time to inspect text and edges. This loop runs many times per piece, so start-up
must be quick and the sheet must fit an agent's image input.

**B. Checking every template with hard inputs.** A test in the foundation repository compiles
each template with long names, many-digit prices and pictures of different shapes, and runs the
tool with `frames: {"all": true}` and `outputs.frames: false`. Only numbers are used: a text
that never becomes visible, a span where nothing moves for more than a second, a last frame
that does not lead into the first, a frame that is empty. This runs over dozens of documents of
up to 540 frames each, so the numbers-only path must not write image files.

**C. Fitting text before rendering.** Layout code needs to know how wide a seller's text really
is. `measure` answers that for a batch of strings in one process start.

A later use, not part of v1 but worth keeping possible: reference images for regression tests,
which is why output must repeat exactly.

## Hard Rules

- Same Skia sources as the Android library. **Do not fetch or merge upstream for this work.**
- The Android targets, their exported symbols and their behavior must not change. If code is
  shared with the Android runtime, share it by moving JNI-free code into files both targets
  compile; do not copy it. If sharing needs a change to how the Android library behaves, stop
  and report.
- Put new code in new files under `skottie_player/` (suggested: `skottie_player/wmotion_host/`)
  and add one GN target. Do not modify upstream Skia files other than root `BUILD.gn`.
- Fonts come only from the job or from `data:font/` URIs in the document. Use the same
  FreeType-backed custom empty font manager as the Android library. The tool must never fall
  back to a system font: a document whose font is not supplied must render without that text,
  as it does on the device.
- Text is shaped as on the device: the HarfBuzz shaping factory and the same unicode backend the
  Android build uses. Record which backend that is.
- No GL, EGL, Vulkan, window system or display. The tool must run with `DISPLAY` unset, inside a
  container or sandbox, with no GPU.
- No network access. Read only the paths named by the job. Write only inside the output
  directory.
- Deterministic: the same executable with the same inputs writes byte-identical image files and
  an identical report apart from the fields marked as timings. This holds for any number of
  worker threads, if threads are used at all.
- An ordinary failure (missing file, malformed JSON, a document Skottie rejects) ends with the
  documented exit code and a report; it must not crash or hang.
- If something cannot be implemented as written, stop and report instead of improvising.

## Command Line (authoritative)

Executable name: `wmotion-render`.

```text
wmotion-render version
wmotion-render render  --job <job.json> --out <directory>
wmotion-render measure --job <job.json> --out <directory>
```

- `--out` is created when missing, including parent directories. Existing files with the names
  listed below are overwritten. A `frames/` directory or `sheet-NN.png` files left by an earlier
  run in the same directory are removed first, so the directory never mixes two runs. Nothing
  else in the directory is touched.
- Relative paths inside a job are resolved against the job file's directory.
- A job is UTF-8 JSON. Unknown fields are an error (exit code 2), so a misspelled option is
  noticed. `contract` must be 1.
- Standard output carries nothing except for `version`. Diagnostics go to standard error.

### `version`

Prints one JSON object to standard output and exits 0:

```json
{ "contract": 1, "skiaMilestone": 151, "forkCommit": "<hash>", "unicodeBackend": "<name>", "backend": "cpu" }
```

### `render` job

```json
{
  "contract": 1,
  "document": "wmotion-product-card.json",
  "fonts":  [ { "name": "probe-font", "file": "fonts/NotoSerif-Regular.ttf" } ],
  "images": [ { "assetId": "square", "file": "images/square.png" } ],
  "frames": { "count": 12 },
  "scale": 0.25,
  "background": "#FF000000",
  "outputs": {
    "frames": true,
    "sheet": { "columns": 4, "maxEdge": 1568, "labels": true },
    "layers": false
  }
}
```

| Field | Meaning |
|---|---|
| `document` | A Lottie JSON file. Required |
| `fonts` | Registered under the Lottie `fName`, as `nSetFont` does. TTF or OTF. Optional |
| `images` | Registered under the Lottie image asset id, as `nSetImageBitmap` does. PNG, JPEG and WebP at least. Optional |
| `frames` | Which frames to render; exactly one of the three forms below. Required |
| `scale` | Output size as a factor of the composition size, in (0, 1]. Default 1 |
| `background` | `#AARRGGBB` the target is cleared to before each frame, as `clearColorArgb` in `nDraw`. Default `#FF000000` |
| `outputs.frames` | Write one PNG per rendered frame. Default true |
| `outputs.sheet` | Write contact sheets; omit or `null` for none. Inside it `columns` defaults to 4, `maxEdge` to 1568, `labels` to true |
| `outputs.layers` | Add the layer list to the report. Default false |

`frames` forms. In all of them, composition frame `f` is rendered at time `f / frameRate`
seconds from the in-point, and `frameCount` is `round(durationSeconds * frameRate)`.

- `{ "times": [0.0, 0.3, 2.0] }`: seconds from the in-point, the same meaning as `timeSeconds`
  in `nDraw`. The host rounds each JSON number directly to the nearest IEEE 754 binary64
  value (ties to even) and passes those seconds unchanged to `seekFrameTime`. Skottie
  interpolates at its sampled composition time and clamps at the animation endpoints.
  An empty list is valid and means "load the document and report, render nothing".
- `{ "count": N }`: N frames, N at least 2 and at most `frameCount`, spread from the first
  composition frame to the last one: frame `round(i * (frameCount - 1) / (N - 1))` for
  `i = 0 .. N-1`.
- `{ "all": true }`: every composition frame, `0 .. frameCount - 1`, in order. Combined with
  `outputs.frames: false` this computes the per-frame numbers of a whole document without
  writing hundreds of files.

Rendering rules:

- Output width and height are the composition's multiplied by `scale`, rounded to the nearest
  integer, at least 1.
- Each frame is rendered into a premultiplied RGBA8 sRGB raster surface of the output size,
  cleared to the premultiplied `background`, with a destination rectangle of the output size,
  so a scaled output shows the whole composition. This mirrors `nDraw` with a scaled target.
- Resource lookup order is the Android contract's. Image: registered for the asset id, then a
  `data:` URI in the document, then none. Font: registered for the `fName`, then a `data:font/`
  URI, then none.
- An image is decoded at its stored size and is not rescaled or rotated by the tool; no EXIF
  orientation is applied (the foundation side decodes upright before registering, and will
  supply upright files here). Skottie scales it to the asset's declared size, with linear
  sampling, as on the device. The registered pixels may have any resolution with the declared
  aspect ratio.
- A job entry the document never asks for is not an error; it is reported as unused.
- Limits: refuse (exit code 2) an output larger than 4096 pixels on a side or a request of more
  than 20000 frames, rather than running out of memory.

### `render` outputs

| File | Content |
|---|---|
| `report.json` | Always written, also when loading failed. Schema below |
| `frames/0000.png`, `frames/0001.png`, … | One per rendered frame, in request order, when `outputs.frames` is true. RGBA, unpremultiplied as PNG requires |
| `sheet-01.png`, `sheet-02.png`, … | Contact sheets, when `outputs.sheet` is given |

PNG files are written with one fixed set of encoder options and no time stamps or other
variable metadata, so identical pixels give identical bytes.

Contact sheet rules:

- Frames are tiled in request order, left to right then top to bottom, `columns` per row, with
  a gutter of at least 8 pixels in a mid grey (`#FF808080`), which also fills unused cells.
- With `labels: true` each cell has a strip above it reading request index, composition frame
  and time, in the form `#03  f24  0.800s`, light text on a dark strip, at least 14 pixels
  tall at the sheet's own size. Labels must not depend on a system font: embed a small font in
  the executable or draw the characters as shapes.
- Neither side of a sheet exceeds `maxEdge` pixels. The reason for the limit is that an agent's
  image input is downscaled beyond roughly that size, which makes small text unreadable. Cells
  are scaled down from the rendered frames with good filtering to fit, never up.
- When the requested frames do not fit one sheet with cells at least 160 pixels wide, continue
  on further sheets, each as full as the rule allows.
- Sheets are opaque RGB; a transparent `background` is shown over the gutter color's checker
  or a flat mid grey, whichever is simpler, and the choice is recorded in the notes.

## `report.json`

```json
{
  "contract": 1,
  "tool": { "forkCommit": "<hash>", "skiaMilestone": 151, "backend": "cpu" },
  "ok": true,
  "error": null,
  "document": {
    "file": "wmotion-product-card.json", "bytes": 5309, "width": 1080, "height": 1920,
    "frameRate": 30.0, "inPointSeconds": 0.0, "durationSeconds": 3.0, "frameCount": 90
  },
  "output": { "width": 270, "height": 480, "scale": 0.25, "background": "#FF000000" },
  "log": [
    { "level": "warning", "source": "skottie", "message": "<text from Skottie's logger>", "detail": "<json fragment or null>", "count": 1 }
  ],
  "fonts":  [ { "name": "probe-font", "source": "registered" } ],
  "images": [ { "assetId": "square", "declaredWidth": 1000, "declaredHeight": 1000, "source": "registered", "width": 500, "height": 500 } ],
  "unusedFonts": [],
  "unusedImages": [],
  "layers": [ { "name": "title", "kinds": "TOX" } ],
  "frames": [
    {
      "index": 0, "frame": 0, "timeSeconds": 0.0, "file": "frames/0000.png",
      "coverage": 1.0, "bounds": [0, 0, 1080, 1920],
      "prev": null
    },
    {
      "index": 1, "frame": 8, "timeSeconds": 0.2667, "file": "frames/0001.png",
      "coverage": 1.0, "bounds": [0, 0, 1080, 1920],
      "prev": { "meanDiff": 0.0312, "changedFraction": 0.27 }
    }
  ],
  "loop": { "meanDiff": 0.0004, "changedFraction": 0.001 },
  "sheets": [ "sheet-01.png" ],
  "timings": { "loadMs": 4.1, "renderMs": 180.3, "totalMs": 201.0 }
}
```

Field rules:

- Numbers: times in seconds with 4 decimals, fractions with 4 decimals, always formatted the
  same way, so two runs compare equal as text. This output rounding happens after sampling.
  Only `frames.times` requires binary64 input precision. Other fractional job fields
  (`scale`, `fontSize`, `lineHeight`, `boxWidth`, `boxHeight`) use skjson single precision.
- `ok` is false when the document could not be loaded; `error` then holds one sentence and
  `frames` is empty. Everything known up to the failure is still reported.
- `log` holds every message Skottie's logger produced while building the animation, in order,
  identical consecutive messages folded into one entry with a `count`. `source` is `skottie`
  for those. This is the same source `nTakeLog` reads on Android, and what `SkottieTool.cpp`
  prints with `!!` (error) and `??` (warning). The tool adds its own entries with `source`
  `tool`: a font or image the document names and nothing supplies, an image whose aspect ratio
  differs from the declared one by more than 1%, a text layer naming a font that is missing.
- `fonts` and `images` list what the document asks for (from its `fonts.list` and its image
  assets); `source` is `registered`, `embedded` (a `data:` URI in the document) or `missing`.
  For an image, `width` and `height` are the decoded pixels, or null when missing.
  `unusedFonts` and `unusedImages` list job entries the document never asked for.
- `layers` is present when `outputs.layers` is true: layer names in document order, with the
  same kind letters `nListEditableLayers` uses (`T` transform, `O` opacity, `C` fill color,
  `X` text). It comes from the same property observer the Android runtime installs.
- For a requested time, `frames[].frame` and the sheet label use Skottie's sampled frame.
  Add `timeSeconds * frameRate` to the document in-point in binary64, round to binary32,
  and clamp between the in-point and the last binary32 value before the exclusive out-point.
  Use the nearest integer to `timeSeconds * frameRate` (halfway rounds away from zero),
  bounded to `0 .. max(0, frameCount - 1)`. If the sample is below that frame's start
  (`inPoint + frame` rounded to binary32), use the preceding frame, down to frame 0.
  This compares samples and layer starts on the same timeline even for fractional in-points.
  `file` is null when `outputs.frames` is false.
- `coverage` is the fraction of output pixels whose value differs from the cleared background
  in any channel. `bounds` is the smallest rectangle containing those pixels, as left, top,
  right, bottom in composition pixels (output pixels divided by `scale`, left and top rounded
  down, right and bottom rounded up), or null when the frame is empty. A document with a
  full-canvas background layer always reports full coverage; these two numbers are meant for
  transparent pieces and for the "nothing was drawn" case.
- `prev` compares a frame with the one before it in request order: `meanDiff` is the mean
  absolute difference over all pixels and the four 8-bit premultiplied channels, divided by
  255; `changedFraction` is the fraction of pixels where any channel differs by more than 2.
  It is null for the first frame. The numbers mean "motion between neighbours" only when the
  request is `all`; the tool does not judge that.
- `loop` is the same comparison between the document's last composition frame and its first.
  The tool renders those two frames for this purpose when the request did not include them.
  It is null when the request renders nothing.
- `timings` are the only fields allowed to differ between two identical runs. They describe the
  development machine and say nothing about a device.

When the job itself is unusable (exit code 2) and the output directory can be written, write a
`report.json` with `ok: false`, the `error` sentence and no other content, so a caller that
only reads the report still learns why.

## `measure` Job And Output

Shapes text with the same code path as `nMeasureText`, so layout can be checked on the
development machine. No document is involved.

```json
{
  "contract": 1,
  "fonts": [ { "name": "probe-font", "file": "fonts/NotoSerif-Regular.ttf" } ],
  "items": [
    {
      "id": "title-short", "fontName": "probe-font", "text": "Áo thun cổ tròn",
      "fontSize": 84, "lineHeight": 100.8, "boxWidth": 960, "boxHeight": 220,
      "align": 2, "resize": 2
    }
  ]
}
```

- `align`: 0 start, 1 end, 2 center. `resize`: 0 none, 2 downscale to fit. These are the values
  of `nMeasureText` and of the `j` and `rs` keys the compiler writes.
- A line break in `text` may be written as `\n`, `\r\n` or `\r`; all three mean the paragraph
  break Lottie writes as `\r`.
- Vertical alignment is visual center, as the foundation's text layers use.

The tool writes `measure.json`:

```json
{
  "contract": 1,
  "items": [
    {
      "id": "title-short", "ok": true,
      "left": 212.0, "top": 71.5, "right": 748.0, "bottom": 148.0,
      "scale": 1.0, "lineCount": 1, "missingGlyphs": 0
    }
  ]
}
```

Bounds are the visual bounds relative to the box's top-left corner, the same seven values
`nMeasureText` fills in the same meaning. `ok` is false for an item whose font is not in the
job (the other fields are then null); the other items are still measured and the exit code
stays 0.

## Exit Codes

| Code | Meaning |
|---|---|
| 0 | The command ran. Warnings in the log, missing resources and unmeasurable items do not change this |
| 1 | `render`: the document could not be loaded (unreadable JSON, or Skottie built no animation). `report.json` is written with `ok: false` |
| 2 | Bad arguments, an unreadable or invalid job, a font or image file that cannot be read or decoded, a request over the limits, or an output directory that cannot be written. One line on standard error says which |
| 3 | An internal error |

A document file that does not exist is a job problem (2). A document file that exists but is
not a loadable Lottie document is a document problem (1).

## The Lottie Content To Expect

### Documents compiled by the foundation (`LottieCompiler`)

These are the bulk of the input and must render exactly as on the device. The compiler emits
only this subset:

| Part | What is written |
|---|---|
| Root | `v` "5.7.4", `fr` 30, `ip` 0, `op` (frame count), `w` 1080, `h` 1920, `nm`, `ddd` 0, `assets`, `layers`, `fonts` |
| Image asset | `id`, `w`, `h`, `u` "", `p` "" (resolved by id from the registry) or a `data:` URI, `e` 1 |
| Font entry | `fonts.list[]` with `fName`, `fFamily`, `fStyle`, `fPath` "" (resolved by `fName`) or a `data:font/` URI, `ascent` 75, `origin` 3 |
| Layer types | `ty` 2 image (`refId`), 4 shape, 5 text. No precompositions, nulls, solids or parenting |
| Layer fields | `ind`, `nm` (unique), `sr` 1, `ks`, `ao` 0, `ip`, `op`, `st` 0, `bm` 0 |
| Transform `ks` | `o` opacity 0–100, `r` rotation, `p` position (3 values), `a` anchor, `s` scale in percent; each static (`a` 0) or keyframed (`a` 1) |
| Keyframes | `t` (may be fractional, for example 12.4), `s`, and either `h` 1 (hold) or `o`/`i` cubic handles with `x` and `y` arrays; linear timing is written as handles 0.167/0.833 |
| Shapes | One group `gr` holding a rectangle `rc` (`s`, `p`, `r`, each possibly keyframed) or an ellipse `el`, a fill `fl` (`c` with 4 values, `o`, both possibly keyframed), and a group transform `tr` |
| Layer clip | An alpha track matte: a shape layer named `<layer>#clip` with `td` 1 directly above the clipped layer, which carries `tt` 1. The matte's rectangle is in canvas space |
| Text | One text document keyframe `t.d.k[0].s` with `f`, `t` (lines separated by `\r`), `s`, `lh`, `ls` 0, `tr` 0, `j`, `fc`, and the paragraph box `sz` and `ps`; Skottie's extensions `rs` (0 none, 2 downscale to fit) and `vj` 4 (visual center); empty `p`, `m` and `a` (no animators) |

Things to know about them:

- Layer order is top-first, as Lottie requires.
- Spring motion is baked into many linear keyframes; one property may carry over a hundred.
  The largest sample is 136 KB with 35 layers.
- Text is always box text with shrink-to-fit. Vietnamese diacritics are normal content
  ("Giày thể thao nữ đế êm, thoáng khí", "Chỉ 1.290.000₫").
- A picture slot filled with a video on the device is an image asset whose pixels change every
  frame through `nSetImageTexture`. Here it is a still picture; that is expected.

### Lottie written by hand

Agents will write decorative pieces that use more of Skottie: gradients, strokes, trim paths,
masks, luma and alpha mattes, precompositions, layer effects, text animators, blend modes,
slots. These files may also be invalid or use things Skottie lacks: expressions, unsupported
effects, layer styles, 3D. For this input the tool's job is to render what Skottie renders and
to say as much as Skottie says about the rest. `SUPPORTED_FEATURES.md` (deliverable 4) is the
other half of that: it tells authors beforehand what will work.

## Existing Tools And References

Looked at from the foundation side on 2026-11-17. Use them freely as starting points and as
reading; none replaces this tool.

**Skia's `modules/skottie/src/SkottieTool.cpp`** (read in upstream at `chrome/m151`; whether
the fork still has it and it builds there is not checked). What it does:

- Flags: `--input/-i`, `--writePath/-w` (frames named `[0-9]{6}.png`), `--format/-f` (`png`,
  `skp`, `null`, and `mp4` when built with a video encoder), `--t0`, `--t1` (normalized 0..1),
  `--fps`, `--width` (default 800), `--height` (default 600), `--threads`, `--gpu/-g`.
- CPU raster by default (`SkSurfaces::Raster`, N32 premultiplied), one frame generator per
  worker thread; `--gpu` uses a GL context.
- Resources: a caching provider over a `data:` URI proxy over a file provider rooted at the
  input's directory. Text shaping through `SkShapers::BestAvailable()`.
- Collects Skottie's parse errors and warnings with their JSON fragment and prints them.

What it lacks for this contract, each a reason it cannot be used as it is:

- On Linux its font manager is FontConfig, that is, system fonts. This contract forbids that.
- It finds fonts and images by file path next to the input, not by registered name or id.
- Time is a normalized range, not seconds from the in-point; no arbitrary frame list.
- No report file, no per-frame numbers, no contact sheet, no text measurement.
- PNG frames are written with fast, unfiltered compression; fine, but fix the options.

**lotio** (`matrunchyk.github.io/lotio`): a third-party command-line tool described as
Skia-based that writes one PNG per frame from a Lottie file. Seen only in search results; its
pages did not load when checked, so its maturity, license and exact Skia version are unknown.
Worth ten minutes to see how it builds Skia for a host and feeds fonts.

**Skia's `tools/lottiecap`**: renders Lottie in a headless browser with Puppeteer and saves a
5x5 filmstrip PNG. Not the same renderer path; useful only as a picture of what a contact
sheet for motion looks like.

**CanvasKit (`canvaskit-wasm`)**: Skottie compiled to WebAssembly. A different build and
version of Skottie from the fork, so not a substitute, but a quick second opinion when a
document renders unexpectedly.

**`diffusionstudio/lottie`** (MIT, `github.com/diffusionstudio/lottie`): an agent skill,
`text-to-lottie`, in which a coding agent writes Lottie JSON and reviews it in a local player
built on CanvasKit Skottie. It is the closest existing practice to use A above. Points taken
from its `SKILL.md` and `references/player-contract.md`:

- The agent validates the JSON, then inspects frame 0, the midpoint and `op - 1` of every new
  scene, against a checklist: blank canvas, missing assets, unstyled shapes, layer order,
  easing, timing, cropping, text overflow.
- It refuses to verify through another renderer (`lottie-web`), for the reason this tool
  exists: only the target renderer's output counts.
- Its font rule, worth testing here: `fFamily` must equal the font file's real family name,
  and a text layer with no matching font renders transparent. Note that the foundation
  resolves fonts by `fName` through its own resource provider, so report whether `fFamily`
  matters on this path (the samples use `fFamily` "NotoSerif" and `fName` "probe-font").
- It exposes editable values through Lottie slots (`sid`, top-level `slots`). The foundation
  does not use slots yet; see "Left For Later".
- Its reference files (`lottie-spec-map.md`, the recipes, `visual-effects`) are a ready list
  of constructs agents will reach for, hence good test material for deliverable 4.

**Remotion agent skills** (`remotion.dev`, community `remotion-visual-debug`): agents write
video as React code and review it by rendering frames into grids, re-rendering only the changed
range after a fix. Different technology, same loop; it supports the choice of contact sheets
plus single frames on request.

**Lottie format references**: the Lottie specification (`lottie.github.io/lottie-spec`) and the
community documentation (`lottiefiles.github.io/lottie-docs`) for key names; Skottie's own
sources under `modules/skottie/src` are the authority on what is rendered.

## Implementation Guidance

Advice, not requirements, except where it restates a rule above. API names are upstream's and
should be checked at the fork's commit.

Suggested shape:

```text
skottie_player/wmotion_core/   JNI-free code shared with the Android runtime:
                               resource provider (registered fonts and images, data: URIs),
                               logger, property observer, text measurement
skottie_player/wmotion_host/   this tool: job parsing, render loop, numbers, sheet, report
```

Loading, mirroring `nCreateAnimation`:

```text
resources = shared provider with the job's fonts and images registered
builder   = skottie::Animation::Builder()
              .setResourceProvider(resources)
              .setFontManager(custom empty FreeType manager)
              .setTextShapingFactory(HarfBuzz factory)
              .setLogger(collecting logger)
              .setPropertyObserver(layer observer)
animation = builder.make(json bytes)        // null -> exit code 1
```

One frame, mirroring `nDraw` on its indirect path:

```text
surface = SkSurfaces::Raster(SkImageInfo::Make(outW, outH, kRGBA_8888, kPremul, sRGB))
canvas.clear(premultiplied background)
animation.seekFrameTime(timeSeconds)
animation.render(canvas, &SkRect::MakeWH(outW, outH))
pixels  = surface.peekPixels()              // numbers are computed on these
```

- Keep the previous frame's pixels to compute `prev`; keep the first frame's for `loop`.
  Numbers-only runs need no encoder at all.
- If threads are used, each worker needs its own `Animation` (seeking mutates it), and results
  must be assembled in request order. A single thread is acceptable: a 540-frame document at
  quarter size is small work.
- Encode PNG from the premultiplied surface through Skia's encoder, which unpremultiplies;
  fix the filter and compression options once.
- Job parsing: Skia ships a JSON reader (`SkJSON`) and writer (`SkJSONWriter`); no new
  dependency is needed.
- Sheet labels: Skia's test font or a few dozen path-drawn glyphs (digits, `#`, `f`, `s`,
  `.`) are enough.
- The Android library's `SkResources.cpp` carries debugging edits (extra logging, a lower
  decode cap with nearest sampling). They are outside both contracts; say in the notes whether
  the host tool goes through that code and what it does to image quality here.
- Missing glyphs, shrink-to-fit scale and line count for drawn text are not reported per layer
  in v1; `measure` gives them for any string.

## Build And Packaging Requirements

- Platform: Linux x86_64. Record the distribution and compiler the build was made with, and the
  lowest glibc version the executable needs.
- One self-contained executable: Skia linked statically, with the third-party libraries the fork
  already vendors (FreeType, HarfBuzz, the unicode backend, libpng, libjpeg-turbo, libwebp,
  zlib) rather than the system's, so text and image decoding match the Android build. `ldd` must
  list only the C/C++ runtime libraries.
- Not linked: fontconfig, any GL/EGL/Vulkan library, X11 or Wayland. Expected GN arguments
  include `skia_use_fontconfig=false`, `skia_enable_ganesh=false` (or this milestone's
  equivalent) and the `skia_use_system_*=false` set; verify the names at this commit and record
  the final `args.gn`.
- Release configuration. Stripping and size are not requirements here; report the size.
- Reproducibility: commit the `args.gn` and one script that generates, builds and copies the
  executable. A fresh clone plus that script must reproduce it.

## Samples In The Foundation Repository

Next to this document, under `samples/`, except the first row.

| File | What it is |
|---|---|
| `docs/contracts/samples/skottie-native-runtime-sample.json` | The Android contract's sample: 1080x1920, 30 fps, 90 frames, 5 layers (`title`, `badge`, `product`, `card`, `background`), font `brand-regular`, image `img_product` declared 512x512 |
| `samples/wmotion-product-card.json` | Compiler output, the single card: 90 frames, 8 layers, 5 KB, image `square` 1000x1000, three texts, no mattes |
| `samples/wmotion-product-launch.json` | Compiler output, one-picture seamless design: 270 frames, 16 layers of which 6 are mattes, 48 KB, image `portrait` 768x1024, five texts, baked springs |
| `samples/wmotion-collection.json` | Three-picture seamless design: 409 frames, 20 layers (8 mattes), 57 KB, images `portrait`, `landscape` 1024x576, `square` |
| `samples/wmotion-film-fashion.json` | A multi-scene film: 540 frames, 35 layers (14 mattes), 136 KB, ten texts, four picture layers over three images |
| `samples/images/*.png` | `portrait` 384x512, `landscape` 512x288, `square` 500x500: checkered test pictures with a black border and corner marks (top-left red, top-right green, bottom-left blue, bottom-right white), so cropping, flipping and scaling show |
| `samples/fonts/README.md` | Says which font to put there: `NotoSerif-Regular.ttf` (OFL), the font the demo reads from the device. Not committed |
| `samples/job-*.json` | Ready `render` jobs for the four documents, a numbers-only job over the film, and a `measure` job |

All four compiler documents name the font `probe-font` (`fFamily` "NotoSerif") with no embedded
data, and every layer name in them is unique. They were compiled from the foundation's
templates at commit `23aeed5` with every picture slot filled.

## Deliverables

1. Sources and the build script committed in the fork, on a branch, with the commit hash.
2. The `wmotion-render` executable for Linux x86_64 with its SHA-256.
3. `HOST_TOOL_NOTES.md` in the fork: the five decisions, Skia commit, toolchain, exact commands,
   `args.gn`, the executable's size and `ldd` output, the unicode backend, and every deviation
   from this contract with its reason.
4. `SUPPORTED_FEATURES.md` and the same content as `supported-features.json`: what Skottie at
   this commit renders, read from its sources with the file each entry comes from. At least:
   layer types, shape items, fill and stroke kinds including gradients, mask modes, track matte
   modes, blend modes, layer effects by match name, layer styles, text features (animators,
   range selectors, box text, resize modes, per-character 3D), time remapping, precompositions,
   slots, markers, and whether expressions are evaluated. For each unsupported or partly
   supported item, say whether Skottie logs it or drops it silently. Suggested JSON shape:
   `{ "category": "effect", "name": "Gaussian Blur", "key": "ADBE Gaussian Blur 2",
   "support": "full|partial|none", "logged": true, "source": "modules/skottie/src/effects/…",
   "note": "…" }`. This list is what an agent writing Lottie by hand will be told to stay
   inside.
5. A test script in the fork that runs the acceptance checks below and prints one pass or fail
   line per check, together with the small fixture documents it needs.
6. The outputs of the sample jobs (`report.json`, sheets, `measure.json`) for the four compiler
   documents, so the consumer can see real results before installing anything.

## Acceptance Checks

"The sample" is `skottie-native-runtime-sample.json`; "the compiler documents" are the four
under `samples/`. Checks that need other content use fixtures the producer writes and
commits.

| # | Check | Pass when |
|---|---|---|
| 1 | Version | `version` prints contract 1, milestone 151, the fork commit and the unicode backend |
| 2 | Headless | Every check below passes with `DISPLAY` unset and no GPU device visible |
| 3 | Load only | On the sample, `frames: {"times": []}` exits 0, writes a report with document facts (1080, 1920, 30, 3.0 s, 90 frames) and no image files |
| 4 | Fonts | With a font that covers Vietnamese registered as `brand-regular`, the sample's title is drawn; `measure` for the same string reports 0 missing glyphs and bounds inside the 960x220 box |
| 5 | No system fonts | With no font in the job, creation succeeds, the shapes render, the title area is empty, the report lists `brand-regular` as `missing`, and the log has a `tool` entry for it |
| 6 | Images | With `img_product` in the job the product area shows it at 2.0 s, upright and not mirrored (corner marks in place); without it the report lists the asset as `missing` and the shapes still render |
| 7 | Time | Frames at 0.0 s, 0.3 s and 2.0 s show what the keyframes say (card and product hidden at 0, card arriving at 0.3, everything settled at 2.0), matching check 13 of the Android contract |
| 8 | Determinism | Two runs of the same job give byte-identical PNG files and reports that differ only in `timings`; the same holds between one and several worker threads if threads exist |
| 9 | Scale | `scale: 0.25` writes 270x480 frames showing the whole composition, not a crop |
| 10 | Contact sheet | 12 frames at 4 columns give one sheet within `maxEdge` with readable labels in the documented form; a request too large for one sheet continues on `sheet-02.png` |
| 11 | Frame numbers | On a fixture that stands still for a known span and loops exactly, an `all` request reports `prev.changedFraction` of 0 inside the still span and above 0 elsewhere, and `loop.changedFraction` near 0; on a fixture that does not loop, `loop` is clearly above 0 |
| 12 | Coverage and bounds | On a transparent fixture with one rectangle of known position and size, `coverage` and `bounds` match it within one output pixel |
| 13 | Compiler documents | All four load with `ok: true`, no `skottie` log entries, every font and image `registered`, and frame counts 90, 270, 409 and 540; `layers` lists every layer name of the JSON |
| 14 | Mattes | In `wmotion-product-launch.json` the picture is confined to its clip: no picture pixel appears outside the `product#clip` rectangle at any sampled frame |
| 15 | Numbers only | `job-film-fashion-numbers.json` writes a report with 540 frame entries and no image files |
| 16 | Unsupported content | On fixtures using an expression and an effect Skottie does not implement, loading succeeds and each case either appears in `log` or is listed as silent in `SUPPORTED_FEATURES.md` |
| 17 | Bad input | A truncated JSON file, an empty file, JSON that is not a Lottie document, a job with an unknown field, a job naming a missing font file, and an unwritable output directory give exit codes 1 or 2 as specified, with no crash |
| 18 | Measure agrees with render | For a transparent text-only fixture, the bounds from `measure` contain the `bounds` reported by `render` for the same text and box, within one pixel; `job-measure.json` gives `ok: false` only for the item with the unknown font |
| 19 | Packaging | `ldd` lists only C/C++ runtime libraries; the executable runs on a clean container image of the recorded distribution |
| 20 | Android untouched | The Android targets still build from the same branch and their exported symbol list is unchanged |

Agreement with the device is checked by the owner after delivery, not by the producer: the
sample document rendered by this tool and by the Android library at the same time and size
should match within normal filtering tolerance. Report anything known to differ between the CPU
and GL backends that could exceed that (for example blur or text edge treatment).

Speed is not a requirement. As a guide, loading a compiler document and writing 12 frames at
`scale: 0.25` with one sheet should take a second or two, and the numbers-only run over the
540-frame film well under a minute; report what they take.

## Handing The Result Back

Send the foundation side:

- the fork branch and commit, the executable's location and SHA-256;
- `HOST_TOOL_NOTES.md`, `SUPPORTED_FEATURES.md` and `supported-features.json`;
- the outputs of the sample jobs (deliverable 6);
- the pass/fail lines of the test script, with the machine it ran on;
- a short list of anything in this contract that turned out wrong, unclear or expensive, and
  anything Skottie does that an author should know and this document does not say.

The foundation side then records where the executable lives, adds a thin caller that renders
every motion template and every hand-written Lottie piece with hard inputs (long names,
many-digit prices, portrait and landscape pictures) into contact sheets and reports, and turns
the report's numbers into automatic checks. `SUPPORTED_FEATURES.md` becomes the vocabulary limit
for hand-written Lottie. Contract changes after delivery go through this document with a
version bump.

## Left For Later

Not part of v1. Do not build them, but do not choose a structure that rules them out.

- Per-layer numbers (bounds of one layer's pixels, whether a layer drew anything).
- Slot values and in-place layer edits supplied by the job, mirroring `nSetLayerText` and its
  siblings.
- A sequence of pictures per image asset, to stand in for a video clip.
- Comparing two images or a frame against a stored reference.
- A GPU backend, a Windows build, animated output (WebP or MP4) for a person to watch.
- A long-running mode that keeps an animation loaded between requests.
