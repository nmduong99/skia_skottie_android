# Architectural decisions

ADRs explain durable direction. Current state and evidence remain in state docs. Supersede decisions
explicitly instead of rewriting their rationale. Owner means the repository owner/user.

## ADR-001: Project-owned agent harness

- Date/status: 2026-11-17, accepted through the user's docs-harness request and supplied templates.
- Decision: additive `AGENTS.md` and versionable project docs; three mandatory prereads; focused
  module/feature routes; current state replaces old facts; session history is append-only.
- Preserve template core semantics: ADR-backed constraints, complete build-unit coverage,
  practical 500-line authored-source rule, explicit evidence and complete public boundaries.
- Provenance is hash-pinned because the supplied templates are unversioned. Do not modify them
  during materialization. External inputs use byte-preserved snapshots, not assumed committed refs.
- Consequence: agent docs are shared project policy once committed, not private ignored notes.
  No source split/refactor is authorized by the documentation bootstrap.
- Revisit: routing misses required information, duplicate authority, or an explicit template upgrade.

## ADR-002: Nested overlay and independent GN roots

- Date/status: 2026-11-17, **accepted explicitly by owner**.
- Context: repository follows upstream Skia. Baseline `a46b40d2b3` already restores upstream files
  and gives Android an independent GN root.
- Decision: keep `skottie_player/`; place host at `skottie_player/wskottie_render_tool/` with its
  own GN root. Preserve Android paths. Do not edit upstream root `BUILD.gn` for the host.
- Alternatives: top-level host folder has similar isolation but violates the current placement
  clause; full overlay rename has churn without useful sync benefit; separate repo is premature.
- Consequence: `wmotion-render` is still the public executable name. Internal GN label may be
  `wmotion_render`; shared JNI-free semantics are extracted only as required, under the overlay.
- Verify: upstream path diff plus product builds. Revisit if upstream adopts a colliding path or
  products acquire independent repository/release ownership.

## ADR-003: CPU reference before upstream upgrade and GPU

- Date/status: 2026-11-17, **accepted explicitly by owner after discussing Debian/K620 and newer Skia**.
- Decision sequence: host CPU on m151 → upgrade the Android/host pair on an isolated branch/worktree
  to a selected new SHA → evaluate GPU. Keep `a46b40d2b3` as the m151 Android reference.
- Context: source base is June 2026; upstream web inspection shows m160 in November. A moving
  `main` is not a reproducible pin. Host outputs must remain meaningful against Android output.
- CPU provides a headless acceptance path and preserves v1's no-GL packaging contract. GPU may
  help but needs end-to-end measurement including readback and PNG/report cost on the actual host.
- Consequence: do not fetch/merge newer Skia during host-v1 implementation. Pinned third-party
  bootstrap is allowed within an authorized build task. Later upgrade changes the contract baseline
  and requires new capability/visual/ABI evidence and coordinated foundation artifacts.
- Optional GPU target must not add GL dependencies to the CPU executable; future CLI/report changes
  require an explicit contract revision. No guarantee of CPU/GPU/device pixel identity is made.
- Verify: [host gates](features/host-render-tool/ACCEPTANCE.md) and [sync runbook](delivery/UPSTREAM_SYNC.md).
  Revisit when those gates pass or an owner-approved prerequisite makes m151 work infeasible.

## ADR-004: Output-folder delivery

- Date/status: 2026-11-17, owner accepted Linux and folder-based delivery; layout details are
  documented producer recommendations, not a new external API.
- Decision: keep Android `.so`, unstripped symbols and Linux host executable in distinct
  platform/ABI locations; record exact source/configuration and hashes. Preserve current Android
  staging paths and assemble bundles from them. Never share a mutable `out/` between worktrees.
- Recommended consumer discovery: `WMOTION_RENDER`; no executable checked into foundation.
- CI/publishing automation is deferred. The final output root is caller-selected. Determine Debian
  version/glibc floor before delivery and test it; this session's Mint host is not Debian evidence.
- Verify: manifest/hash/linkage/clean-environment checks. Revisit with actual CI/release requirements.

## ADR-005: Preserve native boundaries and lifecycle

- Date/status: 2026-11-17, accepted input-contract obligations and supplied Android/core harness rules.
- Decision: preserve JNI surface/behavior and caller-owned GL context semantics. Shared extraction
  moves JNI-free resource/text/observer responsibilities, keeping platform adapters separate.
- Resources outlive animations; texture/context invalidation is explicit. New/changed UI work
  does not wait for IO/GL completion, and asynchronous results retain their initiating identity.
- Consequence: 30 exported JNI names at the selected baseline are a comparison set, not alone a
  behavioral proof. Legacy blocking/mixed JNI surfaces remain documented risks until separately fixed.
- Verify: source contract, ABI set comparison, targeted lifecycle/visual evidence. Revisit only with
  a versioned boundary change; never silently change Android to simplify host code.

## ADR-006: Namespace fork documentation

- Date/status: 2026-11-18, owner explicitly selected `docs/wmotion/`.
- Decision: move all fork harness, contracts, templates, feature docs and evidence beneath that
  directory. Root `AGENTS.md` remains the entry point. Preserve upstream `docs/examples/`,
  `docs/architecture/CPU.*` and
  future upstream docs outside the namespace.
- Captured contracts and templates retain their exact bytes and hashes. Update live links and
  test fixture paths; historical paths inside captured inputs retain their original meaning.
- Verify: snapshot hashes, link/path resolution and no upstream-owned documentation diff.

## ADR-007: Paired Skia m160 integration

- Date/status: 2026-11-18, owner explicitly requested phase 2 after reviewing the upstream audit.
- Pin: `90f942bba5b7b919aedfa3ea05dcfe9c571325b1` (m160), merged on an isolated integration branch
  based on `bad97296f9` and its Android H1 fix, shared core and host tool.
- Supersedes ADR-003's m151-only implementation phase and C3 for this integration. Preserve the
  m151 reference; build Android and host from the same new sources and keep JNI/CLI schemas at v1.
- Milestone metadata/acceptance moves to 160. Captured m151 work orders remain unchanged;
  producer reconciliation records the approved baseline change. Device comparison and deferred
  Debian packaging remain explicit open gates, not prerequisites for starting this owner-requested
  integration and not implied passes. Publishing consumer binaries is a later handoff action.
- Existing measurement APIs keep zero tracking; document tracking in rendered Lottie follows
  upstream. This upgrade does not add a JNI argument or job field. Document the measurement scope
  and test the new render behavior. GPU remains a separate later evaluation.

## ADR-008: Isolated local GPU experiment

- Accepted 2026-11-18: owner authorized implementation after local P1000 EGL verification.
- The evaluation branch started from `host-render-tool` at `5bf73b1fdc9b` on pinned m160.
  Its four commits through `73ab24ec94` were consolidated into `main` and `host-render-tool`.
  GPU adapter/target/binary/build outputs remain inside the host overlay. No engine, Android,
  shared-core or accepted CPU handoff changes are part of this experiment.
- Use one hardware EGLDevice context and Ganesh/OpenGL, synchronous readback, shared host job,
  resource, metrics and output code. Keep CPU raster as the reference and CI path.
- Experimental executable `wmotion-render-gpu` identifies `ganesh-gl-experimental`, consumes the
  existing job shape and never falls back to CPU. This is not the shipped CPU v1 contract or an
  adoption decision. Any stable GPU selection/report contract requires separate consumer review.
- Measure whole jobs, including context/readback/metrics/PNG; compare identical frozen inputs.
  The outcome can retain CPU as default even when a GPU prototype works.
- Debian/Proxmox K620 in LXC is optional future deployment. No remote setup or driver changes
  are needed to evaluate locally. [Scope](proposals/HOST_GPU_EVALUATION.md),
  [implementation guide](../../skottie_player/wskottie_render_tool/GPU_EXPERIMENT.md).
- Verify: clean builds, JNI export sets/alignment, producer acceptance, baseline image/metric
  comparison and new text/style regression fixtures; then owner/device and target-Linux checks.

## ADR-009: Local native releases

2026-11-19, Foundation H17. Refines ADR-004 for producer delivery. Build trees
remain per checkout. The producer copies verified binaries into one immutable
release directory on the owner's machine. A text pointer recommends a CPU release.
A host-only update may carry Android binaries from the previous handoff with both
source revisions and matching hashes in the manifest. CPU and device comparison
evidence is scoped to the actual binaries and workloads tested.
[Publishing guide](delivery/NATIVE_RELEASES.md).
