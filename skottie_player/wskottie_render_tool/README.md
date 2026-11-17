# wskottie_render_tool

Accepted home for the Linux host renderer. Public executable name: **`wmotion-render`**.
Status: documentation only; implementation, `BUILD.gn`, args and build script do not exist yet.

Start with the repository's three prereads, then the
[host feature package](../../docs/features/host-render-tool/README.md).
The [source contract](../../docs/contracts/skottie-host-render-tool/README.md) defines CLI and outputs;
[contract reconciliation](../../docs/contracts/README.md) records baseline corrections.

Owner-approved sequence: CPU host on m151 → paired Android/host Skia upgrade → optional GPU evaluation.
Use a separate GN root here. Keep upstream `BUILD.gn` unchanged, preserve Android paths, and extract
JNI-free code into shared overlay files only as required. Do not copy Android runtime semantics.

Proposed contents: `src/`, `args/`, `tests/`, `build.py`, `BUILD.gn` and actual producer notes/capability
deliverables. Build intermediates belong in a separate repository `out/` tree; binary staging must
be ignored when introduced. No placeholder build file or fake deliverable is supplied by bootstrap.
