# Documentation routing

Always read `docs/wmotion/STATE_SNAPSHOT.md` → `docs/wmotion/DOC_ROUTING.md` → `docs/wmotion/AGENT_CONTRACT.md`.
Do not preread `SESSION_LOG.md` or templates during normal work.

## Task routes

| Trigger | Mandatory focused docs | Conditional docs |
|---|---|---|
| Host tool, `wmotion-render`, render/measure/report/sheet | [feature state](features/host-render-tool/STATE.md), [requirements](features/host-render-tool/REQUIREMENTS.md), [constraints](features/host-render-tool/CONSTRAINTS.md) | [source contract](contracts/skottie-host-render-tool/README.md) for any implementation; feature acceptance/tasks for verification; feature architecture/boundaries for code structure |
| `wmotion_core/`, code shared by Android and host | [wmotion-core](modules/wmotion-core.md), [native runtime guide](modules/native-runtime.md), [host constraints](features/host-render-tool/CONSTRAINTS.md) | Both source contracts; Android export comparison (AC-20) for any change |
| `wmotion/`, `SkottieRuntime*.cpp`, Android JNI v1 | [native runtime guide](modules/native-runtime.md), [constraints](CONSTRAINTS.md), [contract authority](contracts/README.md) | [Android source contract](contracts/skottie-native-runtime.md), [H35A slot/marker API](contracts/H35A-runtime-hooks.md), [H40 runtime API](contracts/H40-runtime-api.md), lifecycle guide; host boundaries if extracting shared code |
| Gradle, SDK, dependency versions, packaging | [build tooling](BUILD_TOOLING.md), affected module guide below | Native guide for `.so` changes; [source-size inventory](SOURCE_SIZE.md) if splitting |
| `:DwSkottie`, GL view/renderer, legacy JNI | [DwSkottie](modules/dwskottie.md), [lifecycle](ANDROID_LIFECYCLE.md) | [legacy native](modules/legacy-native.md), Android source contract only for v1 |
| `:app`, media picker/fragments | [app](modules/app.md), [lifecycle](ANDROID_LIFECYCLE.md) | DwSkottie guide for playback |
| `:democompose`, Compose picker/replacer | [democompose](modules/democompose.md), [lifecycle](ANDROID_LIFECYCLE.md) | DwSkottie guide; existing demo README for UI intent |
| `:androidGpuImage`, YUV/filter/GLTextureView | [androidGpuImage](modules/android-gpu-image.md), [lifecycle](ANDROID_LIFECYCLE.md) | Build tooling, source-size inventory |
| Sync, fetch, upstream, milestone, rebase/merge, worktree | [upstream runbook](delivery/UPSTREAM_SYNC.md), [m160 upgrade](delivery/SKIA_M160_UPGRADE.md), [decisions](DECISIONS.md) | [Historical layout rationale](proposals/OVERLAY_LAYOUT.md); host acceptance and native guide for compatibility gates |
| Host GPU, Debian/K620 benchmark, phase 3 | [GPU overview](proposals/HOST_GPU_EVALUATION.md), [decisions](DECISIONS.md), [consumer review](delivery/SKIA_M160_CONSUMER_REVIEW.md) | [P1000 results](delivery/HOST_GPU_P1000_EVALUATION.md) for adoption/performance; host constraints and build tooling before implementation |
| New module, dependency/ownership/API change | [architecture](ARCHITECTURE.md), [boundaries](MODULE_BOUNDARIES.md), affected module guide | Constraints/ADRs and source contract if changing a public promise |
| Crash, hang, context loss, stale picker result | Owning module guide and [lifecycle](ANDROID_LIFECYCLE.md) | Source contract; session log only if chronology helps |
| Docs bootstrap/maintenance | [contract](AGENT_CONTRACT.md), owning doc, [provenance](agents/PROVENANCE.json) | Templates only when changing harness semantics |

Host source-folder entry: [wskottie_render_tool/README](../../skottie_player/wskottie_render_tool/README.md).
Feature navigation: [README](features/host-render-tool/README.md).

## Authority and precedence

1. Explicit owner decisions in the current task take precedence; record durable consequences.
2. Agreed public contracts own CLI/JNI/schema semantics. [Contract authority](contracts/README.md)
   identifies captured source revisions and unresolved discrepancies.
3. Root ADRs/constraints own repository direction; feature docs refine feature behavior.
4. Source/configuration proves implementation facts, not product intent or acceptance.
5. State owns current evidence; session log owns chronology; templates are never live project policy.

Use the m160 build pin in current state; `a46b40d2b3` is the retained m151 reference. Do not use
`skottie_player/BUILD.gn` as the new product build definition. Host work does not route through
foundation Gradle modules, upstream platform demos, Windows projects or iOS docs.

## Update triggers and ownership

Repository owner owns these docs; implementation agents maintain their affected sections.

| Change | Update |
|---|---|
| Global current baseline, active tracks, evidence, risk | `STATE_SNAPSHOT.md`; replace stale facts |
| Host current progress | Feature `STATE.md`; actionable remaining work in `TASKS.md` |
| Product outcome/scope | Root or feature `REQUIREMENTS.md` |
| Architecture/ownership/API | Architecture, boundaries, affected build-unit guide and source contract |
| New hard rule | Constraints plus backing ADR; supersede old ADR if necessary |
| Build commands/toolchain/output paths | `BUILD_TOOLING.md`, owning module guide/build notes |
| Accepted roadmap/layout decision | `DECISIONS.md`, feature roadmap, layout and current state |
| External contract snapshot | Explicit reconciliation plus `SOURCE_MANIFEST.json`; never silent overwrite |
| Acceptance evidence | Feature `STATE.md` and linked evidence; retain exact build/environment |
| Meaningful completed work | Append `SESSION_LOG.md`; do not append chronology to state |
