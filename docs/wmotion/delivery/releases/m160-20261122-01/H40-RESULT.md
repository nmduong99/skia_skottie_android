# H40 result and Foundation coordinator handoff

Lock **m160-20261122-01** in the shared fork store, `skottie_player/releases/m160-20261122-01/`.
Manifest SHA-256 is `1ad05408413c0e15c3f7b65608f1db301922934814d2e3ca7236ff3b08dd4c26`.
The recommended pointer selects it. The CPU tool and all three Android ABIs were built from clean
source `3afc3e02da6ef02dbd5e1527a56fd7002a51b4d6` on `h40/runtime-api-completion`.
Base is fork main `2cfd5a62fc1d6b183d47a0c48330f317f205e89d`. Foundation order is
`304deb0`. Foundation owns its lock and Kotlin declarations.

| Lock input | SHA-256 |
|---|---|
| `linux-x64/cpu/wmotion-render` | `9e76585dba5f149d3bacd938b1ce67fdddabae2f8902dfa5951f95cc672a621a` |
| `android/arm64-v8a/libskottie_android.so` | `ca1937cd735c93085b57022847e983ef0c6e7b3ad17677f502f081ba6362fb8f` |
| `android/armeabi-v7a/libskottie_android.so` | `664134ea97a42a4da0ed4dca82497cf2062edb764feee08490badf1f4ce1ba97` |
| `android/x86_64/libskottie_android.so` | `21532ca04ca920f2ab46135bc9ab8b0b6a9a5aac0cc0e1b8a5b2db99369469ee` |

The [manifest](release.json) records the sizes and SHA-256 hashes of all 28 payloads including
unstripped symbols. The publisher verified its staging directory. Rehashing the published copy
passed, and its executable reproduced all 13 product-card PNGs against the previous release.

## New JNI calls

Package `com.dw.skottie.gl`, object `SkottieRuntimeNative`.

```kotlin
external fun nSetSlotTextValue(animation: Long, slotId: String, patchJson: String): Boolean
external fun nGetSlotValue(animation: Long, type: String, slotId: String): String?
external fun nSetLayerSkew(animation: Long, layer: String, degrees: Float, axisDegrees: Float): Boolean
external fun nSetSystemFontFallback(resources: Long, enabled: Boolean): Boolean
external fun nMeasureTextWithAscent(resources: Long, fontName: String, text: String,
    fontSize: Float, lineHeight: Float, boxWidth: Float, boxHeight: Float,
    align: Int, resize: Int, ascent: Float, out: FloatArray): Boolean
```

```text
Java_com_dw_skottie_gl_SkottieRuntimeNative_nGetSlotValue
Java_com_dw_skottie_gl_SkottieRuntimeNative_nMeasureTextWithAscent
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetLayerSkew
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetSlotTextValue
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetSystemFontFallback
```

The [H40 contract](../../../contracts/H40-runtime-api.md) lists every text field, enum, unit,
retained default, failure return and an executable example job. Host `render.slots` applies
ordered typed edits before the first seek. The report lists markers. Optional `fonts[].fallback`
applies to render and measure, and `measure.items[].ascent` takes pixels.

Size changes scale line height and first-line ascent. A new face uses the supplied ascent
percentage of the final size or zero for measured ascent. Explicit pixel overrides win.
A registered or embedded primary remains first. Missing characters use Android's system faces
or the host job's explicitly marked files in order. Android opt-out precedes animation creation.

Decorators are `wordHighlight` and `lineHighlight` (color, padding, radius), `underline`
(color, thickness, offset) and `progressUnderline` (also startSeconds and endSeconds).
For a highlight, use a plain, uniquely named root text layer, a unique text sid, and
`ks.o.k = 99` or another live percentage in (0, 99]. Full restrictions are in the contract.
The layer opacity gives m160 a transparent saveLayer before the callback paints with DstOver.
Unverified isolation skips the boxes and logs the slot id. A general pre-glyph callback,
arbitrary opaque-layer backgrounds and decorator-expanded scene bounds would require upstream
support for those semantics. This delivery implements the owner-approved isolated case entirely
in the overlay. Bounds-dependent clipping, effects and culling still use Skottie's glyph bounds.

## Verification

- **35 passed, 0 failed, AC-19 deferred.** Mint 22.3 x86_64, clang 18, NDK 28.2.13676358.
  CPU linkage and the glibc 2.38 floor were checked locally. The clean-distribution test has no
  Docker/Podman runner on this machine. [Acceptance output](acceptance-results.txt).
- Six jobs compared to H35A, 70/70 matching PNG bytes and filenames, identical measure output.
  All five render reports differ only by the added markers after excluding tool identity and timings.
- For each stripped ABI, `llvm-nm -D --defined-only` matched the expected 42 exports. All 37
  previous names and ordered JNI argument/return types matched H35A. All LOAD alignments
  are at least 0x4000 and every GNU_RELRO ends on a 16 KB boundary.
  `git diff --name-only 2cfd5a62fc..HEAD` contains only the two authorized trees.
- The [CPU hook test](../../../../../skottie_player/wskottie_render_tool/tests/RuntimeHooksTest.cpp)
  checks full text round-trip, all typed getters, atomic rejection and visibility changes.
  [Job tests](../../../../../skottie_player/wskottie_render_tool/tests/checks_h40.py) compare four
  slot-versus-rebuild multiline rasters with and without authored ascent. They check primary/missing
  glyph selection, reverse karaoke seeks and isolated/unisolated highlights on a patterned image.
- On physical Samsung SM-G988B (arm64) and SM-A115F (ARMv7), the release JNI library passed a
  [standalone EGL probe](../../../../../skottie_player/wskottie_render_tool/tests/H40DeviceProbe.java).
  It reads actual pixels for skew, skew axis, isolation and a color emoji, toggles system fallback
  and reads text/ascent values. On-device library hashes matched the table. This probe does
  not exercise Foundation playback, app integration or its full M-N1 contract suite.

## Host cost of isolation

Median CPU draw time per frame on Intel Core i5-10400, 720×1280, two lines at 54 px, 120 frames,
one warm-up and seven rotating measured runs per variant. The interval includes canvas clear, seek
and draw. PNG output was disabled. The same underline holds fragment layout constant across
the two opacity settings. [All timings](highlight-cost.json).

| Scene | Underline, 100% | Underline, isolated at 80% | Word highlight, isolated at 80% |
|---|---:|---:|---:|
| Caption on a cleared surface | 0.209 ms | 0.350 ms | 0.442 ms |
| Caption over scaled image | 6.919 ms | 6.834 ms | 7.002 ms |

In the text-only scene, isolation added 0.141 ms/frame and replacing the isolated underline
with word boxes added a further 0.092 ms/frame. With the image, the isolation-only delta
fell within run-to-run variation. These CPU figures do not establish a phone frame budget.

## Reproduction

From the fork root at the recorded source commit:

```sh
python3 skottie_player/wskottie_render_tool/build.py --jobs 4
third_party/ninja/ninja -C out/wskottie_render_tool/linux-x64 wmotion-runtime-hooks-test
python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py --ndk /home/dw/Android/Sdk/ndk/28.2.13676358
python3 skottie_player/wskottie_render_tool/tests/compare_revisions.py --baseline skottie_player/releases/m160-20261121-01/linux-x64/cpu/wmotion-render --candidate skottie_player/releases/m160-20261122-01/linux-x64/cpu/wmotion-render --out /tmp/h40-fresh-comparison
```

The [benchmark](../../../../../skottie_player/wskottie_render_tool/tests/benchmark_highlight.py)
takes `--tool <published executable>` and optional `--text-only` at the evidence commit.
For the device probe, compile the Java fixture against android.jar, dex the two classes with
D8 (min API 24), and push the jar, the matching library, runtime-hooks.json and NotoSerif-Regular.ttf
to a fresh shell-owned directory on the phone. Run
`CLASSPATH=<dir>/probe.jar app_process /system/bin com.dw.skottie.gl.H40DeviceProbe <dir>`.
