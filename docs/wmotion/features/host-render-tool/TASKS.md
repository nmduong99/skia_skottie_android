# Host implementation backlog

Owner: native producer unless specified. Complete tasks disappear from this backlog once reflected
in [STATE.md](STATE.md) and history. T2 to T11 of the first plan are done on `host-render-tool`.

| ID | Task / outcome | Depends on | Gate |
|---|---|---|---|
| T12 | Compare the sample on Android devices vs host; record tolerated differences | Executable on the foundation side | Owner/device gate |
| T13 | Run the executable and the acceptance runner on the Debian server or a clean container. Deferred by the owner until that server is set up | Target machine or container runtime | AC-19 |
| T14 | Foundation side reads `skottie_player/wskottie_render_tool/handoff/HANDOFF.md` and records `WMOTION_RENDER` | Foundation agent | First real job run from the foundation repository |
| T15 | Run the Android contract's device checks with the libraries in `handoff/android/`, then replace the ones bundled in `:wskottie` | Owner, foundation | Paired m160, line-count/newline fixes and H1 reach the app after device checks |
| T16 | Review/merge `integration/skia-m160` (includes host branch) into `main` and publish when accepted | Owner | Branch policy |

P2 was authorized on 2026-11-18; see root state for the paired m160 integration and evidence.
P3 GPU remains later work in [ROADMAP.md](ROADMAP.md). Keep the m151 artifacts and comparison
outputs as the migration reference; device and target-Linux gates remain explicit.
