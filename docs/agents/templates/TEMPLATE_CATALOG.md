# Template Catalog

Select the smallest complete set. Every selected template must be read fully; unselected platform
profiles should not be preread because they introduce irrelevant concepts.

Repository maintainers should also read `REPOSITORY_SETUP.md`; product bootstrap agents do not need
it unless they are installing or upgrading template provenance.

## Required Selection

| Repository type | Select |
|---|---|
| Native Android | universal core root set below + `profiles/android/` |
| Native iOS/iPadOS | universal core root set below + `profiles/ios-native/` |
| Deliberately mixed Android+iOS monorepo | universal core root set below + both profiles, with separate platform routes |

Do not select both profiles merely because the template repository contains both.

## Universal Core Root Set and Outputs

Read `core/README.md` plus every template in the table below. This is the required universal core
root set. It does not include the optional `core/modules/`, `core/features/`, `core/contracts/`,
`core/delivery/`, or `core/operations/` packages; select those separately only when justified.

Materialize these into the product's `docs/` root:

| Template | Generated role |
|---|---|
| `core/AGENT_CONTRACT.md` | Universal session, documentation, verification, and handoff rules |
| `core/STATE_SNAPSHOT.md` | Current repository state; replaces stale facts |
| `core/DOC_ROUTING.md` | Task-to-doc routes and update triggers |
| `core/CONSTRAINTS.md` | Falsifiable active invariants, each backed by an ADR |
| `core/DECISIONS.md` | Durable architectural rationale |
| `core/ARCHITECTURE.md` | Build graph, entry points, and major flows |
| `core/MODULE_BOUNDARIES.md` | Build-unit ownership and public API boundaries |
| `core/REQUIREMENTS.md` | Confirmed product goal, scope, and platform envelope |
| `core/SESSION_LOG.md` | Append-only meaningful-work audit trail |

Merge applicable platform profile rules into these generated docs or keep a focused routed platform
doc when that is clearer. Never maintain two competing sources of truth.

## Scalable Packages

| Concern | Template |
|---|---|
| Every active first-party build unit | `core/modules/_MODULE_TEMPLATE.md` plus selected profile guidance |
| Large feature spanning owners/milestones | `core/features/_FEATURE_PACKAGE/` |
| UI/module, SDK, host/runtime, producer/consumer boundary | `core/contracts/_INTEGRATION_CONTRACT.md` |
| Persistence/network/analytics/inter-team records | `core/contracts/_DATA_CONTRACT.md` |
| Designer/CDN/bundled/generated assets | `core/contracts/_ASSET_PUBLICATION_CONTRACT.md` |
| Bounded implementation handoff | `core/delivery/_HANDOFF.md` |
| Manual/automated/device/external acceptance | `core/delivery/_ACCEPTANCE_GATE.md` |
| Schema/storage/runtime/platform migration | `core/delivery/_MIGRATION_GATE.md` |
| Repeatable operational procedure | `core/delivery/_RUNBOOK.md` |
| Copy/port/replace reference implementation | `core/delivery/_SOURCE_REUSE_MATRIX.md` |
| Multi-owner recurring evidence collection | `core/operations/` |

The standard large feature package contains `README`, `STATE`, `REQUIREMENTS`, `ACCEPTANCE`,
`TASKS`, `CONSTRAINTS`, `ARCHITECTURE`, `MODULE_BOUNDARIES`, `ROADMAP`, and `DECISIONS`.

## Feature Promotion Test

Use the large feature package when at least two are true:

- multiple build units or owners are involved;
- requirements and current state change at different cadences;
- feature-specific lifecycle, concurrency, persistence, security, or compatibility rules exist;
- the feature needs a roadmap or multiple acceptance gates;
- unrelated agents should not preread its contracts/history;
- work spans several sessions or release milestones.

Otherwise keep behavior in the owning root/build-unit docs.

## Build-Unit Coverage

The selected platform profile defines what counts as a build unit:

- Android: active Gradle modules/build-logic units.
- Native iOS: active Xcode targets and first-party Swift packages; schemes/configurations are build
  views, not automatically separate ownership units.

Every active first-party unit gets a guide. Generated/vendor-only units need an explicit exemption
in `MODULE_BOUNDARIES.md` with owner, reason, and authoritative build/API contract.

## Status Metadata

Use front matter only when maintained by tooling or multiple owners:

```yaml
---
status: draft | active | accepted | superseded
owner: role_or_team
last_verified: YYYY-MM-DD
review_cadence: on_change | per_release | weekly | none
source_of_truth: true | false
supersedes: path-or-N/A
---
```

## Anti-Patterns

- Generating every optional document for a small project.
- Mixing Android and iOS rules into one route in a single-platform project.
- Treating source code or TODO comments as product intent.
- Allowing a constraint without a backing ADR.
- Allowing an active first-party build unit without a guide or explicit exemption.
- Duplicating current state in snapshot, feature state, handoff, and session history.
- Calling a request/click/launch “complete” before the owning completion boundary.
- Calling manual QA passed without build, environment/device, evidence, and acceptance owner.
- Letting a summary or template update silently override a project contract.
