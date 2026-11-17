# Host tool current state

- Last verified: 2026-11-17; source/document review only.
- Overall state: **not started (implementation); documentation ready**.
- Accepted sequence: CPU m151 reference → paired Skia upgrade → GPU evaluation.
- Selected reference: `a46b40d2b3`, now the working HEAD (owner fast-forward, 2026-11-17).
- Build prerequisites present on this machine and probe-built; details in
  [STATE_SNAPSHOT.md](../../STATE_SNAPSHOT.md#verification-baseline). No tool source exists yet.

## Implemented and accepted

- Agent harness, captured contracts/samples with checksums, accepted directory/phase decisions.
- `skottie_player/wskottie_render_tool/README.md` establishes source ownership. It is the only
  file in the new tool folder; no executable, GN target, args or build script exists there.

## Planned implementation

- Shared JNI-free core extraction from existing Android runtime, with behavior preservation.
- Linux CPU executable `wmotion-render`, reports/frames/sheets/measure, acceptance runner,
  source-backed supported-features inventory and delivery bundle.
- Native library and host artifacts will go into output folders; exact packaging root is a caller
  choice. CI is deferred. Detailed pending work: [TASKS.md](TASKS.md).

## Gates and risks

All host checks AC-01 through AC-20 in [ACCEPTANCE.md](ACCEPTANCE.md) are **not run**. Device
comparison is owner evidence, pending. No actual `HOST_TOOL_NOTES.md` or supported-features output
has been generated; do not substitute a planning document for those deliverables.

| Risk | Impact | Next evidence |
|---|---|---|
| Structured logging vs Android string log | Sharing as-is loses required host diagnostics | Design adapter/sink boundary preserving Android behavior |
| Resources/text/observer in 954-line JNI unit | Host cannot compile that Android translation unit | Cohesive extraction and parity checks |
| Font fixture not yet copied | Sample jobs cannot pass as supplied | Local OFL NotoSerif v2.004 identified (snapshot G5); copy with checksum; no system fallback |
| Debian target not characterized | glibc/driver portability unknown | Determine exact distro and clean-environment execution |
| CPU and Android GL can differ in filtering | Host reference is not device proof | Report known deviations and owner image comparison |

Newer upstream and GPU are later phases, not missing v1 implementation requirements.
