# Legacy native and project paths

Owner: fork maintainer. Routing refreshed against m160; legacy standalone project builds remain unverified.

| Path | Observed role | Routing rule |
|---|---|---|
| Root `BUILD.gn` `skottie_android` | Upstream Skia Android test application; upstream file preserved | Product JNI builds use `//skottie_player/wmotion` |
| `skottie_player/BUILD.gn` | Large old copy of a Skia root build definition, also references the missing header | Historical/configuration debt; do not extend or sync this copy |
| `skottie_player/SkottiePlayer.sln`, `SkottiePlayer/*.vcxproj` | Windows project and older renderer/native experiments | No active Windows delivery requirement or verified build; preserve unless specifically tasked |
| `glSkottie.cpp`, `DwImageResourcesProvider.*`, json11 | Legacy eight-function GL JNI implementation | Still linked by the m160 runtime target; preserve behavior and include the wallpaper consumer in M-N1 |
| `SkottieRunner`/`SkottieAnimation` JNI calls | Separate older Java proxy API | Do not assume symbols exist in the modern library merely because Java compiles |

Current supported producer direction is documented in [native runtime](native-runtime.md).
The new host does not depend on copied BUILD files, Windows EGL setup or legacy proxy classes.
Do not delete old code during documentation/bootstrap. Verify real consumers before future cleanup.
