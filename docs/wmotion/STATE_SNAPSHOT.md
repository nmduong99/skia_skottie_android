# Current repository state

Read this file, [DOC_ROUTING.md](DOC_ROUTING.md), then [AGENT_CONTRACT.md](AGENT_CONTRACT.md).
Replace stale facts; chronology belongs in `SESSION_LOG.md`.

## Baseline and authority

- Updated 2026-11-22. Recommended CPU release [m160-20261122-01](delivery/releases/m160-20261122-01/H40-RESULT.md)
  builds host and all three Android ABIs from `3afc3e02da` on `h40/runtime-api-completion`,
  based on main at `2cfd5a62fc`. Foundation owns adoption, its lock and Kotlin declarations.
- Upstream pin: `90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, milestone 160. Merged with no conflicts.
  `origin` is the fork; `upstream` is `https://skia.googlesource.com/skia.git`.
- Retained m151 references: upstream `76941bbcaf`, fork reference commit `bad97296f9`, original host
  binary `cbad77aa3c`, Android H1 binaries `1b5ae1fa6a`. Foundation has staged both m160 ARM
  libraries and validated host output; its H35A device gate remains pending.
  [Reference hashes](delivery/SKIA_M151_REFERENCE.json), [consumer review](delivery/SKIA_M160_CONSUMER_REVIEW.md).
- The m151 local binaries and build trees were retired. The reference hashes and six-job
  [comparison results](delivery/SKIA_M160_COMPARISON.json) remain in Git.
- Local docs before sync were backed up under `out/references/host-render-tool-sync-20261118/`.
  Their audit content is already in `docs/wmotion/`; superseded state/routing copies were removed.
  Captured contracts, templates, historical audit and acceptance evidence remain versioned.
- Owner selected `docs/wmotion/` for all fork docs (ADR-006). Upstream retains other docs,
  including `docs/examples/` and `docs/architecture/CPU.*`. Root `AGENTS.md` routes here.
- Template provenance, original contract hashes and the H26 producer amendment are recorded in
  [template provenance](agents/PROVENANCE.json) and [contract reconciliation](contracts/README.md).

## Active tracks

| Track | Current truth | Next gate |
|---|---|---|
| Android native runtime v1 + H40 | Three ABIs, all 37 prior JNI exports plus five, 16 KB alignment, standalone EGL probes passed on SM-G988B and SM-A115F | Foundation lock and app-level acceptance |
| Host CPU render tool | 35 passed, zero failed, AC-19 deferred. Full slot jobs, marker reports and explicit font fallback. 70/70 identical regression PNGs | Foundation checker adoption and clean-distribution gate |
| Paired Skia upgrade | Merged into main after owner accepted consumer output; source/host review complete | [Consumer acceptance and remaining gates](delivery/SKIA_M160_CONSUMER_REVIEW.md) |
| GPU host evaluation | P3.1/P3.2 complete locally: 27 GPU checks pass, 117 paired jobs/1,128 PNG pairs; clean source `811cc955eb` | P3.3 consumer/adoption review; recommend CPU default and selective optional GPU. [Evidence](delivery/HOST_GPU_P1000_EVALUATION.md) |
| Android Gradle demos | Four modules unchanged; build health not established | Narrow build/device evidence if changed |

## Ownership and direction

The optimized CPU and P1000 builds from `022ce17832` use fused SSE2 metrics and swap GPU
readback buffers between frames. Each backend reproduced its own baseline across all 117 jobs
and 1,128 PNGs. For the 540-frame full-size metrics job, median wall time was 5.04 s on CPU
and 1.79 s on P1000. Use CPU for GPU-free CI/CD and select GPU locally for larger metrics jobs.
Timing samples and artifact identities are versioned. [Slice record](delivery/HOST_GPU_METRICS_SLICE.md).

- First-party code: `skottie_player/`. First-party docs: `docs/wmotion/` and root `AGENTS.md`.
  The diff against the upstream pin outside these paths is empty. Recheck collisions every sync.
- Android GN root `//skottie_player/wmotion`; host root `//skottie_player/wskottie_render_tool`,
  executable `wmotion-render`; both compile `//skottie_player/wmotion_core`.
- Accepted public CLI/JNI/job/report schemas remain v1. Experimental `wmotion-render-gpu`
  reuses the job/report shape but identifies `ganesh-gl-experimental`; it is not CPU v1 adoption.
  Renderer document `tr` now works on m160;
  `measure` and `nMeasureText` remain zero-tracking APIs with no new parameter.
- The CPU binary stays free of GL/EGL/Vulkan/fontconfig dependencies. The handoff file points to
  `skottie_player/releases/`. Host `dist/` holds local CPU and GPU build outputs.
- Owner authorized main merge/publication after foundation validated output. Both ARM binaries
  are staged in the consumer; device and target-Linux checks remain separate evidence.
  Build/handoff: [upgrade](delivery/SKIA_M160_UPGRADE.md), [consumer review](delivery/SKIA_M160_CONSUMER_REVIEW.md).

## Current risks and open gates

| ID | Fact / impact | Next evidence |
|---|---|---|
| G4 | Full extraction/H1 device suite remains open after H40’s focused two-device JNI probes | Device tests with the new libraries |
| G6 | Host needs glibc 2.38; only run on Mint 22.3 | Owner-deferred AC-19 on Debian/server or clean container |
| G8 | Foundation contract at `8477b7f` reports prior arm64 M-N1 passed on SM-G988B. H13 covered 16 ARMv7 construct readbacks. H35A library/device parity is open | Foundation device tests on the H35A lock |
| G9 | Noto Serif 2.004 fixture may differ from a phone's system font | Compare with exactly the same font bytes |
| G11 | Nonzero document tracking changes render layout; measure API has no tracking field | Keep its zero-tracking scope explicit; any API extension is separate work |

## Verified evidence

H40 source `3afc3e02da`: verified 28 payloads, source scope, JNI descriptors, ABI alignment, six jobs and two device probes. [Handoff and benchmark](delivery/releases/m160-20261122-01/H40-RESULT.md).

Historical H35A source `3d55b3e317`: all 28 release payloads verified, five live slot types and composition
markers verified on CPU. All six regression jobs matched H26, including 70 PNGs.
[Manifest and handoff](delivery/releases/m160-20261121-01/H35A-RESULT.md).

Historical m160 host source `40615ba147`, clang 18.1.3, GN 2175, Ninja 1.12.1, Mint 22.3 / glibc 2.39:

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
The evaluation record links to the retained measurements. The local benchmark trees were removed
after the Foundation release cutover.
The owner's separate Debian/K620 system is a possible Proxmox LXC deployment, not a prerequisite
for local GPU development; remote driver, guest and device access remain unverified.
