# [Target] Source Reuse and Disposition Matrix

This review prevents a new implementation from accidentally depending on, copying, or
preserving compatibility with a reference project/module without an explicit decision.

## Scope and Ownership

- Target owner: `[module/feature]`
- Reference sources: `[repositories/modules/versions]`
- Allowed relationship: `reference-only | copy-and-own | runtime dependency | mixed by row`
- Compatibility promise: `[explicit statement or none]`

## Disposition Vocabulary

- **REUSE AS DEPENDENCY** — consume through an approved stable API.
- **COPY AND OWN** — copy/adapt; target owns future evolution and attribution obligations.
- **PORT ALGORITHM** — reproduce reviewed behavior, not lifecycle/architecture wholesale.
- **USE AS PATTERN** — design reference only; rewrite for target contracts.
- **KEEP EXISTING TARGET** — reference offers no justified replacement.
- **REJECT** — prohibited due to ownership, lifecycle, security, compatibility, or quality concerns.
- **NEEDS DECISION** — do not implement until owner confirms.

## Matrix

| Reference source/area | Disposition | Target owner/location | Required adaptation | Compatibility implication | Evidence/decision |
|---|---|---|---|---|---|
|  |  |  |  |  |  |

## Explicitly Rejected

- [Concrete dependency/type/pattern and failure it would reintroduce.]

## Licensing, Provenance, and Security

- Source license/ownership: `[verified status]`.
- Attribution obligations: `[rule]`.
- Secrets/generated/vendor content exclusions: `[rule]`.
- Security review required: `[yes/no and owner]`.

## Validation

- [ ] No undeclared build/runtime dependency was introduced.
- [ ] Copied code has local package/module ownership and no hidden source-checkout requirement.
- [ ] Lifecycle, concurrency, persistence, and error behavior were reviewed for the target app.
- [ ] Rejected compatibility fields/adapters did not leak into the target schema/API.
- [ ] Reference provenance and licensing obligations are recorded.
