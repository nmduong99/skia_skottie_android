# Mobile Agent Documentation Templates

This package provides one universal documentation contract for native mobile application projects,
with platform profiles for Android and native iOS. Business-specific behavior belongs in generated
project docs, never in the reusable templates.

## Entry Point

Start with [BOOTSTRAP_PROMPT.md](BOOTSTRAP_PROMPT.md). It selects:

1. universal `core/` templates;
2. exactly the applicable platform profile(s);
3. only optional feature, contract, delivery, and operating packages justified by the repository.

After bootstrap, normal agent sessions do not reread the bootstrap prompt. They always read the
generated project docs in this order:

```text
docs/STATE_SNAPSHOT.md
  -> docs/DOC_ROUTING.md
  -> docs/AGENT_CONTRACT.md
  -> focused docs selected by routing
```

`docs/SESSION_LOG.md` is appended after meaningful changes but is not a default preread.

## Layout

```text
docs/templates/
  README.md
  TEMPLATE_CATALOG.md
  BOOTSTRAP_PROMPT.md
  core/
    root document templates
    modules/
    features/
    contracts/
    delivery/
    operations/
  profiles/
    android/
    ios-native/
```

## Non-Negotiable Core Semantics

- Root `STATE_SNAPSHOT.md` and feature `STATE.md` describe what is true now and replace stale facts.
- `SESSION_LOG.md` records what agents did and is append-only.
- Every active constraint has a backing ADR.
- Every active first-party build unit has a guide; generated/vendor-only units need an explicit
  short-form exemption.
- Authored implementation files stay at or below 500 physical lines whenever practical. Split by
  cohesive responsibility/ownership, never arbitrary helper/extension dumps. Generated, vendored,
  and machine-produced files are exempt; unavoidable exceptions are justified in handoff.
- UI/product boundaries expose state, actions, events/results, configuration, lifecycle,
  cancellation, and typed failures without leaking implementation internals.
- Stable identity crosses asynchronous system UI, permission, SDK, network, and callback boundaries.
- Product intent, ownership, compatibility, migration, and acceptance are never inferred silently
  from current code.

Platform profiles refine these rules; they must not weaken or replace them.

## Template Ownership and Versioning

For cross-project reuse, extract this directory into a dedicated versioned template repository.
Each product materializes a selected snapshot rather than adding a runtime/build dependency.
See [REPOSITORY_SETUP.md](REPOSITORY_SETUP.md) for extraction, release, and upgrade rules.

Generated project docs should record:

```yaml
template_source: mobile-agent-doc-templates
template_version: <tag-or-revision>
profiles: [android] # or [ios-native], or both for a truly mixed repository
materialized_on: YYYY-MM-DD
```

Once materialized, project docs are authoritative for that project. A newer template version never
silently overwrites product decisions, state, constraints, contracts, or accepted evidence.

If project docs are intentionally ignored/unversioned to prevent developer conflicts, identify their
authoritative owner/location explicitly; do not imply that a local copy is shared repository truth.
