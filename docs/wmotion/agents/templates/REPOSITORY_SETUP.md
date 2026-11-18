# Template Repository Setup and Distribution

This directory is intentionally self-contained so it can become a dedicated repository such as
`mobile-agent-doc-templates`. Do not split Android and iOS into independent repositories; universal
contract changes would drift.

## Extracting This Package

When an authorized destination is available:

1. preserve the package at `docs/templates/` in the new repository so bootstrap paths remain valid;
2. preserve `core/`, `profiles/android/`, and `profiles/ios-native/` together;
3. initialize the chosen VCS and record the initial source repository/revision/date;
4. validate both platform profiles before tagging the first release;
5. publish immutable semantic versions or revisions.

The standalone repository may add a small root `README.md`, release notes, and validation fixtures,
but `docs/templates/BOOTSTRAP_PROMPT.md` remains the portable product-repository entry point.

Do not initialize a nested VCS inside a product repository unless that ownership model is explicitly
approved.

## Release Policy

Classify template changes:

- **Patch:** wording, examples, broken links, or validation improvements with no workflow semantic
  change.
- **Minor:** new optional template/profile capability that does not alter existing generated
  contracts.
- **Major:** preread order, state/history semantics, ADR requirement, 500-line rule, build-unit
  coverage, documentation authority, update triggers, or other agent workflow contract changes.

Every release records:

- core semantic changes;
- Android profile changes;
- native iOS profile changes;
- migration guidance for already materialized project docs;
- validation fixtures/results.

## Materializing Into a Product

1. Pin a template tag/revision and select the platform profile(s).
2. Run `BOOTSTRAP_PROMPT.md`; do not blindly copy unresolved placeholders.
3. Generate project-owned docs under the product's `docs/` tree.
4. Record template source/version/profile provenance in `STATE_SNAPSHOT.md`.
5. Keep product docs independent of the template repository at build/runtime.

## Upgrading Existing Project Docs

A template upgrade is a contract review, not file synchronization:

1. compare release semantics with the project's current contracts;
2. route changes to their owning project docs;
3. ask owners before changing product behavior, architecture, ownership, compatibility, migration,
   acceptance, or documentation authority;
4. preserve project ADR/history and append a project `SESSION_LOG` entry;
5. update provenance only after the project-specific review is complete.

Never overwrite `STATE`, requirements, constraints, decisions, contracts, gates, or history from a
new blank template.

## Validation Fixtures

Before releasing the standalone repository, validate at least:

- one multi-module native Android fixture;
- one native iOS fixture with an app target and first-party Swift package or extension;
- one small single-unit project proving optional packages are not generated unnecessarily;
- platform-leakage scans: universal core contains no platform-only contract, Android profile contains
  no iOS requirements, and iOS profile contains no Android requirements;
- semantic checks for three prereads, append-only session history, replace-current-state behavior,
  backing ADRs, build-unit coverage, and the 500-line authored-source rule.
