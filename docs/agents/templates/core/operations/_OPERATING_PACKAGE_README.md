# [Operating Package] Coordination Guide

Use when several roles or systems repeatedly contribute data/evidence to one application product,
quality, release, acquisition, monetization, support, or operational decision process.

## Purpose and Decisions Supported

1. [Decision/question this package must answer.]

## Shared Operating Contract

- Cadence/window: `[daily/weekly/per release/on demand]`.
- Timezone and completeness rule: `[value]`.
- Environment/cohort/version rule: `[value]`.
- Missing value: `[N/A/null and distinction from zero]`.
- Shared data contract: `[path]`.
- Privacy/redaction: `[rule]`.

## Roles and Outputs

| Role | Brief | Required? | Source | Primary output |
|---|---|---:|---|---|
|  |  |  |  |  |

## Source-of-Truth Boundaries

| Question/metric/evidence | Source of truth | Must not do |
|---|---|---|
|  |  |  |

Similar labels from separate systems are not automatically joinable. Preserve original definitions,
populations, windows, and attribution rules.

## Operating Flow

1. Coordinator publishes the complete window/build/release context.
2. Each owner submits its role brief output with source and extraction/evidence metadata.
3. Coordinator validates definitions, denominators, completeness, versions, and missing values.
4. Coordinator fills the scorecard and separates instrumentation/evidence gaps from product failure.
5. Authorized owners choose bounded actions, owners, target outcomes, and guardrails.
6. The next review checks whether actions moved outcomes without harming guardrails.

## Known Gaps

| Gap | Decision blocked | Owner | Remediation/target |
|---|---|---|---|
|  |  |  |  |

## Agent Rules

- Compute only from supplied compatible inputs.
- Preserve raw counts/sample size with rates.
- Do not compare incomplete and complete windows without explicit normalization.
- Do not infer causation from correlation or one qualitative report.
- Do not expose PII, user-created content, tokens, raw paths, or unauthorized identifiers.
