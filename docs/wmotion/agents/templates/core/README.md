# Universal Core Contract

These templates define platform-neutral semantics shared by native Android and native iOS projects.
Read every selected core template completely, then apply exactly the selected platform profile.

## Core Documents

- `STATE_SNAPSHOT.md`, `DOC_ROUTING.md`, and `AGENT_CONTRACT.md` are the mandatory session prereads.
- `SESSION_LOG.md` is append-only meaningful-work history and is not preread by default.
- `REQUIREMENTS`, `ARCHITECTURE`, `MODULE_BOUNDARIES`, `CONSTRAINTS`, and `DECISIONS` own stable
  product, structure, ownership, invariant, and rationale semantics.
- `modules/` means build-unit guides. The selected platform profile defines which targets/modules/
  packages require one.
- `features/`, `contracts/`, `delivery/`, and `operations/` are selected only when justified.

## Profile Composition Rule

Profiles refine generic terms such as build unit, UI/main isolation, lifecycle, entry point,
permission, build configuration, and distribution. During materialization:

- merge platform-specific rules into the owning generated core doc; or
- create one focused routed platform doc when merging would make the root doc too large.

Do not duplicate the same rule in both places. The generated project must say which document wins if
both a summary and a focused platform contract mention the same concern.

Profiles cannot weaken the 500-line source-file contract, three prereads, append-only session history,
replace-current-state semantics, backing ADR requirement, build-unit coverage, or ask-when-ambiguous
rule.
