---
role: role_or_team
cadence: weekly_or_on_change
timezone: project_timezone_or_NA
required_now: true_or_false_or_conditional
---

# [Role] Collection/Delivery Brief

## Copy-Paste Request

> [Concise request stating window/build, exact outputs, denominator/evidence needs, missing-value rule,
> privacy restrictions, and where to return results.]

## Objective

[Which decision this role's evidence supports and what it cannot prove.]

## Source and Scope

- Source of truth: `[actual system]`.
- Window/environment/version/cohort: `[rule]`.
- Extraction/evidence timestamp: `[required]`.
- Known backfill/incompleteness: `[rule]`.

## Required Output

| Record/metric/evidence | Raw inputs | Value/result | Dimensions/context | Definition | Notes |
|---|---|---|---|---|---|
|  |  |  |  |  |  |

## Interpretation Boundaries

- [What must not be merged, inferred, or treated as downstream completion.]
- [Minimum sample/evidence threshold.]

## Validation Checklist

- [ ] Window, timezone, source, environment/build/version, and extraction time are present.
- [ ] Rates include raw numerator/denominator or are marked unavailable.
- [ ] Missing/uninstrumented evidence is not represented as zero or success.
- [ ] Definitions and source-specific caveats are preserved.
- [ ] Sensitive data and user-created content are removed or handled by approved policy.

## Handoff Format

```text
Role/source:
Window/build/environment:
Completeness/backfill status:
Output attached/pasted:
Known limitations:
Extracted/observed at:
```
