# Native iOS Profile

Apply this profile to native iOS/iPadOS projects built with Xcode and Swift/Objective-C. It refines
the universal core without replacing its semantics. It does not describe cross-platform shared-code
projects.

## Build Units

Create a guide for every active first-party Xcode target and Swift package that owns source or a
public boundary: application, framework/library, app extension, widget, share/action extension,
notification extension, intents extension, tests, demo/sample, tooling, and local packages when
present. Schemes and build configurations are build views, not automatically separate ownership
units. Generated/vendor-only units may use the core short-form exemption.

## Platform Concepts

| Core term | Native iOS interpretation |
|---|---|
| UI/main isolation | `MainActor` / main run loop |
| Entry point | SwiftUI `App`, app/scene delegate, URL/universal link, extension, notification/background task |
| External system UI | photo/document picker, share/auth/payment sheet, permission or settings UI |
| Lifecycle | process, scene, SwiftUI view/task, view controller, extension, background task, media/Metal owner |
| Build configuration | target, scheme, configuration, destination, SDK, `.xcconfig` |
| Distribution | archive/export/signing/provisioning/TestFlight/App Store or enterprise path |

## Required Platform Reviews

- `MainActor`, actor isolation, `Sendable`, structured task ownership, cancellation, and continuation
  correctness under the project's Swift concurrency mode.
- SwiftUI state/Observation or UIKit controller/delegate ownership without duplicate sources of truth.
- Scene/background/termination restoration and late delegate/callback behavior.
- Stable identity plus durable/security-scoped access for picker/document URLs where applicable.
- Xcode targets, local Swift packages, resource bundles, app extensions, entitlements, app groups,
  signing, and scheme/configuration boundaries.
- URL schemes/universal links, privacy manifest/usage descriptions, Keychain, ATS, backup, logging,
  and sensitive-data handling.
- Core Data/SwiftData/files/defaults/Keychain migration and recovery when used.
- Metal/Core Image/AVFoundation/resource lifecycle only when used.

Do not require SwiftUI, UIKit, Combine, SwiftData, Core Data, CocoaPods, Metal, or another framework
unless verified in the project.
