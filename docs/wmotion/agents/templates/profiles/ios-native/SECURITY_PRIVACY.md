# Native iOS Security and Privacy Contract Addendum

Document only applicable surfaces and link accepted decisions/policies.

- Entitlements/capabilities: least privilege, target ownership, app groups, Keychain access groups,
  associated domains, push, background modes, iCloud/CloudKit when used.
- External entry: URL schemes, universal links, user activities, notification payloads, document
  imports, extension requests, and caller/source validation.
- Files/URLs: security-scoped access, bookmark lifecycle, file coordination, path containment, type
  validation, app-group boundaries, and backup exclusion.
- Privacy: `PrivacyInfo.xcprivacy`, required-reason APIs where applicable, Info.plist usage
  descriptions, tracking/ATT policy, SDK manifests, and App Store declarations matching behavior.
- Secrets and identity: Keychain ownership/accessibility, token redaction/rotation, no secrets in
  source, defaults, logs, screenshots, or analytics.
- Network/WebKit: ATS exceptions, certificate/domain policy, JavaScript/message handlers, navigation
  allowlists, file access, and untrusted content when used.
- Pasteboard/photos/camera/microphone/location/contacts: explicit product purpose, minimum access,
  denial behavior, and no background collection by inference.
- Logging/analytics/crash data: no PII, raw user content, security-scoped URLs, tokens, filenames,
  paths, or unbounded exception/server payloads.
