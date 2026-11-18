# m160 consumer review and owner acceptance — 2026-11-18

The owner reports valid output from the foundation agent and explicitly authorizes commit,
merge into `main` and push. The fork's integration tip `5c4795012d` has been fast-forwarded into
`main`; the reviewed binaries remain built from `40615ba147` on Skia `90f942bba5` (m160).
Documentation-only acceptance/publication commits do not rebuild or replace those artifacts.

## Evidence read from foundation

Source: `/home/dw/DevSpace/RND/editor-foundation/docs/delivery/SKOTTIE_M160_ACCEPTANCE.md`.
Read 2026-11-18; SHA-256:
`0e2917e05e54a23b69ec980d71e428cc1bdb8b2c67b6093bcf48c710e0d16f79`.
Foundation HEAD was `d23baebcb612a3712587c7b03265813dc4b2565b`, but the review document was
untracked. Its hash identifies the reviewed bytes; that commit alone does not identify the review.
This is a summary of consumer evidence, not a new fork-side device run.

| Consumer check | Reported result |
|---|---|
| Artifacts and configuration | All seven binary/symbol hashes and four args hashes match; three ABIs retain 30 JNI exports and 16 KB ELF alignment; 22 runtime Kotlin declarations match |
| Producer runner rerun | 25 passed, zero failed, AC-19/20 not run; consumer separately verified binaries. Producer's existing result remains 26 passed, AC-19 deferred |
| Six supplied jobs | 70 PNG pairs byte-identical between m151 and m160; reports match excluding tool identity/timings; measure output identical |
| Current app-bound Lottie | 40 variants, 534 sampled frames plus sheets: 614 PNG pairs byte-identical; reports and warnings match between revisions |
| Foundation demo tests | 51 executed, 49 passed, two failed; Kotlin compilation passed |
| Consumer staging | Both ARM libraries copied to foundation `wskottie/src/main/jniLibs/`; GPU bench CPU-reference default selects the m160 host |

The fork independently rehashed the two staged ARM files during publication preparation; both
match [the producer manifest](SKIA_M160_ARTIFACTS.json). No foundation file was edited here.

The two failing tests encounter a pre-existing Type Poster placeholder mismatch: a 1×1 PNG is
declared as 600×800, generating aspect-ratio warnings. The exact failures reproduce on m151;
26 of the 40 variants have existing placeholder warnings. Foundation tracks correction as M-N2.
This is not an entirely green consumer test suite and not evidence of an m160 regression.

## Acceptance scope and remaining gates

- Owner accepts the reviewed output for source merge/publication. This closes the fork's merge
  decision and host handoff task; it does not turn missing environment/device evidence into passes.
- Foundation M-N1 remains pending: APK/device preview, edit, replacement, export, lifecycle,
  legacy wallpaper JNI and H1 GL state checks using the new libraries. Prior H1 device evidence
  covers the earlier m151 binary.
- AC-19 clean Debian/container execution remains deferred. The current host requires glibc 2.38+.
- GPU host evaluation is a separate optional workstream; see [the overview](../proposals/HOST_GPU_EVALUATION.md).
  Ongoing host/native work for foundation is tracked in the [backlog](../features/host-render-tool/TASKS.md).
  The owner subsequently selected local Mint/P1000 for initial development; Debian/K620 LXC
  deployment is optional. Workload timings and remote validation remain separate.

Existing artifact locations and `WMOTION_RENDER` remain valid in `out/worktrees/skia-m160/`;
that worktree now checks out `main`. Binary publication remains folder-based; this Git push
publishes sources, manifests and documentation, not the ignored binaries.
