# Host tool current state

- Last verified: 2026-11-17, by building and running on the agent's Mint 22.3 machine.
- Overall state: **implemented on branch `host-render-tool`; producer checks 23 of 24 passed,
  one not run (deferred); hand-over folder ready, not yet used by the foundation; no device
  comparison**.
- Accepted sequence: CPU m151 reference → paired Skia upgrade → GPU evaluation.
- Build recorded in [HOST_TOOL_NOTES.md](../../../../skottie_player/wskottie_render_tool/HOST_TOOL_NOTES.md):
  commit `cbad77aa3c`, executable SHA-256 `235149a8…81598a`, needs glibc 2.38.

## Implemented

- `wmotion_core/`: shared resources, observer, text measurement, builder and log seam; the
  Android runtime compiles it and exports the same 30 names as before.
- `wmotion-render`: `version`, `render` (report, frames, sheets, numbers) and `measure`.
- Own GN root, tracked arguments, `build.py`, acceptance runner with fixtures and pinned font.
- Notes, sample outputs and the supported-features inventory in the tool folder.

## Evidence

[acceptance-results.txt](../../../../skottie_player/wskottie_render_tool/acceptance-results.txt),
from the build above:

| Checks | Result |
|---|---|
| AC-01 to AC-18 | Passed |
| AC-19 Packaging | **Not run.** `ldd` lists only the C/C++ runtime; no clean-container run (no docker/podman here) and no run on the Debian server |
| AC-20 Android untouched | Passed for build and exported names on three ABIs. Android behavior on a device is not covered |
| Four rule cases (output directory, limits, strict job, text lines) | Passed |

AC-08 covers one worker; the tool has no worker threads. AC-14 uses a flat magenta picture so
picture pixels can be told apart. AC-16 passed through Skottie's log for both fixtures.

## Open gates and risks

| Item | Impact | Next evidence |
|---|---|---|
| AC-19 clean environment, deferred by the owner | Portability to the Debian server is unproven | Run `wmotion-render version` and the runner there once it is set up |
| Device comparison (T12) | Host pixels are not device proof | Owner renders the sample on SM-S908E/SM-A115F at the same time and size |
| Android device checks 1–15 after the core extraction | Extraction verified by build, exports and source review only | Foundation device run with the rebuilt libraries |
| Font fixture version vs the phone's font | Small text differences possible | Compare with the device's own font file if it matters |
| Hand-over point exists, unused so far | `handoff/HANDOFF.md` plus the executable and Android libraries under `handoff/` (not committed) | Foundation agent runs a job through `WMOTION_RENDER` |
| `\n` in a document's own text draws a missing-glyph box | Hand-written Lottie must use `\r`; the text calls and `measure` now convert | [Text line audit](../../modules/native-runtime.md#text-lines-audited-behavior-2026-11-17) |
| Rebuilt Android libraries change three behaviors (line count, `\n`, vertex state after `nDraw`) and are unverified on a device | The app keeps the old behavior until the foundation takes them | Device checks, then owner replaces the bundled libraries from `handoff/android/` |

Newer upstream and GPU are later phases, not missing v1 requirements.
