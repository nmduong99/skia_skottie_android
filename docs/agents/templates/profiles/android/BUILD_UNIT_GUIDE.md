# Android Build-Unit Addendum

Use with `core/modules/_MODULE_TEMPLATE.md` for each active Gradle module.

## Gradle Identity

- Gradle path: `:[module]`
- Plugin(s): `[com.android.application/library, kotlin-jvm, etc.]`
- Namespace/application ID: `[value or N/A]`
- Variants/flavors: `[values]`
- Public `api` dependencies: `[values]`
- Internal `implementation` dependencies: `[values]`

## Android Components and Resources

| Component/resource owner | Manifest/process/exported state | Lifecycle/public role |
|---|---|---|
|  |  |  |

## Module Verification

```text
./gradlew :[module]:[narrowestCompileTask]
```

Record variant-specific lint/tests/consumer rules only when applicable.
