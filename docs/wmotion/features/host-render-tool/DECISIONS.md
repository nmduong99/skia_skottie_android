# Host tool decisions

## H-ADR-001: V1 contract as the producer boundary

- Date/status: 2026-11-17, adopted as phase input after owner selected host CPU m151 first.
- Source: [host work order](../../contracts/skottie-host-render-tool/README.md), with
  [documented reconciliation](../../contracts/README.md).
- Decision: preserve v1 CLI/schema/resource/time/measurement/error/acceptance semantics. Implement
  CPU headless reference before optional GPU. Shared Android semantics have one JNI-free owner;
  host file IO/reporting and Android platform adapters remain separate.
- Alternatives: unmodified `SkottieTool.cpp` has system-font/file-provider and reporting differences;
  CanvasKit/browser renderers are different builds and do not establish this native baseline.
- Consequences: H-C1–H-C8 are testable producer obligations; source-backed capability inventory and
  all 20 acceptance checks are real deliverables. Current evidence is in [STATE.md](STATE.md). If a schema ambiguity
  blocks implementation, record/resolve it instead of inventing consumer-visible behavior.
- Revisit: baseline migration, contract version change, or actual evidence contradicting assumptions.

Root ADR-002 owns layout/GN root, ADR-003 owns phase order, ADR-004 owns output-folder delivery and
ADR-005 owns Android compatibility. They are not duplicated as separate feature choices.

The implementation uses one render worker, Skia JSON facilities, fixed PNG options and a
host-specific structured log sink. These choices do not add public product requirements.
