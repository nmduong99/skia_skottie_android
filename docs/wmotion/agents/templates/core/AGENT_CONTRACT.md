# Agent Contract

This file contains universal session, documentation, verification, and handoff behavior for this
mobile application repository. Architecture, product requirements, build-unit ownership, and
feature rules live in focused routed docs.

At the start of every agent session in the repository, read in this order:

1. `docs/STATE_SNAPSHOT.md`;
2. `docs/DOC_ROUTING.md`;
3. `docs/AGENT_CONTRACT.md`;
4. only the focused documents selected by routing.

Keep `AGENTS.md`/`CLAUDE.md` entry instructions consistent with this order. `SESSION_LOG.md` remains
excluded from default prereading.

## Universal Session Rules

- **Scope discipline:** implement only what the prompt authorizes. Flag and confirm materially
  different behavior, API direction, ownership, migration policy, or product design.
- **Evidence discipline:** distinguish verified source/config/runtime facts, documented decisions,
  inference requiring confirmation, and unknowns. Source code proves current behavior, not product
  intent.
- **Ownership discipline:** fix at the responsible abstraction and owning build unit. Do not patch a
  consumer when the reusable owner or public boundary is wrong.
- **OOP and design purity:** preserve encapsulation and fix behavior at the parent class, interface,
  contract, or owning build unit when that is where responsibility belongs. Do not accumulate local
  workarounds, duplicated engine/domain logic, or arbitrary helper/extension dumps.
- **Working-copy discipline:** inspect current repository state and preserve unrelated developer
  changes. Follow the project's Git/SVN/other VCS policy; do not assume generated or ignored docs are
  shared source of truth.
- **Package placement:** check the owning build-unit guide before adding/moving files. Use cohesive
  responsibility packages; do not use a root package or arbitrary helper/extension file as a dump.
- **Source-file size:** keep authored implementation files at or below 500 physical lines whenever
  practical. Before a change crosses the limit, split by cohesive responsibility and ownership, not
  arbitrary extension/helper dumps. Generated, vendored, and machine-produced source is exempt. An
  unavoidable exception must be justified in the handoff.
- **Ask when unclear:** stop for ambiguity in behavior, ownership, public API, new abstraction,
  persistence, compatibility, external side effects, or acceptance policy.

## Concurrency and Lifecycle Rules

- Before cross-context work, identify UI/main isolation, task/coroutine scope, worker/queue/actor,
  callback/delegate, extension/service, render/media context, and lifecycle owner involved.
- Never block the UI/main execution context on IO, SDK callbacks, service/extension teardown,
  background work, rendering, decode, actor/queue work, or another context's lifecycle. State any
  justified exception explicitly in `CONSTRAINTS.md`.
- Use platform-appropriate lifecycle-aware observation and structured concurrency. Define
  cancellation, late-result, scene/process recreation, and termination behavior at every
  asynchronous boundary.
- Select the handoff by semantics: latest-wins state, ordered commands, single-flight operation,
  transactional mutation, or broadcast event. Do not pick a queue/flow/reference without stating
  the required ordering and loss behavior.
- For caches/resources, document both lifecycle invalidation and data-change eviction plus terminal
  release. Add platform, renderer/GPU, database, or media-specific rules only when used.

## Boundary and UI Integration Rules

For a capability consumed across build units or by a separately owned UI, expose a documented,
lifecycle-safe boundary containing:

- state;
- actions;
- events/results;
- configuration;
- lifecycle/cancellation;
- typed failures and recovery.

Keep boundaries semantic and data-oriented. UI/product code must not reach database, SDK, decoder,
renderer/GPU, framework, or service internals merely because a public seam is missing. Reusable
components must not embed app navigation, monetization, analytics, copy, or product visibility
policy.

Across an asynchronous picker, permission, ad, network, SDK, delegate, continuation, or system UI
callback, retain the stable ID/token from the initiating action. Do not act on whichever item happens
to be selected when the callback returns.

## Pipeline and Component Rules

When several implementations participate in one pipeline/chain:

- define a shared interface with the actual input/output operation, not lifecycle hooks alone;
- have the orchestrator depend on that interface;
- keep shared pools/schedulers/resources orchestrator-owned and operation-scoped for workers;
- use one consistent optional-component policy rather than scattered null/special cases.

Apply this only where a real pipeline exists; do not invent abstraction for a single implementation.

## Documentation Update Contract

Update only authoritative docs affected by the change. Do not duplicate the same fact everywhere.

| What changed | Update |
|---|---|
| Universal session/build/VCS rule | `AGENT_CONTRACT.md` and entry routing if needed |
| Global route, active feature, or cross-project ownership | root `STATE_SNAPSHOT.md` / `DOC_ROUTING.md` |
| Feature current status or pending evidence | feature `STATE.md` — replace stale facts |
| Current implementation files/components, risks, or verification baseline | root and/or feature state — replace stale facts |
| Confirmed product behavior/scope | relevant `REQUIREMENTS.md` |
| Architecture/data/control flow | relevant `ARCHITECTURE.md` |
| Build-unit ownership/public boundary | `MODULE_BOUNDARIES.md` and build-unit guide |
| Hard invariant, concurrency, lifecycle, security rule | relevant `CONSTRAINTS.md` |
| New or changed active constraint | relevant `CONSTRAINTS.md` plus a backing/superseding ADR |
| Accepted direction without a constraint | relevant `DECISIONS.md`, superseding older ADR when needed |
| Integration/data/asset boundary semantics | owning contract |
| Gate implementation/evidence/status | named gate and feature `STATE.md` if status changed |
| Feature acceptance definition or actionable backlog | feature `ACCEPTANCE.md` / `TASKS.md` |
| Any meaningful code/docs/config/asset/operational work | append an accurate `SESSION_LOG.md` entry |

Pure implementation details need no doc update when they do not change current state, public
behavior, ownership, contract, decision, or risk, but meaningful completed work still receives a
concise `SESSION_LOG.md` entry. No-op investigation or answer-only sessions need no entry.

### Current state versus history

- `SESSION_LOG.md` answers “what did agents do?” and is append-only.
- Root `STATE_SNAPSHOT.md` answers “what is true across the repository now?” and replaces stale facts
  after meaningful changes that affect current repository state.
- Feature `STATE.md` answers the same current-state question at feature detail level.
- Do not copy full chronology into either state document, and do not use the session log as current
  authority.

## Verification Contract

Project-specific commands:

```text
[narrowest affected compile/type-check task]
[affected lint/test/schema/asset validation when useful or required]
```

- Prefer the narrowest meaningful check. Do not automatically run full `build` or release packaging.
- Follow project testing policy: do not generate tests when manual QA is explicitly the standard.
- A compile proves type/build integration, not runtime acceptance.
- Manual QA must name build, environment/device, workflow, expected result, and retained evidence.
- External-system acceptance remains pending until the authorized owner supplies evidence.

## Build and Tooling Rules

Replace this section with verified project rules; keep it even when the project has no unusual
plugin restriction.

- Build tool/project format and supported toolchain: `[verified versions/commands]`.
- Language/UI-framework compatibility: `[rules]`.
- Dependency declaration/package-management policy: `[rules]`.
- Build configurations/schemes/variants and narrow compile tasks: `[rules]`.
- Generated source/codegen ownership: `[rules]`.
- Lint/static-analysis/optimization/linker/package rules: `[rules]`.
- VCS and ignored/generated-file policy: `[rules]`.

Do not copy platform-profile restrictions into another project without verifying its build.

## Handoff

Report outcome first, then:

- files/owners changed;
- checks and manual evidence actually completed;
- checks not run and why;
- remaining risks, pending gates, and assumptions;
- source-file size exceptions;
- docs updated and their authority.

Before handoff, append `SESSION_LOG.md` when this session made meaningful changes. Never call
unverified behavior complete or an evidence-pending gate accepted.
