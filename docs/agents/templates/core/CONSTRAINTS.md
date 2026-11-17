# Constraints

This file contains repository-wide hard rules that an agent can use to detect a violation. Keep
feature-specific rules in the routed feature `CONSTRAINTS.md`.

Do not fill sections with generic best practices. Each active invariant must be falsifiable, owned,
and supported by platform facts, production evidence, or an accepted decision. Every active
constraint must link to a backing ADR; a short ADR is still required when the choice is to obey a
specific platform behavior.

## Invariant Format

### C-[N]: [Short falsifiable rule]

- **Rule:** `[specific must/must-not statement]`.
- **Applies to:** `[modules/classes/workflows]`.
- **Owner:** `[module/component/team]`.
- **Failure prevented:** `[concrete incorrect behavior]`.
- **Verification:** `[source pattern, command, test, manual/runtime evidence]`.
- **Decision:** `[required ADR]`.
- **Exceptions:** `[explicit approved exception or none]`.

Vague rules such as “use clean architecture” or “be performant” do not qualify. An agent reading
this file should be able to identify a violation without first reconstructing intent from source.

## Critical Architecture Invariants

<!-- Add only project-supported invariants. Common mobile-app categories to inspect:
  - dependency direction and product-policy ownership;
  - semantic/domain state versus platform/runtime handles;
  - one source of truth for state and configuration;
  - stable identity across asynchronous callbacks;
  - completion evidence versus request/click events;
  - persistence atomicity and compatibility;
  - external entry point, URL/message, and permission safety.
-->

### C-1: [Example placeholder — replace]

- **Rule:** `[build unit A]` must not import `[build unit B/product concern]`; consumers use `[public API]`.
- **Applies to:** `[packages/build units]`.
- **Owner:** `[owner]`.
- **Failure prevented:** `[dependency cycle/product leakage/etc.]`.
- **Verification:** `[build-graph/dependency/source check]`.
- **Decision:** `[ADR]`.
- **Exceptions:** none.

## Thread and Concurrency Rules

### Execution-context inventory

| Operation | Caller context | Owner context | Handoff semantics | Cancellation/release |
|---|---|---|---|---|
|  | UI/main/IO/worker/actor/queue/callback/media/render |  | latest-wins/FIFO/single-flight/transaction/event |  |

### Main-thread rule

The UI/main execution context must not wait synchronously for IO, database/network, SDK callbacks,
background work/service completion, render/media/decoder teardown, or another context's lifecycle.
If the app has a narrowly justified exception, name the exact method, upper bound, evidence, and
ADR.

### Cross-thread semantic selection

- Use latest-wins state when intermediate values may be dropped.
- Use FIFO commands only when every command and order matter.
- Use a transaction when several mutations must commit or roll back atomically.
- Use single-flight/reject/replace rules for operations that cannot overlap.
- Use events only when missed replay is acceptable or explicitly handled.

Document the required semantics first; implementation primitives (observable state/stream, channel,
actor, mutex, atomic reference, queue, callback/delegate) follow from that requirement.

### Lifecycle and late results

For every task/coroutine scope, worker, service/extension, system UI result, permission, ad, SDK,
media, or renderer callback state:

- who owns cancellation;
- what survives UI/scene recreation and process termination;
- how stale generations/tokens are rejected;
- what happens after disposal;
- whether retry is automatic, explicit, or prohibited.

## Resource Lifecycle Rules

For every cache/pool/long-lived resource, document applicable policies:

| Resource | Owner context | Lifecycle invalidation | Data-change eviction | Terminal release | Rebuild source |
|---|---|---|---|---|---|
|  |  |  |  |  |  |

- Lifecycle invalidation handles owner/context/process/surface/session replacement.
- Data-change eviction removes resources whose semantic input is removed or replaced.
- Terminal release prevents callbacks/threads/handles surviving disposed ownership.
- Rebuild sources must be durable/semantic where recovery is promised; runtime handles are not
  persisted state.

Not every resource needs all policies, but every `N/A` needs a reason.

## Boundary Design Rules

### UI/reusable-module integration

A public integration surface must describe state, actions, events/results, configuration,
lifecycle/cancellation, and typed failures. UI must not reach internal repositories, SDKs, services,
workers, decoders, renderers, or resource handles to compensate for a missing API.

App/product policy—including navigation, analytics, monetization, copy, and feature visibility—stays
with the product owner unless an accepted architecture explicitly assigns it elsewhere.

### Stable identity across asynchronous work

Actions that cross pickers, permissions, external system UI, ads, SDK/network callbacks, or delayed
background work retain the initiating stable ID/key/token. Completion must not target “current
selection” or another mutable UI shortcut.

### Completion boundaries

Define success at the owning completion evidence: committed database transaction, validated server
response, OS-observed state, durable publication, completed SDK callback, or visible/rendered result
as applicable. A click, launch, request acceptance, or ad reward is not downstream completion.

## Pipeline and Component Design Rules

Apply this section only when multiple nodes participate in a real pipeline/chain.

### Shared interface includes the operation

The interface must define `execute/process/handle/transform` (or equivalent) with compatible input,
output, error, cancellation, and ownership semantics. Lifecycle-only interfaces are incomplete.

### Orchestrator owns shared infrastructure

Shared pools, schedulers, temporary buffers, transactions, and backpressure policy belong to the
orchestrator/session owner. Workers borrow them per operation and must not hide competing pools.

### Optional nodes use one explicit policy

Choose one per pipeline: always-present no-op implementation, or nullable optional node handled once
by the orchestrator. Do not scatter both styles across workers.

Do not introduce these abstractions for one implementation without demonstrated variation or policy.

## Persistence, Data, and Compatibility Rules

| Data/store/protocol | Identity/version | Atomicity | Corruption/missing behavior | Migration/rollback | Sensitive data rule |
|---|---|---|---|---|---|
|  |  |  |  |  |  |

- Persist semantic state, not UI/controller/model-owner/SDK/runtime/resource instances.
- Unknown schema/version behavior must be explicit and fail safely.
- Backup/restore, uninstall/reinstall, and device transfer are separate from normal app update.
- Compatibility is a product/architecture promise, not something inferred from an old reader/class.

## Platform Security and Privacy Rules

Document only applicable rules, including:

- externally reachable entry point and caller validation;
- URL/deep-link/message/payload validation and redirection prevention;
- permission and system-result ownership;
- file-provider/security-scoped-access/path/root-containment rules;
- secrets, tokens, PII, user content, analytics/logging, and retention;
- embedded web/network certificate or cleartext policy.

Link a focused security contract/audit when details exceed a small root rule.

## Build-Unit Dependency Rules

| Build unit/owner | May depend on | Must not depend on | Supported boundary | Reason/ADR |
|---|---|---|---|---|
|  |  |  |  |  |

Keep this table consistent with the verified build graph. Planned dependency direction must not be
documented as if it already exists; label it as a proposed decision/roadmap item.
