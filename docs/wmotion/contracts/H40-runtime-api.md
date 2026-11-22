# H40 runtime and CPU job extensions

Foundation handoff `304deb0` extends the m160 H35A contract on 2026-11-22. Existing JNI
descriptors, entry points, render/measure commands, contract number 1 and handle ownership
continue to apply. Foundation owns the Kotlin source. Merge these five declarations into
`com.dw.skottie.gl.SkottieRuntimeNative`.

```kotlin
external fun nSetSlotTextValue(animation: Long, slotId: String, patchJson: String): Boolean
external fun nGetSlotValue(animation: Long, type: String, slotId: String): String?
external fun nSetLayerSkew(animation: Long, layer: String, degrees: Float, axisDegrees: Float): Boolean
external fun nSetSystemFontFallback(resources: Long, enabled: Boolean): Boolean
external fun nMeasureTextWithAscent(resources: Long, fontName: String, text: String,
    fontSize: Float, lineHeight: Float, boxWidth: Float, boxHeight: Float,
    align: Int, resize: Int, ascent: Float, out: FloatArray): Boolean
```

Calls are synchronous. The engine owner serializes edits, resource changes, measurement,
seek/draw and destruction. A text patch reads the current slot, validates the entire patch
and applies it to every target of the sid. Failure returns false. Omitted fields keep their
current values subject to the size/typeface rule below. Duplicate or unknown patch keys fail.
Skew edits both angles in degrees and preserves the other four transform properties.

## Value readback and text patches

A getter returns a UTF-8 JSON value in a JVM String. A wrong type, unknown id or zero animation
returns Kotlin null. Type strings match `nListSlots`. Color is a `"#AARRGGBB"` string, scalar
a number, vec2 a two-number array, image the bound registration or embedded asset id (JSON null
if unavailable), and text the object below. Reading reflects the live Skottie slot, including
edits through older calls. When a sid binds multiple properties, readback follows Skottie's
first target. Image readback identifies the binding even after its live pixels are cleared.

| Text key | Encoding and units |
|---|---|
| `text`, `fontFamily`, `locale` | UTF-8 strings. Text normalizes LF and CRLF to CR. Locale uses BCP 47. |
| `fontName` | Registered typeface name. Readback is JSON null for a typeface without a current registration, including an embedded font. A null round-trip preserves that face. |
| `fontSize`, `minFontSize`, `maxFontSize` | Composition pixels. Size is positive. Auto-size limits are nonnegative and ordered. |
| `maxLines` | Nonnegative integer, 0 means unlimited. |
| `lineHeight`, `lineShift`, `ascent`, `strokeWidth` | Composition pixels. Ascent is negative for an explicit first-line ascent, 0 for measured. |
| `tracking` | Extra letter spacing in 1/1000 em. |
| `box` | [x, y, width, height] in composition pixels, dimensions nonnegative. |
| `horizontalAlign` | 0 left, 1 right, 2 center. |
| `verticalAlign` | 0 top, 1 top baseline, 2/3/4 hybrid top/center/bottom, 5/6/7 visual top/center/bottom. These are H35A runtime values. |
| `resizePolicy`, `lineBreakPolicy` | Resize 0 none, 1 scale to fit, 2 downscale to fit. Break 0 paragraph wrap, 1 explicit CR. |
| `direction`, `capitalization` | Direction 0 LTR, 1 RTL. Capitalization 0 unchanged, 1 uppercase. |
| `fillColor`, `strokeColor`, `hasFill`, `hasStroke` | Independent ARGB strings and JSON booleans. Transparent black is a valid color. |
| `strokeJoin`, `paintOrder` | Join 0 miter, 1 round, 2 bevel. Order 0 fill then stroke, 1 stroke then fill. |
| `decorator` | One registry object below, or JSON null to remove it. |

A size change scales current ascent and line height by new size / previous positive size.
Changing to a different typeface resets ascent to 0. The write-only `ascentPercent` supplies
the new font entry's Bodymovin percentage, giving `-0.01 × percentage × final fontSize`.
An explicit pixel `ascent` or `lineHeight` takes precedence over automatic updates.
Specifying both ascent representations fails. Existing layer and slot setters use the same
size rule. Measurement accepts the final ascent in pixels and retains the seven output
floats, zero tracking and visual-center alignment. Legacy measurement defaults to ascent 0.

## Character fallback

The provider loads the template's registered or embedded face first. HarfBuzz's font-run
iterator consults the character fallback manager for missing code points. Android uses the
device's installed Android font configuration and FreeType, including supported color emoji.
Coverage and emoji sequences depend on the installed fonts and shaping. For an opt-out template,
set `nSetSystemFontFallback(resources, false)` **before creating its animation**. Resource
configuration applies to new animations and subsequent measurement. Existing animations retain
their selected manager. Host render and measure accept optional `fallback: true` in a `fonts[]`
entry. The shaper may reuse its current fallback run. On a lookup the first marked file in job
order with a glyph wins. Omit the flags for bundled-only rendering. Neither manager supplies
an undeclared primary by family name. The host never reads system font directories.

## Decorators and isolation

All four names require `color` in #AARRGGBB. Geometry uses composition pixels multiplied by
Skottie's current auto-size scale. Each animation supplies its own seek time in seconds from
the composition in-point. Repeated and out-of-order draws use that exact requested time.

| `name` | Parameters and drawing |
|---|---|
| `wordHighlight`, `lineHighlight` | Optional nonnegative `padding` and `radius`, default 0. Rounded boxes union transformed glyph ink on each visual baseline. Word mode also splits on blank glyphs. |
| `underline` | Positive `thickness`, optional `offset` (default 0, positive below baseline). Spans each line's glyph advances. |
| `progressUnderline` | Underline parameters plus finite `startSeconds` and `endSeconds` with end > start. Consumes line widths in order, left to right, from zero to full length, clamped at both ends. |

**Authoring a highlight.** Use a root composition text layer (`ty:5`) with a unique `nm`
and a unique `t.d.sid` binding in the document. Supply `ks.o` with a live percentage in
(0, 99], for example `"ks":{"o":{"a":0,"k":99}}`. Omit `ef`, `sy`, `masksProperties`,
`tt`, `td`, layer `w` and layer `h`. The text box in `t.d` is supported. Keep a background
image on a sibling layer below the text. The percentage also applies to the final text plus
highlight. For horizontal captions, consecutive glyph origins within 0.5 px of the same
baseline form one line. Independently transformed/path glyphs can split runs.

The guard checks the binding, the actual text handle and its live opacity after seek. On this
plain m160 layer the opacity flows through the transform and single-child text root.
`GlyphDecoratorNode::onRender` calls `setIsolation(..., true)`. The nonopaque context creates
a transparent saveLayer before painting glyphs. The callback then paints boxes with
`kDstOver` into that layer. The sibling image is outside it. A precomposition alone does not
establish isolation. Unproven layouts, shared slots and live opacity above 99 skip the boxes
and log `highlight skipped` once per consecutive skipped interval that reaches the callback.
An invisible layer may never reach the callback. Underlines draw normally after glyphs.
[TextAdapter](../../../modules/skottie/src/text/TextAdapter.cpp),
[opacity and saveLayer](../../../modules/sksg/src/SkSGRenderNode.cpp).

## Host job and report

`render` accepts an optional ordered `slots` array. Every entry has exactly `type`, `id`
and `value`. Value encodings match the getter, with text using partial patches and image using
a job registration. Edits run after animation creation, before the first seek, including
load-only jobs. An invalid edit returns exit 2 and a failed report without rendering frames.
Every built document's report includes a `markers` array in H35A order and units.
`measure.items[]` accepts optional `ascent` in pixels, default 0.

```json
{
  "contract": 1,
  "document": "runtime-hooks.json",
  "fonts": [{"name":"serif","file":"fonts/NotoSerif-Regular.ttf"}],
  "frames": {"times":[0,0.5,1]},
  "slots": [
    {"type":"color","id":"ink","value":"#FF3080F0"},
    {"type":"text","id":"caption","value":{"text":"Play","fillColor":"#FFFFFFFF",
      "hasFill":true,"decorator":{"name":"progressUnderline","color":"#FFFFC000",
      "thickness":2,"offset":1,"startSeconds":0,"endSeconds":1}}}
  ]
}
```
