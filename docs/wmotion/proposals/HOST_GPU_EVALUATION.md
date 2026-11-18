# Phase 3: evaluate GPU rendering on the Linux host

Status: P3.1/P3.2 evaluated on 2026-11-18. The P1000 evaluation used the separate EGL/Ganesh
executable built from clean source `811cc955eb`; GPU checks pass 27/27, CPU checks 25 passed/0 failed
(AC-19/20 not rerun). 117 jobs/1,128 PNG pairs and twelve repeated timing workloads are recorded in
[the P1000 evaluation](../delivery/HOST_GPU_P1000_EVALUATION.md). Recommendation: CPU stays default;
GPU remains optional for measured larger workloads. P3.3 consumer adoption is pending. Details and
commands: [GPU_EXPERIMENT.md](../../../skottie_player/wskottie_render_tool/GPU_EXPERIMENT.md).
Host-tool maintenance continues independently on `host-render-tool`. No driver installation or
remote deployment is required. The earlier m160 merge itself contained no GPU implementation.
ADR-003 remains the roadmap authority. The outcome can be either a useful optional GPU renderer
or evidence that CPU remains the better choice for the actual jobs.

The follow-up metrics optimization preserved each backend’s images and report metrics across
117 jobs. Optimized executable paths and the workload comparison are in the
[metrics slice record](../delivery/HOST_GPU_METRICS_SLICE.md).

## Starting point

- Use the accepted paired m160 sources and the current CPU artifact as the baseline. Keep the
  same fonts, resources, animation inputs, dimensions and sampling times across comparisons.
- First development/benchmark machine: local Mint/P1000, authorized by the owner. The separate
  Debian/Proxmox server with Quadro K620 is an optional deployment target, not a prerequisite.
  The owner selected LXC for that possible deployment; its versions, driver and GPU access
  remain unverified. Passing locally does not establish K620 or LXC compatibility.
- The CPU executable remains the portable reference and CI path. A GPU experiment has its own
  GN target, output folder and artifact; it must not introduce GL/EGL dependencies into CPU.
- Source layout stays under `skottie_player/wskottie_render_tool/`, sharing `wmotion_core`.
  No engine patch, upstream build-file edit or new Skia revision is assumed for this phase.

## Work sequence

| Step | Work | Reviewable output |
|---|---|---|
| P3.0 Environment and CPU baseline | Use local Mint/P1000 first; record the selected machine's OS/glibc, GPU/driver and EGL/GL identity. Measure the CPU jobs on the same machine used for GPU timings | Local EGL/GL environment verified below; workload timings and clean-container AC-19 remain separate |
| P3.1 Minimal offscreen GPU path | Ganesh/OpenGL with a headless EGLDevice context; reject software/mismatched devices and report errors | Complete locally: `wmotion-render-gpu`, clean-source 27 checks pass on physical P1000 |
| P3.2 Compare correctness and cost | Representative jobs on CPU/GPU with frozen inputs, readback/PNG included | Complete locally: 117 jobs, 1,128 pairs, 53/53 RGB probe criteria, timing/RSS and visual review; [evidence](../delivery/HOST_GPU_P1000_EVALUATION.md) |
| P3.3 Decide adoption | Review workload benefit, visual differences and runtime cost with foundation | Pending; recommend CPU default, optional GPU only for workloads with useful measured gains |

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

## Environment evidence and optional Proxmox deployment

Local checks on 2026-11-18, outside the agent's device-isolating sandbox:

- Linux Mint 22.3, kernel `7.0.0-28-generic`, i5-10400 (6 cores / 12 threads).
- Quadro P1000, 4096 MiB, NVIDIA `580.173.02`; Intel UHD 630 is also present.
- With `DISPLAY` and `WAYLAND_DISPLAY` unset, EGL reports NVIDIA EGL 1.5 and OpenGL 4.6
  on `Quadro P1000/PCIe/SSE2`. Intel and llvmpipe are also enumerated; select the physical
  NVIDIA device explicitly for the experiment.
- An EGLDevice/pbuffer probe created a 4x4 RGBA8 surface, cleared it and read all pixels back.
  Readback `[64, 127, 191, 255]` matches the requested color within one byte. Local probe and
  JSON are in `out/gpu-environment/`. This is a context/readback check, not a Skia render or timing.
- Earlier sandbox `nvidia-smi` failures came from hidden GPU device nodes; outside it the driver
  works. Do not infer a host-driver failure or install a replacement based on that sandbox result.
  The all-platform `eglinfo -B` scan also reports unavailable X11/Wayland and one failed device;
  its nonzero overall exit does not invalidate the verified NVIDIA EGLDevice path.

The owner's remote inventory is two Xeon E5-2678 v3 CPUs (24 physical cores total), 32 GiB RAM
and a Quadro K620, with a proposed LXC guest on Proxmox. This is owner-supplied information;
no SSH or remote checks have run. More CPU cores may help independent jobs/builds, but the current
tool uses one render worker and does not automatically parallelize one job across those cores.

An attached monitor is not required by the proposed offscreen EGL path; see
[NVIDIA's headless EGL guidance](https://developer.nvidia.com/blog/egl-eye-opengl-visualization-without-x-server/).
LXC shares the host kernel and needs access to the selected GPU devices; see
[Proxmox's container documentation source](https://github.com/proxmox/pve-docs/blob/master/pct.adoc).
For a later K620 deployment, verify the supported NVIDIA driver on the Proxmox host, guest
device permissions, and compatible userspace EGL/OpenGL libraries. `nvidia-smi` alone is not an
OpenGL check. NVIDIA distinguishes graphics libraries from compute/utility support in its
[container graphics documentation](https://docs.nvidia.com/datacenter/cloud-native/container-toolkit/latest/docker-specialized.html);
those Docker commands are not a Proxmox LXC configuration recipe.

Use local development and benchmarking first. Remote deployment is useful if an independent,
always-on job runner is wanted; it is not needed merely to use GPU. Record Proxmox version,
guest distro/glibc, privileged/unprivileged mode, GPU mapping and driver versions before that work.
The clean recorded-distribution container check in AC-19 can be performed locally; it does not
require this physical Debian server and has not passed merely because EGL works here.

## Benchmark and visual matrix

Use the six supplied jobs and representative foundation variants, including text-heavy frames,
strokes/mattes, large images, blur/glow and the 540-frame numbers-only job. Sample the normal
review scale and larger outputs (for example 0.25, 0.5 and 1.0). Freeze the corpus and hashes.

Measure separately:

- Cold process/context startup and animation/resource loading.
- Seek, draw, GPU completion and pixel readback; GPU queue submission alone is not render time.
- Metrics, sheet composition, PNG encoding and total wall time.
- Repeated fresh-process runs with OS/driver caches retained (median and maximum), errors and
  peak process RSS; do not label these as a persistent warm context or GPU VRAM measurement.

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
