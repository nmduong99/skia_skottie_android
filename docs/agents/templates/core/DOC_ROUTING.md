# Documentation Routing

This file answers: “For this task, what is the smallest authoritative doc set to read?”

Read `docs/STATE_SNAPSHOT.md`, then this file, then `docs/AGENT_CONTRACT.md` before the focused routed
documents. Do not read `SESSION_LOG.md` unless detailed chronology is required.

## Always Read (3 files)

- `docs/STATE_SNAPSHOT.md`
- `docs/DOC_ROUTING.md`
- `docs/AGENT_CONTRACT.md`

## Route Format

Each route must include:

- **Trigger:** concrete feature, module, class, file, workflow, or external system names.
- **Mandatory:** smallest source-of-truth set; target three files when practical.
- **Conditional:** contracts, decisions, gates, runbooks, or history selected by subtask.
- **Precedence:** which route wins when old/new or product/reusable paths overlap.
- **Do not read:** optional exclusion when unrelated history commonly causes mistakes.

## Task Routes

### [Feature/Product Workflow]

**Trigger:** task mentions `[workflow, feature name, route, ViewModel/API classes]`.

**Mandatory:**
- `docs/features/<feature>/STATE.md`
- `docs/features/<feature>/REQUIREMENTS.md`
- `docs/features/<feature>/CONSTRAINTS.md`

**Conditional:**
- `ACCEPTANCE.md` / `TASKS.md` — definition of done, QA evidence, or actionable backlog
- `ARCHITECTURE.md` / `MODULE_BOUNDARIES.md` — data flow, ownership, or public API changes
- relevant `contracts/*` — only when crossing that boundary
- relevant `delivery/*GATE.md` — implementation or evidence for that gate
- `DECISIONS.md` — direction or prior rationale may change

**Precedence:** [State explicit old/new or product/shared routing precedence.]

### [Build Unit/Platform Area]

**Trigger:** task touches `[target/module/package]`, `[types/files]`, background execution, extensions,
storage, networking, media, renderer, or another distinct platform owner.

**Mandatory:**
- `docs/modules/<module>.md`
- relevant root or feature `CONSTRAINTS.md`

**Conditional:**
- `ARCHITECTURE.md` — flow change
- integration/data contract — boundary change
- acceptance/runbook — operational or runtime verification

### Cross-Module or Ownership Change

**Trigger:** public API crosses modules, dependency direction changes, a module is added/removed, or
product policy appears in a reusable module.

**Mandatory:**
- `docs/ARCHITECTURE.md`
- `docs/MODULE_BOUNDARIES.md`
- relevant feature/module boundary docs

**Conditional:**
- `CONSTRAINTS.md` and `DECISIONS.md`
- source-reuse or migration matrix/gate

### Incident, Hang, Crash, or Lifecycle Failure

**Trigger:** platform responsiveness incident, crash, freeze/hang, lost result, scene/process
recreation, external system UI return, background component failure, corrupted persistence, leaked
task/thread/resource, or production diagnostic.

**Mandatory:**
- affected feature `STATE.md` + `CONSTRAINTS.md`
- owning module guide
- incident/triage runbook if present

**Conditional:**
- `SESSION_LOG.md` — only when chronology is useful
- acceptance gate — when reproducing or validating remediation

Do not patch from a stack breadcrumb alone; classify the owning lifecycle and completion boundary.

### Data, Analytics, or External Reporting

**Trigger:** metrics, event schema, export, cohort, dashboard, attribution, operational report, or
another inter-team dataset.

**Mandatory:**
- owning data contract
- package README/operating brief

**Conditional:**
- source-specific role brief/runbook
- scorecard or acceptance gate

Preserve source definitions, missing values, time windows, privacy rules, and join boundaries.

## Update Rules

| What changed | Authoritative update |
|---|---|
| Current feature status | feature `STATE.md`; replace stale facts |
| Global active routes/ownership | root `STATE_SNAPSHOT.md` and/or this file |
| Current implementation baseline, recent resulting facts, risks, or verification | root and/or feature state; replace stale facts |
| Product behavior/scope | relevant `REQUIREMENTS.md` |
| Architecture/flow | relevant `ARCHITECTURE.md` |
| Ownership/public API | boundaries + owning module guide/contract |
| Hard rule | relevant `CONSTRAINTS.md` |
| Accepted direction | relevant `DECISIONS.md` |
| Boundary schema/semantics | owning contract |
| Gate evidence/status | named gate; reflect status in feature state |
| Feature definition of done or actionable backlog | feature `ACCEPTANCE.md` / `TASKS.md` |
| Repeatable procedure | owning runbook |
| Meaningful agent work completed | append `SESSION_LOG.md`; it remains excluded from default preread |

Do not require a row for every file regardless of type. Require every authoritative file to have a
clear owner, route, and update trigger. Do not append chronology to state, constraints, architecture,
or contracts. The session log is the dedicated repository-wide chronology.
