# Module Boundaries

This root file defines global target/module/package ownership and public-boundary rules.
Feature-specific ownership belongs in the routed feature package.

## Ownership Map

| Concern | Single owner | Consumers | Must not be duplicated in |
|---|---|---|---|
| Product navigation/policy | application/feature owner |  | reusable foundation/data units |
| Domain state/use cases |  |  | UI/runtime caches |
| Persistence/network |  |  | UI views/controllers |
| Platform host/lifecycle |  |  | pure domain units |
| SDK integration |  |  | feature UI/direct callers |

Replace these categories with actual build units. “Owns” means authoritative source of truth, not merely
that code currently happens to live there.

## Module Ownership

Document every active first-party build unit (target, module, or package). Generated/vendor-only
units may use a short-form exemption:

| Exempt build unit | Owner | Why full guide is unnecessary | Authoritative build/API contract |
|---|---|---|---|
|  |  |  |  |

### `[target/module/package]`

- Owns: `[responsibilities, public APIs, durable state]`.
- Does not own: `[product policy/platform internals/etc.]`.
- May depend on: `[build units]`.
- Must not depend on: `[build units/packages/types]`.
- Public integration contract: `[path/API]`.

## Public API Design Rules

### Product policy stays with product owners

Reusable modules must not hardcode navigation destinations, ads/IAP gates, analytics policy,
localized copy, feature visibility, product geometry, or campaign/business rules. Expose semantic
capability/configuration/result seams instead.

### Boundaries expose complete consumer semantics

When consumed across a module/team boundary, identify state, actions, events/results, configuration,
lifecycle/cancellation, and typed failures. A consumer must not access internal repositories,
services, SDK objects, decoders, renderers, or caches because one surface is missing.

### Stable identity crosses async boundaries

Public APIs must accept/return stable IDs, keys, or tokens for work that crosses system UI,
permissions, network, ads, SDKs, workers, extensions/services, or scene/process recreation. Mutable
selection is not identity.

### Package placement follows ownership

Reserve a module root package for a small deliberate public API surface. Place implementation in the
narrowest cohesive package (`model`, `domain`, `controller`, `data`, `persistence`, `network`,
`integration`, `runtime`, `host`, `ui`, `worker`, `service`, `media`, `render`, `internal`, etc.).
Update the module guide when a new ownership category is introduced.

### Authored implementation files stay within 500 physical lines

Keep authored implementation files at or below 500 physical lines whenever practical. Split before
adding more behavior when a change would cross the limit, using cohesive responsibility and
ownership boundaries. Generated, vendored, and machine-produced files are exempt. An unavoidable
exception must be recorded in the module guide and handoff with its reason.

### Domain and durable state stay semantic

Do not persist or pass UI views/controllers, UI state holders, model owners, task/coroutine scopes,
SDK clients, cursor/stream, decoder, renderer, GPU/resource handles, or cache instances as semantic
state. Platform URL/resource-reference types may cross only when the owning contract explicitly
defines durability and permission/access behavior.

### Caller and reusable owner configure at the right level

The caller owns product choices; the reusable module owns safety/performance/protocol invariants.
Do not expose internal timeouts, storage keys, memory budgets, or schema constants as product flags.
Prefer a coherent immutable configuration façade when many related product options exist.

## Ownership Change Rule

Moving responsibility, changing dependency direction, or creating a new public abstraction requires
owner confirmation plus updates to architecture, boundaries, affected module docs, contracts, and an
ADR when the rationale is non-obvious.
