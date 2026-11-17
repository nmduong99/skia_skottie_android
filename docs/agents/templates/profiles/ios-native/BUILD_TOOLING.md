# Native iOS Build and Tooling Contract Addendum

Populate with verified values; do not copy assumptions between Xcode projects.

| Concern | Project rule/source |
|---|---|
| Xcode / Swift toolchain |  |
| Workspace versus project entry |  |
| Deployment target / SDK / destinations |  |
| Targets/products/local Swift packages |  |
| SPM/CocoaPods/other dependency policy |  |
| Schemes/configurations/`.xcconfig` |  |
| Swift language/concurrency settings |  |
| Code generation/macros/plugins |  |
| SwiftLint/format/static analysis |  |
| Resources/localization/asset catalogs |  |
| Signing/provisioning/entitlements/secrets |  |
| XCTest/Swift Testing/XCUITest |  |
| CI and narrow verification commands |  |

Prefer shared schemes and explicit workspace/project, configuration, SDK, and destination in agent
commands. Archive/export/signing/TestFlight/App Store operations require explicit authorization and
are not default bootstrap checks.
