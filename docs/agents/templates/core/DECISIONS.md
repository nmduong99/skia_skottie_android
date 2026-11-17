# Architectural Decisions

ADRs record why an accepted, non-obvious direction exists. They do not replace current constraints,
requirements, state, contracts, or acceptance evidence.

## ADR Rules

- Use a root ADR for cross-feature/module direction; use feature ADRs for feature-local choices.
- Every active constraint has a backing ADR. When platform behavior forces the constraint,
  a short ADR records the platform fact, the chosen compliance boundary, and its consequences.
- Do not create ADRs for obvious syntax or routine implementation details that do not establish an
  active constraint or durable direction.
- Observed code is not automatically an accepted decision. Use `Proposed` or ask the owner.
- Never edit history to pretend a superseded decision never existed. Add a new ADR and link both.
- Link active consequences from `CONSTRAINTS.md`, boundaries, or contracts without duplicating them.

## ADR-001: Agent Documentation Structure

- Date: `YYYY-MM-DD`
- Status: `Accepted`
- Owner/approver: `[role/team]`
- Supersedes: `N/A`

### Context

Agents need a small reliable entry point while platform features, build units, contracts, and operational
evidence change at different cadences. One large document causes unrelated prereading, duplicated
facts, and stale policy.

### Decision

- Root docs own routing, global state, cross-project architecture/ownership, and universal rules.
- Large features use routed feature packages with separate state, requirements, constraints,
  architecture, boundaries, roadmap, and decisions.
- Focused integration/data/asset contracts own cross-boundary semantics.
- Acceptance, migration, handoff, and runbook docs remain distinct because they have different
  owners and evidence/update cadence.
- Current state replaces stale facts; agent work chronology lives in append-only `SESSION_LOG.md`,
  which is written at handoff but excluded from default prereading.

### Consequences

- Agents read only the smallest routed set.
- Summaries must link to and not override authoritative contracts.
- Every authoritative doc needs a route, owner, and update trigger.
- Small repositories/features should omit unnecessary packages.

### Verification and Revisit Trigger

- Review when agents repeatedly miss required docs, routes exceed a practical preread set, or two
  documents claim authority for the same fact.

## ADR-[NNN]: [Decision Title]

- Date: `YYYY-MM-DD`
- Status: `Proposed | Accepted | Superseded`
- Owner/approver: `[role/team]`
- Supersedes: `[ADR or N/A]`
- Related: `[requirements/constraints/contracts/gates]`

### Context

[Concrete problem, platform/product constraints, incident or measured evidence.]

### Decision Drivers

- [What must be optimized/preserved.]

### Options Considered

1. `[Option]` — [benefit/cost/risk].
2. `[Option]` — [benefit/cost/risk].

### Decision

[Specific accepted choice, owner, and public/API/dependency consequences.]

### Consequences

- Positive: [result].
- Cost/tradeoff: [result].
- Prohibited future shortcut: [result].
- Required docs/evidence: [result].

### Verification and Revisit Trigger

- Verification: `[source/test/measurement/manual/external evidence]`.
- Revisit when: `[new platform, scale, incident, product requirement, or evidence threshold]`.
