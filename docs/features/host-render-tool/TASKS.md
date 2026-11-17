# Host implementation backlog

Owner: native producer unless specified. Complete tasks disappear from this backlog once reflected
in [STATE.md](STATE.md) and history. T2 to T11 of the first plan are done on `host-render-tool`.

| ID | Task / outcome | Depends on | Gate |
|---|---|---|---|
| T12 | Compare the sample on Android devices vs host; record tolerated differences | Executable on the foundation side | Owner/device gate |
| T13 | Run the executable and the acceptance runner on the Debian server or a clean container. Deferred by the owner until that server is set up | Target machine or container runtime | AC-19 |
| T14 | Foundation side reads `skottie_player/wskottie_render_tool/handoff/HANDOFF.md` and records `WMOTION_RENDER` | Foundation agent | First real job run from the foundation repository |
| T15 | Decide on the one-flag line-count fix in `wmotion_core/TextMeasure.cpp` ([audit](../../modules/native-runtime.md#text-lines-audited-behavior-2026-11-17)) | Owner | Android rebuild, AC-18 and AC-20 again, new executable in `handoff/` |
| T16 | Merge `host-render-tool` into `main` and push | Owner | Branch policy |

P2 upstream upgrade and P3 GPU experiments are sequential later work in [ROADMAP.md](ROADMAP.md).
Newer Skia may change capability output; regenerate `SUPPORTED_FEATURES` at that later pin and
keep the m151 sample outputs as the migration reference.
