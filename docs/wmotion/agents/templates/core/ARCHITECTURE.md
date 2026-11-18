# Architecture

This root file is a small map of the application, build-unit dependency direction, entry points,
and cross-feature flows. Detailed behavior belongs in build-unit and feature docs.

## System Context

- Product/app: `[one sentence]`.
- Applications/processes/extensions: `[targets/modules/packages/processes]`.
- External systems/SDKs: `[systems and boundary owners]`.
- Persistence/content sources: `[stores/services/assets]`.

## Module Dependency Graph

```text
[application target/module]
  -> [feature units]
  -> [platform host]
  -> [core/domain]
  -> [data/integration]
```

Replace with the verified project/target/module/package graph. Mark planned dependencies as proposed;
do not mix them with current state.

## Module Summary

| Build unit | Type | Purpose | Depends on | Product policy allowed? |
|---|---|---|---|---:|
| `[app target/module]` | application |  |  | yes |
|  |  |  |  |  |

## Platform Entry Points

| Entry | Component/process | Trigger | Flow owner | Completion boundary |
|---|---|---|---|---|
| Launcher |  |  |  |  |
| Deep link |  |  |  |  |
| Service/worker/receiver/provider |  |  |  |  |

## Major Flows

```text
[user/system trigger] -> [app orchestration] -> [public boundary] -> [durable/OS/external completion]
```

Link feature architecture for details. Include process, external activity, service, or worker
transitions when they affect identity, lifecycle, or outcome evidence.

## Shared State and Data Ownership

| State/data | Source of truth | Writers | Consumers | Durable/versioned? |
|---|---|---|---|---|
|  |  |  |  |  |

## Boundary Rule

Start from `DOC_ROUTING.md`. Change this root map only when global dependency direction, entry points,
shared ownership, or cross-feature flows change.
