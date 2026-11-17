# Android Build and Tooling Contract Addendum

Populate with verified values; do not copy example restrictions blindly.

| Concern | Project rule/source |
|---|---|
| Gradle wrapper / JDK |  |
| AGP / Kotlin / Compose compiler |  |
| compile/min/target SDK |  |
| Version catalog / dependency policy |  |
| Convention/build-logic ownership |  |
| KSP/KAPT/codegen |  |
| Build types/flavors/variants |  |
| Lint/baseline |  |
| R8/ProGuard/consumer rules |  |
| Packaging/signing/secrets |  |
| CI and narrow verification commands |  |

Release APK/AAB, signing, publishing, dependency upgrades, and baseline regeneration require explicit
task scope or project policy; they are not default bootstrap verification.
