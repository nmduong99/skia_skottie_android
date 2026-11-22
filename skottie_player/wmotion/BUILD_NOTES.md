# wmotion Skottie runtime — build notes

Implements `docs/wmotion/contracts/skottie-native-runtime.md` (v1) from HDD-Foundation.

## What is here

| Path | Role |
|---|---|
| `../SkottiePlayer/SkottieRuntime.cpp` | Baseline JNI class `com.dw.skottie.gl.SkottieRuntimeNative` (22 original functions across the runtime sources) |
| `../SkottiePlayer/glSkottie.cpp` | Legacy `com.dw.skottie.gl.SkottieNative` (8 functions), unchanged, linked into the same library |
| `BUILD.gn` | The fork's own GN root target, `//skottie_player/wmotion:libskottie_android` |
| `exports.map` | Linker version script: only `Java_*` is exported |
| `build.py` | Sync (optional), generate, build, strip and check every ABI |
| `args/<abi>.gn` | The GN arguments used per ABI (written by `build.py`; NDK path omitted) |
| `../SkottiePlayer/SkottieRuntimeHooks.cpp` | Seven H35A extensions. Foundation owns Kotlin. [Declarations](../../docs/wmotion/contracts/H35A-runtime-hooks.md) |
| `dist/<abi>/libskottie_android.so` | Stripped output (git-ignored) |

Unstripped libraries for symbolization stay in `out/wmotion/<abi>/libskottie_android.so`.

## Why a separate root target

`gn gen <out> --root-target=//skottie_player/wmotion` loads this directory's `BUILD.gn` first
instead of the root one, so the library is defined without editing any upstream file. Merging
google/skia therefore cannot conflict with the build definition. It also allows
`skia_enable_tools = false`; the old `skottie_android` target in root `BUILD.gn` only exists
inside the tools block.

The fork carries no engine patch: `git diff 90f942bba5 -- . ':!skottie_player' ':!docs/wmotion'
':!AGENTS.md'` is empty on the m160 integration. Product code is under `skottie_player/` and
the agent harness is under `docs/wmotion/`. Earlier edits to root `BUILD.gn`,
`.gitignore` and `modules/skresources/src/SkResources.cpp` were reverted on 2026-11-13; as a
result data-URI images on the legacy path use upstream's decode cap again (2048x2048, linear)
instead of the fork's 1280x1280 with nearest sampling. Bound image size on the app side and pass
a Bitmap through `nSetImageBitmap` instead.

## Build

    python skottie_player/wmotion/build.py            # arm64-v8a, armeabi-v7a, x86_64
    python skottie_player/wmotion/build.py --sync     # fresh clone: fetch third_party + ninja first

Requirements: Python 3, `bin/gn`, ninja, Android NDK r28+ (`--ndk` or `ANDROID_NDK_HOME`).

## Recorded build (2026-11-13)

This section and subsequent dated records describe the m151 history. Current m160 build identity,
hashes and gate results are in [upgrade evidence](../../docs/wmotion/delivery/SKIA_M160_UPGRADE.md).

- Skia: milestone 151, fork `main` at the commit containing this file, upstream merge base `76941bbcaf`.
- NDK 28.2.13676358 (clang 19.0.1), host Windows 10 x64, gn 2175, ninja 1.11.1, `ndk_api = 24`.

| ABI | Unstripped | Stripped | gzip -9 | Exported symbols | 16 KB LOAD + RELRO end |
|---|---:|---:|---:|---:|---|
| arm64-v8a | 25,653,536 | 17,908,128 | 6,883,668 | 30 | ok |
| armeabi-v7a | 21,269,896 | 15,103,316 | 6,309,625 | 30 | ok |
| x86_64 | 24,761,712 | 18,076,856 | 6,974,128 | 30 | ok |

Previous arm64 library: 19.0 MB stripped, 7.3 MB gzip, about 2,237 exported symbols.

Size: `.rodata` is 10.2 MB of the arm64 library and 10.9 MB of that input is ICU's data file
(`third_party/externals/icu/common/icudtl.dat`), which skunicode needs for line breaking and
bidi. Code (`.text`) is 6.1 MB. A meaningfully smaller library requires replacing or trimming
ICU; that was not done here.

## Deviations and notes against the contract

1. **Not run on a device.** The libraries compile, link and pass the packaging checks
   (alignment, exports, sizes). None of the behavioral acceptance checks 1–15 has been executed,
   and the device test project (deliverable 5) is not written.
2. **Build definition location.** The contract allowed editing the `skottie_android` source list
   in root `BUILD.gn`; the owner asked for a target that never conflicts with upstream, so the
   target lives here instead and root `BUILD.gn` is not touched by this work.
3. **Fill color handle.** Skottie's observer does not distinguish fill from stroke, so
   `nSetLayerFillColor` drives the first color property Skottie reports inside the layer
   (effects excluded). For a shape with both a stroke and a fill, which one comes first must be
   confirmed on a device.
4. **`nSetLayerText` with a font size** scales line height and ascent by the same ratio, so the
   paragraph keeps its proportions.
5. **`nMeasureText`** passes ascent 0 (the contract's signature has no ascent). With
   `kVisualCenter` alignment this should not move the bounds; unverified.
6. **Direct draw path** is taken for `stencilBits` 8 or 16 (the values Ganesh accepts for a
   wrapped target); anything else uses the internal surface and blit.
7. **Missing image assets** bind to an empty live slot instead of failing the layer, so a later
   `nSetImageBitmap`/`nSetImageTexture` for that id appears without a rebuild. The miss is
   reported through `nTakeLog(animation)`.
8. **Duplicate layer names** are detected through a second layer-level transform.
9. **`nTakeLog(0)`** needs one process-wide log buffer (capped at 64 KB) in addition to the
   state the contract lists as allowed globals. The font manager is a process-wide immutable
   singleton.
10. WebP decoding is now registered alongside PNG/JPEG/GIF.
11. **`nMeasureText` line count** (2026-11-17) is the real number of lines. Until then it was
    always 1, because the text was shaped without `Shaper::Flags::kFragmentGlyphs` and Skottie
    keeps line indices only in that mode. Bounds, scale and missing glyphs did not change
    (measured on 160 cases with the host tool).
12. **Line breaks in `nSetLayerText` and `nMeasureText`** (2026-11-17): `\n` and `\r\n` in the
    text are turned into `\r`, the only character Skottie breaks a line on. Before, a `\n` was
    drawn as a missing-glyph box on the same line. Text inside a document is not touched.
13. **Sources** (2026-11-17): the runtime is split into `SkottieRuntime.cpp`,
    `SkottieRuntimeEdits.cpp`, `SkottieRuntimeJni.cpp` and the JNI-free `../wmotion_core/`, which
    the Linux host tool `../wskottie_render_tool/` compiles as well. Exported names are unchanged.
14. **GL vertex state after `nDraw`** (2026-11-17): on every return after its first GL call,
    `nDraw` leaves vertex array object 0 bound and a divisor of 0 on every vertex attribute index
    (`glVertexAttribDivisor`), on contexts that have vertex array objects and instancing. Ganesh
    draws strokes and some paths instanced and used to leave a divisor of 1 behind, which blanks
    a caller's next ES 2 style draw. Enabled attribute arrays, bound buffers, program, blend,
    scissor and all other state remain whatever Skia left; the caller sets those. Ganesh's
    cached vertex state is invalidated at the same point. The legacy `SkottieNative` surface
    (`glSkottie.cpp`) is unchanged and gives no such guarantee.

## H40 runtime

Character-only fallback uses the Android font manager and vendored Expat at API 24. Five additional JNI exports bring the total to 42. See the [H40 runtime contract](../../docs/wmotion/contracts/H40-runtime-api.md).
