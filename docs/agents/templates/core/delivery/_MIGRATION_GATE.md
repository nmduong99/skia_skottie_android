# [Migration Name] Migration Gate

Use with the general acceptance gate structure when old and new versions, schemas, modules,
services, stores, or ownership models must coexist or transition safely.

## Authority and Status

- Status: `draft | ready | pending-evidence | accepted | superseded`
- Migration owner: `[role/team]`
- Data/product acceptance owner: `[role/team]`
- Old version range/state: `[value]`
- New version/build/state: `[value]`

## Scope and Non-Goals

- Migrates: `[exact state/users/components]`.
- Does not migrate: `[explicit exclusions]`.
- Does not change: `[independent settings/contracts/policies]`.

## Old and New Shapes

```text
[old storage/runtime/dependency/component shape]

[new shape]
```

## Preservation Contract

| Concern | Preserve/transform/drop | Evidence | Failure behavior |
|---|---|---|---|
| Identity |  |  |  |
| User data/content |  |  |  |
| Settings |  |  |  |
| Pending/in-flight state |  |  |  |
| External/system ownership |  |  |  |

Dropping state requires an explicit reason. Never treat unconfirmed or stale external state as a
successful migration.

## Reader/Writer Compatibility

| Running version | Reads old | Reads new | Writes | Mixed-version behavior |
|---|---:|---:|---|---|
| Old |  |  |  |  |
| Transitional |  |  |  |  |
| New |  |  |  |  |

State whether migration is one-way, atomic, idempotent, retryable, and safe after process death.

## Migration Matrix

| ID | Starting state | Action/update path | Expected new state | Evidence | Status |
|---|---|---|---|---|---|
| M1 |  |  |  |  | pending |

Include missing, current, valid legacy, corrupt, partially migrated, backup/restore, rollback, and
external ownership cases when applicable.

## Corruption and Fail-Closed Behavior

- Original data preservation: `[rule]`.
- Atomic write/recovery: `[rule]`.
- Unknown version: `[rule]`.
- User-visible and diagnostic result: `[typed behavior]`.

## Rollout and Rollback

- Rollout order/gating: `[rule]`.
- Downgrade support: `[supported/not supported and consequence]`.
- Rollback/feature-disable path: `[rule]`.
- Point of no return: `[state or N/A]`.

## Evidence and Closure

- Automated checks: `[commands/results]`.
- Manual/external checks: `[devices/accounts/system state]`.
- Acceptance owner confirmation: `[date/status]`.
- Remaining compatibility bridge and removal trigger: `[rule]`.
