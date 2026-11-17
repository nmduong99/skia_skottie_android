# [Feature] Architecture

## End-to-End Flow

```text
[entry] -> [product owner] -> [domain/API] -> [platform/runtime] -> [completion evidence]
```

Describe the completion boundary, not only the button or entry point.

## Components

| Component | Module | Responsibility | Public boundary |
|---|---|---|---|
|  |  |  |  |

## State and Control Flow

| State/data | Source of truth | Writers | Consumers | Durable? |
|---|---|---|---|---|
|  |  |  |  |  |

## Asynchronous Boundaries

Document tasks/coroutines, actors/queues, callbacks/delegates, system UI results,
service/extension/background-work lifecycle, GPU/render contexts, and external SDK callbacks that
affect correctness.

## Failure and Recovery Flow

| Phase | Typed failure | Owner | User-visible outcome | Retry/recovery |
|---|---|---|---|---|
|  |  |  |  |  |

## Related Contracts and Decisions

- [Focused contract/ADR links.]
