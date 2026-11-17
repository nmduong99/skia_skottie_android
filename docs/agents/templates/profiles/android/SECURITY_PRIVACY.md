# Android Security and Privacy Contract Addendum

Document only applicable surfaces and link accepted decisions/policies.

- Manifest components: exported state, permissions, caller validation, process ownership.
- Incoming Intents/deep links: allowlists, nested Intent/redirect prevention, parcelable/URI checks.
- PendingIntent: mutability, explicit target, request identity, replay behavior.
- Files/URIs: `FileProvider`, grants, persisted permissions, path/root containment, MIME validation.
- Runtime permissions: request/result owner, denial/permanent-denial behavior, lifecycle restoration.
- Network/WebView: cleartext/certificate/domain policy, JavaScript/bridge/file access when used.
- Storage/backup: encryption, Auto Backup/data extraction, migration, deletion, retention.
- Analytics/logging: no secrets, PII, raw user content, paths/URIs, or unbounded exception text.
- Play policy/Data Safety: declarations must match actual SDK/API/data behavior.
