# Skottie supported features (Skia milestone 160)

This is an inventory of what Skottie, Skia's Lottie renderer, does with each Lottie construct at the
revision checked out in this repository (Skia milestone 160). Every row comes from reading
`modules/skottie/src` in this checkout; the Source column names the file and line where the construct is
dispatched or where the dispatch table shows it is missing. Rows marked "Verified with wmotion-render"
refer to historical m151 probes. Source references are refreshed for upstream
`90f942bba5b7b919aedfa3ea05dcfe9c571325b1`; m160 producer/upgrade cases are recorded in
[acceptance-results.txt](acceptance-results.txt), not a rerun of every historical probe.

Hand-written Lottie JSON should stay inside the rows marked `full`. The machine-readable copy is
[`supported-features.json`](supported-features.json), with the same 249 entries.

How to read the columns:

- **Support**: `full` renders as described; `partial` renders, with the gap named in the Note; `none` has no effect
  or a wrong one.
- **Logged**: applies to `partial` and `none` rows. `yes` means Skottie reports the construct through its Logger,
  so it shows up in the render report's `log` array with `source: "skottie"`; the Note quotes the message.
  `no` means the construct is dropped or altered silently. `-` is used for `full` rows.
- Statements about "this project" refer to how `skottie_player/wmotion_core/AnimationBuilder.cpp` configures
  Skottie: a resource provider, HarfBuzz text shaping, a property observer and a logger are installed; no font
  manager, marker observer, expression manager or precomp interceptor.

## Layer types and layer flags

Category `layer-type`, 24 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Precomposition layer | `ty: 0` | full | - | `modules/skottie/src/Layer.cpp` | gLayerBuildInfo -> attachPrecompLayer. Needs `refId` to an asset with `layers`. Layer transform also applies to its effects. |
| Solid layer | `ty: 1` | full | - | `modules/skottie/src/layers/SolidLayer.cpp:29` | Needs `sw`, `sh` (non-zero) and `sc` as '#RRGGBB'; alpha is forced opaque. Anything else logs error 'Could not parse solid layer.' and the layer draws nothing (verified with `sc: "red"`). |
| Image layer | `ty: 2` | full | - | `modules/skottie/src/layers/FootageLayer.cpp:196` | attachFootageLayer; pixels come from the ResourceProvider (see asset category). Missing `refId` logs 'Layer missing refId.'; unknown id logs "Asset not found: '%s'." |
| Null layer | `ty: 3` | full | - | `modules/skottie/src/layers/NullLayer.cpp` | No content; exists for parenting (transform chain). |
| Shape layer | `ty: 4` | full | - | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:387` | Reads `shapes`. See shape and fill-stroke categories. |
| Text layer | `ty: 5` | full | - | `modules/skottie/src/layers/TextLayer.cpp:389` | Reads `t.d`, `t.a`, `t.m`, `t.p`. Missing `t.d` logs error 'Invalid text layer.' See text category. |
| Audio layer | `ty: 6` | partial | yes | `modules/skottie/src/layers/AudioLayer.cpp:56` | Never draws. Skottie only forwards seek times to ResourceProvider::loadAudioAsset; when the provider returns no track it logs warning "Could not load audio asset '%s'." This project's provider has no audio support, so that warning always appears. Verified with wmotion-render. |
| Placeholder video layer | `ty: 7` | none | no | `modules/skottie/src/Layer.cpp` | Table entry is nullptr: the layer builds no content and nothing is logged. Its transform still exists for parenting. Verified with wmotion-render. |
| Image sequence layer | `ty: 8` | none | no | `modules/skottie/src/Layer.cpp` | Table entry is nullptr: no content, no log. |
| Video layer | `ty: 9` | partial | no | `modules/skottie/src/Layer.cpp` | Dispatched to attachFootageLayer, same as an image. Frames only change if the ResourceProvider returns a multi-frame ImageAsset; this project's provider returns single still images, so a video layer shows one static frame or nothing. |
| Placeholder still layer | `ty: 10` | none | no | `modules/skottie/src/Layer.cpp` | Table entry is nullptr: no content, no log. |
| Guide layer | `ty: 11` | none | no | `modules/skottie/src/Layer.cpp` | Table entry is nullptr: no content, no log. |
| Adjustment layer | `ty: 12` | none | no | `modules/skottie/src/Layer.cpp` | Table entry is nullptr: no content, no log; its effects are not applied to layers below (attachEffects returns early on empty content). Verified with wmotion-render. |
| Camera layer | `ty: 13` | full | - | `modules/skottie/src/Camera.cpp:124` | Uses `ks` plus `pe` (zoom). One-node vs two-node is decided by the presence of `ks.a` (point of interest). Applies to layers with `ddd: 1` in the same composition. |
| Additional camera layers | `ty: 13 (second and later)` | none | yes | `modules/skottie/src/Composition.cpp:78` | Only the first camera in the layer array is used. Others log warning 'Ignoring duplicate camera layer.' Verified with wmotion-render. |
| Light layer | `ty: 14` | none | no | `modules/skottie/src/Layer.cpp` | Table entry is nullptr: no content, no log. Verified with wmotion-render. |
| Unknown or missing layer type | `ty: 15+ / absent / non-integer` | none | no | `modules/skottie/src/Layer.cpp:355` | Type outside the 15-entry table leaves the builder null: no content, no log (verified with `ty: 99`). |
| Hidden flag | `hd: true` | partial | no | `modules/skottie/src/Layer.cpp:542` | Only a JSON boolean is honoured (skjson::BoolValue). `hd: 1` is ignored and the layer is drawn. A hidden layer can still serve as a matte source or parent. Verified with wmotion-render. |
| Legacy matte-source flag | `td: 1` | full | - | `modules/skottie/src/Layer.cpp:548` | Hides the layer from normal drawing; only consulted when `hd` is absent. Accepts number or boolean. |
| 3D layer flag | `ddd: 1` | full | - | `modules/skottie/src/Layer.cpp:359` | Switches the layer (and its whole parent chain) to the 3D transform adapter and roots it on the composition camera. Layers are still painted in array order: there is no depth sorting (Composition.cpp:118). |
| Layer parenting | `parent: <ind>` | full | - | `modules/skottie/src/Layer.cpp:400` | Parent is looked up by `ind`. A `parent` that matches no layer is ignored without a log. Only the transform is inherited, not opacity. |
| Auto-orient | `ao: 1` | partial | no | `modules/skottie/src/Transform.cpp:39` | Works for 2D layers with a regular (non-separated) animated position: rotation follows the motion tangent. Not applied to 3D layers (Transform.cpp:199 'TODO: auto_orient') nor to separated-dimension positions (Vec2KeyframeAnimator.cpp:288). |
| Collapse transformations / continuous rasterization | `cl / ct` | none | no | `modules/skottie/src/Layer.cpp` | Neither key is read anywhere in modules/skottie/src (grep). Precomps always render through their own w/h clip. |
| Motion blur flag | `mb: true` | none | no | `modules/skottie/src/Layer.cpp` | Key is never read (grep); no motion blur is produced inside Skottie. |

## Shape items

Category `shape`, 19 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Group | `ty: "gr"` | full | - | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:112` | Reads `it`; nested groups supported. A `bm` on the group is applied to the group draw. |
| Rectangle | `ty: "rc"` | full | - | `modules/skottie/src/layers/shapelayer/Rectangle.cpp:34` | Animatable `s`, `p`, `r` (corner radius). `d: 3` reverses direction. |
| Ellipse | `ty: "el"` | full | - | `modules/skottie/src/layers/shapelayer/Ellipse.cpp:34` | Animatable `s`, `p`. `d: 3` reverses direction. |
| Polystar | `ty: "sr"` | partial | no | `modules/skottie/src/layers/shapelayer/Polystar.cpp:68` | `sy: 1` star, `sy: 2` polygon; animatable `pt`, `p`, `r`, `ir`, `or`. Inner/outer roundness `is`/`os` are bound but never used ('TODO: inner/outer "roundness"?'): corners are always sharp. |
| Polystar with unknown star type | `ty: "sr", sy not 1 or 2` | none | yes | `modules/skottie/src/layers/shapelayer/Polystar.cpp:110` | Logs error 'Unknown polystar type.' and adds no geometry. Missing `sy` hits this too. Verified with wmotion-render. |
| Path | `ty: "sh"` | full | - | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:170` | Reads `ks` with `v`, `i`, `o`, `c`; `i`/`o` are optional. Every keyframe must have the same vertex count as the first one, otherwise the whole property fails with error 'Could not parse keyframed property.' |
| Group transform | `ty: "tr"` | full | - | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:357` | 2D `a`, `p`, `s`, `r`, `sk`, `sa`, plus `o` opacity. |
| Trim paths | `ty: "tm"` | full | - | `modules/skottie/src/layers/shapelayer/TrimPaths.cpp:37` | Animatable `s`, `e` (percent), `o` (degrees). `m: 1` simultaneous, `m: 2` individually. |
| Round corners | `ty: "rd"` | full | - | `modules/skottie/src/layers/shapelayer/RoundCorners.cpp:32` | Animatable `r`. |
| Repeater | `ty: "rp"` | full | - | `modules/skottie/src/layers/shapelayer/Repeater.cpp:139` | Animatable `c`, `o`; `m: 1` below, otherwise above; `tr.a`, `tr.p`, `tr.s`, `tr.r`, `tr.so`, `tr.eo`. Without a `tr` object the repeater is skipped. |
| Merge paths | `ty: "mm"` | full | - | `modules/skottie/src/layers/shapelayer/MergePaths.cpp` | `mm` 1 merge, 2 add/union, 3 subtract, 4 intersect, 5 exclude/XOR. Out-of-range values (including 0) fall to XOR. Paints above the merge in the same group are suppressed. |
| Pucker and bloat | `ty: "pb"` | full | - | `modules/skottie/src/layers/shapelayer/PuckerBloat.cpp:150` | Animatable `a` (percent). |
| Offset paths | `ty: "op"` | full | - | `modules/skottie/src/layers/shapelayer/OffsetPaths.cpp:41` | Animatable `a`, `ml`; `lj` 1 miter, 2 round, 3 bevel. |
| Zig zag | `ty: "zz"` | none | yes | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:112` | Not in gShapeInfo. Logs error 'Unknown shape.'; the item is skipped and the rest of the group still draws. Verified with wmotion-render. |
| Twist | `ty: "tw"` | none | yes | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:112` | Not in gShapeInfo. Logs error 'Unknown shape.' Verified with wmotion-render. |
| No-style paint | `ty: "no"` | none | yes | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:112` | Not in gShapeInfo. Logs error 'Unknown shape.' Verified with wmotion-render. |
| Any other or missing shape type | `ty: <not listed> / absent` | none | yes | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:217` | The table holds exactly: el, fl, gf, gr, gs, mm, op, pb, rc, rd, rp, sh, sr, st, tm, tr. Anything else, or an item without a string `ty`, logs error 'Unknown shape.' Verified with wmotion-render. |
| Hidden shape item | `hd: true (on a shape item)` | full | - | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:221` | Unlike the layer-level flag, a number is accepted here too. |
| Effects on a shape group | `ef (inside a shape group)` | none | no | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:283` | The group branch only reads `it`; `ef` is never looked at. Verified with wmotion-render. |

## Fills and strokes

Category `fill-stroke`, 15 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Solid fill | `ty: "fl"` | full | - | `modules/skottie/src/layers/shapelayer/FillStroke.cpp:166` | Animatable `c` ([r,g,b] or [r,g,b,a], floats 0..1, clamped) and `o`. Always antialiased. |
| Solid stroke | `ty: "st"` | full | - | `modules/skottie/src/layers/shapelayer/FillStroke.cpp:174` | Animatable `c`, `o`, `w`. |
| Gradient fill | `ty: "gf"` | full | - | `modules/skottie/src/layers/shapelayer/Gradient.cpp:254` | Needs `g.p` (colour stop count) and `g.k`; animatable `s`, `e`, `o`. |
| Gradient stroke | `ty: "gs"` | full | - | `modules/skottie/src/layers/shapelayer/Gradient.cpp:263` | Gradient plus the stroke keys `w`, `lc`, `lj`, `ml`, `d`. |
| Linear gradient | `t: 1` | full | - | `modules/skottie/src/layers/shapelayer/Gradient.cpp:51` | Also the default when `t` is absent. |
| Radial gradient | `t: 2` | full | - | `modules/skottie/src/layers/shapelayer/Gradient.cpp:51` | Any `t` other than 1 is treated as radial. Radius is the distance from `s` to `e`. |
| Radial gradient highlight | `h (length), a (angle)` | full | - | `modules/skottie/src/layers/shapelayer/Gradient.cpp:105` | Moves the focal point; `h` is clamped just inside -100..100. |
| Gradient colour and opacity stops | `g.p, g.k` | full | - | `modules/skottie/src/layers/shapelayer/Gradient.cpp` | `g.k` holds `p` records of (t,r,g,b) followed by any number of (t,a) opacity records; the two lists are merged. |
| Malformed gradient | `g absent / g.p absent / g.k length mismatch` | none | no | `modules/skottie/src/layers/shapelayer/Gradient.cpp:43` | Missing `g` or `g.p` returns a null paint: the shape is not drawn and nothing reaches the Logger. A wrong `g.k` length only prints through SkDebugf and leaves the gradient without stops. Verified with wmotion-render. |
| Fill rule | `r: 1 / r: 2` | full | - | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp` | 1 non-zero, 2 even-odd, default 1. Any other value, including 0, becomes even-odd (verified with `r: 0`). |
| Stroke dashes | `d: [{v}, ..., {v}]` | full | - | `modules/skottie/src/layers/shapelayer/FillStroke.cpp:187` | Positional: all entries but the last are dash/gap lengths, the last is the offset; each `v` is animatable. The `n` names are not read. An array with fewer than 2 entries is ignored. |
| Line cap | `lc: 1 / 2 / 3` | full | - | `modules/skottie/src/layers/shapelayer/FillStroke.cpp` | 1 butt, 2 round, 3 square; out of range becomes square. |
| Line join | `lj: 1 / 2 / 3` | full | - | `modules/skottie/src/layers/shapelayer/FillStroke.cpp` | 1 miter, 2 round, 3 bevel; out of range becomes bevel. |
| Miter limit | `ml` | partial | no | `modules/skottie/src/layers/shapelayer/FillStroke.cpp:57` | Read once as a plain number (default 4). An animated miter limit (`ml2` or an object in `ml`) is not read. |
| Blend mode on a fill, stroke or group | `bm (on shape item)` | full | - | `modules/skottie/src/layers/shapelayer/ShapeLayer.cpp:256` | Same table as layer blend modes. |

## Masks

Category `mask-mode`, 13 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Add | `mode: "a"` | full | - | `modules/skottie/src/Layer.cpp:62` |  |
| Subtract | `mode: "s"` | full | - | `modules/skottie/src/Layer.cpp:62` |  |
| Intersect | `mode: "i"` | full | - | `modules/skottie/src/Layer.cpp:62` |  |
| Difference | `mode: "f"` | full | - | `modules/skottie/src/Layer.cpp:62` | Implemented as XOR. |
| None | `mode: "n"` | full | - | `modules/skottie/src/Layer.cpp:182` | The mask is skipped, as intended. This is the mode to use for a mask that only carries a text path. |
| Lighten | `mode: "l"` | none | yes | `modules/skottie/src/Layer.cpp:189` | Logs warning "Unsupported mask mode: 'l'." and skips that mask. Verified with wmotion-render. |
| Darken | `mode: "d"` | none | yes | `modules/skottie/src/Layer.cpp:189` | Logs warning "Unsupported mask mode: 'd'." and skips that mask. Verified with wmotion-render. |
| Missing or malformed mode | `mode absent / not one character` | none | yes | `modules/skottie/src/Layer.cpp:177` | Logs error 'Invalid mask mode.' Any other single character logs "Unsupported mask mode: '%c'." |
| Mask path | `pt` | full | - | `modules/skottie/src/Layer.cpp:193` | Animatable. A path that fails to parse logs error 'Could not parse mask path.' |
| Mask opacity | `o` | full | - | `modules/skottie/src/Layer.cpp:95` | Animatable, percent. |
| Mask feather | `f` | full | - | `modules/skottie/src/Layer.cpp:97` | Animatable [x, y]; approximated with a blur of sigma = feather x 0.38. |
| Mask inverted | `inv: true` | full | - | `modules/skottie/src/Layer.cpp:201` |  |
| Mask expansion | `x` | none | no | `modules/skottie/src/Layer.cpp:83` | MaskAdapter binds only `o` and `f`; `x` is never read, so the mask keeps its drawn outline. |

## Track mattes

Category `track-matte`, 6 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Alpha matte | `tt: 1` | full | - | `modules/skottie/src/Layer.cpp:556` |  |
| Alpha inverted matte | `tt: 2` | full | - | `modules/skottie/src/Layer.cpp:556` |  |
| Luma matte | `tt: 3` | full | - | `modules/skottie/src/Layer.cpp:556` |  |
| Luma inverted matte | `tt: 4` | full | - | `modules/skottie/src/Layer.cpp:556` |  |
| Unknown matte mode | `tt: 5+` | none | yes | `modules/skottie/src/Layer.cpp:579` | Logs error 'Unknown track matte mode: %zu\n'; the layer is drawn unmatted. Verified with wmotion-render. |
| Matte parent | `tp: <ind>` | full | - | `modules/skottie/src/Layer.cpp:565` | Matte source is the layer whose `ind` equals `tp`. Without `tp` the previous layer in the array is used. The source is hidden only if it carries `td: 1` or `hd: true`; blend modes are not applied to the matte source. |

## Blend modes

Category `blend-mode`, 19 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Normal | `bm: 0` | full | - | `modules/skottie/src/BlendModes.cpp` | Default; no blender attached. |
| Multiply | `bm: 1` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Screen | `bm: 2` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Overlay | `bm: 3` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Darken | `bm: 4` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Lighten | `bm: 5` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Color dodge | `bm: 6` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Color burn | `bm: 7` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Hard light | `bm: 8` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Soft light | `bm: 9` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Difference | `bm: 10` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Exclusion | `bm: 11` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Hue | `bm: 12` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Saturation | `bm: 13` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Color | `bm: 14` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Luminosity | `bm: 15` | full | - | `modules/skottie/src/BlendModes.cpp` |  |
| Add | `bm: 16` | full | - | `modules/skottie/src/BlendModes.cpp` | Maps to SkBlendMode::kPlus. |
| Hard mix | `bm: 17` | full | - | `modules/skottie/src/BlendModes.cpp:28` | Custom runtime-effect blender. Renders without a log (verified). |
| Any higher mode | `bm: 18+` | none | yes | `modules/skottie/src/BlendModes.cpp:92` | Logs warning 'Unsupported blend mode %zu\n' and draws with normal blending. Verified with wmotion-render. |

## Layer effects

Category `effect`, 60 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Effect lookup by match name | `ef[].mn` | full | - | `modules/skottie/src/effects/Effects.cpp:73` | Effects are identified by `mn` against the 29-entry table. Effect parameters are positional: the Nth entry of the effect's own `ef` array, read from its `v`; parameter names are ignored. |
| Legacy numeric effect type fallback | `ef[].ty: 20 / 21 / 23 / 25 / 26 / 29` | full | - | `modules/skottie/src/effects/Effects.cpp:89` | Used only when `mn` is absent or not in the table: 20 tint, 21 fill, 23 tritone, 25 drop shadow, 26 radial wipe, 29 gaussian blur. No other `ty` is recognised. |
| Unsupported effect | `mn not in table and ty not in fallback` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Logs warning 'Unsupported layer effect: %s' with the match name, or '(unknown)' when `mn` is absent; the effect is skipped. Verified with wmotion-render. |
| Effect enabled flag | `ef[].en: 0` | none | no | `modules/skottie/src/effects/Effects.cpp:114` | `en` is never read: an effect marked disabled is still applied (verified: output with `en: 0` is identical to `en: 1`). |
| Effect without parameter array | `ef[] entry lacking ef` | none | no | `modules/skottie/src/effects/Effects.cpp:126` | A recognised effect whose own `ef` array is missing is skipped without a log. Verified with wmotion-render. |
| SkSL effects enabled in this build | `SK_ENABLE_SKOTTIE_SKSLEFFECT` | full | - | `modules/skottie/src/effects/SkSLEffect.cpp:56` | Defined by modules/skottie/BUILD.gn public_config, so both SkSL entries below are compiled in. |
| Black & White | `mn: "ADBE Black&White"` | partial | no | `modules/skottie/src/effects/BlackAndWhiteEffect.cpp:91` | Reds, yellows, greens, cyans, blues, magentas (params 0-5). Tint and tint colour (6, 7) are a TODO and ignored. |
| Brightness & Contrast | `mn: "ADBE Brightness & Contrast 2"` | full | - | `modules/skottie/src/effects/BrightnessContrastEffect.cpp:156` | Brightness, contrast, use-legacy (params 0-2). |
| Bulge | `mn: "ADBE Bulge"` | partial | no | `modules/skottie/src/effects/BulgeEffect.cpp:193` | Horizontal radius, vertical radius, centre, height (0-3). Taper, antialiasing and pinning (4-6) are not read. |
| Corner Pin | `mn: "ADBE Corner Pin"` | full | - | `modules/skottie/src/effects/CornerPinEffect.cpp:48` | Four corner points (0-3). |
| Displacement Map | `mn: "ADBE Displacement Map"` | partial | no | `modules/skottie/src/effects/DisplacementMapEffect.cpp:259` | Map layer, selectors, max displacement, map/edge behaviour, expand output (0-7). Hue, lightness and saturation selectors are not implemented ('TODO: RGB->HSL stage'). |
| Drop Shadow | `mn: "ADBE Drop Shadow"` | full | - | `modules/skottie/src/effects/DropShadowEffect.cpp:39` | Colour, opacity, direction, distance, softness, shadow-only (0-5). |
| Levels | `mn: "ADBE Easy Levels2"` | full | - | `modules/skottie/src/effects/LevelsEffect.cpp:132` | Channel, input black/white, gamma, output black/white, clip flags (0, 2-8). |
| Fill | `mn: "ADBE Fill"` | partial | no | `modules/skottie/src/effects/FillEffect.cpp:51` | Only colour (2) and opacity (6). Fill mask, all masks, invert and feather (0, 1, 3-5) are not read. |
| Fractal Noise | `mn: "ADBE Fractal Noise"` | partial | no | `modules/skottie/src/effects/FractalNoiseEffect.cpp:392` | Fractal/noise type, transform, complexity, sub settings, evolution are read. Source marks invert, contrast, brightness and opacity as TODO, and perspective offset (13) and blending mode (30) are not read. |
| Gaussian Blur | `mn: "ADBE Gaussian Blur 2"` | full | - | `modules/skottie/src/effects/GaussianBlurEffect.cpp:51` | Blurriness, dimensions (1 both, 2 horizontal, 3 vertical), repeat edge pixels (0-2). |
| Transform | `mn: "ADBE Geometry2"` | partial | no | `modules/skottie/src/effects/TransformEffect.cpp:82` | Anchor, position, uniform scale, scale height/width, skew, skew axis, rotation, opacity (0-8). Shutter angle and sampling (9-11) are not read. |
| Hue/Saturation | `mn: "ADBE HUE SATURATION"` | partial | no | `modules/skottie/src/effects/HueSaturationEffect.cpp:136` | Master hue, saturation, lightness only, and only when channel control is Master (1); other channels produce no filter. Colorize (5-8) is a TODO. |
| Invert | `mn: "ADBE Invert"` | partial | no | `modules/skottie/src/effects/InvertEffect.cpp:49` | Channel selector (RGB, R, G, B, HLS, H, L, S, YIQ, Y, I, Q, A). Only param 0 is bound; blend-with-original is not read. |
| Linear Wipe | `mn: "ADBE Linear Wipe"` | full | - | `modules/skottie/src/effects/LinearWipeEffect.cpp:55` | Completion, angle, feather (0-2). |
| Directional Blur | `mn: "ADBE Motion Blur"` | full | - | `modules/skottie/src/effects/DirectionalBlur.cpp:39` | Direction, blur length (0-1). |
| Levels (Individual Controls) | `mn: "ADBE Pro Levels2"` | full | - | `modules/skottie/src/effects/LevelsEffect.cpp:198` | Per-channel RGB/R/G/B/A in/out/gamma plus clip flags. |
| Radial Wipe | `mn: "ADBE Radial Wipe"` | partial | no | `modules/skottie/src/effects/RadialWipeEffect.cpp:102` | Completion, start angle, centre, wipe direction (0-3). Feather (4) is bound but disabled ('TODO: this feature is disabled ATM'). |
| Gradient Ramp | `mn: "ADBE Ramp"` | partial | no | `modules/skottie/src/effects/GradientEffect.cpp:122` | Start/end point and colour, ramp shape (0-4). Scatter and blend-with-original (5, 6) are bound but unused ('TODO: blend, scatter'). |
| Sharpen | `mn: "ADBE Sharpen"` | full | - | `modules/skottie/src/effects/SharpenEffect.cpp:41` | Amount (0). |
| Shift Channels | `mn: "ADBE Shift Channels"` | partial | no | `modules/skottie/src/effects/ShiftChannelsEffect.cpp:88` | Sources alpha, red, green, blue, luminance, full on, full off work. Hue, lightness and saturation sources are TODO and yield zero. |
| Threshold | `mn: "ADBE Threshold2"` | full | - | `modules/skottie/src/effects/ThresholdEffect.cpp:61` | Level (0). |
| Motion Tile | `mn: "ADBE Tile"` | full | - | `modules/skottie/src/effects/MotionTileEffect.cpp:208` | Tile centre, tile width/height, output width/height, mirror edges, phase, horizontal phase shift (0-7). |
| Tint | `mn: "ADBE Tint"` | full | - | `modules/skottie/src/effects/TintEffect.cpp:49` | Map black to, map white to, amount (0-2). |
| Tritone | `mn: "ADBE Tritone"` | full | - | `modules/skottie/src/effects/TritoneEffect.cpp:50` | Highlights, midtones, shadows, blend with original (0-3). |
| Venetian Blinds | `mn: "ADBE Venetian Blinds"` | full | - | `modules/skottie/src/effects/VenetianBlindsEffect.cpp:54` | Completion, direction, width, feather (0-3). |
| CC Sphere | `mn: "CC Sphere"` | partial | no | `modules/skottie/src/effects/SphereEffect.cpp:122` | Rotation, radius, offset, render mode, light and shading values. 'metal' and 'reflective' parameters are ignored (source TODO). |
| CC Toner | `mn: "CC Toner"` | partial | no | `modules/skottie/src/effects/CCTonerEffect.cpp:44` | Tone mode and five colours (0-5). Blend with original (6) is declared but not bound. |
| SkSL colour filter (Skottie extension) | `mn: "SkSL Color Filter"` | full | - | `modules/skottie/src/effects/SkSLEffect.cpp:303` | Param 0 carries the shader text in `sh`; later params are uniforms by `nm`. A compile failure logs error 'Failed to parse SkSL shader: %s'. |
| SkSL shader (Skottie extension) | `mn: "SkSL Shader"` | full | - | `modules/skottie/src/effects/SkSLEffect.cpp:292` | As above; child params with `ty: 99` bind the layer content, `ty: 98` an image asset. |
| Glow | `mn: "ADBE Glo2"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Glo2' and is skipped. Verified with wmotion-render. |
| Fast Box Blur | `mn: "ADBE Box Blur2"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Box Blur2' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Radial Blur | `mn: "ADBE Radial Blur"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Radial Blur' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Camera Lens Blur | `mn: "ADBE Camera Lens Blur"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Camera Lens Blur' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Stroke | `mn: "ADBE Stroke"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Stroke' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Roughen Edges | `mn: "ADBE Roughen Edges"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Roughen Edges' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Turbulent Displace | `mn: "ADBE Turbulent Displace"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Turbulent Displace' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Wave Warp | `mn: "ADBE Wave Warp"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Wave Warp' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Twirl | `mn: "ADBE Twirl"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Twirl' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Ripple | `mn: "ADBE Ripple"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Ripple' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Spherize | `mn: "ADBE Spherize"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Spherize' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Mesh Warp | `mn: "ADBE MESH WARP"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE MESH WARP' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Puppet | `mn: "ADBE FreePin3"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE FreePin3' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Simple Choker | `mn: "ADBE Simple Choker"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Simple Choker' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Matte Choker | `mn: "ADBE Matte Choker"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Matte Choker' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Set Matte | `mn: "ADBE Set Matte3"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Set Matte3' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Offset | `mn: "ADBE Offset"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Offset' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Mosaic | `mn: "ADBE Mosaic"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Mosaic' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Posterize | `mn: "ADBE Posterize"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Posterize' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Noise | `mn: "ADBE Noise"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Noise' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Curves | `mn: "ADBE CurvesCustom"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE CurvesCustom' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Color Balance (HLS) | `mn: "ADBE Color Balance (HLS)"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Color Balance (HLS)' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Exposure | `mn: "ADBE Exposure2"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Exposure2' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| 4-Color Gradient | `mn: "ADBE 4ColorGradient"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE 4ColorGradient' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. |
| Expression controls (slider, colour, point, ...) | `mn: "ADBE Slider Control"` | none | yes | `modules/skottie/src/effects/Effects.cpp:40` | Not in gBuilderInfo (lines 42-70), so it logs warning 'Unsupported layer effect: ADBE Slider Control' and is skipped. Match name is the commonly exported one; any name outside the table behaves the same. Harmless on its own, but expressions that read such controls are not evaluated either. |

## Layer styles

Category `layer-style`, 10 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Stroke | `sy[].ty: 0` | none | yes | `modules/skottie/src/effects/Effects.cpp:153` | Table entry is nullptr. Logs warning 'Unsupported layer style.' Verified with wmotion-render. |
| Drop shadow | `sy[].ty: 1` | partial | no | `modules/skottie/src/effects/ShadowStyles.cpp:44` | Only `c`, `o`, `a`, `s`, `d` are bound (colour, opacity, angle, size, distance). Every other key of the style (spread/choke, noise, blend mode, knock-out) is ignored. |
| Inner shadow | `sy[].ty: 2` | partial | no | `modules/skottie/src/effects/ShadowStyles.cpp:44` | Same five keys as drop shadow; everything else ignored. |
| Outer glow | `sy[].ty: 3` | partial | no | `modules/skottie/src/effects/GlowStyles.cpp:43` | Only `c`, `o`, `s`, `ch` are used (colour, opacity, size, choke/spread). Range, jitter, noise and blend mode are ignored. |
| Inner glow | `sy[].ty: 4` | partial | no | `modules/skottie/src/effects/GlowStyles.cpp:43` | `c`, `o`, `s`, `ch` plus `sr` (1 edge, 2 centre). Range, jitter, noise and blend mode are ignored. |
| Bevel and emboss | `sy[].ty: 5` | none | yes | `modules/skottie/src/effects/Effects.cpp:153` | Null entry in the eight-entry style table. Logs warning 'Unsupported layer style.' |
| Satin | `sy[].ty: 6` | none | yes | `modules/skottie/src/effects/Effects.cpp:153` | Null entry in the eight-entry style table. Logs warning 'Unsupported layer style.' |
| Color overlay | `sy[].ty: 7` | partial | no | `modules/skottie/src/effects/ColorOverlayStyles.cpp:31` | Binds c (color) and so (opacity, percent). Interpolates RGB with the source; the color alpha scales source alpha. Blend mode and other style keys are ignored. |
| Gradient overlay | `sy[].ty: 8` | none | yes | `modules/skottie/src/effects/Effects.cpp:153` | Beyond the table. Logs warning 'Unsupported layer style.' Verified with wmotion-render. |
| Any other or missing style type | `sy[].ty: 9+ / absent` | none | yes | `modules/skottie/src/effects/Effects.cpp:175` | Logs warning 'Unsupported layer style.' |

## Text

Category `text`, 35 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Font declaration | `fonts.list[]: fName, fFamily, fStyle, fPath, ascent` | full | - | `modules/skottie/src/layers/TextLayer.cpp:182` | `fName`, `fFamily` (non-empty) and `fStyle` are required, else error 'Invalid font.' Text documents refer to the font by `fName` through `f`. `ascent` positions the first baseline. |
| Font loaded through the ResourceProvider | `fName / fPath -> loadTypeface` | full | - | `modules/skottie/src/layers/TextLayer.cpp:265` | First choice: ResourceProvider::loadTypeface(fName, fPath). In this project that means a font registered under `fName` in the job, or a data URI in `fPath`. |
| System font fallback by family and style | `fFamily / fStyle -> SkFontMgr` | partial | yes | `modules/skottie/src/layers/TextLayer.cpp:275` | Skottie can match fFamily/fStyle through an SkFontMgr, but this project's builder (skottie_player/wmotion_core/AnimationBuilder.cpp) sets none. An unregistered font logs error 'Could not load typeface for %s|%s because no SkFontMgr provided.' and later warning "Missing %zu glyphs for '%s'."; no glyphs are drawn. Verified with wmotion-render. |
| Unknown font name in a text document | `t.d.k[].s.f not in fonts.list` | none | yes | `modules/skottie/src/text/TextValue.cpp:48` | Logs error 'Unknown font: "%s".' followed by 'Could not parse keyframed property.'; the layer shows no text. Verified with wmotion-render. |
| Variable font axes | `fonts.list[].fVariation: {"wght": 700, ...}` | full | - | `modules/skottie/src/layers/TextLayer.cpp:116` | Four-character axis tags with numeric values, applied to the resolved typeface. |
| Glyph-path fonts | `chars[] (ch, fFamily, style, w, data.shapes)` | full | - | `modules/skottie/src/layers/TextLayer.cpp:311` | Builds a custom typeface from static paths. Used only for fonts that could not be resolved natively (kPreferEmbeddedFonts is not set here), unless a composition glyph is present. `ch` must be a single code point up to U+FFFF; errors log 'Invalid glyph.' or 'Font not found (%s, %s).' |
| Composition glyphs | `chars[].data: {refId, ip, op, ks} with t: 1` | full | - | `modules/skottie/src/text/Font.cpp:157` | A glyph drawn by a precomposition: `data` follows the precomp layer format and is recognised by a non-zero `ip` or `op`. Any glyph marked `t: 1` makes embedded fonts take priority over native ones. |
| Point text | `t.d.k[].s without sz` | full | - | `modules/skottie/src/text/TextValue.cpp:110` | Baseline-anchored; line breaks only at explicit newlines. `f`, `t`, `s`, `lh` are all required or the document fails to parse. |
| Box (paragraph) text | `sz: [w, h], ps: [x, y]` | full | - | `modules/skottie/src/text/TextValue.cpp:72` | Wraps inside the box. `m: 0/1` can force point/paragraph mode. |
| Justification left, right, center | `j: 0 / 1 / 2` | full | - | `modules/skottie/src/text/TextValue.cpp` |  |
| Justify modes | `j: 3 / 4 / 5 / 6` | none | no | `modules/skottie/src/text/TextValue.cpp:68` | The value is clamped to the 3-entry table, so every justify variant renders as centered text with no log (verified: `j: 3` output equals `j: 2`). |
| Text direction | `d: 0 / 1` | full | - | `modules/skottie/src/text/TextValue.cpp` | 0 left-to-right, 1 right-to-left. |
| Auto-resize (Skottie extension) | `rs: 0 / 1 / 2 (legacy sk_rs)` | full | - | `modules/skottie/src/text/TextValue.cpp` | 0 none, 1 scale to fit, 2 downscale to fit the box; `mf` / `xf` bound the font size. |
| Vertical alignment (Skottie extension) | `vj: 0..5 (legacy sk_vj)` | full | - | `modules/skottie/src/text/TextValue.cpp` | 0-2 top/center/bottom, 3-5 visual top/center/bottom. An unknown value logs warning "Ignoring unknown 'vj' value: %zu". |
| Maximum line count (Skottie extension) | `xl` | full | - | `modules/skottie/src/text/TextValue.cpp:107` | Used together with auto-resize. |
| Line height and baseline shift | `lh, ls` | full | - | `modules/skottie/src/text/TextValue.cpp:41` |  |
| Tracking on the text document | `t.d.k[].s.tr` | full | - | `modules/skottie/src/text/TextValue.cpp:60` | Document tr is parsed in thousandths of an em and applied during shaping, including wrapping. Default 0. Separate from animator tracking. The current measure/nMeasureText API has no tracking argument and measures with 0. |
| All caps | `ca: 1` | full | - | `modules/skottie/src/text/TextValue.cpp` |  |
| Small caps and other caps values | `ca: 2 / 3` | none | no | `modules/skottie/src/text/TextValue.cpp:129` | Clamped to the 2-entry table, so they render as full uppercase with no log (verified: `ca: 2` output equals `ca: 1`). |
| Text fill and stroke | `fc, sc, sw, of, lj` | full | - | `modules/skottie/src/text/TextValue.cpp:193` | `fc`/`sc` colour arrays, `sw` width, `of` true draws stroke over fill, `lj` 1/2/3 join. |
| Text decorations (underline, strikethrough) | `(no key)` | none | no | `modules/skottie/src/text/TextValue.cpp` | The document parser reads no decoration key. |
| Text document keyframes | `t.d.k with several entries` | full | - | `modules/skottie/src/animator/TextKeyframeAnimator.cpp:39` | Switches between whole documents at each keyframe time; never interpolated. |
| Text animator properties | `t.a[].a: p, s, r, rx, ry, o, fc, sc, fo, so, sw, t, ls, bl` | full | - | `modules/skottie/src/text/TextAnimator.cpp:200` | Position, scale, rotation, opacity, fill/stroke colour, fill/stroke opacity, stroke width, tracking, line spacing, blur. |
| Text animator anchor, skew, HSB | `t.a[].a: a, sk, sa, fh, fs, fb` | none | no | `modules/skottie/src/text/TextAnimator.cpp:200` | Not bound, so they have no effect and nothing is logged (verified for `sk` and `a`). |
| Range selector | `t.a[].s with t: 0` | full | - | `modules/skottie/src/text/RangeSelector.cpp:228` | Animatable `s`, `e`, `o`, `a`, `ne`, `xe`, and `sm` (square shape only). |
| Range selector shapes | `sh: 1..6` | full | - | `modules/skottie/src/text/RangeSelector.cpp:267` | Square, ramp up, ramp down, triangle, round, smooth. Other values log warning "Ignoring unknown range selector shape '%d'" and use square. |
| Range selector units | `r: 1 / 2` | full | - | `modules/skottie/src/text/RangeSelector.cpp:251` | Percentage or index. Other values log warning "Ignoring unknown range selector units '%d'". |
| Range selector based-on | `b: 1..4` | full | - | `modules/skottie/src/text/RangeSelector.cpp:256` | Characters, characters excluding spaces, words, lines. Other values log warning "Ignoring unknown range selector domain '%d'". |
| Range selector randomize order | `rn: 1` | full | - | `modules/skottie/src/text/RangeSelector.cpp:277` |  |
| Range selector modes other than add | `m: 2+` | none | yes | `modules/skottie/src/text/RangeSelector.cpp:263` | Only `m: 1` (add) exists. Others log warning "Ignoring unknown range selector mode '%d'" and behave as add. Verified with wmotion-render. |
| Expression and wiggly selectors | `t.a[].s with t: 1 (or other)` | none | yes | `modules/skottie/src/text/RangeSelector.cpp:244` | Logs warning "Ignoring unsupported selector type '%d'". The animator is kept without a selector, which means it applies to all characters at full strength. Verified with wmotion-render. |
| Anchor point grouping and alignment | `t.m.g: 1..4, t.m.a` | full | - | `modules/skottie/src/text/TextAdapter.cpp` | Character, word, line, all; out-of-range is clamped. |
| Per-character 3D | `t.a[].a.rx / ry, 3-component p` | partial | no | `modules/skottie/src/text/TextAdapter.cpp:993` | X/Y rotation and Z position are always applied per glyph as a 4x4 matrix; no enabling flag is read. Perspective only appears when the layer itself is 3D under a camera. Not checked visually. |
| Text on path | `t.p: m, f, l, p, r` | partial | no | `modules/skottie/src/text/TextAdapter.cpp:415` | `m` indexes `masksProperties`; first/last margin, perpendicular and reverse are animatable. Force alignment `a` is a TODO. The referenced mask still clips the layer unless its mode is "n". |
| Complex text shaping | `(builder setting)` | full | - | `modules/skottie/src/text/TextShaper.cpp` | This project installs the HarfBuzz shaping factory (wmotion_core/AnimationBuilder.cpp); Skottie's own default would be the primitive shaper. |

## Time

Category `time`, 5 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Composition timing | `fr, ip, op, w, h` | full | - | `modules/skottie/src/Skottie.cpp:401` | All required to be sane; otherwise error 'Invalid animation params (size: [...], frame rate: ..., in-point: ..., out-point: ...)' and no animation. Out point is exclusive. |
| Layer in and out points | `ip, op` | full | - | `modules/skottie/src/Layer.cpp:281` | Layer is visible for ip <= t < op. Transform animators keep running while invisible so children still follow. |
| Time remapping | `tm (on a precomp layer)` | full | - | `modules/skottie/src/layers/PrecompLayer.cpp:183` | Animatable value in seconds, multiplied by the frame rate. When present it replaces `st`/`sr`. |
| Start time | `st` | full | - | `modules/skottie/src/layers/PrecompLayer.cpp:187` | Read on precomp layers only, where it offsets the nested animation. Other layer types do not read it; their keyframe times are used as written. |
| Time stretch | `sr` | partial | no | `modules/skottie/src/layers/PrecompLayer.cpp:188` | Honoured on precomp layers only (nested time is divided by `sr`). Ignored on shape, text, solid, image and null layers (verified: a shape layer with `sr: 2` renders the same as `sr: 1`). |

## Precompositions

Category `precomp`, 5 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Nested precompositions | `ty: 0 with refId -> assets[].layers` | full | - | `modules/skottie/src/layers/PrecompLayer.cpp:208` | Any depth. A reference cycle logs error "Asset cycle detected for: '%s'". |
| Missing precomp reference | `refId absent / not in assets` | none | yes | `modules/skottie/src/Composition.cpp:31` | Logs error 'Layer missing refId.' or "Asset not found: '%s'."; the layer draws nothing. Verified with wmotion-render. |
| Layer size clipping | `w, h (on a layer)` | full | - | `modules/skottie/src/Layer.cpp:474` | Any layer carrying both `w` and `h` is clipped to that rectangle, antialiased. For precomps this is the usual composition bounds clip. |
| Root composition clipping | `top-level w, h` | full | - | `modules/skottie/src/Skottie.cpp:493` | Animation::render clips to the composition size unless the caller passes kDisableTopLevelClipping. |
| External precomp interception | `PrecompInterceptor` | none | no | `modules/skottie/src/layers/PrecompLayer.cpp:103` | Hook exists in Skottie, but this project installs no interceptor, so every precomp comes from `assets`. |

## Slots

Category `slot`, 9 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Slot substitution at load | `top-level slots.<id>.p + sid on a property` | full | - | `modules/skottie/src/animator/Animator.cpp:61` | Any animatable property object carrying `sid` takes its value/keyframes from `slots[sid].p` (verified with a fill colour). |
| Color slot | `sid on a colour property` | full | - | `modules/skottie/src/animator/VectorKeyframeAnimator.cpp:317` | Tracked in SlotManager (setColorSlot). |
| Scalar slot | `sid on a scalar property` | full | - | `modules/skottie/src/animator/ScalarKeyframeAnimator.cpp:124` | Tracked in SlotManager (setScalarSlot). |
| Vec2 slot | `sid on a 2D property` | full | - | `modules/skottie/src/animator/Vec2KeyframeAnimator.cpp:277` | Tracked in SlotManager (setVec2Slot). |
| Image slot | `sid on an image asset` | full | - | `modules/skottie/src/layers/FootageLayer.cpp:100` | Asset fields are taken from `slots[sid].p`; tracked in SlotManager (setImageSlot). |
| Text slot | `sid on t.d` | full | - | `modules/skottie/src/Skottie.cpp:258` | Tracked in SlotManager (setTextSlot). |
| Slots of other property types | `sid on a path, gradient or 3D vector property` | partial | no | `modules/skottie/src/SlotManager.cpp:180` | Load-time substitution still happens, but SlotManager has no setter for these types, so they cannot be changed afterwards. |
| Unresolved slot id | `sid without slots / sid not in slots` | none | yes | `modules/skottie/src/animator/Animator.cpp:64` | Logs warning 'Slotid found but no slots were found in the json. Using default values.' or "Specified slotID not found in 'slots'. Using default values." and keeps the property's own value. For image assets the text ends in 'Using default asset.' Verified with wmotion-render. |
| Changing slots at run time | `SlotManager API` | none | no | `modules/skottie/src/SlotManager.cpp:54` | Skottie exposes Animation::Builder::getSlotManager(), but nothing under skottie_player/wmotion_core or the render tool calls it; slots only act as load-time defaults here. |

## Markers

Category `marker`, 2 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Composition markers | `markers[]: cm, tm, dr` | none | no | `modules/skottie/src/Skottie.cpp:195` | Markers are only forwarded to a MarkerObserver and never affect rendering. This project installs no observer, so they are skipped before any validation (verified: no log even for a malformed marker). With an observer, a bad entry would log warning 'Ignoring unexpected marker.' |
| Layer markers | `(per-layer marker keys)` | none | no | `modules/skottie/src/Layer.cpp` | No layer-level marker key is read (grep). |

## Expressions

Category `expression`, 1 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Property expressions | `x on any property` | none | yes | `modules/skottie/src/animator/Animator.cpp:83` | Evaluated only through an ExpressionManager, and this project installs none. Each such property logs warning 'Expression encountered but ExpressionManager not provided.' and falls back to its `k` value or keyframes. Verified with wmotion-render. |

## Transforms

Category `transform`, 8 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| 2D transform | `ks: a, p, s, r` | full | - | `modules/skottie/src/Transform.cpp:114` | All animatable. When `r` is absent, `rz` is used as the 2D rotation. |
| Skew | `ks: sk, sa` | full | - | `modules/skottie/src/Transform.cpp:50` | Skew angle is clamped to +/-85 degrees. |
| Opacity | `ks.o` | full | - | `modules/skottie/src/Skottie.cpp:114` | Animatable, percent. Not inherited from parents. |
| Separated position | `ks.p: {s: true, x: {...}, y: {...}, z: {...}}` | full | - | `modules/skottie/src/animator/Vec2KeyframeAnimator.cpp:282` | Each component is its own scalar property. `z` is read for 3D layers only. No auto-orient with this form. |
| Top-level split position keys | `ks.px / ks.py / ks.pz` | none | no | `modules/skottie/src/Transform.cpp:117` | Not read; only `ks.p` is. A transform written with px/py and no `p` stays at position 0,0. |
| 3D transform | `ddd: 1 with ks: a, p, s (3 components), rx, ry, rz, or` | full | - | `modules/skottie/src/Transform.cpp:148` | Orientation and axis rotations are summed. Skew is not part of the 3D adapter. |
| 3D position motion paths | `ti / to on a 3D layer position` | none | no | `modules/skottie/src/animator/VectorKeyframeAnimator.cpp:251` | 3D properties use the generic vector animator, which ignores spatial tangents: motion is a straight line between keyframes (verified: identical output with and without ti/to). |
| Default 3D camera | `top-level ddd: 1 without a camera layer` | full | - | `modules/skottie/src/Composition.cpp:89` | A default camera (zoom 879.13) is created when the composition has `ddd: 1`. |

## Assets

Category `asset`, 6 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Image asset | `assets[]: id, w, h, u, p` | full | - | `modules/skottie/src/layers/FootageLayer.cpp:116` | `id`, `u` and `p` must all be strings or the layer is dropped without a log. Loading is delegated to ResourceProvider::loadImageAsset(u, p, id); the image is fitted to the asset `w` x `h`. |
| Image lookup in this project | `job images / data URI in p` | full | - | `modules/skottie/src/layers/FootageLayer.cpp:128` | wmotion_core/Resources.cpp: an image registered under the asset `id` wins, then a data URI through DataURIResourceProviderProxy. Otherwise the tool (not Skottie) logs "missing image: asset id '%s' is not registered and has no embedded data" and the layer stays empty (verified). |
| Embedded flag | `assets[].e` | none | no | `modules/skottie/src/layers/FootageLayer.cpp:116` | Never read by Skottie; whether `p` is a data URI is decided by the resource provider from the string itself. |
| Multi-frame images and sequences | `animated image asset / ty: 8` | partial | no | `modules/skottie/src/layers/FootageLayer.cpp:156` | Skottie asks the ImageAsset for a frame at (t - ip) / fr when the asset reports isMultiFrame(). This project's assets are single still images, and layer type 8 is not dispatched at all. |
| Audio asset | `assets[]: id, u, p (referenced by ty: 6)` | partial | yes | `modules/skottie/src/layers/AudioLayer.cpp:67` | Delegated to ResourceProvider::loadAudioAsset; with no track it logs warning "Could not load audio asset '%s'." (always, in this project). |
| Precomposition asset | `assets[]: id, layers` | full | - | `modules/skottie/src/Skottie.cpp:183` | Assets are indexed by `id`; later duplicates replace earlier ones. |

## Other

Category `other`, 12 entries.

| Name | Key | Support | Logged | Source | Note |
|---|---|---|---|---|---|
| Static and keyframed properties | `{a: 0, k: value} / {a: 1, k: [keyframes]}` | full | - | `modules/skottie/src/animator/Animator.cpp:96` | `a` may be omitted. Failures log error 'Could not parse (explicit) static property.' or 'Could not parse keyframed property.' and the property keeps its default. |
| Hold keyframes | `h: 1` | full | - | `modules/skottie/src/animator/KeyframeAnimator.cpp:203` |  |
| Bezier easing | `i: {x, y}, o: {x, y}` | full | - | `modules/skottie/src/animator/KeyframeAnimator.cpp:207` | Linear when either is missing. |
| Per-dimension easing | `i.x / i.y / o.x / o.y as arrays` | partial | no | `modules/skottie/src/SkottieJson.cpp:28` | Arrays are accepted but only the first element is used, so all components of a value share one easing curve. |
| Spatial tangents on 2D properties | `ti, to` | full | - | `modules/skottie/src/animator/Vec2KeyframeAnimator.cpp:245` | Curved motion paths for 2D positions and other 2D values. |
| Legacy end-value keyframes | `e (with s)` | full | - | `modules/skottie/src/animator/KeyframeAnimator.cpp:133` | The last keyframe may omit `s` and inherit the previous `e`. |
| Keyframe ordering | `t must not decrease` | none | yes | `modules/skottie/src/animator/KeyframeAnimator.cpp:168` | A keyframe earlier than its predecessor rejects the whole property with error 'Could not parse keyframed property.' Verified with wmotion-render. |
| Path morphing with changing vertex count | `sh keyframes of different lengths` | none | yes | `modules/skottie/src/animator/ShapeKeyframeAnimator.cpp:85` | All path keyframes must match the first one's vertex count; otherwise error 'Could not parse keyframed property.' and no path. |
| Names and identifiers | `nm, mn, ln, cl` | partial | no | `modules/skottie/src/Skottie.cpp:292` | `nm` is used (property-observer context, layer info, external precomp lookup). `ln` and `cl` are never read, and `mn` matters only on effects. |
| Layer paint order | `position in layers[]` | full | - | `modules/skottie/src/Composition.cpp:144` | First layer in the array is on top. Not affected by 3D depth. |
| Unparseable or invalid file | `malformed JSON / bad root params` | none | yes | `modules/skottie/src/Skottie.cpp:384` | Logs error 'Failed to parse JSON input.' or 'Invalid animation params (...)'; an animation with no drawable root logs 'Could not parse animation.' |
| Unknown JSON keys in general | `(any key not listed here)` | none | no | `modules/skottie/src/Skottie.cpp` | Skottie reads keys it knows and ignores the rest without logging; only the dispatch points listed in this inventory report anything. |

## Things authors should know

These are the silent cases most likely to bite: nothing appears in the log, and the picture is simply different.

- **Layer types 7, 8, 10, 11, 12, 14 and anything above 14 draw nothing and log nothing.** That includes adjustment
  layers (12): their effects do not reach the layers below.
- **`hd` on a layer must be the JSON boolean `true`.** `"hd": 1` is ignored and the layer is drawn.
- **`en: 0` on an effect is ignored.** A disabled effect is still applied; remove it from the file instead.
- **Effect parameters are positional.** Skottie reads the Nth entry of the effect's `ef` array; reordering or
  omitting entries changes which value goes where. A recognised effect with no `ef` array is skipped silently.
- **`ef` inside a shape group does nothing.** Effects only work on layers.
- **Mask expansion (`x`) is ignored.** Draw the mask path at its final size.
- **Layer styles use only a few keys.** Shadows read colour, opacity, angle, size, distance; glows read colour,
  opacity, size, choke (and source for inner glow); Color Overlay reads `c` and `so`. Spread, noise, range and blend mode are dropped.
- **Document tracking (`tr`) is supported in m160.** It changes shaping and wrapping; `measure` and `nMeasureText` currently measure zero-tracking text only.
- **Justified text (`j` 3-6) renders centered, and small caps (`ca: 2`) renders as all caps.**
- **Text animator anchor point, skew and fill hue/saturation/brightness are ignored.**
- **Time stretch (`sr`) only works on precomp layers.** Bake the stretch into the keyframes of other layers.
- **3D position keyframes move in straight lines** (`ti`/`to` are ignored on 3D layers), and **auto-orient is 2D only**.
- **Per-dimension easing uses the first component's curve for all components.**
- **Polystar roundness (`is`/`os`) is ignored**; stars and polygons always have sharp corners.
- **A gradient without `g.p` makes its shape disappear**, with no log entry.
- **Fill rule: only `r: 1` is non-zero.** Any other value, including 0, is even-odd.
- **`cl`/`ct` (collapse transformations), `mb` (motion blur) and markers have no effect.**
- **Split position must be written as `p: {"s": true, "x": ..., "y": ...}`.** Top-level `px`/`py` are not read.
- **A track matte source stays visible unless it has `td: 1` or `hd: true`.**
- **A mask used as a text path still masks the layer** unless its mode is `"n"`.

Logged, and therefore easy to catch in the report: unknown shape types (`zz`, `tw`, `no`), mask modes `l`/`d`,
`tt` above 4, `bm` above 17, unsupported effects and layer styles, expressions, unresolved slot ids, fonts that are
not registered, unknown font names, expression text selectors and out-of-order keyframes.
