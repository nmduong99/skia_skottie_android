# Build unit: native Android runtime

Owner: native fork maintainer. Consumers: external foundation `:wskottie`, legacy GL JNI consumers.
Verified in the working tree on branch `host-render-tool`, 2026-11-17, with a Linux build of all
three ABIs before and after the shared-core extraction.

## Build and files

- GN root `//skottie_player/wmotion`; target `:libskottie_android`.
- `skottie_player/wmotion/BUILD.gn`, `build.py`, `args/*.gn`, `exports.map`, `BUILD_NOTES.md` own
  native packaging. [Build guide](../BUILD_TOOLING.md) owns commands and prerequisites.
- `SkottiePlayer/SkottieRuntime.cpp`: engine, resource registration, animation and draw JNI.
- `SkottiePlayer/SkottieRuntimeEdits.cpp`: layer edits, `nMeasureText`, `nTakeLog` JNI.
- `SkottiePlayer/SkottieRuntimeJni.cpp`, `SkottieRuntimeInternal.h`: Java string conversion, the
  flat-text log sink behind `nTakeLog`, engine/animation records. 22 baseline runtime JNI methods.
- `wmotion_core/`: lookup, observer, measurement and builder code shared with the host tool.
- `SkottiePlayer/glSkottie.cpp` plus resource provider/json11: eight legacy GL JNI methods.
- `SkottiePlayer/SkottieRuntimeHooks.cpp`: seven additive slot/marker methods. Foundation owns
  Kotlin declarations. [H35A signatures, semantics and inventory](../contracts/H35A-runtime-hooks.md).

## Public boundary

Authority: [native contract](../contracts/skottie-native-runtime.md) and its documented producer
deviations at the selected commit. Read [snapshot reconciliation](../contracts/README.md).

| Surface | Contract |
|---|---|
| State | Opaque engine/resources/animation handles; info and editable layer properties |
| Actions | Create/delete/abandon, register resources, build/seek/draw, edit, measure, take logs |
| Results | Contract return values, info/measure arrays, layer names and accumulated logs |
| Configuration | Caller FBO, dimensions/stencil/time/clear color; registered font/image identity |
| Lifecycle | Caller owns GL context; resources outlive animations; delete/abandon are distinct |
| Failures | 0/false and `nTakeLog`; ordinary errors do not throw Java exceptions |

`nDraw` leaves vertex array object 0 bound and every vertex attribute divisor at 0 on return
(contexts with those features), because Ganesh's instanced draws otherwise blank a caller's next
ES 2 style draw. It restores nothing else. Requested by the foundation's hand-off H1; details in
`wmotion/BUILD_NOTES.md` item 14. Not verified on a device.

Resource mutations are serialized by the caller with construction/drawing. Image slots are live;
borrowed textures remain caller-owned. Typeface lookup is registered `fName`, data URI, then none.
H40 keeps that primary lookup and supplies Android system fonts for missing glyphs. The five new calls and opt-out are in the [H40 contract](../contracts/H40-runtime-api.md).

## Shared-core boundary

JNI-free implementations live in [`wmotion_core/`](wmotion-core.md); GL, JNI and Bitmap conversion
stay here. The core reports log events through an interface. `TextLogSink` is the Android side of
it and keeps what `nTakeLog` has always returned: one line per message, Skottie messages as
`error: ...`/`warning: ...` without the JSON fragment, formatted lines cut at 511 bytes, nothing
added once 64 KB are held. Do not change that presentation to suit the host.

## Text lines: audited behavior (2026-11-17)

Read from `modules/skottie/src/text/TextShaper.cpp` at m151, compared with upstream `main` on
2026-11-17 (same code in every part named here), and measured with the host tool.

- **`nMeasureText` line count was always 1; fixed in `cbad77aa3c`.** It shaped with flags 0.
  In that mode (`commitConsolidatedRun`) Skottie puts every glyph into one fragment with line
  index 0; line indices exist only with `Shaper::Flags::kFragmentGlyphs`. This is upstream's
  design since the max-lines change of 2022 ("kFragmentGlyphs is always enabled for cases where
  line index tracking is relevant"), not a Skottie bug. `wmotion_core/TextMeasure.cpp` now passes
  that flag. Measured over 160 cases (10 texts, 4 boxes, both resize modes, two alignments):
  bounds, scale and missing glyphs are identical with and without the flag, and the count
  becomes the real one (1 to 17). Owner approved this Android result change on 2026-11-17.
- **Only `\r` breaks a line.** `\n` is shaped as an ordinary character: it draws the font's
  missing-glyph box on the same line and Skottie logs "Missing 1 glyphs for ...". The
  foundation's compiler converts `\n` to `\r`. Since `cbad77aa3c`, `nSetLayerText` and
  `nMeasureText` convert `\n` and `\r\n` themselves (`wmotion::NormalizeLineBreaks`, owner
  approved 2026-11-17). Text inside a document is still taken as written.
- **Shrink-to-fit searches for height, not for a line count.** `kDownscaleToFit` first shapes at
  full size; if the wrapped text does not fit the box it searches (up to 16 steps) for the
  largest scale whose wrapped text fits. Wrapping is redone at every step, so shrunk text can
  use more lines than expected, and one unbreakable word wider than the box shrinks everything
  until that word fits. A trailing `\r` counts as an empty last line and moves the vertical
  centering. Without a resize policy, text simply overflows the box.
- None of this differs between Android and the host: both run the same shaper with HarfBuzz and
  ICU. It is how Skottie lays out box text, not a cost of the Android build.

## Evidence and gaps

Linux build 2026-11-17, NDK 28.2.13676358: three ABIs, 30 exported names, 16 KB alignment, before
and after the extraction; the name sets are identical and equal
`wskottie_render_tool/tests/android-exports.txt`, with unchanged `args.gn`. The same holds at
`cbad77aa3c`, which changes two results on purpose (line count, `\n` handling; see below and
`wmotion/BUILD_NOTES.md` items 11 and 12). Device checks 1–15 of the Android contract remain not run: the extraction
is verified by build, export set and source review, not by behavior on a device.

After any change here or in `wmotion_core`: rebuild, run host acceptance check 20, then owner
device comparison. No broad legacy rewrite belongs in host v1.
