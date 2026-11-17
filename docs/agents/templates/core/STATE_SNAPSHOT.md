# Current Repository State

This root snapshot is the current repository handoff: what is true now after the most recent
meaningful changes. Read it first, then `DOC_ROUTING.md`, then `AGENT_CONTRACT.md`, before continuing
into focused routed docs. Replace stale facts; do not append chronology.

## Snapshot Metadata

- Last verified: `YYYY-MM-DD`
- Verified revision/build: `[value or unversioned local docs]`
- Documentation authority/versioning: `[tracked/generated/local/external owner]`
- Template source/version: `[repository URL/path plus immutable tag/revision]`
- Selected platform profile(s): `[android / ios-native / explicitly mixed]`
- Materialized/reviewed: `[YYYY-MM-DD by owner/agent]`

## Repository Shape

- Application(s): `[targets/modules/packages/processes/extensions]`.
- Active reusable/platform/data build units: `[summary]`.
- Removed/historical/demo units: `[summary and routing warning]`.

## Active Feature Tracks

| Feature | State | Source of truth | Pending gate/risk |
|---|---|---|---|
|  |  | `docs/features/.../STATE.md` |  |

Keep this concise and current. Detailed feature state belongs in feature `STATE.md`; milestone
history belongs in the session log or explicitly historical evidence docs.

## Global Ownership

- `[owner/module]` owns `[cross-feature concern]`.

## Global Constraints

- [Short cross-feature rule with link to `CONSTRAINTS.md`; do not duplicate full rationale.]

## Known Global Risks

| ID | Risk | Impact | Owner/next evidence |
|---|---|---|---|
| G-W1 |  |  |  |

## Verification Baseline

Last relevant checks (include date/build; omit stale exhaustive file lists):

- `[command/manual gate]` — `[result and what it proves]`.

## Recent Meaningful State Changes

Describe the resulting current state from the latest meaningful work, not a chronological task log.

| Area/file/build unit | Current resulting fact | Why it matters | Verified by |
|---|---|---|---|
|  |  |  |  |

Keep only changes needed to orient the next agent. Remove entries once absorbed into the stable
repository/feature summaries or no longer recent/relevant.

## Current Implementation Baseline

| Build unit/feature | Significant current files/components | Current role/status |
|---|---|---|
|  |  |  |

This is a compact ownership-oriented inventory, not an exhaustive file listing. Feature `STATE.md`
may carry the detailed baseline when root duplication would be large.

## Update Rule

Refresh this file after meaningful work changes the current repository state. Replace affected stale
facts rather than appending a task entry or blindly rewriting unrelated verified sections.

- Update root summaries when active feature status, repository shape, routing, ownership, global
  constraints, known risks, verification baseline, recent meaningful resulting state, or current
  implementation baseline changes.
- Update the routed feature `STATE.md` with detailed feature progress in the same handoff.
- If a task is meaningful but changes no current-state fact (for example, a pure internal refactor),
  append `SESSION_LOG.md` only.
- `SESSION_LOG.md` remains the authority for what the agent did; this file remains the authority for
  what is true now.
