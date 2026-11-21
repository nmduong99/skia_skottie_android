# H35A producer result and handoff to H35B

Lock `skottie_player/releases/m160-20261121-01/` for the CPU host and three Android ABIs.
The local recommended pointer selects this release. Both products come from clean fork source
`3d55b3e3175bd0cadf110b90fc430075a9a6a7b2` on `main`, based on
`8ff5c75ee7e30aaf07d55cb29a6381c75ed3f41e`. Foundation work order `8477b7f` and ADR-067
assign the Kotlin declarations and adoption tests to H35B. The duplicate fork Kotlin file was deleted.

| H35B lock input | SHA-256 |
|---|---|
| `release.json` | `b08d1a1a549fa21b5cb08516a7b33f3846843650977a0c19b3909535dd33b903` |
| `android/arm64-v8a/libskottie_android.so` | `99a846fd1e7f7d9bef6e24235bbbf1401a10350aae8281b05c856d5d257b9e7b` |
| `android/armeabi-v7a/libskottie_android.so` | `e0e909085774866f9579e966fda50977065f865d422ce466741461800e46165e` |
| `android/x86_64/libskottie_android.so` | `23e007f07b0b297068339d57a7f3ccaadeb4f9b07c017114e59b1329ff7cc4a7` |
| `linux-x64/cpu/wmotion-render` | `1be8e2781d3b8b24dd6d6539718a2251aeaa35acadba6c50aec01af21b140636` |

The [release manifest](release.json) identifies every payload file by SHA-256 and byte count,
including three unstripped libraries, the test template and acceptance output. The published
copy was independently rehashed and its host reproduced all 13 product-card PNGs.

## New declarations for Foundation

Merge these declarations into the existing object. No new library name, package or version query
is needed. The [runtime contract](../../../contracts/H35A-runtime-hooks.md) specifies JSON fields,
time units, text edit defaults, alignment values, resource registration, thread and lifetime rules.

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

## Hook decisions and exported symbols

The [m160 inventory and ExternalLayer evaluation](../../../contracts/H35A-runtime-hooks.md#m160-hook-inventory-and-decisions)
records the decision for each hook. Android retains the per-animation SlotManager, collects
composition markers at build time and exposes the five typed setters and two lists.
ExternalLayer and its interceptor remain deferred. Expressions remain disabled.

Compared `llvm-nm -D --defined-only` on the stripped libraries in `m160-20261120-02` and
this release for each ABI. All 30 previous names remain. The complete previous JNI declarations
(return and ordered arguments) also match the source baseline. The seven added exports have the
same signatures on all three ABIs. Each ELF LOAD alignment and RELRO end meets 16 KB.

```text
Java_com_dw_skottie_gl_SkottieRuntimeNative_nListMarkers
Java_com_dw_skottie_gl_SkottieRuntimeNative_nListSlots
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetSlotColor
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetSlotImage
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetSlotScalar
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetSlotText
Java_com_dw_skottie_gl_SkottieRuntimeNative_nSetSlotVec2
```

## Verification

Mint 22.3 x86_64, glibc 2.39, host clang 18.1.3, NDK 28.2.13676358, GN 2175, Ninja 1.12.1.

- **30 passed, 0 failed, 1 not run.** AC-20 rebuilt all three ABIs. AC-19 verified local linkage
  and the glibc 2.38 floor. Its clean-distribution run remains deferred (no Docker/Podman runner).
  H35A device JNI/GL behavior and Foundation adoption are consumer gates. [Acceptance output](acceptance-results.txt)
- The [sid template](../../../../../skottie_player/wskottie_render_tool/tests/fixtures/runtime-hooks.json)
  feeds one animation to the production builder and layer observer. At fixed draw time the CPU
  test checks each slot type, including separate pixel changes for text, font, size, box and both
  alignments. Image replacement/removal propagates through the rebound registration. Marker
  checks cover a nonzero in-point, escaping, duplicates, zero duration and a malformed record.
  [Executable test](../../../../../skottie_player/wskottie_render_tool/tests/RuntimeHooksTest.cpp)
- Six contract jobs against the previous release produced 70 byte-identical PNGs. Render reports
  matched after excluding tool identity and timings. Measured values matched. The host CLI and job
  schema remain v1. Slot mutations run in the host tool's separate GN test executable.

From the fork root, the following commands reproduce the build and checks at the source commit.

```sh
python3 skottie_player/wskottie_render_tool/build.py --jobs 4
third_party/ninja/ninja -C out/wskottie_render_tool/linux-x64 wmotion-runtime-hooks-test
python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py --ndk /home/dw/Android/Sdk/ndk/28.2.13676358
```

Publication used `publish_release.py` with the clean CPU dist directory, rebuilt Android
stripped/unstripped pairs staged under `out/h35a-publish/native`, and the recorded acceptance log.
The release store is local to the shared checkout. Foundation owns its lock and Kotlin source.
