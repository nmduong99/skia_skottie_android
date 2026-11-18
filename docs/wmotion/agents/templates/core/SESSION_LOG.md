# Session Log

Append-only audit trail of meaningful agent work. It must not become the current-state source of
truth and is not a default preread.

## Rules

- Append; do not rewrite prior entries except to correct clearly identified factual errors.
- Append one concise entry before handoff whenever a session changes code, docs, configuration,
  assets, schemas, operational state, or acceptance evidence.
- Answer-only, no-op inspection, and clarification-only sessions need no entry.
- Link authoritative requirements, constraints, decisions, contracts, gates, and state rather than
  duplicating their full contents.
- Record only checks actually run and evidence actually observed.
- Never reconstruct a missing entry from guesswork. If reliable diff/revision/gate evidence exists,
  append a clearly labeled `Recovered entry` with its evidence source. Otherwise append a `History
  gap` marker describing only the known missing range/context.
- Read this file only when `DOC_ROUTING.md` says chronology is relevant.

`SESSION_LOG.md` answers “what did agents do?”. Root `STATE_SNAPSHOT.md` and feature `STATE.md`
answer “what is true now?” and must be refreshed separately when those facts change.

## [YYYY-MM-DD] — [Task/Incident/Release Evidence]

- Scope: `[feature/modules/workflow]`
- Owner/request context: `[role, no personal/sensitive data]`
- Build/revision/environment: `[value]`

### Outcome

- [Outcome-first summary.]

### Changed or Investigated

- `[path/component]` — [why it mattered].

### Decisions and Contract Changes

- [ADR/contract/constraint links, or none.]

### Verification and Evidence

- `[command/manual/external check]` — `[result and what it proves]`.

### Remaining Risks or Follow-up

- [Risk, pending gate, owner, or none.]

## Recovered Entry / History Gap Format

```text
## [date or range] — Recovered entry | History gap
Evidence source: revision/diff/gate/owner record, or unavailable
Known facts:
- ...
Unknown/not reconstructed:
- ...
Recorded on:
```
