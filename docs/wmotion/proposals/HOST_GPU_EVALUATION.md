# Phase 3: evaluate GPU rendering on the Linux host

Status: optional GPU workstream after owner acceptance of m160 output and source publication.
Host-tool maintenance for foundation continues independently on `host-render-tool`; this overview
does not make GPU the only next task. Create a separate branch when GPU implementation begins.
No GPU implementation, driver installation or benchmark was performed as part of the merge.
ADR-003 remains the roadmap authority. The outcome can be either a useful optional GPU renderer
or evidence that CPU remains the better choice for the actual jobs.

## Starting point

- Use the accepted paired m160 sources and the current CPU artifact as the baseline. Keep the
  same fonts, resources, animation inputs, dimensions and sampling times across comparisons.
- Target machine: the owner's Debian server with Quadro K620. Debian version, glibc, installed
  driver and headless EGL/OpenGL availability are not yet recorded. The agent's Mint/P1000
  machine is a different environment.
- The CPU executable remains the portable reference and CI path. A GPU experiment has its own
  GN target, output folder and artifact; it must not introduce GL/EGL dependencies into CPU.
- Source layout stays under `skottie_player/wskottie_render_tool/`, sharing `wmotion_core`.
  No engine patch, upstream build-file edit or new Skia revision is assumed for this phase.

## Work sequence

| Step | Work | Reviewable output |
|---|---|---|
| P3.0 Environment and CPU baseline | Record Debian/architecture/glibc, GPU/driver, GL vendor/renderer/version and EGL extensions. Run the CPU tool and acceptance on that machine; rebuild to a suitable distro floor if glibc is too old | Environment record, CPU timings and target-Linux packaging evidence; retain AC-19 as pending until its actual condition passes |
| P3.1 Minimal offscreen GPU path | Try Ganesh/OpenGL with a headless EGL context, render the existing sample and read pixels back. Verify the selected renderer is the K620 rather than software fallback | A separate experimental target, renderer identity, one frame and errors/diagnostics |
| P3.2 Compare correctness and cost | Run representative jobs on CPU and GPU with matching inputs; compare images/metrics and measure total job time, including readback and output generation | Before/after images, diff summaries, cold/warm timing table and memory observations |
| P3.3 Decide adoption | Review speed, visual differences, driver requirements and operational cost. Adopt GPU only when it improves the real workflow enough to justify those requirements | Decision to retain CPU alone or ship an optional GPU artifact with explicit consumer contract/selection |

Ganesh/OpenGL is the proposed first experiment because Android already uses that engine path.
The host must create and make current its own GL context; Skia does not create it for the caller.
See [Skia's GPU surface guidance](https://skia.org/docs/user/api/skcanvas_creation/).
The pinned tree's `tools/ganesh/gl/egl/CreatePlatformGLTestContext_egl.cpp` supplies a source
reference for EGL/pbuffer setup, not proof of support on the K620 or a production adapter to copy
wholesale. GN flags are checked against the pinned sources; general
[build documentation](https://skia.org/docs/user/build/) is supporting context.

Start with one context and one rendering thread. Reuse the shared resource/shaping/builder
semantics; GPU context, surfaces, submission/readback and context teardown belong to the host
adapter. Keep resource/context ownership explicit. Existing `measure` remains zero-tracking.

## Benchmark and visual matrix

Use the six supplied jobs and representative foundation variants, including text-heavy frames,
strokes/mattes, large images, blur/glow and the 540-frame numbers-only job. Sample the normal
review scale and larger outputs (for example 0.25, 0.5 and 1.0). Freeze the corpus and hashes.

Measure separately:

- Cold process/context startup and animation/resource loading.
- Seek, draw, GPU completion and pixel readback; GPU queue submission alone is not render time.
- Metrics, sheet composition, PNG encoding and total wall time.
- Repeated warm runs (median and tail latency), errors and peak memory where observable.

For output parity, inspect alpha, bounds, text edges, image filtering, blur and mattes. Report
pixel differences and visually review representative frames. CPU/GPU PNG byte identity is not
assumed. Any accepted tolerances must be written down; do not silently weaken existing CPU checks.
Record the GL renderer so a software fallback cannot be mistaken for a GPU benchmark.

GPU speed is not guaranteed: small previews may spend much of their time in setup, readback,
metrics or encoding. Choose adoption from end-to-end measurements on the actual workload.
Until then, performance targets and a shipped GPU CLI/report contract remain undecided.

## Consumer and completion boundaries

Foundation M-N1 device validation and M-N2 placeholder cleanup stay visible alongside this plan;
they are not GPU-host implementation tasks. The consumer review is summarized in
[the acceptance record](../delivery/SKIA_M160_CONSUMER_REVIEW.md).

An experimental executable does not silently replace `WMOTION_RENDER`. Before adoption, define
how consumers select the GPU artifact and how version/report metadata identifies its backend;
review any contract change. Keep CPU-only execution working without a GPU or display server.
CI automation, multiple workers and service deployment are separate follow-up scope.
