# Host implementation backlog

Owner: native producer unless specified. V1 implementation and handoff are complete; this is the
remaining evidence backlog, not a list of missing v1 commands. Continue on the m160
`host-render-tool` branch. Completed work lives in [STATE.md](STATE.md) and history.

| ID | Task / outcome | Depends on | Gate |
|---|---|---|---|
| T12 | Compare the sample on Android devices vs host; record tolerated differences | Executable on the foundation side | Owner/device gate |
| T13 | Run the executable and the acceptance runner on the Debian server or a clean container. Deferred by the owner until that server is set up | Target machine or container runtime | AC-19 |
| T15 | Run foundation M-N1 against the already staged m160 ARM libraries, including H1 and legacy JNI | Owner, foundation | Named APK/device evidence |
| M-B2b | Foundation-requested Android test project for native contract checks 1–15; native-fork work distinct from the host executable | Native contract and device harness | Broader device evidence; M-N1 smoke alone does not close this item |

Foundation's `docs/features/motion-probe/TASKS.md` still records M-B2b as pending on 2026-11-18.
Its M-N2 placeholder failures belong to the foundation generators; they reproduce on m151.

Host handoff and the paired m160 main merge were accepted on 2026-11-18. No new host v2 work
order was found in the current foundation contract: per-layer metrics, slot/edit jobs, reference
comparison and long-running mode remain future scope. Add concrete consumer requests here when
agreed; contract/schema extensions need explicit reconciliation with foundation.

GPU is a separate optional workstream in [ROADMAP.md](ROADMAP.md), not the only possible next
task. Preserve archived m151 artifacts/comparison results; open gates do not require an m151 branch.

P3.1/P3.2 are complete locally on `host-gpu-evaluation`; [P1000 evidence](../../delivery/HOST_GPU_P1000_EVALUATION.md)
supports retaining CPU as default. P3.3 remains a consumer decision on optional GPU selection,
visual/metric tolerances and worthwhile workloads. K620/LXC deployment is optional; no remote
setup is needed to close the local experiment. Existing CPU/device/packaging gates remain separate.
