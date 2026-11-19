# Repository constraints

Every active rule has a backing ADR. Known baseline violations are documented as debt, not proof
of compliance. Host-specific rules are in [feature constraints](features/host-render-tool/CONSTRAINTS.md).

| ID | Falsifiable rule | Owner / failure prevented | Verification | ADR |
|---|---|---|---|---|
| C1 | Read the three prereads in order; replace stale state; append session history | Agent / stale or contradictory handoff | Entry/order and state/history review | [ADR-001](DECISIONS.md#adr-001-project-owned-agent-harness) |
| C2 | New product code stays in overlay; product targets use separate GN roots without modifying upstream build files | Native producer / recurring sync conflicts | Diff upstream-owned paths; inspect GN roots | [ADR-002](DECISIONS.md#adr-002-nested-overlay-and-independent-gn-roots) |
| C3 | Paired upgrade uses pinned m160 sources for Android and host; retain m151 as the comparison baseline | Repository owner / mismatched render reference | Source/manifest/contract baseline comparison | [ADR-007](DECISIONS.md#adr-007-paired-skia-m160-integration) |
| C4 | Preserve existing JNI names/signatures and Android behavior during host extraction | Native producer / broken existing consumers | Exact exported-name set plus behavioral fixtures/device evidence | [ADR-005](DECISIONS.md#adr-005-preserve-native-boundaries-and-lifecycle) |
| C5 | Keep authored source ≤500 physical lines where practical; record justified exceptions; cover every active build unit | Agent / opaque ownership and skipped modules | Source inventory and guide table | [ADR-001](DECISIONS.md#adr-001-project-owned-agent-harness) |
| C6 | New/changed async code retains initiating identity and does not block Android Main on IO/GL completion; GL resources obey owner/context lifetime | Android owner / stale result, ANR, invalid-context deletion | Owning module review and lifecycle tests | [ADR-005](DECISIONS.md#adr-005-preserve-native-boundaries-and-lifecycle) |
| C7 | Build outputs stay isolated by worktree. Published artifacts identify exact source/configuration and are separated by immutable release ID, platform and ABI | Build producer / mixed or irreproducible artifacts | Manifest, SHA-256, output paths and packaging evidence | [ADR-009](DECISIONS.md#adr-009-local-native-releases) |

C2 applies to new work. Current branches have no engine patches outside the additive overlay and
harness paths (see the [upstream audit](delivery/UPSTREAM_AUDIT_2026-11-18.md)). Root `AGENTS.md` and
fork-authored harness docs are the documented exception to code placement; `docs/examples/` stays
upstream-owned. Vendor/generated code is exempt from C5;
existing first-party over-limit files are scoped debt in [SOURCE_SIZE.md](SOURCE_SIZE.md).

C6 does not claim legacy wrappers are already compliant. See their concrete risks in
[ANDROID_LIFECYCLE.md](ANDROID_LIFECYCLE.md). Persistent user editing, URI restore and backup policy
remain undefined; do not turn in-memory demo behavior into a compatibility promise.
