# Host tool notes

Producer notes for `wmotion-render`, deliverable 3 of the
[host render tool contract v1](../../docs/wmotion/contracts/skottie-host-render-tool/README.md).
Updated 2026-11-18 for the paired m160 upgrade. Nothing here was measured on a device.
See [upgrade evidence](../../docs/wmotion/delivery/SKIA_M160_UPGRADE.md).

## Build identity

| Fact | Value |
|---|---|
| Fork branch / commit built | `integration/skia-m160` / `40615ba14709bb190e89300c1f0b19ecb08798be` |
| Android source / historical reference | Paired m160 sources at the build commit above; foundation has staged both ARM libraries, with M-N1 device validation pending; m151 artifacts remain archived |
| Upstream Skia merge base | `90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, milestone 160 |
| Changes to upstream files | None. `git diff 90f942bba5 -- . ':!skottie_player' ':!docs/wmotion' ':!AGENTS.md'` is empty |
| Executable | `wmotion-render`, 19,571,928 bytes, not stripped |
| SHA-256 | `da1fdaf83fe6dcc49a5989d4295c2bde788568224ffdba793e369b78f0863acf` |
| Unicode backend | ICU (`icu`), the same as the Android build |
| Build machine | Linux Mint 22.3 (Ubuntu 24.04 base), x86_64, glibc 2.39 |
| Compiler | Ubuntu clang version 18.1.3 (1ubuntu1), libstdc++ from GCC 13 |
| GN / Ninja | 2175 (b2afae122eeb) / 1.12.1 |
| Lowest glibc the executable needs | 2.38 (highest versioned symbol it imports) |

The commit above holds the sources. These notes, the sample outputs and the feature inventory
were committed after it; the executable was not rebuilt for those documentation commits.

`ldd`:

```text
linux-vdso.so.1
libstdc++.so.6 => /lib/x86_64-linux-gnu/libstdc++.so.6
libm.so.6 => /lib/x86_64-linux-gnu/libm.so.6
libgcc_s.so.1 => /lib/x86_64-linux-gnu/libgcc_s.so.1
libc.so.6 => /lib/x86_64-linux-gnu/libc.so.6
/lib64/ld-linux-x86-64.so.2
```

Only the C and C++ runtime. No fontconfig, GL, EGL, Vulkan, X11 or Wayland library is linked.

## Commands

```sh
python3 skottie_player/wskottie_render_tool/build.py --sync     # fresh clone
python3 skottie_player/wskottie_render_tool/build.py            # afterwards
python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py --ndk <Android NDK r28+>
```

`build.py` runs `gn gen out/wskottie_render_tool/linux-x64
--root-target=//skottie_player/wskottie_render_tool` with the arguments below plus
`wmotion_fork_commit`, builds `wmotion-render` with ninja and copies it to
`dist/linux-x64/cpu/` next to `build-info.json`.

`args/linux-x64.gn`:

```gn
is_official_build = true
is_component_build = false
target_cpu = "x64"
skia_enable_tools = false
skia_enable_ganesh = false
skia_enable_graphite = false
skia_use_gl = false
skia_use_vulkan = false
skia_use_dawn = false
skia_use_x11 = false
skia_use_fontconfig = false
skia_enable_skottie = true
skia_enable_pdf = false
skia_enable_svg = false
skia_enable_skparagraph = false
skia_use_dng_sdk = false
skia_use_piex = false
skia_use_perfetto = false
skia_use_libjxl_decode = false
skia_use_lua = false
skia_use_partition_alloc = false
skia_use_libjpeg_turbo_decode = true
skia_use_libpng_decode = true
skia_use_libwebp_decode = true
skia_use_wuffs = true
skia_use_libjpeg_turbo_encode = false
skia_use_libpng_encode = true
skia_use_libwebp_encode = false
skia_use_freetype = true
skia_use_harfbuzz = true
skia_use_icu = true
skia_use_expat = false
skia_enable_fontmgr_custom_empty = true
skia_use_system_freetype2 = false
skia_use_system_harfbuzz = false
skia_use_system_icu = false
skia_use_system_libjpeg_turbo = false
skia_use_system_libpng = false
skia_use_system_libwebp = false
skia_use_system_zlib = false
cc = "clang"
cxx = "clang++"
```

`skia_enable_ganesh = false` is this milestone's switch for a CPU-only build.
The host keeps Expat disabled. Obsolete `skia_use_libavif` was removed for m160.

## The five decisions

| # | Question | Decision |
|---|---|---|
| 1 | Platforms besides Linux x86_64 | None. Sources use the C++ standard library (`std::filesystem`, streams) and no POSIX-only call |
| 2 | CPU or GPU | CPU. GPU is evaluated later, after the paired Skia upgrade (ADR-003) |
| 3 | Fork commit to build from | Initial m151 reference `a46b40d2b3`; paired m160 upgrade pinned in ADR-007 and the identity table above |
| 4 | Starting point | The Android runtime's JNI-free code, moved into `skottie_player/wmotion_core/` and compiled by both products. `SkottieTool.cpp` was read for the raster loop only |
| 5 | Where the executable lives | Outside the foundation repository. `build.py` stages it in `dist/linux-x64/cpu/` (git-ignored) for local builds. Foundation resolves the executable under `skottie_player/releases/` from its lock |

## Deviations from the contract, with reasons

1. **Folder and build root.** Code is in `skottie_player/wskottie_render_tool/` and
   `skottie_player/wmotion_core/`, not `wmotion_host/`, and root `BUILD.gn` is not modified: the
   tool has its own GN root, as the Android library does (owner decision, ADR-002).
2. **No font manager on the builder.** The contract's sketch calls `setFontManager`. The Android
   runtime does not, and the tool uses the very same builder function, so it does not either.
   Skottie's family-name fallback only runs when a font manager is set; with none, a font that
   is not registered and not embedded stays missing, as on the device. The custom empty FreeType
   manager is still what turns font files into typefaces and what the shaper receives.
3. **SkResources debugging edits.** They no longer exist at `a46b40d2b3`: `SkResources.cpp` is
   upstream's. The tool only reaches it for `data:` URIs (decode cap 2048x2048, linear sampling).
   Registered images are decoded by the tool at their stored size.
4. **`frames/` cleaning.** The tool removes `frames/NNNN.png` and `sheet-NN.png` from an earlier
   run and removes `frames/` only when that leaves it empty. Any other file is kept, in `frames/`
   too, so the tool never deletes something it did not write.
5. **Unusable job in `measure`.** It writes `report.json` with `ok: false` and the error, like
   `render`; the contract names that file only in general terms.
6. **Sheet geometry that cannot hold.** When `columns` cells of `min(160, frame width)` pixels
   do not fit `maxEdge`, the job is rejected (exit 2) instead of writing cells narrower than
   the contract allows. `columns` must be 1..64 and `maxEdge` 64..16384.
7. **Strictness beyond "unknown fields".** A field written twice, a font name or asset id
   registered twice and a measure id used twice are errors (exit 2).
8. **Log sources.** The shared runtime's messages (missing font, missing image, duplicate layer
   name) appear with source `tool`. An image asset no layer refers to is never requested by
   Skottie; the tool adds the same message for it. `skottie` is only Skottie's own logger.
9. **Explicit times (H26).** The host locates the numeric tokens at `frames.times` and
   converts them directly with `std::from_chars(double)`. On a range error, C-locale
   `strtod` distinguishes underflow to signed zero from overflow to infinity. Numeric
   placeholders let skjson validate the structure even outside its float exponent range.
   Other numeric fields retain their skjson representation. Report and sheet labels follow
   Skottie's binary32 absolute composition time and exclusive out-point as specified in
   the [v1 contract](../../docs/wmotion/contracts/skottie-host-render-tool/README.md).
10. **`count` above the document's frame count**, an output over 4096 pixels and a document of
    more than 20000 frames under `all` are found after loading; the report then has `ok: false`
    with the error and the document facts, and the exit code is 2.

Choices the contract left to the producer: transparent frames are shown on flat mid grey
(`#FF808080`) in sheets; labels are 5x7 dot glyphs drawn as rectangles, two pixels per dot when
the cell is at least 200 pixels wide; PNG is written with all filters enabled and zlib level 6;
one worker thread.

## What an author or caller should know

- **Only `\r` breaks a line in Skottie.** A `\n` inside a document's text is drawn as a
  missing-glyph box on the same line, and Skottie logs "Missing 1 glyphs for ...". `measure`
  (and Android `nMeasureText`, `nSetLayerText`) turn `\n` and `\r\n` into `\r` since
  `cbad77aa3c`; text written into a Lottie file by hand gets no such help.
- **`lineCount` is the real line count** since `cbad77aa3c`. Before, `measure` and Android
  `nMeasureText` always answered 1. The fix shapes with `kFragmentGlyphs`; bounds, scale and
  missing glyphs were measured identical with and without it on 160 cases.
- **Shrink-to-fit (`rs: 2`) re-wraps.** Skottie searches for the largest size whose wrapped text
  fits the box height, so shrunk text can take more lines than at full size, and one word wider
  than the box shrinks the whole text until the word fits.
- **`fFamily` does not matter on this path.** Fonts resolve by `fName` through the resource
  provider. The samples load with `fFamily` "NotoSerif" although the file's family name is
  "Noto Serif".
- **An image is drawn at the asset's declared size** whatever its pixel size; the report warns
  when the aspect ratio differs by more than 1%.
- **Expressions are not evaluated.** Skottie logs "Expression encountered but ExpressionManager
  not provided." and uses the property's plain value. An unknown effect is logged as
  "Unsupported layer effect: <match name>". `SUPPORTED_FEATURES.md` lists the rest.
- **`coverage` compares with the cleared background**, so a layer painted in exactly the
  background color does not count. The product-card sample reports 0.994 for that reason.
- **CPU and GL can differ** in blur, in the edges of anti-aliased shapes and text, and in image
  filtering at large scale factors. The tool's pixels are a reference for layout, order,
  presence and timing, not a byte-level prediction of the device.
- **The font fixture is Noto Serif 2.004.** A phone's `/system/fonts/NotoSerif-Regular.ttf` can
  be another version; text may then differ slightly between the tool and the device.

## Historical m151 speed on the build machine (12 cores, one used)

| Job | Wall time |
|---|---|
| Product card, 12 frames at 0.25, one sheet | 0.14 s |
| Product launch, 12 frames at 0.25, one sheet | 0.20 s |
| Film, 24 frames at 0.25, two sheets | 0.36 s |
| Film, all 540 frames, numbers only | 0.6 to 0.9 s |

## Migration behavior

Document `tr` is now supported by Skottie and changes text layout; `measure`/`nMeasureText` have
no tracking argument and measure at zero tracking. Color Overlay style now binds `c` and `so`;
other style keys remain unsupported. Three focused upgrade cases pass on m160. On all six supplied
jobs, 70 PNGs are byte-identical to m151; reports match excluding `tool` and `timings`, and measure
results match exactly. This is not device/GPU parity or a general guarantee for every document.

## Acceptance

`acceptance-results.txt` records **26 passed, 0 failed, 1 not run**: 20 contract checks, four
rule cases and three focused upgrade cases. AC-20 rebuilds all three Android ABIs and checks the
exact 30 exported names; each also passes 16 KB alignment checks. AC-19 clean Debian/container
execution remains owner-deferred, so the runner returns 3. Local linkage lists only C/C++ runtime
libraries and the glibc floor is 2.38. Android device behavior remains a separate owner gate.

## H40 CPU jobs

The [H40 contract](../../docs/wmotion/contracts/H40-runtime-api.md) adds registered fallback files, pre-seek slot edits, ascent-aware measurement and marker reports. It supersedes the original builder font-manager decision for opted-in jobs.
