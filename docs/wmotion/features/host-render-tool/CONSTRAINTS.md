# Host tool constraints

These are obligations for implementation, not claims that code already exists. Root constraints
still apply. Each feature invariant is backed by [H-ADR-001](DECISIONS.md#h-adr-001-v1-contract-as-the-producer-boundary).

| ID | Rule | Owner / failure prevented | Verification |
|---|---|---|---|
| H-C1 | Preserve CLI, job/report/measure semantics, exit codes and exact executable name | Host adapter / incompatible consumer | AC-01/03/15/17/18 and schema fixtures |
| H-C2 | CPU v1 has no GL/EGL/Vulkan/window/fontconfig linkage and runs without display/GPU/network | Host build / nonportable CI artifact | AC-02/19, linkage and sandbox run |
| H-C3 | Resource lookup is registered identity, embedded data, then missing; no system-font/path fallback | Shared resource owner / misleading pixels | AC-04/05/06/13 |
| H-C4 | Use Android-equivalent FreeType/HarfBuzz/ICU text semantics; share JNI-free implementation without copying | Shared core / text and asset drift | Source review, AC-04/18/20 |
| H-C5 | Same binary and input produce identical images and report except timings; retain request order | Job/render owner / unstable checks | AC-08, also multiple workers if implemented |
| H-C6 | Seek-mutated animations are never used concurrently; every optional worker owns one | Render owner / races | Worker ownership review and deterministic multiworker check |
| H-C7 | Runtime reads only authorized job paths/embedded input; writes and cleanup stay inside output and touch only named generated products | IO owner / accidental file access/deletion | Path/cleanup/failure fixtures including unrelated sentinel file |
| H-C8 | Ordinary bad input/resource/output failures return documented errors without crash/hang; honor size/frame limits | Job owner / uncontrolled allocation or ambiguous errors | AC-17 plus boundary inputs |

H-C4 does not permit changing Android behavior to simplify extraction. If preserving it is impossible,
resolve the specific contract conflict with the owner before that change. Logger adapters may differ
in presentation only where preserving each public contract requires it.

Host lifetime: process owns jobs; job owns resource registrations, animations, surfaces and reports;
workers borrow job inputs but own mutable render state. No UI/Main context exists. Cancellation by
process termination is not successful completion; no resume/daemon contract exists in v1.
Keep outputs as durable semantic artifacts; never persist Skia objects or handles.

ADR-008 authorizes a separate phase-3 GPU experiment, not a change to H-C2's CPU obligation.
Hardware/driver-specific repeatability evidence and provisional backend identity are recorded
in [the P1000 evaluation](../../delivery/HOST_GPU_P1000_EVALUATION.md). GPU adoption requires
consumer agreement; the captured v1 contract and CPU assertions remain unchanged.
