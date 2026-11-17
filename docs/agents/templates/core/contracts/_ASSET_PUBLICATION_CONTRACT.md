# [Asset Family] Publication Contract

Use for designer-to-app, offline-tool-to-runtime, bundled-pack, CDN, localization, media, model, or
other source-to-runtime asset pipelines.

## Authority and Roles

| Role | Responsibility |
|---|---|
| Source author |  |
| Packager/converter |  |
| Publisher/CDN owner |  |
| App materializer/cache |  |
| Runtime consumer |  |

Raw source ownership and runtime artifact ownership must remain distinct.

## Source and Publication Layout

```text
[source tree]

[published tree/archive]
```

State which files are runtime inputs, catalog/preview artifacts, edit references, metadata, or
delivery-only files. Define normalized names versus names/case/extensions that must be preserved.

## Manifest/Schema

- Schema/version: `[value]`.
- Stable asset/package identity: `[key]`.
- Relative-path and root-containment rules: `[rule]`.
- Required fields/files: `[list]`.
- Optional fields/files and defaults: `[list]`.
- Coordinate/color/time/unit conventions: `[rule]`.

## Authoring Rules

- [Exact naming/binding constraints.]
- [Supported limits/envelope and what requires extra QA.]
- [What runtime may infer and what it must never guess.]
- [Source immutability and output directory policy.]

## Transformation and Publication Flow

```text
author source -> validate -> convert/package -> publish metadata/artifacts -> materialize -> consume
```

For each phase identify inputs, outputs, owner, atomicity, and failure handling.

## Runtime Consumption Contract

| Published element | Runtime owner | Identity/binding | Lifecycle/rebuild rule |
|---|---|---|---|
|  |  |  |  |

Do not persist runtime handles, decoded objects, texture IDs, open streams, or cache internals as
semantic asset state.

## Compatibility, Cache, and Rollout

- Schema/app-version compatibility: `[rule]`.
- CDN/cache invalidation key: `[rule]`.
- Publication order: `[metadata last/artifacts first/etc.]`.
- Rollback/disable behavior: `[rule]`.
- Missing/corrupt asset behavior: `[visible typed failure/fallback]`.

## Validation Levels

| Level | Checks | Failure policy | Owner |
|---|---|---|---|
| Packaging | paths, schema, required files, basic geometry/metadata | skip/fail |  |
| Publication | artifact presence, hashes/URLs/cache keys | stop/rollback |  |
| Runtime | representative load/render/use | recover/fail visibly |  |
| Release | target-device/business acceptance | gate |  |

Distinguish errors from warnings. Never silently bind a different asset when identity is ambiguous.
