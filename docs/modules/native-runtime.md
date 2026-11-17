# Build unit: native Android runtime

Owner: native fork maintainer. Consumers: external foundation `:wskottie`, legacy GL JNI consumers.
Verified against `a46b40d2b3` via Git objects, 2026-11-17; this unit is not checked out yet.

## Build and files

- GN root `//skottie_player/wmotion`; target `:libskottie_android`.
- `skottie_player/wmotion/BUILD.gn`, `build.py`, `args/*.gn`, `exports.map`, `BUILD_NOTES.md` own
  native packaging. [Build guide](../BUILD_TOOLING.md) owns commands and prerequisites.
- `SkottiePlayer/SkottieRuntime.cpp`: 22 runtime JNI methods, resources, logger, observer, text.
- `SkottiePlayer/glSkottie.cpp` plus resource provider/json11: eight legacy GL JNI methods.
- `wmotion/SkottieRuntimeNative.kt`: contract declaration delivered to consumers, not automatically
  a compiled source of the in-repo Gradle `:DwSkottie` module.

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

Resource mutations are serialized by the caller with construction/drawing. Image slots are live;
borrowed textures remain caller-owned. Typeface lookup is registered `fName`, data URI, then none.
Custom-empty FreeType + HarfBuzz + ICU is the selected baseline configuration, with no system fallback.

## Planned extraction boundary

Move cohesive JNI-free implementations into `wmotion_core/` for both producers to compile.
Keep GL/JNI/Bitmap conversion in Android. Do not copy or reimplement text/resource semantics in host.
Existing logger ignores JSON detail and truncates/caps messages; host needs a structured sink.
Design sink separation so the Android `nTakeLog` result remains compatible. Runtime lookup and
observer behavior also need source-backed parity checks before and after moving them.

## Evidence and gaps

Prior BUILD_NOTES reports three ABIs, 30 exports and 16 KB alignment. Device checks 1–15 are explicitly
not run there. This session did not verify binaries/builds or foundation device behavior.
Verification after extraction: same-config Android rebuild, exact exported-name diff, ABI/alignment,
behavioral fixtures and owner device comparison. See host acceptance check 20.

The 954-line runtime is first-party source debt; proposed cohesive split is in
[SOURCE_SIZE.md](../SOURCE_SIZE.md). No broad legacy rewrite belongs in host v1.
