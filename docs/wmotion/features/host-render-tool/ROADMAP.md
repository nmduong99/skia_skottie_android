# Host and renderer roadmap

Owner confirmed this order on 2026-11-17. No dates or effort estimates are commitments.

| Phase | Outcome | Entry | Exit | Current status |
|---|---|---|---|---|
| P0 | Harness, baseline map and overlay decision | User bootstrap request | Reviewable docs and accepted sequence | Complete |
| P1 | Host CPU v1 on m151 | Incorporate `a46b40d2b3`; source contract and baseline ready | All producer acceptance/deliverables, owner device comparison tracked separately | Implemented; AC-19 clean-environment run and hand-over open |
| P2 | Newer pinned Skia with paired Android/host artifacts | P1 reference outputs retained | Build/ABI/capability/visual/device gates on isolated integration branch/worktree | m160 producer integration verified 2026-11-18; device and AC-19 gates open |
| P3 | Evaluate optional GPU host path on actual hardware | P2 pair accepted, GPU/driver environment characterized | Measured end-to-end benefit, documented differences and explicit backend contract decision | Waiting for P2 |

P2 uses upstream `90f942bba5b7b919aedfa3ea05dcfe9c571325b1` (m160), accepted through the upgrade
request after audit (ADR-007). Preserve m151 binaries and outputs as migration reference.

P3 may end with no shipped GPU mode if cost/portability outweigh measured benefit. CPU acceptance
remains independent of GPU. A desktop GL backend is not proof of Android-device equivalence.

CI/CD automation, published artifact service, Windows, long-running rendering, video and per-layer
metrics are deferred without milestone commitments. Output layout should support worktree-local
builds and later CI without needing a path migration.
