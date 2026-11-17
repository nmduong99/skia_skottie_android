# [Feature] Constraints

Only feature-specific hard rules live here. Cross-feature rules belong in root `CONSTRAINTS.md`.

## Invariants

For each invariant state the rule, owner, failure if violated, and verification method.

### F-C1: [Falsifiable rule]

- Rule: [Must/must not statement tied to API/class/data shape.]
- Owner: `[module/component]`
- Failure prevented: [Concrete incorrect behavior.]
- Verification: [Code review, test, manual evidence, runtime diagnostic.]
- Decision: `[required feature/root ADR]`

## Threading and Lifecycle

| Interaction | Caller context | Owner context | Handoff | Cancellation/release rule |
|---|---|---|---|---|
|  |  |  |  |  |

State explicitly whether Main may wait. For external activities, services, workers, media, database,
or render threads, document process death and late-callback behavior.

## Persistence and Recovery

- Durable semantic state: `[what may persist]`
- Transient state: `[what must not persist]`
- Corruption/missing-data behavior: `[typed fail/recovery]`
- Version/migration rule: `[contract or gate link]`

## Security and Privacy

- [Data/permission/external-entry/message/URL/logging constraints, or N/A with reason.]

## Module and Import Rules

| Owner | Must not depend on/access | Supported boundary |
|---|---|---|
|  |  |  |
