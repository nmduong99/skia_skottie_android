# Repository requirements

## Confirmed outcome

Maintain a Skia fork whose product-specific code remains easy to sync with Google Skia, while
producing Android Skottie JNI libraries and a Linux host renderer for foundation authoring/QA.
The owner confirmed nested overlay placement and the phase sequence on 2026-11-17.

| ID | Required outcome | Evidence / authority |
|---|---|---|
| R1 | Keep first-party runtime/tool code in `skottie_player/`; use separate GN product roots | Owner decision; ADR-002 |
| R2 | Retain CPU m151 reference; upgrade Android and host together to pinned m160; evaluate GPU afterwards | Owner decisions; ADR-003/007 |
| R3 | Deliver Android `.so` and host executable into output folders with source/build identity | Owner direction; ADR-004 |
| R4 | Preserve Android JNI v1 and eight legacy functions during host work | [native contract](contracts/skottie-native-runtime.md), [host contract](contracts/skottie-host-render-tool/README.md) |
| R5 | Host renders observable frames and reports, measures text, and exposes unsupported-content evidence | [host requirements](features/host-render-tool/REQUIREMENTS.md) |
| R6 | Agent harness provides small prereads, clear ownership, current state, history and acceptance gates | User request and selected templates |

## Platform envelope

- Android native integration: m160 (m151 retained as reference), NDK r28+, `ndk_api=24`, required arm64-v8a/armeabi-v7a,
  x86_64 built by the existing script. Android behavior has outstanding device acceptance.
- Gradle demo SDK values are configuration facts in [BUILD_TOOLING.md](BUILD_TOOLING.md), not a
  promise that the API-24 native artifact works on the demo's API-23 configuration.
- Host v1: Linux x86_64 CPU, headless/offline at execution time, self-contained vendored Skia
  dependencies; C/C++ runtime dynamic dependencies permitted by the source contract.
- Owner's intended host: Debian with K620; exact Debian version and binary glibc floor remain
  packaging decisions to verify before release.
- Device comparison uses owner equipment; the foundation contract names SM-A115F and SM-S908E.

## Scope

This bootstrap creates docs, evidence snapshots and a host-folder entry. It does not implement
the executable, update Git refs, upgrade dependencies, migrate existing sources, or create CI.
Future native work follows the accepted roadmap. Windows, GPU production mode, animated output,
video/audio, daemon mode and per-layer pixel metrics are outside host v1.

Demo UI behavior, accessibility targets, persistent editing/backup guarantees and store release
policy are not defined by this task. Preserve existing behavior; clarify when such work is requested.
