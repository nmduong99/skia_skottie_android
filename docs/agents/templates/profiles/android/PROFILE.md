# Native Android Profile

Apply this profile to native Android projects built with Gradle/Android Gradle Plugin. It refines the
universal core without replacing its semantics.

## Build Units

Create a guide for every active first-party Gradle module, including application, library, dynamic
feature, JVM/KMP-support, build-logic, demo/sample, SDK integration, and tooling modules when present.
Generated/vendor-only modules may use the core short-form exemption. A source directory is not a
module unless verified by Gradle settings/build logic.

## Platform Concepts

| Core term | Android interpretation |
|---|---|
| UI/main isolation | Android Main Looper / `Dispatchers.Main` |
| Entry point | Activity, deep link, Service, Receiver, Provider, Worker, wallpaper/service component |
| External system UI | ActivityResult, picker, permission UI, settings, wallpaper chooser, SDK UI |
| Lifecycle | process, Activity/Fragment, Compose, Service/Worker, Surface/media/render owner |
| Build configuration | variant, build type, product flavor, manifest/resource merge |
| Distribution | APK/AAB, signing config, Play track/other store |

## Required Platform Reviews

- Main-thread ANR/deadlock and lifecycle-aware coroutine collection.
- Configuration change and process-death restoration.
- Stable identity and persisted permission for external `Uri`/picker results.
- Manifest merge, exported component, Intent/deep-link and pending-intent security.
- Service/Worker/background restrictions and notification/foreground-service policy.
- Resource/cache invalidation, especially media/GL/EGL/Surface lifecycles when used.
- SDK, permission, Data Safety, backup, signing, R8/consumer rules, and release boundaries.

Do not add renderer, CameraX, Media3, WorkManager, Hilt, Compose, or another library rule unless the
project actually uses it.
