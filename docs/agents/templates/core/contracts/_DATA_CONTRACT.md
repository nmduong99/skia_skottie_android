# [Dataset/Protocol] Data Contract

Use for persisted records, network payloads, analytics exports, inter-process messages, or structured
handoffs between teams/tools.

## Authority and Purpose

- Contract owner: `[role/module/team]`
- Producers: `[list]`
- Consumers: `[list]`
- Source of truth: `[system/file/API]`
- Environment(s): `[debug/staging/production/etc.]`
- Version: `[schema/protocol revision]`

## Grain and Identity

- One record represents: `[exact grain]`.
- Primary/stable identity: `[key]`.
- Uniqueness scope: `[scope]`.
- Ordering: `[defined or explicitly undefined]`.
- Timezone/time semantics: `[if applicable]`.
- Missing value: `[N/A/null/absent and distinction from zero/empty]`.

## Record Shape

| Field | Type | Required | Allowed values/units | Meaning | Sensitive? |
|---|---|---:|---|---|---:|
| `schema_version` | integer | yes | non-negative | Contract revision | no |
|  |  |  |  |  |  |

For rates or aggregates, retain numerator, denominator, unit, dimensions, source, and exact
inclusion/exclusion definition.

## Canonical Definitions

| Name | Definition | Completion/evidence boundary |
|---|---|---|
|  |  |  |

Do not merge similar names from different systems unless this contract explicitly defines the join.

## Producer Rules

- [When records are emitted/written.]
- [Atomicity, deduplication, retry, and partial-write behavior.]
- [Bounded enums/error codes; no raw exception strings as data fields.]

## Consumer Rules

- [Validation and unknown-field/version behavior.]
- [Missing/corrupt/duplicate record handling.]
- [Incomplete period/state handling where applicable.]

## Versioning and Migration

| Version | Reader behavior | Writer behavior | Compatibility status |
|---|---|---|---|
|  |  |  |  |

- Forward/backward compatibility: `[rule]`.
- Unknown version behavior: `[fail closed/fallback/etc.]`.
- Migration gate: `[link or N/A]`.

## Privacy, Security, and Retention

- Prohibited fields/content: `[PII, user content, paths, tokens, etc.]`.
- Redaction/anonymization: `[rule]`.
- Access and retention: `[owner-approved policy or Needs confirmation]`.
- Logging/export restrictions: `[rule]`.

## Validation Checklist

- [ ] Identity, grain, version, and required metadata are present.
- [ ] Units, timezone, and missing-value semantics are explicit.
- [ ] Unknown/corrupt/duplicate behavior is tested or manually validated.
- [ ] Compatibility and migration behavior are explicit.
- [ ] Sensitive and user-created data are excluded or handled by approved policy.
- [ ] Producer output and consumer interpretation agree on a representative fixture/export.
