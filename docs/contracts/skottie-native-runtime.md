# Skottie Native Runtime Contract (v1)

This is a self-contained work order for building the next native Skottie library used by the
motion probe. It is written to be handed to an engineer or agent working in the native fork. The
foundation repository consumes the result; it does not build native code.

## Authority and Scope

- Status: implemented in the fork at `a46b40d2b3` and bundled in `:wskottie` on 2026-11-13.
  Packaging requirements are met. Acceptance checks 1–15 have not been run and the device test
  project (deliverable 5) does not exist. Deviations are listed in the fork's
  `skottie_player/wmotion/BUILD_NOTES.md`.
- Contract owner: main developer / repository owner.
- Producer: the native fork `skia_skottie_android` (`github.com/nmduong99/skia_skottie_android`),
  currently HEAD `26ae5b827f`, Skia milestone 151.
- Consumer: `:wskottie` in this repository, and through it `:wmotion-demo`.
- In scope: a new JNI surface in `libskottie_android.so`, its behavior, build and packaging rules,
  deliverables and acceptance checks.
- Out of scope: Kotlin wrappers and renderer changes in this repository, export, audio, any change
  to Skottie's own animation semantics, and upgrading the Skia base.

Read with: `docs/features/motion-probe/STATE.md` (why this exists and what was measured) and
`docs/modules/wskottie.md` (how the current library is used).

## Why a New Surface

The current library exposes eight functions in `com.dw.skottie.gl.SkottieNative`: create/delete
engine, cache limit, create animation from JSON bytes (two variants), delete animation, duration,
and draw at a normalized progress into a caller FBO. That is enough to play a document. It is not
enough to edit one:

1. Every edit must rebuild the whole animation from JSON. A rebuild is workable for discrete edits
   but far too slow for dragging or sliders, and its cost grows with layer count.
2. Images and fonts can only arrive as base64 `data:` URIs inside the JSON. A 247 KB font makes
   every revision about 326 KB, and images are decoded again by Skia on the GL thread at each
   rebuild, with no downsampling control.
3. Each frame is rendered to an internal surface and then copied to the caller's FBO, always at
   the composition's full size.
4. Time is passed as a 0..1 progress value rather than a time.
5. Layout cannot measure text before rendering.

All Skia/Skottie APIs needed already exist at milestone 151 (`PropertyObserver`, `SlotManager`,
`ResourceProvider::loadTypeface`, `ImageAsset::getFrameData`, `SkImages::BorrowTextureFrom`,
`Animation::seekFrameTime`, `skottie::Shaper`). **Do not fetch or merge upstream for this work.**

## Hard Rules

- Keep the library name `libskottie_android.so` and keep all eight existing
  `Java_com_dw_skottie_gl_SkottieNative_*` functions working unchanged. Existing consumers must not
  notice the new build.
- Add the new functions under a new JNI class, `com.dw.skottie.gl.SkottieRuntimeNative`, exactly as
  declared below. Do not rename, reorder parameters, or change types; if something cannot be
  implemented as written, stop and report instead of improvising.
- Put new native code in new files under `skottie_player/SkottiePlayer/`. Do not modify upstream
  Skia files other than the `skottie_android` target's source list in root `BUILD.gn`.
- No global mutable state except the JNI class cache and codec registration. Several engines and
  animations must be able to coexist.
- Never create an EGL context or surface, never call `eglMakeCurrent` or swap buffers.
- No function may throw a Java exception for an ordinary failure; return the documented failure
  value and record a message retrievable through `nTakeLog`.

## Kotlin Declaration (authoritative)

Deliver this file verbatim as `SkottieRuntimeNative.kt`. Handles are opaque native pointers; `0`
means invalid.

```kotlin
package com.dw.skottie.gl

import android.graphics.Bitmap
import java.nio.ByteBuffer

object SkottieRuntimeNative {
    init { System.loadLibrary("skottie_android") }

    /** Contract version implemented by the loaded library. This document is version 1. */
    external fun nGetRuntimeVersion(): Int

    // ---- Engine: one Ganesh context bound to the GL context current on the calling thread ----
    external fun nCreateEngine(): Long
    /** Releases GPU resources. The owning GL context must be current. */
    external fun nDeleteEngine(engine: Long)
    /** For a lost or destroyed GL context: frees native memory without issuing any GL call. */
    external fun nAbandonEngine(engine: Long)
    external fun nSetResourceCacheLimit(engine: Long, bytes: Long)

    // ---- Resources: fonts and images shared by any number of animations ----
    external fun nCreateResources(): Long
    external fun nDeleteResources(resources: Long)
    /** Registers a font under a Lottie `fName`. [data] is a direct buffer holding a TTF/OTF file. */
    external fun nSetFont(resources: Long, fontName: String, data: ByteBuffer): Boolean
    /** Registers or replaces an image asset by Lottie asset id; pixels are copied. */
    external fun nSetImageBitmap(resources: Long, assetId: String, bitmap: Bitmap): Boolean
    /**
     * Registers or replaces an image asset backed by a caller-owned GL_TEXTURE_2D (RGBA8).
     * The texture is borrowed, never deleted by native code. Call again whenever its contents or
     * identity change. GL thread only.
     */
    external fun nSetImageTexture(
        resources: Long, engine: Long, assetId: String,
        textureId: Int, width: Int, height: Int,
        originTopLeft: Boolean, premultiplied: Boolean,
    ): Boolean
    external fun nRemoveImage(resources: Long, assetId: String)

    // ---- Animation ----
    /** [resources] may be 0. Returns 0 on failure; details through [nTakeLog] with handle 0. */
    external fun nCreateAnimation(engine: Long, resources: Long, json: ByteArray): Long
    external fun nDeleteAnimation(animation: Long)
    /** Fills [out] with: width, height, frame rate, in-point seconds, duration seconds. */
    external fun nGetInfo(animation: Long, out: FloatArray): Boolean
    /**
     * Seeks to [timeSeconds] from the in-point and renders, scaled to fill the target, into
     * [targetFbo]. [stencilBits] is the stencil depth actually attached to that FBO (0 if none).
     * Returns false when nothing was drawn.
     */
    external fun nDraw(
        animation: Long, targetFbo: Int, targetWidth: Int, targetHeight: Int,
        stencilBits: Int, timeSeconds: Double, clearColorArgb: Int,
    ): Boolean

    // ---- In-place edits, addressed by Lottie layer name ("nm") ----
    /** [values]: anchorX, anchorY, positionX, positionY, scaleX, scaleY (1 = 100%), rotationDeg. */
    external fun nSetLayerTransform(animation: Long, layerName: String, values: FloatArray): Boolean
    /** [opacity] in 0..1. */
    external fun nSetLayerOpacity(animation: Long, layerName: String, opacity: Float): Boolean
    /** Fill color of the first fill inside a shape layer. */
    external fun nSetLayerFillColor(animation: Long, layerName: String, argb: Int): Boolean
    /** Pass null [text] or NaN [fontSize] to keep the current value; [fillArgb] 0 keeps the fill. */
    external fun nSetLayerText(
        animation: Long, layerName: String, text: String?, fontSize: Float, fillArgb: Int,
    ): Boolean
    /** Names of layers that accept edits, one per line, each prefixed `T:` transform, `O:` opacity,
     *  `C:` fill color or `X:` text, followed by the layer name. */
    external fun nListEditableLayers(animation: Long): String

    // ---- Text measurement with the same shaper the renderer uses ----
    /**
     * Shapes [text] as a paragraph in a [boxWidth] x [boxHeight] box. [align]: 0 start, 1 end,
     * 2 center. [resize]: 0 none, 2 downscale to fit (Skottie values). Fills [out] with:
     * left, top, right, bottom of the visual bounds relative to the box's top-left, applied scale,
     * line count, missing glyph count.
     */
    external fun nMeasureText(
        resources: Long, fontName: String, text: String,
        fontSize: Float, lineHeight: Float, boxWidth: Float, boxHeight: Float,
        align: Int, resize: Int, out: FloatArray,
    ): Boolean

    /** Returns and clears accumulated messages for [handle] (animation, or 0 for global). */
    external fun nTakeLog(handle: Long): String
}
```

## Behavior

### Engine

- `nCreateEngine` wraps the GL context current on the calling thread, as the existing function
  does. Keep `fDisableDistanceFieldPaths = true` unless a measured reason says otherwise.
- `nDeleteEngine` releases resources with GL calls. `nAbandonEngine` must call
  `GrDirectContext::abandonContext()` and free memory without touching GL; it exists because the
  current "release and abandon" path issues GL deletes that may hit a different, newer context.
- An engine may serve any number of animations. Animations must be deleted before their engine;
  deleting an engine with live animations is a caller error that must not crash later calls into
  `nDeleteAnimation` (make them no-ops for that engine or keep the context alive until the last
  animation goes).

### Resources

- A resources object is a `skresources::ResourceProvider`. Lookup order for an image asset is: an
  image registered for the asset id, then a `data:` URI in the JSON (existing behavior), then none.
  For a font: a typeface registered for the `fName`, then a `data:font/` URI, then none.
- Registered typefaces are parsed once and reused by every animation built afterwards. Use the
  FreeType-backed custom empty font manager, as today.
- A registered image asset is live. Its `ImageAsset` must report `isMultiFrame() == true` and
  return the currently registered image from `getFrameData`, so that calling `nSetImageBitmap` or
  `nSetImageTexture` for an id an existing animation already uses changes what that animation
  draws at its next `nDraw`, with no rebuild. Scaling to the asset's declared size is Skottie's
  normal `SizeFit::kCenter`; request linear sampling.
- `nSetImageBitmap` accepts `ARGB_8888` bitmaps (premultiplied, as Android stores them), copies the
  pixels and may be called from any thread. The foundation side is responsible for decoding at a
  sensible size; do not rescale inside native code.
- `nSetImageTexture` wraps the texture with `SkImages::BorrowTextureFrom` on the given engine.
  Because the same texture id may carry new pixels each frame (this is how video will arrive
  later), every call must produce a fresh image object so Skottie sees a change. After
  `nRemoveImage` or a replacement, native code must hold no reference to the old texture once the
  next `nDraw` returns.
- Registration calls and `nCreateAnimation`/`nDraw` for animations using the same resources are
  serialized by the caller; do not add locking beyond what is needed to avoid crashes.
- Resources must outlive every animation created with them.

### Animation

- `nCreateAnimation` copies the JSON, builds with the resources provider (or the existing default
  data-URI provider when `resources` is 0), the HarfBuzz shaping factory, a `PropertyObserver`
  that records handles (below), and a logger that feeds `nTakeLog`.
- `nDraw`:
  - calls `resetContext()` first, because the caller's GL state is unknown;
  - seeks with `seekFrameTime(timeSeconds)`; values outside the animation are clamped by Skottie;
  - renders with a destination rectangle of `targetWidth` x `targetHeight`, so a target smaller
    than the composition yields a correctly scaled preview;
  - when `stencilBits >= 8`, renders directly into the wrapped target FBO with top-left origin;
    otherwise uses the existing internal-surface-then-blit path, sized to the target. The direct
    path exists to remove one full-canvas pass per frame; it must produce the same pixels as the
    indirect path within normal filtering tolerance;
  - clears the target to `clearColorArgb` (premultiply it) before drawing;
  - ends with `flushAndSubmit()`. The GL state it leaves behind is unspecified; the caller restores
    its own state.
- Wide-gamut targets are not part of v1: assume RGBA8.

### In-place edits

- During build, a `PropertyObserver` records, for each layer scope (`NodeType::LAYER`, tracked
  with enter/leave callbacks), the layer's own transform and opacity handles, the first fill color
  handle found inside a shape layer, and the text handle of a text layer. Only handles belonging
  to the layer itself count for transform and opacity, not those of shape groups nested inside it.
- Layer names are unique in documents produced by the foundation compiler. If a name occurs more
  than once, the setters act on the first and `nTakeLog` reports the duplicate once.
- Setters return false for an unknown layer or a property the layer does not have.
- A setter changes the value Skottie will draw at the next `nDraw`; it must trigger whatever
  invalidation Skottie needs. No rebuild, no JSON reparse.
- A property that is keyframed in the JSON is overwritten by its animator on the next seek. That
  is expected and is the caller's concern; do not try to remove animators.
- `nSetLayerTransform` units match the Lottie document: pixels, scale factor where 1 means 100%,
  degrees clockwise.
- Slots (`SlotManager`) are not required in v1. If they turn out to be simpler for some property
  than a handle, report that rather than changing the declared functions.

### Text measurement

- `nMeasureText` shapes with `skottie::Shaper` using the registered typeface and the same
  line-breaking, alignment, vertical alignment (`kVisualCenter`) and resize policy the renderer
  uses for the foundation's text layers, so its bounds agree with drawn text. It needs no engine
  and no GL context and may run on any thread.
- It returns false when the font is not registered.

### Threading

| Call group | Thread |
|---|---|
| Engine functions, `nSetImageTexture`, `nCreateAnimation`, `nDeleteAnimation`, `nDraw`, edit setters | The GL thread, with the engine's context current |
| `nCreateResources`, `nDeleteResources`, `nSetFont`, `nSetImageBitmap`, `nRemoveImage` | Any single thread at a time, never concurrently with building or drawing an animation that uses the same resources |
| `nMeasureText`, `nGetInfo`, `nGetRuntimeVersion`, `nTakeLog` | Any thread |

## Build and Packaging Requirements

- Base: the fork's current Skia milestone 151 checkout. Record the exact commit.
- ABIs: `arm64-v8a` and `armeabi-v7a` are required. `x86_64` is welcome for emulators.
- NDK r28 or newer. Every `LOAD` segment must be 16 KB aligned (`readelf -lW` shows `0x4000`) and
  the RELRO segment must end on a 16 KB boundary.
- Release configuration: `is_official_build=true` (or the equivalent set of flags), no debug
  logging in release, symbols stripped from the shipped `.so`, an unstripped copy kept for
  symbolization.
- Export only JNI entry points: build with hidden visibility and a linker version script (or
  equivalent) so `nm -D --defined-only` lists the `Java_*` functions and nothing from Skia.
- Disable what this library does not use (Vulkan, Dawn, PDF, XPS, SVG, tools-only code). Keep GL
  Ganesh, Skottie, skshaper with HarfBuzz, skunicode, PNG/JPEG/GIF/WebP decoders. Report anything
  you had to keep that looks removable.
- Size: report stripped and gzip sizes per ABI. The current arm64 library is 19.0 MB stripped and
  7.3 MB gzipped; the new one must not be larger and should be clearly smaller.
- Reproducibility: commit to the fork the `args.gn` for each ABI and one script that syncs
  dependencies, generates and builds all ABIs, strips, and copies the outputs. A fresh clone plus
  that script must reproduce the libraries.
- The debugging edits currently in `modules/skresources/src/SkResources.cpp` (extra logging, a
  lower decode cap with nearest sampling) are outside this contract. Leave them as they are and
  mention them in the notes; do not add more.

## Deliverables

1. Native sources and build script committed in the fork, on a branch, with the commit hash.
2. `libskottie_android.so` for each required ABI, stripped, plus unstripped copies.
3. `SkottieRuntimeNative.kt`, identical to the declaration above.
4. `BUILD_NOTES.md` in the fork: Skia commit, NDK version, exact commands, `args.gn` contents,
   per-ABI sizes, `readelf` alignment output, the exported symbol list, and any deviation from this
   contract with its reason.
5. A device test in the fork's Android project that runs the acceptance checks below and prints a
   pass/fail line per check, with the device model and API level it was run on.

## Acceptance Checks

Use `docs/contracts/samples/skottie-native-runtime-sample.json` from the foundation repository. It
is a 1080x1920, 30 fps, 3 second document with layers named `background`, `card`, `product`
(image asset `img_product`, no embedded data), `badge` and `title` (text, font `brand-regular`, no
embedded data). Render into an RGBA8 FBO and read pixels back.

| # | Check | Pass when |
|---|---|---|
| 1 | Legacy surface | The eight `SkottieNative` functions still play a data-URI document as before |
| 2 | Version | `nGetRuntimeVersion()` returns 1 |
| 3 | Fonts | After `nSetFont("brand-regular", <a font with Vietnamese coverage>)`, the title renders; `nMeasureText` for the same string reports 0 missing glyphs and bounds inside the 960x220 box |
| 4 | Missing resources | With no font or image registered, creation still succeeds, the shapes render, and `nTakeLog` names what was missing |
| 5 | Bitmap image | After `nSetImageBitmap("img_product", …)` the product area shows the bitmap at t = 2 s |
| 6 | Live image | Replacing that bitmap with a different solid color changes the next `nDraw`, same animation handle |
| 7 | Texture image | `nSetImageTexture` with a caller texture shows its content; updating the texture's pixels and calling it again shows the update |
| 8 | Transform edit | `nSetLayerTransform("badge", …)` moves the badge on the next `nDraw` with no rebuild; the call plus draw costs about one normal frame |
| 9 | Color, opacity, text edits | `nSetLayerFillColor("badge", …)`, `nSetLayerOpacity("card", 0.5f)` and `nSetLayerText("title", "Áo thun cổ tròn", NaN, 0)` each change the next frame |
| 10 | Unknown layer | Every setter returns false for `"nope"` and nothing crashes |
| 11 | Scaled target | `nDraw` into a 540x960 FBO shows the whole composition scaled, not a crop |
| 12 | Direct path | With an 8-bit stencil attachment and `stencilBits = 8`, output matches the `stencilBits = 0` output within a small per-channel tolerance, including the rounded card and the circle edge |
| 13 | Time | `nDraw` at 0.0 s, 0.3 s and 2.0 s gives the frames expected from the keyframes (card and product hidden at 0, card arriving at 0.3, everything settled at 2.0); drawing the same time twice gives identical pixels |
| 14 | Engine reuse | Creating and deleting 50 animations on one engine, drawing each once, neither leaks GL objects nor grows native memory without bound |
| 15 | Abandon | After `nAbandonEngine`, no GL call is issued (verify by calling it with no context current) and later deletes of its animations do not crash |
| 16 | Packaging | Alignment, exported symbols and sizes meet the build requirements |

## What Happens After Delivery

The foundation side replaces the bundled libraries in `:wskottie`, adds a typed Kotlin wrapper and
a renderer that uses one engine, one resources object, time-based drawing and in-place edits, then
measures rebuild-free edits and preview-sized rendering on SM-A115F and SM-S908E. Contract changes
after delivery go through this document with a version bump.
