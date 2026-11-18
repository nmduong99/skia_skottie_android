# [Area] Implementation Handoff

This is a first-read map and bounded delivery checklist for `[recipient role/team]`. It is not the
source of truth for architecture or API semantics.

## Authority

- Recipient: `[role/team]`
- Delivery owner: `[role/team]`
- Visual/product source of truth: `[path/owner or N/A]`
- Integration/API source of truth: `[contract path]`
- Current-state source of truth: `[STATE path]`

If this handoff conflicts with a linked contract, follow the contract and coordinate before changing
architecture or product behavior.

## Current Confirmed Decisions

- [Only decisions the recipient must preserve. Link rather than duplicate detailed rationale.]

## Scope to Complete

- [Concrete deliverable.]

## Editing Ownership

### May edit directly

- `[paths/components]` — [allowed responsibility].

### Coordinate before editing

- `[paths/components/public APIs]` — [owner and reason].

### Must not introduce

- [Duplicate state owner, parallel UI, bypass API, product policy in reusable module, etc.]

## File and Flow Map

```text
[entry] -> [coordinator] -> [public boundary] -> [completion]
```

## Capability Matrix

| Capability | Variant A | Variant B | Source of truth |
|---|---:|---:|---|
|  |  |  |  |

Consumers must derive support from public capability state, not labels or a duplicate local model.

## State and Action Map

| Consumer concern | Existing boundary to use | Forbidden shortcut |
|---|---|---|
|  |  |  |

## Required User/Operational States

- Loading/preparing.
- Empty/unavailable, when applicable.
- Success/ready.
- Typed error and retry/recovery.
- Disabled/unsupported.
- In-flight/single-flight.
- Cancellation, disposal, and process/lifecycle restoration.

Remove states that truly do not apply; add business-specific states explicitly.

## Definition of Done

- [ ] Work stays inside the stated ownership surface.
- [ ] State/actions/events/config/lifecycle/failure semantics use the linked contract.
- [ ] Stable identities survive asynchronous callbacks.
- [ ] Product/UI output preserves its stated source of truth.
- [ ] Accessibility, localization, privacy, and error presentation are complete where applicable.
- [ ] Relevant acceptance gate has evidence or remains explicitly pending.
- [ ] Authored implementation files remain at or below 500 physical lines, or each unavoidable
  exception is identified with reason and cohesive split follow-up.

## Manual QA

- [Workflow, build/environment/device, expected observable outcome.]
