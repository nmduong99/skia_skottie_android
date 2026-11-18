# Agent contract

Read `STATE_SNAPSHOT.md`, `DOC_ROUTING.md`, then this file at session start. Read focused docs
afterward. `SESSION_LOG.md` is append-only history, excluded from default prereading.

## Working rules

- Inspect Git status and preserve unrelated changes. Distinguish working HEAD, tracking refs,
  upstream base and delivered artifact revision. Do not assume a local tracking ref is fresh.
- Implement authorized work autonomously. Ask about materially different product behavior,
  compatibility, ownership or public API decisions that are not already settled. A pending
  decision blocks only dependent work. Do not ask again for an accepted decision.
- Separate verified source/configuration, prior documented build evidence, actual runtime
  evidence, proposals and unknowns. Never infer intended scope from TODOs or legacy code.
- Fix behavior at its owning boundary. Keep shared resource/text semantics in one implementation;
  product policy belongs with the caller. Do not duplicate the engine in adapters.
- Follow the accepted overlay and phase sequence in [DECISIONS.md](DECISIONS.md). No implicit
  upstream upgrade as part of host v1. Dependency bootstrap at the pinned revision is distinct.
- Keep authored implementation files at or below 500 physical lines where practical; split by
  responsibility, not arbitrary helpers. Existing debt and vendor exemptions are in
  [SOURCE_SIZE.md](SOURCE_SIZE.md). Justify unavoidable exceptions in the handoff.
- Do not normalize upstream-owned files, autoformat vendor trees, replace the supplied templates,
  or rewrite project contracts during routine implementation.

## Boundaries and lifecycle

- Public boundaries document state, actions, results, configuration, lifecycle/cancellation and
  typed failures. Retain initiating IDs/generations across asynchronous callbacks.
- State ordering explicitly: latest-wins input state, ordered commands, serialized mutations,
  or independent jobs. Do not choose queues/threads without specifying the semantics.
- Keep Android UI responsive. New/changed code must not synchronously wait on IO or GL teardown;
  known legacy violations are risks in [ANDROID_LIFECYCLE.md](ANDROID_LIFECYCLE.md), not precedents.
- GL/EGL objects stay on their owning context/thread. Distinguish release with a live context
  from abandon after context loss. Resources outlive their animations.
- Each host worker, if added, owns its mutable animation. Assemble reports in request order.
  One worker is acceptable; do not introduce concurrency for an unmeasured need.
- Define lifecycle invalidation, data replacement eviction and terminal release for resources.
  Persist semantic inputs, never native pointers, Views, contexts, textures or task scopes.
- Where a real multi-stage pipeline exists, shared infrastructure belongs to the job/session;
  use a common operation boundary and one explicit optional-stage policy. Do not invent a
  framework for a single implementation.

## Build and verification

Use [BUILD_TOOLING.md](BUILD_TOOLING.md) and the owning guide. Native GN/Ninja and Android Gradle
are separate build layers. A wrapper compile does not rebuild the checked-in JNI libraries.
Do not run release APK/AAB/signing/publishing work as default validation.

For docs-only work, validate links, provenance, referenced paths and current-vs-proposed claims.
For native work, use the narrow target, then the required compatibility/acceptance checks. Host
v1 explicitly requires an acceptance runner and fixtures; do not substitute compile-only checks.
Do not broaden test runs after relevant checks pass without a changed risk or failure.

Never claim device, GPU, clean-container, ABI, deterministic rendering or visual acceptance
without its evidence. Record build SHA, environment, command, expected result and retained output.
Android/device comparison remains owner acceptance after producer delivery.

## Documentation and handoff

Update owning requirements, architecture, boundaries, constraints/ADRs, module guides or contracts
when their facts change. Refresh current state by replacement; append meaningful work to
`SESSION_LOG.md`. Template upgrades are explicit reviews, never blind regeneration.

Handoff: outcome, changed owners/files, checks actually run, checks not run and why, remaining
risks/gates, any size exceptions, and docs updated. An output folder alone is not accepted
delivery until its provenance and required evidence are present.
