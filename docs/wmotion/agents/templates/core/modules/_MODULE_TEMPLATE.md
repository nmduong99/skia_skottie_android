# Build Unit: `[target/module/package]`

This is the authoritative implementation and public-boundary guide for `[target/module/package]`.

Create one guide for every active first-party build unit selected by the platform profile. A
generated/vendor-only unit may use a short-form exemption recorded in `MODULE_BOUNDARIES.md`,
including owner, reason, and where its build/public contract is documented. Do not silently skip
demo, extension, integration, SDK, or tooling units.

## Summary

- Build-system type: `[application/library/framework/target/package/etc.]`
- Purpose: `[one sentence]`
- Owner: `[role/team]`
- Consumers: `[build units]`
- Last verified: `YYYY-MM-DD`

## Package Layout

| Package | Ownership | Public/internal |
|---|---|---|
| `[root]` | Reserved for deliberate host-facing API/namespace | public |
|  |  |  |

If a new file does not fit, add a cohesive package and ownership row in the same change. Do not use
the root package or arbitrary helpers/extensions as temporary storage.

## Public API

For each host-facing type document purpose, callers, concurrency/lifecycle contract, and compatibility.

### `[PublicType]`

```text
[Minimal public signature shape; keep synchronized with source.]
```

- Callers: `[modules]`.
- State/actions/events/config/failures: `[contract link or summary]`.
- Threading/lifecycle: `[rule]`.
- Compatibility: `[rule]`.

## Internal Ownership

| Component/package | Responsibility | Must not leak |
|---|---|---|
|  |  |  |

## State and Data

| State/data | Owner/source of truth | Writers | Consumers | Durable/versioned? |
|---|---|---|---|---|
|  |  |  |  |  |

## Threading and Async Boundaries

| Operation | Caller context | Owner context | Handoff semantics | Cancellation/late-result rule |
|---|---|---|---|---|
|  |  |  |  |  |

Remove this section only for a provably synchronous pure unit. Include UI/main isolation, IO,
worker/extension/service, SDK callback/delegate, media/render, and external system UI interactions
that apply.

## Lifecycle and Resources

```text
[create/attach/start] -> [active/pause/recreate] -> [cancel/release]
```

| Resource/cache | Lifecycle invalidation | Data-change eviction | Terminal release | Rebuild source |
|---|---|---|---|---|
|  |  |  |  |  |

## Dependencies and Boundary Rules

- May depend on: `[build units/libraries]`.
- Must not depend on: `[product/platform/internal owners]`.
- Product configuration seam: `[API or N/A]`.
- Related contracts/ADRs: `[links]`.

## Verification

- Compile/check: `[narrow command]`.
- Runtime/manual: `[workflow/device/environment or N/A]`.

## Known Risks

| ID | Risk/workaround | Affected environment | Evidence | Owner/next step |
|---|---|---|---|---|
|  |  |  |  |  |

Keep current risks only. Historical incidents belong in a triage doc or optional session history.

## Source-File Size Review

- Authored implementation files over 500 physical lines: `[none or paths]`.
- Existing approved exceptions and reason: `[none or list]`.
- Planned cohesive split owner/boundary: `[N/A or plan]`.

Generated, vendored, and machine-produced files are exempt. Do not create arbitrary helper or
extension dumps merely to satisfy the number.
