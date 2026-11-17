# Android Concurrency and Lifecycle Contract Addendum

Merge applicable rules into generated `CONSTRAINTS.md`, `AGENT_CONTRACT.md`, module docs, or a
focused routed Android lifecycle contract.

## Execution Contexts

| Operation | Caller | Owner | Handoff | Cancellation/stale-result rule |
|---|---|---|---|---|
| UI state/action | Main | ViewModel/controller | direct/StateFlow/event | lifecycle-aware |
| IO/network/database | coroutine/executor | repository | suspend/Flow/callback | structured cancellation |
| Service/Worker/SDK | platform callback | named owner | token/channel/callback | process/late-result rule |
| Media/render/GL | owner thread/context | runtime | queue/latest-wins/transaction | terminal release |

## Hard Review Points

- Main never synchronously waits for IO, Worker/Service, SDK, media/render, or teardown completion.
- Coroutine work has an explicit scope owner; lifecycle-aware collection does not create a second
  state owner.
- ActivityResult/permission/SDK callbacks retain the initiating stable ID/token and reject stale
  generations after navigation or recreation.
- Process death restores only durable semantic inputs; ViewModel, Activity, View, Surface, decoder,
  GL/EGL handles, and coroutine scopes are not persisted.
- Service/Worker callbacks cannot mutate disposed UI/session owners.
- GL/EGL/Surface rules are required only when used and must name context/thread ownership,
  invalidation, data-change eviction, and terminal release.
