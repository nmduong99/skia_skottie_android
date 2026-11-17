# Native iOS Concurrency and Lifecycle Contract Addendum

Merge applicable rules into generated `CONSTRAINTS.md`, `AGENT_CONTRACT.md`, build-unit docs, or a
focused routed iOS lifecycle contract.

## Isolation Inventory

| Operation/state | Caller isolation | Owner isolation | Handoff | Cancellation/stale-result rule |
|---|---|---|---|---|
| UI state/action | `MainActor` | view model/controller/store | direct/observation/event | scene/view lifetime |
| IO/network/database | actor/task/queue | repository/store | async/stream/callback | structured cancellation |
| Delegate/continuation/SDK | framework-defined | named owner | token/continuation/stream | single-resume/late-result rule |
| Media/Metal/render | owner queue/actor/context | runtime | queue/latest-wins/transaction | terminal release |

## Hard Review Points

- Main run loop/`MainActor` never synchronously waits for IO, network/database, SDK callbacks,
  background tasks, media/render, actor work, or teardown completion.
- Mutable non-`Sendable` state does not cross actor/task boundaries without an accepted isolation
  contract. Do not use `@unchecked Sendable` merely to silence diagnostics.
- Every unstructured or detached task has a documented reason, owner, cancellation path, error
  destination, and protection against disposed UI/session mutation.
- Checked/unsafe continuations resume exactly once on every success, failure, and cancellation path;
  cancellation and late callback behavior are explicit.
- Async stream/Combine/delegate bridges define buffering, ordering, replay, termination, and owner
  release; they do not create a second semantic source of truth.
- SwiftUI `.task`, Observation/state owners, UIKit delegates/controllers, scene lifecycle, and app
  termination restore only durable semantic inputs.
- Extensions and background tasks respect execution deadlines/expiration and cannot retain app UI
  or process-local resource assumptions.
- Metal/Core Image/AVFoundation rules are required only when used and must define queue/context,
  cache invalidation, data-change eviction, memory pressure, and terminal release.
