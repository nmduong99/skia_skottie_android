# Host implementation backlog

All native tasks are pending; bootstrap did not start implementation. Owner: native producer unless
specified. Complete tasks disappear from this backlog once reflected in state/history.

| ID | Task / outcome | Depends on | Gate |
|---|---|---|---|
| T2 | Capture Android baseline args, exact exported-name sets and relevant reference behavior | Baseline in tree | AC-20 before/after evidence |
| T3 | Resolve logger/error-output/sheet-limit ambiguities at affected boundary; record five owner decisions in producer notes | Source contract/reconciliation | Stable public behavior |
| T4 | Extract cohesive JNI-free resource/logger/observer/measurement code, compile Android against it | T2/T3 | AC-04/05/06/18/20 |
| T5 | Add separate Linux CPU GN root, pinned args and reproducible bootstrap/build/copy script | T4 | AC-01/02/19 |
| T6 | Implement strict CLI/job validation, resources and load-only reporting | T3/T5 | AC-03/04/05/06/13/17 |
| T7 | Implement time/scale, CPU frames, metrics, deterministic PNG/report and sheets | T6 | AC-07 through AC-16 |
| T8 | Implement batch measure and render agreement | T4/T6 | AC-18 |
| T9 | Produce source-backed supported-features Markdown + JSON with logged/silent status | Pinned baseline | AC-16 and deliverable D4 |
| T10 | Implement acceptance runner/fixtures; supply pinned licensed font; run all checks and four sample jobs | T6–T9 | AC-01–20, deliverables D5/D6 |
| T11 | Package output folder, hashes, args/toolchain/glibc/linkage notes and deviations | T10 | D1–D6 complete |
| T12 | Compare sample on Android devices vs host; record tolerated differences | Delivered artifacts | Owner/device gate |

Packaging questions before T11: exact Debian target/version, supported glibc floor and caller's chosen
output root. They do not block source documentation or initial architecture. No system font fallback
may be used to work around the missing sample font.

P2 upstream upgrade and P3 GPU experiments are sequential later work in [ROADMAP.md](ROADMAP.md),
not hidden scope in T2–T11. Newer Skia may change capability output; regenerate it at that later pin.
