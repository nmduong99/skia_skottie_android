# Current repository state

Read this file, [DOC_ROUTING.md](DOC_ROUTING.md), then [AGENT_CONTRACT.md](AGENT_CONTRACT.md).
Replace stale facts; chronology belongs in `SESSION_LOG.md`.

## Baseline and authority

- Updated 2026-11-18 after the owner authorized the next optimization slice and reaffirmed
  CPU for GPU-free CI/CD alongside useful local GPU execution.
- Working branch: `host-gpu-evaluation` in `/home/dw/DevSpace/RND/skia_skottie_android`,
  branched from `host-render-tool` at `5bf73b1fdc9b8cb892baef0ab01c865d02901f8c`.
  CPU maintenance continues on `host-render-tool`; this branch isolates the GPU experiment.
  Accepted product build source:
  `40615ba14709bb190e89300c1f0b19ecb08798be`; later commits record docs/evidence.
- `main` remains in `out/worktrees/skia-m160`, with the accepted bundle used by foundation.
  Keep that path stable. Both checkouts use m160; their dependencies and build outputs are independent.
- Upstream pin: `90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, milestone 160. Merged with no conflicts.
  `origin` is the fork; `upstream` is `https://skia.googlesource.com/skia.git`.
- Retained m151 references: upstream `76941bbcaf`, fork reference commit `bad97296f9`, original host
  binary `cbad77aa3c`, Android H1 binaries `1b5ae1fa6a`. Foundation has staged both m160 ARM
  libraries and validated host output; its m160 device gate remains pending.
  [Reference hashes](delivery/SKIA_M151_REFERENCE.json), [consumer review](delivery/SKIA_M160_CONSUMER_REVIEW.md).
- m151 binaries, staging and old GN trees are archived under `out/references/m151/`, preserving
  their original relative paths. The old manifest's paths are relative to that archive now.
  `REFERENCE.json` records the relocation; do not use moved GN trees for new builds.
- Local docs before sync were backed up under `out/references/host-render-tool-sync-20261118/`.
  Their audit content is already in `docs/wmotion/`; superseded state/routing copies were removed.
  Captured contracts, templates, historical audit and acceptance evidence remain versioned.
- Owner selected `docs/wmotion/` for all fork docs (ADR-006). Upstream retains other docs,
  including `docs/examples/` and `docs/architecture/CPU.*`. Root `AGENTS.md` routes here.
- Templates and captured contract files retain their bytes/hashes; sources and authority are in
  [template provenance](agents/PROVENANCE.json) and [contract reconciliation](contracts/README.md).

## Active tracks

| Track | Current truth | Next gate |
|---|---|---|
| Android native runtime v1 | m160 builds for all three ABIs; exact 30 exports and 16 KB alignment; shared core/JNI source unchanged | Foundation M-N1 device checks; both ARM binaries staged |
| Host CPU render tool | v1 implemented and consumed; m160 producer checks 26/27 passed, AC-19 deferred | Continue foundation-driven fixes/extensions on `host-render-tool`; [backlog](features/host-render-tool/TASKS.md) distinguishes packaging and device evidence |
| Paired Skia upgrade | Merged into main after owner accepted consumer output; source/host review complete | [Consumer acceptance and remaining gates](delivery/SKIA_M160_CONSUMER_REVIEW.md) |
| GPU host evaluation | P3.1/P3.2 complete locally: 27 GPU checks pass, 117 paired jobs/1,128 PNG pairs; clean source `811cc955eb` | P3.3 consumer/adoption review; recommend CPU default and selective optional GPU. [Evidence](delivery/HOST_GPU_P1000_EVALUATION.md) |
| Android Gradle demos | Four modules unchanged; build health not established | Narrow build/device evidence if changed |

## Ownership and direction

The optimized CPU and P1000 builds from `022ce17832` use fused SSE2 metrics and swap GPU
readback buffers between frames. Each backend reproduced its own baseline across all 117 jobs
and 1,128 PNGs. For the 540-frame full-size metrics job, median wall time was 5.04 s on CPU
and 1.79 s on P1000. Use CPU for GPU-free CI/CD and select GPU locally for larger metrics jobs.
Builds and manifests are in `out/gpu-metrics-slice/artifacts/{cpu,gpu}/`. [Slice record](delivery/HOST_GPU_METRICS_SLICE.md).

- First-party code: `skottie_player/`. First-party docs: `docs/wmotion/` and root `AGENTS.md`.
  The diff against the upstream pin outside these paths is empty. Recheck collisions every sync.
- Android GN root `//skottie_player/wmotion`; host root `//skottie_player/wskottie_render_tool`,
  executable `wmotion-render`; both compile `//skottie_player/wmotion_core`.
- Accepted public CLI/JNI/job/report schemas remain v1. Experimental `wmotion-render-gpu`
  reuses the job/report shape but identifies `ganesh-gl-experimental`; it is not CPU v1 adoption.
  Renderer document `tr` now works on m160;
  `measure` and `nMeasureText` remain zero-tracking APIs with no new parameter.
- CPU binary stays free of GL/EGL/Vulkan/fontconfig dependencies. The primary checkout's
  `skottie_player/wskottie_render_tool/handoff/` preserves the accepted m160 CPU artifact.
  Primary `dist/` contains current experimental-branch builds; it is not accepted handoff.
  Foundation keeps using the accepted worktree bundle. GPU has a separate `dist/linux-x64/gpu/`.
- Branch cleanup does not depend on device or packaging acceptance. Preserve reference hashes
  and artifacts; a branch name is not a required part of the m151 baseline. `main` holds accepted
  milestones; `host-render-tool` is the development branch. GPU does not replace host maintenance.
- Owner authorized main merge/publication after foundation validated output. Both ARM binaries
  are staged in the consumer; device and target-Linux checks remain separate evidence.
  Build/handoff: [upgrade](delivery/SKIA_M160_UPGRADE.md), [consumer review](delivery/SKIA_M160_CONSUMER_REVIEW.md).

## Current risks and open gates

| ID | Fact / impact | Next evidence |
|---|---|---|
| G4 | Android device checks after extraction/H1 and m160 have not run in this fork | Device tests with the new libraries |
| G6 | Host needs glibc 2.38; only run on Mint 22.3 | Owner-deferred AC-19 on Debian/server or clean container |
| G8 | Consumer has staged m160 ARM binaries; current APK/device behavior is not yet verified | Foundation M-N1 with the new APK and retained GL guard |
| G9 | Noto Serif 2.004 fixture may differ from a phone's system font | Compare with exactly the same font bytes |
| G12 | Foundation has two existing placeholder-warning test failures, reproduced on m151 and m160 | Foundation M-N2 fixes generator metadata/pixels; keep assertions intact |
| G11 | Nonzero document tracking changes render layout; measure API has no tracking field | Keep its zero-tracking scope explicit; any API extension is separate work |

## Verified evidence

Host source `40615ba147`, clang 18.1.3, GN 2175, Ninja 1.12.1, Mint 22.3 / glibc 2.39:

- Executable builds/links, reports m160 and retains CPU-only runtime linkage; glibc floor 2.38.
- Three focused upgrade cases pass: document tracking, Color Overlay and zero-glyph bidi content.
- Six supplied jobs: all 70 PNGs byte-identical to m151; reports equal except tool identity/timing,
  measure output identical. [Comparison](delivery/SKIA_M160_COMPARISON.json).
- Android three ABIs build, export exactly the 30 baseline names and pass 16 KB alignment checks.
- Full acceptance: 26 passed, 0 failed, AC-19 NOT-RUN (runner exit 3). Device, Debian/container,
  GPU and Gradle validation have not run. [Artifact hashes](delivery/SKIA_M160_ARTIFACTS.json).

Consumer evidence (2026-11-18): all hashes/ABI checks pass; 40 app-bound variants produce 614
byte-identical PNG pairs between m151 and m160. Foundation tests: 49 passed, two existing
placeholder failures. Both ARM staging hashes were independently verified here. No m160 APK/device
or clean Debian run is claimed. [Review scope](delivery/SKIA_M160_CONSUMER_REVIEW.md).

Primary checkout sync (2026-11-18): 45 DEPS pins verified clean; fresh GN generation passes for
host and three Android ABIs. Copied artifacts match the accepted manifest; the host rerun is
25 passed, 0 failed, AC-19/20 NOT-RUN (no clean container or new Android rebuild in this task).
The earlier producer's AC-20 result remains valid for its recorded build. Source/runtime code
was unchanged by that sync. [Build paths](BUILD_TOOLING.md).

Local GPU audit (2026-11-18): outside the device-isolating sandbox, Quadro P1000 4 GiB and
NVIDIA 580.173.02 work through EGL 1.5 / OpenGL 4.6 with DISPLAY/Wayland unset. A 4x4 pbuffer
clear/readback passed on the physical NVIDIA renderer. Earlier sandbox `nvidia-smi` errors were
not host-driver failures. GPU source `811cc955eb4c037c53cc0bf680a46591b5a43f77` adds a host-only
EGL/Ganesh surface and shared render-loop profiling. Clean-source GPU checks pass 27/27; CPU
25 passed/0 failed/AC-19+20 not run. Six CPU reference jobs preserve all 70 PNG bytes and reports
except identity/timing. GPU comparison: 117 paired jobs/1,128 PNG pairs, 53/53 opaque RGB probe
criteria; reports differ only in pixel-derived metrics after excluding identity/timing. GPU is
not byte-identical to CPU. Twelve workloads measured five times each show benefit for larger
numbers-only jobs, mixed/small benefit for PNG review. No consumer GPU adoption is claimed.
Versioned results and artifact hashes: [P1000 evaluation](delivery/HOST_GPU_P1000_EVALUATION.md).
Stable local experiment artifacts: `out/gpu-evaluation/artifacts/{cpu,gpu}/`; accepted handoff
remains separate. Evidence-only commits after the build do not change its embedded source SHA.
The owner's separate Debian/K620 system is a possible Proxmox LXC deployment, not a prerequisite
for local GPU development; remote driver, guest and device access remain unverified.
