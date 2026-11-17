# Bootstrap Prompt — Native Mobile Agent Docs

Use this once when a native mobile repository lacks reliable project-specific agent documentation.
After bootstrap, normal sessions use the generated three-file preread and routed docs.

## Objective

Inspect the repository and materialize the smallest accurate documentation set from these templates.
Preserve all non-negotiable core semantics. Do not invent product intent, ownership, compatibility,
migration, public API direction, or acceptance policy.

## 1. Read and Select

Read completely, in order:

1. `docs/templates/README.md`;
2. `docs/templates/TEMPLATE_CATALOG.md`;
3. `docs/templates/core/README.md` and every template listed in the catalog's Universal Core Root
   Set and Outputs table;
4. exactly the applicable platform profile:
   - `docs/templates/profiles/android/`, or
   - `docs/templates/profiles/ios-native/`;
5. only optional feature/contract/delivery/operations templates justified by the repository.

For a mixed monorepo, select both profiles and create explicit, separate Android and iOS routes.
Do not blend platform constraints into an ambiguous shared rule.

## 2. Establish Authority and Evidence

Determine whether project docs are version-controlled, generated, local/ignored, or externally
owned. Record the template source/version/profile selection and the owner of generated docs.

Classify every statement:

| Class | Meaning | May become authoritative without clarification? |
|---|---|---:|
| Verified | Source/config/build/runtime evidence | Yes, for current implementation facts |
| Documented decision | Accepted owner/ADR/spec statement | Yes |
| Inferred | Plausible interpretation of code/naming/TODO | No; label and ask |
| Unknown/conflicting | Insufficient evidence | No; record question |

## 3. Optional Delegated Discovery

If the agent runtime supports subagents, the primary may delegate bounded, read-only evidence scans
after it has read all selected template instructions. Suggested independent scans:

- build units, dependency graph, entry points, and toolchain;
- concurrency, lifecycle, background work, and resources;
- persistence, networking, assets, security, and privacy;
- tests, CI, release/signing, diagnostics, and existing docs.

Delegation is optional, not a repository contract. Subagents collect evidence only; they do not make
product, ownership, architecture, migration, or acceptance decisions. The primary reconciles
conflicts, asks clarifying questions, and owns final docs. Do not let multiple agents concurrently
edit the same authoritative document.

## 4. Explore Using the Selected Profile

Follow the selected profile's `BOOTSTRAP_CHECKLIST.md` completely. In all cases:

- enumerate every active first-party build unit and explicit generated/vendor exemptions;
- trace user/system workflows to real completion boundaries;
- map state, actions, events/results, configuration, lifecycle/cancellation, and typed failures at
  public integration boundaries;
- inventory execution contexts, async ordering, stable identity, late results, and terminal release;
- inspect persistence/schema/version/migration/backup, external entry points, permissions,
  sensitive data, and asset publication;
- inventory authored implementation files over 500 physical lines and document cohesive splits or
  justified exceptions;
- distinguish compile, automated behavior, manual device, and external-owner evidence.

## 5. Clarify Before Inventing

Ask when behavior, ownership, public API, abstraction, concurrency, persistence, compatibility,
backup, migration, security/privacy, visual source of truth, acceptance threshold, or documentation
authority is ambiguous. Continue documenting unrelated verified facts while answers are pending.

## 6. Materialize Docs in Authority Order

1. `REQUIREMENTS.md` — confirmed outcomes and scope.
2. `ARCHITECTURE.md` and `MODULE_BOUNDARIES.md` — verified structure and ownership.
3. `CONSTRAINTS.md` — falsifiable active rules.
4. `DECISIONS.md` — backing ADR for every active constraint and other durable decisions.
5. One guide per active first-party build unit or explicit allowed exemption.
6. Large feature packages and focused contracts/delivery/operating docs.
7. `STATE_SNAPSHOT.md` — current global state, recent resulting facts, and implementation baseline.
8. `DOC_ROUTING.md` — three prereads, focused routes, precedence, and update triggers.
9. `AGENT_CONTRACT.md` — universal workflow plus selected platform build/lifecycle/tooling rules.
10. `SESSION_LOG.md` — append the bootstrap entry; exclude it from default prereading.

Generated docs become project-owned truth. Record provenance, but do not retain template placeholders
or copy both platform profiles into a single-platform project's mandatory docs.

## 7. Configure Session Entry

Update repository entry instructions when authorized to require:

```text
At the start of every agent session, read docs/STATE_SNAPSHOT.md, docs/DOC_ROUTING.md, and
docs/AGENT_CONTRACT.md in that order, then only the focused documents selected by routing.
Do not preread docs/SESSION_LOG.md unless chronology is needed.
```

## 8. Verify Proportionately

- Run the selected profile's narrow build/type-check commands when requested or useful under project
  policy; do not default to release/archive distribution builds.
- Do not add automated tests when project policy requires manual QA unless explicitly requested.
- Validate schemas, paths, archives, fixtures, entitlements/capabilities, and generated outputs when
  applicable.
- Keep manual-device and external-system gates pending until actual evidence exists.

## Completion Checklist

- [ ] The universal core root set, exactly the applicable platform profile(s), and every selected
      optional template were read completely; unselected optional packages were not preread.
- [ ] Provenance and project-doc authority are explicit.
- [ ] Product intent and roadmap were not inferred from implementation/TODOs.
- [ ] Three mandatory prereads and focused routing are consistent everywhere.
- [ ] Every active constraint has a backing ADR.
- [ ] Every active first-party build unit has a guide or allowed explicit exemption.
- [ ] Authored implementation files above 500 lines are split or justified.
- [ ] Public boundaries cover state/actions/events/config/lifecycle/failures and stable async identity.
- [ ] Large feature packages contain acceptance criteria and current tasks.
- [ ] State docs contain current facts; `SESSION_LOG` contains the bootstrap chronology.
- [ ] No irrelevant platform terminology or fictional business rule remains.
