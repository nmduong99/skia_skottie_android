# H35A runtime hooks for Foundation

Foundation handoff `8477b7f2b8ca6de0f033648c3a2313b002bece62`, ADR-067. Fork base
`8ff5c75ee7e30aaf07d55cb29a6381c75ed3f41e`, upstream m160
`90f942bba5b7b919aedfa3ea05dcfe9c571325b1`. Foundation owns the Kotlin object. The fork
deleted its duplicate Kotlin file and ships the native implementation. The seven declarations
below extend the existing runtime v1 object. Consumers can gate them by release lock.

## Kotlin declarations

```kotlin
package com.dw.skottie.gl

object SkottieRuntimeNative {
    external fun nListSlots(animation: Long): String
    external fun nListMarkers(animation: Long): String
    external fun nSetSlotColor(animation: Long, slotId: String, argb: Int): Boolean
    external fun nSetSlotScalar(animation: Long, slotId: String, value: Float): Boolean
    external fun nSetSlotVec2(animation: Long, slotId: String, x: Float, y: Float): Boolean
    external fun nSetSlotImage(animation: Long, slotId: String, assetId: String): Boolean
    external fun nSetSlotText(
        animation: Long, slotId: String, text: String?, fontName: String?, fontSize: Float,
        box: FloatArray?, horizontalAlign: Int, verticalAlign: Int,
    ): Boolean
}
```

## Calling conventions

Use the owning GL thread and serialize all seven calls with build, resource updates, draw and
deletion. A successful setter updates the existing animation for its next draw. Each setter
returns false for handle zero, an unknown ID, the wrong slot type or invalid input. A deleted
handle is invalid. Edits to a static property survive seeks. For a keyframed property the
animator can write its authored value again on seek. Use static slots for persistent overrides.

| Call | Wire format and units |
|---|---|
| List slots | UTF-8 JSON carried as a Java String, e.g. `[{"type":"color","id":"ink"}]`. Sorted by type, then ID in UTF-8 byte order. Lists tracked bindings from the actual scene. A shared ID appears once per tracked type. Unused entries in the top-level slots dictionary do not appear. |
| List markers | JSON, e.g. `[{"name":"intro","startSeconds":0.5,"durationSeconds":0.25}]`. Document order, duplicate names and zero durations preserved. Start is seconds on the draw timeline relative to the composition in-point: approximately `(tm-ip)/fr`. Duration is approximately `dr/fr`. m160 supplies normalized float endpoints, so these conversions carry their rounding. Starts may lie outside the composition. Malformed markers and non-finite callbacks (including zero-length compositions) are omitted. Both list calls return `[]` for a zero handle or an empty result. |
| Set color | Unpremultiplied Android ARGB, including alpha zero. |
| Set scalar / vec2 | Finite values in the authored property's native units, e.g. opacity in percent and position in layer pixels. |
| Set image | First register a bitmap or texture using the existing resource calls. Pass that registration's asset ID in the animation's own resources. The slot stays bound to the live registration across subsequent replacements and removal. Missing/empty registrations fail. |
| Set text | Null text/font/box, NaN size and alignment −1 each preserve that field. An empty string clears the text. Font is an existing registered fName. Size is finite and positive. Box has exactly four finite floats [left, top, width, height] in local pixels with nonnegative extent. Horizontal 0/1/2 means left/right/center. Vertical 0–7 means top, top-baseline, hybrid-top, hybrid-center, hybrid-bottom, visual-top, visual-center, visual-bottom. CRLF and LF normalize to CR. Invalid edits leave the value intact. |

The text setter reads the current text document, applies the requested fields and broadcasts
that document to all text bindings for the ID, as m160's SlotManager specifies. Use separate
IDs for text layers with different styles. Font fallback, tracking, fill/stroke, line height,
line-break and resize policies come from the current text document. Author paragraph text for
wrapping. Changing the box edits its geometry.

## m160 hook inventory and decisions

This table describes the modern runtime and CPU tool at the fork base and the H35A decision.
The entry points are defined in [Skottie.h](../../../modules/skottie/include/Skottie.h),
[SkottieProperty.h](../../../modules/skottie/include/SkottieProperty.h),
[SlotManager.h](../../../modules/skottie/include/SlotManager.h),
[ExternalLayer.h](../../../modules/skottie/include/ExternalLayer.h),
[TextShaper.h](../../../modules/skottie/include/TextShaper.h) and
[SkResources.h](../../../modules/skresources/include/SkResources.h).

| Hook | Purpose and previous exposure | Decision |
|---|---|---|
| Builder flags | Defer static image loading to seek, or prefer embedded glyph outlines. Both defaults were off. | Keep defaults. Either switch changes asset timing or text fidelity across the paired renderers. |
| Builder factories | Construct from bytes, a stream or a file. The Android caller passes bytes and the host reads an authorized job path. | Already bridged by build from bytes. Stream/file entry points add no editing capability. |
| ResourceProvider, ImageAsset | Resolve external images and provide per-time frame data with size-fit, matrix and sampling. Registered bitmaps, borrowed textures, data URIs and live frame replacement were available. | Already bridged. Image slots now reuse the same live registry. |
| ResourceProvider generic load and audio | Generic bytes can supply nested external animations. ExternalTrackAsset receives seek time for audio. The runtime supplied neither. | Defer. Precomp substitution and audio playback/synchronization require explicit content and lifecycle owners. |
| ResourceProvider fonts and setFontManager | Registered font bytes and embedded font data use custom-empty FreeType. The separate builder fallback manager is unset. Legacy raw font loading is superseded by typeface loading. | Already bridged by nSetFont. Keep deterministic registered/embedded lookup. An arbitrary system font manager would break parity. |
| setTextShapingFactory and Shaper | HarfBuzz/ICU shape text. Shared measurement returns bounds, scale, lines and missing glyphs through nMeasureText and host measure. | Already integrated. Keep shaping fixed across targets. |
| setLogger | Build-time warnings/errors reach nTakeLog and structured host logs. | Already bridged. With the marker observer installed, Android also receives upstream diagnostics on malformed marker records. |
| setPropertyObserver | Enter/leave composition, layer, effect and other nodes. Lazy handles expose transform, opacity, first fill color and text by layer name. | Already bridged by the four layer setters and nListEditableLayers. Keep the existing layer addressing and duplicate-name behavior. |
| GlyphDecorator | A TextPropertyValue can draw per-glyph decorations on a native canvas with bounds, cluster, transform and advance. | Defer. Requires a render-time canvas callback, a lifetime contract and a host implementation. |
| getSlotManager, SlotInfo and typed setters/getters | Static defaults worked at load. Color, scalar, vec2, image and text can be tracked by sid and edited together after construction. The builder previously discarded its manager. | Bridge the five setters and the ID/type list. Read the current text value to preserve fields. General value inspection is deferred: no consumer readback contract, especially for native typefaces/images. Other property types support load-time substitution only. |
| setMarkerObserver | Build-time composition callbacks provide a name and two normalized endpoints. Previously discarded. | Bridge the ordered metadata list in seconds. Layer marker callbacks are absent in m160. |
| setExpressionManager | Supplies number, string and numeric-array evaluators for AE expressions. Unset at base. | Defer. AE-compatible evaluation needs an embedded JavaScript engine and expression environment. |
| setPrecompInterceptor and ExternalLayer | Replace a named precomp with caller-controlled drawing inside the composition. Unset at base. | Defer pending a rendering and ownership contract. See evaluation below. |
| getStats and getLayerInfo | Builder-only timing/size/animator counts and per-layer name/size/in/out metadata. Existing host timings and layer reports use host instrumentation. | Defer raw introspection. Neither hook mutates a composition and no consuming API requires the extra fields. |
| Animation metadata, seek and render | Size, frame rate, in/out, duration, document version, normalized/frame/seconds seek and canvas draw. Existing runtime uses nGetInfo and nDraw in seconds. | Already bridged for playback and host sampling. Document version and raw frame seek remain available to native code. |
| RenderFlags and seek invalidation | Skip top-level isolation, disable clipping, optionally collect dirty bounds. The modern runtime redraws into a cleared target. Legacy GL can skip unchanged frames. | Defer public toggles/dirty rectangles. Composition, clearing and target ownership currently require full-frame semantics. |

## ExternalLayer evaluation

At build time m160 passes the precomp reference ID, layer name and declared size to
onLoadPrecomp. Returning a layer substitutes a scene node at that location. Returning null
continues normal precomp construction. At draw time the node receives the current SkCanvas and
mapped layer time in seconds, including the precomp start/stretch or time remap. A native
renderer could draw video, another animation or custom vector content between authored layers
with their transform and compositing context. [PrecompLayer.cpp](../../../modules/skottie/src/layers/PrecompLayer.cpp)

A bridge would need stable registration by precomp, an owner for callback references, a policy
for missing or late frames, teardown on animation deletion and GL-context loss, and equivalent
CPU rendering for host tests. The canvas is borrowed for one synchronous draw. Crossing JNI per
frame, uploading/copying pixels or isolating pending effects on an intermediate surface can add
cost. These costs are inferred from the callback path and have not been benchmarked. H35A ships
live image slots for registered images and textures. External drawing remains a separate design.

## H40 inventory update

The historical decisions above describe H35A. H40 exposes complete text values, typed slot readback, layer skew/axis, character fallback, glyph decorators, ascent-aware measurement and CPU job edits/marker reports. The additive descriptors and limits are in the [H40 contract](H40-runtime-api.md).
