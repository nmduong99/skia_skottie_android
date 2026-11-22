# Build unit: wmotion core

Owner: native fork maintainer. Consumers: `//skottie_player/wmotion` (Android library) and
`//skottie_player/wskottie_render_tool` (Linux host tool). Label `//skottie_player/wmotion_core`,
a `skia_source_set`; it has no output of its own. Extracted from `SkottieRuntime.cpp` on 2026-11-17.

Purpose: the rules that decide what a document shows exist once, so the host tool draws and
measures what the device does. Nothing here knows about JNI, GL, files, jobs or reports.

## Files

| File | Owns |
|---|---|
| `Log.h/.cpp` | `LogSink` interface (`onSkottie`, `onRuntime`, `runtimef`) and the Skottie logger adapter |
| `Resources.h/.cpp` | Font manager (custom empty FreeType), codec registration, `Resources` registry, live image slots, `RuntimeResourceProvider`, optional `ResourceLookupListener` |
| `RuntimeHooks.h/.cpp` | Per-animation SlotManager, typed live edits and composition marker collection. [API](../contracts/H35A-runtime-hooks.md) |
| `LayerObserver.h/.cpp` | Editable handles per layer name, kind letters, duplicate-name report |
| `TextMeasure.h/.cpp` | `MeasureText`: the shaping call behind `nMeasureText` and `measure` |
| `AnimationBuilder.h/.cpp` | `BuildAnimation`: the one configuration of `skottie::Animation::Builder` |

## Public boundary

| Surface | Semantics |
|---|---|
| State | `Resources`: fonts by `fName`, image slots by asset id; caller serializes mutation with building and drawing |
| Actions | Register font/image, build an animation, measure text |
| Results | `sk_sp<skottie::Animation>` or null; `TextMeasureResult`; lookup notifications |
| Configuration | None of its own. Lookup order is fixed: registered, `data:` URI, missing |
| Lifecycle | Ref-counted; resources outlive the animations built from them; a listener must outlive the provider it was given |
| Failures | Null animation plus log events; missing resources are logged, never fatal; no exceptions |

Rules:

- At m160, `MeasureText` still measures zero-tracking text. The JNI/host request has no tracking
  field. Rendered Lottie document `tr` is honored by upstream; nonzero tracking is outside the
  current measure/render agreement promise.

- No include of `jni.h`, Android, GLES/EGL or Ganesh headers; no file or network access.
- [H40](../contracts/H40-runtime-api.md) adds an optional character-only manager, deterministic file order on host and Android system glyphs on device. The resource provider still owns primary face lookup.
- Both products use the same full slot codec, decorator registry and per-animation seek clock. The host parses jobs and the Android adapter owns system discovery.
- A sink decides presentation. Core code formats complete messages and never truncates.
- A behavior change here changes the Android library. Follow ADR-005: resolve it with the owner
  first, then rebuild Android and compare exports (host acceptance check 20).

Verification: both products build; `wskottie_render_tool/tests/run_acceptance.py` checks 4, 5, 6,
13, 18 and 20 exercise this unit from the host side. There is no Android device evidence yet.
