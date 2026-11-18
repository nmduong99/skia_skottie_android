# wskottie_render_tool

Linux host renderer for Lottie documents, built on the same Skottie the Android library ships.
Public executable name: **`wmotion-render`**. Contract:
[host render tool v1](../../docs/wmotion/contracts/skottie-host-render-tool/README.md).

```sh
python3 skottie_player/wskottie_render_tool/build.py            # add --sync on a fresh clone
dist/linux-x64/cpu/wmotion-render version
dist/linux-x64/cpu/wmotion-render render  --job job.json --out out/
dist/linux-x64/cpu/wmotion-render measure --job job.json --out out/
python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py --ndk <Android NDK>
```

| Path | Content |
|---|---|
| `src/` | Job parsing, render loop, frame numbers, contact sheets, report, measure |
| `../wmotion_core/` | Code shared with the Android library: resources, observer, measurement, builder |
| `BUILD.gn`, `args/linux-x64.gn`, `build.py` | Own GN root, tracked arguments, reproducible build and copy |
| `tests/` | Acceptance runner, fixtures, pinned font, Android export baseline |
| `HOST_TOOL_NOTES.md` | Decisions, pins, toolchain, commands, deviations |
| `SUPPORTED_FEATURES.md`, `supported-features.json` | What Skottie renders at this revision, read from its sources |
| `handoff/` | Where the foundation side picks the tool up: `HANDOFF.md` and the executable (not committed) |
| `sample-outputs/` | Reports, sheets and measurements of the contract's sample jobs |
| `dist/` | Built executable and `build-info.json` (git-ignored) |

Agents start with the repository's three prereads, then the
[host feature package](../../docs/wmotion/features/host-render-tool/README.md).
CPU on Skia m151 comes first; the paired Skia upgrade and the GPU evaluation are later phases.
