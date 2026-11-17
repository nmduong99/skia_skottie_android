# Gradle unit: :democompose

Owner: Android demo maintainer. Root: `skottie_player/SkottieAndroid/democompose/`.
Included application; Android application, Kotlin, Compose compiler and parcelize plugins.
Namespace/application ID `com.bstech.democompose`; exported launcher `.MainActivity`.

## Ownership and public workflow

- `MainActivity`, `ui/`, `SkottieViewModel`, `model/` own demo navigation, selected project data,
  JSON/image picker UI and playback. Depends on `:DwSkottie` via implementation.
- User selects JSON, parser discovers image slots, image picker supplies replacements, wrapper
  renders the resulting content. `README_LOTTIE_REPLACER.md` describes the existing demo intent.
- State lives in Compose/ViewModel memory; actions are pick/replace/play. Results include parsed
  asset lists, visible frames and UI error text. Durable restore/version/migration is not promised.
- JSON parse runs in IO under remembered coroutine scope; image callback reads current asset
  list. No explicit request-generation guard was seen. Preserve initiating document/asset identity
  in future changes; ignore disposed/obsolete results.
- Player release is wired through the demo's lifecycle/Compose code to the wrapper queue.
  Context replacement and cancellation are not device-verified. See [lifecycle](../ANDROID_LIFECYCLE.md).
- Manifest requests media/storage permissions and enables backup; no explicit service/deep link.

## Build and verification

minSdk 24, compile/target 35, Java/Kotlin 11, Compose/ViewBinding/BuildConfig enabled; release
minification true. Existing BOM declaration is a configuration risk in [build guide](../BUILD_TOOLING.md).
Narrow compile: `./gradlew :democompose:compileDebugKotlin` from Gradle root.

If changed, verify selection cancellation, successive JSON loads, wrong image count, playback,
navigation/disposal and recreation on a named device/build. Native-v1 tests are not implemented
merely because this demo exists. No authored implementation file above 500 lines found here.
