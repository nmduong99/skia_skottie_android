# [Feature] Module Boundaries

## Ownership

| Concern | Owning module/component | Product policy owner | Must not be owned by |
|---|---|---|---|
|  |  |  |  |

## Public Integration Surfaces

| Boundary | State | Actions | Events/results | Configuration | Failure surface |
|---|---|---|---|---|---|
|  |  |  |  |  |  |

Public boundaries must be lifecycle-safe and expose semantic data rather than internal View,
renderer, decoder, database, or SDK implementation objects unless the architecture explicitly
requires a platform type.

## Dependency Rules

- [Allowed dependency direction.]
- [Forbidden dependency/product-policy leakage.]

## Ownership Changes Requiring Confirmation

- [List decisions that cannot be made silently by an implementation agent.]
