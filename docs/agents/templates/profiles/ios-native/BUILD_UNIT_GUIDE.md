# Native iOS Build-Unit Addendum

Use with `core/modules/_MODULE_TEMPLATE.md` for each active Xcode target or first-party Swift package.

## Xcode/SwiftPM Identity

- Unit: `[Xcode target | Swift package/product/target]`
- Container: `[workspace/project/Package.swift]`
- Product type: `[application/framework/library/extension/test/tool]`
- Bundle/module identifier: `[value or N/A]`
- Platform/deployment target: `[values]`
- Resource bundle/assets: `[owners]`
- First-party dependencies: `[targets/packages]`
- External packages/frameworks: `[values]`

## Entry Points, Capabilities, and Isolation

| Entry/API owner | Process/extension | Actor/thread contract | Entitlement/capability |
|---|---|---|---|
|  |  |  |  |

## Unit Verification

```text
xcodebuild -workspace <workspace> -scheme <scheme> -configuration Debug \
  -destination '<simulator-destination>' build

# For a standalone Swift package when applicable:
swift build
```

Record the exact project/workspace choice, shared scheme, configuration, destination, and package
test/static-analysis commands verified for this repository.
