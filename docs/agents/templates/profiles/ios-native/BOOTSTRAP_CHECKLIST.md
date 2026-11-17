# Native iOS Bootstrap Checklist

## Workspace, Targets, Packages, and Build Graph

- Inspect `.xcworkspace`, `.xcodeproj/project.pbxproj`, shared schemes, `.xcconfig`, package
  dependencies, `Package.swift`, resource bundles, build phases, CI scripts, and dependency manager
  files actually present.
- Record Xcode/Swift version policy, deployment targets, platforms/devices, configurations, schemes,
  destinations, Swift language/concurrency settings, modules/products, code generation, static
  analysis, linker flags, signing, entitlements, and archive/export ownership.
- Generate one guide per active first-party Xcode target and Swift package or an allowed explicit
  generated/vendor-only exemption.

## Entry Points and Ownership

- Find SwiftUI `@main App`, `UIApplicationDelegate`, `UISceneDelegate`, URL/universal-link handlers,
  notification handlers, background tasks, app intents, and all extension entry points.
- Trace navigation, pickers, permissions, delegate/completion APIs, SDK/system UI, and extension/app
  handoffs to their real completion evidence.
- Identify SwiftUI versus UIKit ownership and bridging/coordinator boundaries.

## Concurrency and Lifecycle

- Inventory `MainActor`, custom actors, `Task`/task groups, detached tasks, async sequences/streams,
  continuations, queues/operations, Combine/callback/delegate sources, background tasks, media/Metal
  contexts, and cancellation owners.
- Record actor isolation, `Sendable` crossings, ordering semantics, stale request identity,
  scene/process termination, late callbacks, extension deadlines, and terminal release.

## Data, Assets, Security, and Privacy

- Inspect UserDefaults, files, Keychain, Core Data/SwiftData, schema migrations, CloudKit/iCloud if
  used, backup exclusions, network APIs, asset catalogs/resource bundles, downloaded content,
  privacy manifests, Info.plist usage descriptions, entitlements, app groups, and logs/analytics.
- Validate URL schemes/universal links, incoming user activities/notifications, security-scoped URLs
  and bookmarks, file coordination/path containment, Keychain access groups, ATS/WebKit policy, and
  sensitive-data exclusions.

## Verification

- Discover the narrowest `xcodebuild` or `swift build/test` command per affected target/package,
  scheme, configuration, SDK, and simulator destination.
- Do not archive, export, sign, upload, or modify provisioning by default.
- Xcode previews are design feedback, not runtime acceptance evidence.
- Manual QA identifies build/configuration, device/simulator and OS, workflow, expected result, and
  retained evidence.
