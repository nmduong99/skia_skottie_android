# Gradle unit: :app

Owner: Android demo maintainer. Root: `skottie_player/SkottieAndroid/app/`.
Included application; Android application + Kotlin plugins. Namespace/application ID
`com.example.skottieandroid`; launcher class `com.dw.skottieandroid.MainActivity`.

## Ownership and state

- `MainActivity`/fragments own navigation and playback examples; `media/` owns MediaStore browser,
  selection and adapters; `base/` owns existing Activity/Fragment infrastructure.
- Depends on `:DwSkottie` via implementation plus AndroidX/Material/Glide/RxJava dependencies.
  No `:androidGpuImage` project dependency was found in this module.
- Public surface is the exported launcher and demo UI, not an SDK. UI state/actions are selection
  and playback; visible frames are completion evidence. Durable editing/schema migration is not
  an established product promise.
- Media permissions and callbacks belong to app UI. Media loader runs via executor; playback GL
  belongs to wrapper. Define initiating identity/cancellation when changing these flows.
- Backup is enabled with template rules. No source service/receiver/provider/deep link declared;
  merged manifest remains unverified. See [lifecycle/data inventory](../ANDROID_LIFECYCLE.md).

## Build and verification

debug/release, ViewBinding/BuildConfig, Java/Kotlin 1.8, minify false. SDK and dependencies are in
[build guide](../BUILD_TOOLING.md). Narrow compile from Gradle root:
`./gradlew :app:compileDebugKotlin`. Device artifact only when needed: `:app:assembleDebug`.

Verify media permission denial/selection, visible playback and view destruction on a named build
and device if those areas change. Existing sample unit/instrumented tests are not renderer coverage.
No authored implementation file above 500 lines was found in this module at bootstrap.
