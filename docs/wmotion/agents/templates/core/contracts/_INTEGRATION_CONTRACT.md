# [Boundary Name] Integration Contract

Use this for a boundary between UI and reusable logic, app and SDK, producer and consumer, host and
runtime, or app and external platform UI/component. This file is the source of truth for boundary
semantics; implementation details remain in owning build-unit docs.

## Authority and Scope

- Status: `draft | active | superseded`
- Contract owner: `[role/module]`
- Producers: `[callers/components]`
- Consumers: `[components]`
- In scope: `[boundary behavior]`
- Out of scope: `[product/UI/internal implementation behavior]`
- Supersedes: `[path or N/A]`

## Ownership

| Concern | Owner | Must not own/access |
|---|---|---|
| Product policy and presentation |  |  |
| Semantic/domain state |  |  |
| Platform lifecycle |  |  |
| IO/network/database/SDK work |  |  |
| Diagnostics and user-facing errors |  |  |

If a separate UI or product developer is involved, identify the existing visual source of truth and
whether integration work may alter it.

## Public Boundary Shape

Document all six surfaces. Use `N/A` explicitly rather than silently omitting one.

### State

| State | Meaning | Source of truth | Observation/lifetime |
|---|---|---|---|
|  |  |  |  |

### Actions

| Action | Preconditions | Identity required | Effect owner | Idempotency/concurrency |
|---|---|---|---|---|
|  |  |  |  |  |

### Events and Results

| Event/result | Completion boundary | Delivery semantics | Late/duplicate handling |
|---|---|---|---|
|  |  |  |  |

Button clicks and request acceptance are not completion unless the contract explicitly says so.

### Configuration

| Configuration | Owner | Sampling time | Mutable during session? | Persisted? |
|---|---|---|---|---|
|  |  |  |  |  |

Prefer one coherent configuration façade over unrelated booleans. Do not expose internal budgets,
storage keys, retry constants, or protocol values as product configuration.

### Lifecycle

| Phase/transition | Caller | Owner | Cancellation/disposal behavior |
|---|---|---|---|
|  |  |  |  |

Cover UI/scene recreation, process termination, external system UI results, extension/service/worker
lifetime, and late callbacks where relevant. UI/main-isolated APIs must state whether they can block.

### Failures

| Typed failure | Owner | Retryable? | Consumer response | Diagnostic evidence |
|---|---|---|---|---|
|  |  |  |  |  |

Raw exception messages, paths, SDK payloads, or diagnostics are not automatically user-facing copy.

## Identity, Ordering, and Async Safety

- Stable identity crossing asynchronous boundaries: `[ID/key/token]`.
- Ordering semantics: `FIFO | latest-wins | conflated | unordered | transactional`.
- Duplicate/stale-result behavior: `[rule]`.
- Concurrent request policy: `single-flight | queue | reject | replace | merge`.
- Transaction/rollback behavior: `[rule or N/A]`.

Do not replace stable ID-based actions with “currently selected item” shortcuts after an ad, picker,
permission, network, or SDK callback.

## Threading and Concurrency

| Operation | Caller context | Owner context | Handoff primitive | Blocking allowed? |
|---|---|---|---|---|
|  |  |  |  |  |

## Persistence and Compatibility

- Durable inputs/results: `[semantic data only]`.
- Transient state that must not persist: `[UI/handles/cursors/internal instances]`.
- Versioning/backward compatibility: `[rule]`.
- Migration gate: `[link or N/A]`.

## Security, Privacy, and Observability

- Permissions/external-entry/URL/message validation: `[rule or N/A]`.
- Sensitive data and logging exclusions: `[rule]`.
- Stable diagnostic fields/events: `[bounded values]`.

## Consumer Checklist

- [ ] Uses public state/actions/events rather than internal implementation objects.
- [ ] Preserves stable identity across asynchronous callbacks.
- [ ] Handles loading, empty, success, typed failure, cancellation, and disposal states.
- [ ] Does not claim success before the owning completion boundary.
- [ ] Does not duplicate source-of-truth state or lifecycle ownership.
- [ ] Maps diagnostics to appropriate product-facing behavior.
