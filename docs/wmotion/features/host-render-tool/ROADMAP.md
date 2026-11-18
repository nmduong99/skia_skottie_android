# Host and renderer roadmap

Owner confirmed this order on 2026-11-17. No dates or effort estimates are commitments.

| Phase | Outcome | Entry | Exit | Current status |
|---|---|---|---|---|
| P0 | Harness, baseline map and overlay decision | User bootstrap request | Reviewable docs and accepted sequence | Complete |
| P1 | Host CPU v1 on m151 | Incorporate `a46b40d2b3`; source contract and baseline ready | All producer acceptance/deliverables, owner device comparison tracked separately | Reference complete; handoff consumed; AC-19 target-Linux run remains deferred |
| P2 | Newer pinned Skia with paired Android/host artifacts | P1 reference outputs retained | Build/ABI/capability/visual/device gates on isolated integration branch/worktree | m160 output accepted by owner and merged into main; M-N1 device and AC-19 remain open |
| P3 | Evaluate optional GPU host path on actual hardware | P2 pair accepted, GPU/driver environment characterized | Measured end-to-end benefit, documented differences and explicit backend contract decision | Local P3.1/P3.2 complete on `host-gpu-evaluation`; P3.3 adoption pending. [Evidence](../../delivery/HOST_GPU_P1000_EVALUATION.md) recommends CPU default |

P2 uses upstream `90f942bba5b7b919aedfa3ea05dcfe9c571325b1` (m160), accepted through the upgrade
request after audit (ADR-007). Preserve m151 binaries and outputs as migration reference.

P3 may end with no shipped GPU mode if cost/portability outweigh measured benefit. CPU acceptance
remains independent of GPU. A desktop GL backend is not proof of Android-device equivalence.

Ongoing foundation-driven host maintenance and native acceptance continue on the m160
`host-render-tool` branch. This phase sequence does not require all next work to be GPU-related.
Open evidence and current consumer follow-ups are in [TASKS.md](TASKS.md). GPU work is isolated
on `host-gpu-evaluation`, based on synced m160 `host-render-tool` (ADR-008).

CI/CD automation, published artifact service, Windows, long-running rendering, video and per-layer
metrics are deferred without milestone commitments. Output layout should support worktree-local
builds and later CI without needing a path migration.

Detailed next-phase scope and deliverables: [GPU host evaluation](../../proposals/HOST_GPU_EVALUATION.md).
Consumer acceptance and remaining limits: [review](../../delivery/SKIA_M160_CONSUMER_REVIEW.md).
