# Legacy native and project paths

Owner: fork maintainer; source inspected 2026-11-17, build/runtime health unverified.

| Path | Observed role | Routing rule |
|---|---|---|
| Root `BUILD.gn` `skottie_android` | Working HEAD points at custom GL sources and a missing `DwSkottieSingleton.h` | Do not use as next-phase producer; selected baseline restores upstream's target |
| `skottie_player/BUILD.gn` | Large old copy of a Skia root build definition, also references the missing header | Historical/configuration debt; do not extend or sync this copy |
| `skottie_player/SkottiePlayer.sln`, `SkottiePlayer/*.vcxproj` | Windows project and older renderer/native experiments | No active Windows delivery requirement or verified build; preserve unless specifically tasked |
| `glSkottie.cpp`, `DwImageResourcesProvider.*`, json11 | Legacy eight-function GL JNI implementation | Still linked by the m151 runtime target; preserve behavior |
| `SkottieRunner`/`SkottieAnimation` JNI calls | Separate older Java proxy API | Do not assume symbols exist in the modern library merely because Java compiles |

Current supported producer direction is documented in [native runtime](native-runtime.md).
The new host does not depend on copied BUILD files, Windows EGL setup or legacy proxy classes.
Do not delete old code during documentation/bootstrap. Verify real consumers before future cleanup.
