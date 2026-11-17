# Platform Profiles

Select only profiles applicable to the product repository:

- `android/` for native Android/Gradle projects.
- `ios-native/` for native iOS/iPadOS Xcode/Swift projects.

A true mobile monorepo may select both, but it must maintain separate platform build graphs,
boundaries, verification commands, and routes. Shared domain/contracts can remain in universal core.

Read each selected profile completely. Profile examples are discovery prompts, not verified project
facts or mandatory technology choices.
