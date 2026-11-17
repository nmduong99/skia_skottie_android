# [Outcome] Acceptance Gate

This gate defines the evidence required to call `[outcome]` accepted. Implementation or compilation
alone does not close a gate that requires runtime, device, external-system, or owner confirmation.

## Authority and Status

- Status: `draft | ready | pending-evidence | accepted | rejected | superseded`
- Acceptance owner: `[role/team]`
- Technical evidence owner: `[role/team]`
- Target build/revision: `[value]`
- Target environments/devices: `[values]`
- Accepted on: `YYYY-MM-DD or N/A`

## Scope

- In scope: `[outcome and boundaries]`.
- Out of scope: `[related behavior not proven by this gate]`.
- Entry criteria: `[implementation/config/data prerequisites]`.

## Invariants

- [Falsifiable rule that must hold throughout the matrix.]

## Acceptance Matrix

| ID | Scenario | Setup/input | Expected observable result | Evidence required | Status |
|---|---|---|---|---|---|
| A1 |  |  |  | screenshot/log/export/measurement | pending |

Include happy path, cancellation, retry/failure, lifecycle/process recreation, boundary values, and
representative business variants where relevant.

## Diagnostics and Evidence

- Required logs/fields/counters: `[bounded non-sensitive evidence]`.
- Artifact location/format: `[path/link/report]`.
- Evidence freshness: `[same build/revision/window]`.
- Prohibited evidence/data: `[PII, user content, stale logs, etc.]`.

## Automated Evidence

| Command/check | Result | Build/date | What it proves | What it does not prove |
|---|---|---|---|---|
|  |  |  |  |  |

## Manual/External Evidence

| Scenario IDs | Device/environment/source | Result | Evidence | Owner/date |
|---|---|---|---|---|
|  |  |  |  |  |

## Failure, Rollback, and Stop Conditions

- Stop/reject when: `[conditions]`.
- Fail-closed behavior: `[what remains preserved]`.
- Rollback/disable path: `[link or N/A]`.
- Bug report must preserve: `[identity/version/phase/error/evidence fields]`.

## Closure

- Final status: `[status]`.
- Accepted exceptions: `[owner-approved exception or none]`.
- Remaining risks moved to: `[STATE/TASKS path]`.
