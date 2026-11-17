# Host implementation backlog

Owner: native producer unless specified. Complete tasks disappear from this backlog once reflected
in [STATE.md](STATE.md) and history. T2 to T11 of the first plan are done on `host-render-tool`.

| ID | Task / outcome | Depends on | Gate |
|---|---|---|---|
| T12 | Compare the sample on Android devices vs host; record tolerated differences | Executable on the foundation side | Owner/device gate |
| T13 | Run the executable and the acceptance runner on the Debian server or a clean container | Target machine or container runtime | AC-19 |
| T14 | Hand over: choose the output root, copy the executable, send the contract's hand-back list | Owner | Foundation records `WMOTION_RENDER` |
| T15 | Decide whether `nMeasureText`/`measure` should report real line counts | Owner | Versioned Android behavior change, AC-20 again |
| T16 | Merge `host-render-tool` into `main` and push | Owner | Branch policy |

P2 upstream upgrade and P3 GPU experiments are sequential later work in [ROADMAP.md](ROADMAP.md).
Newer Skia may change capability output; regenerate `SUPPORTED_FEATURES` at that later pin and
keep the m151 sample outputs as the migration reference.
