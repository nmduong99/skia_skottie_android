# Feature: [Feature Name]

This directory is the routed documentation package for `[feature]`. This README is a first-read map,
not a second source of truth for every feature fact.

## Goal

[One stable, confirmed paragraph describing user/business outcome. Mark unconfirmed intent as
`Needs confirmation`; do not infer it from implementation alone.]

## Authority and Status

- Status: `proposed | active | maintenance | deprecated | historical`
- Product owner: `[role/team]`
- Technical owner(s): `[role/team/module]`
- Source of truth for current state: [`STATE.md`](STATE.md)
- Last verified: `YYYY-MM-DD`

## Read Map

| Task | Read first | Read conditionally |
|---|---|---|
| Any feature task | `STATE.md`, `REQUIREMENTS.md`, `CONSTRAINTS.md` | — |
| Definition of done / QA | `ACCEPTANCE.md` | named delivery gates and device/external evidence |
| Backlog / follow-up | `TASKS.md` | `ROADMAP.md` for confirmed milestone ordering |
| Architecture/data flow | `ARCHITECTURE.md`, `MODULE_BOUNDARIES.md` | `DECISIONS.md` when direction may change |
| Planning/status | `ROADMAP.md`, `STATE.md` | relevant acceptance gate |
| Integration/data/assets | relevant file under `contracts/` | handoff/runbook/gate selected by routing |

Remove rows and files that the feature does not need. The project `DOC_ROUTING.md` remains the
authority for actual task routing.

## Package Rules

- Keep current facts in `STATE.md`; replace stale statements rather than appending history.
- Keep confirmed behavior in `REQUIREMENTS.md`, hard rules in `CONSTRAINTS.md`, and rationale in
  `DECISIONS.md`.
- Keep stable feature definition of done in `ACCEPTANCE.md`; named cutover/migration/performance
  gates provide evidence for subsets of those criteria.
- Keep actionable pending work in `TASKS.md`; remove or resolve completed items instead of turning it
  into chronology.
- Put consumer-facing boundary semantics in focused contracts, not in a growing README.
- Acceptance files contain evidence for a named gate, not general feature status.
- If a summary conflicts with its linked contract, stop and reconcile the source of truth.
