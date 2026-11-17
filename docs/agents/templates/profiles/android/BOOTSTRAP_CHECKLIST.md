# Android Bootstrap Checklist

## Project and Build Graph

- Read `settings.gradle[.kts]`, root/module build files, version catalogs, convention plugins, wrapper
  configuration, and CI scripts.
- Record AGP, Kotlin, Compose, JDK, Gradle, compile/min/target SDK, namespace/application ID, variants,
  product flavors, code generation, lint, R8/ProGuard, packaging, and signing ownership.
- Generate one guide per active first-party Gradle module or an allowed explicit exemption.

## Entry Points and Ownership

- Inspect merged/source manifests for launcher Activities, deep links, Services, Receivers,
  Providers, Workers, wallpaper components, and custom application/process declarations.
- Trace navigation, ActivityResult, permissions, SDK UI, background components, and system UI to
  actual completion evidence.

## Concurrency and Lifecycle

- Inventory Main, coroutine scopes/dispatchers, executors, Binder/SDK callbacks, Workers/Services,
  media/decoder/render/GL threads, and lifecycle owners.
- Record ordering semantics, cancellation, stale generation/token rejection, configuration change,
  process death, late callbacks, and terminal resource release.

## Data, Assets, Security, and Privacy

- Inspect repositories, Room/DataStore/files/preferences, schema migrations, backup rules, network
  APIs, asset packs/CDN, `FileProvider`, URI grants, secrets, logs, analytics, and Data Safety inputs.
- Validate exported components, incoming Intents/deep links, parcelables/serializables, pending
  intents, permission ownership, path containment, and sensitive-data exclusions.

## Verification

- Discover the narrowest affected Gradle compile/test/lint/schema/asset tasks.
- Do not run release bundle/signing tasks by default.
- Manual QA identifies APK/build variant, device/API, workflow, expected result, and evidence.
