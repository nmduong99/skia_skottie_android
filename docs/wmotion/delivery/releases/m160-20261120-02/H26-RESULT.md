# H26 host exact times — Foundation handoff

The recommended local CPU bundle is `skottie_player/releases/m160-20261120-02/`.
The host reads each explicit timestamp as binary64. Foundation can request `f / fps`
directly. This release supersedes `m160-20261120-01`, which underlabelled some frames at fractional in-points. Foundation owns its lock,
contract copy and checker margin.

| Identity | Value |
|---|---|
| Fork branch and starting commit | `main` at `7721b2bffe334d7ea4e0e2a2ce50ebf5866c82e2` |
| Host source commit | `6fc106892290f73390707c3732fefe23697397ca` |
| Previous release | `m160-20261119-01`, CPU `77228c9253e912cef179da971d09457bde2984d9adbdd1a0bed134486fda28a9` |
| New CPU SHA-256 | `a94e5f5add936da7842562dd1c9d428cd2bef087e324bc381b6bf797a3a61001` (19,582,072 bytes) |
| Android source commit | `40615ba14709bb190e89300c1f0b19ecb08798be` |
| arm64-v8a SHA-256 | `236f3193fc9a6f9b7f32020b2fc90c9c7c7554e48821ab9df7c5d77b17b8f47f` |
| armeabi-v7a SHA-256 | `9f790a3fb7a9409a30216553cb77b429d6ff490873aa36f405a2ee70b1cead44` |
| release.json SHA-256 | `8c58ffbbdf3be412606e8c951b8889927d10d69dda5ccf4266459fbb069bd1d4` |

[All 27 payload hashes and byte counts](release.json) were verified against the published
files. Only the CPU executable, its build info and its acceptance log differ from the previous
bundle. All three stripped Android libraries and all three symbol libraries match byte for
byte by SHA-256. Both app ABI hashes also match Foundation's existing lock.

## Contract v1

The [Foundation-ready patch](contract.patch) applies to `docs/contracts/skottie-host-render-tool/README.md`
from the consumer repository root. The producer ran `git apply --check` there. The host reads the
original `frames.times` tokens with `std::from_chars(double)` before skjson validates the
job structure. This avoids narrowing and supports exponent notation. The seconds pass directly
to Skottie. To label the frame, the host uses Skottie's absolute binary32 composition time
clamped at the exclusive out-point and compares it to the nearest numbered frame’s start
rounded to the same binary32 coordinates. A sample below that start receives the preceding
label, bounded at frame zero. Other fractional job inputs keep skjson precision.

## Producer acceptance

Linux Mint 22.3 x86_64, glibc 2.39, Ubuntu clang 18.1.3. Build and checks against the clean host:

```sh
python3 skottie_player/wskottie_render_tool/build.py --jobs 8
python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py --keep
python3 skottie_player/wskottie_render_tool/tests/compare_revisions.py \
  --baseline skottie_player/releases/m160-20261119-01/linux-x64/cpu/wmotion-render \
  --candidate skottie_player/wskottie_render_tool/dist/linux-x64/cpu/wmotion-render \
  --out out/h26/final-samples
```

- **28 passed, 0 failed, 2 not run.** AC-19 verified local linkage and glibc floor 2.38.
  Clean Debian/container execution remains deferred. AC-20 rebuild was outside this
  host-only order. No Android device or GPU run was performed. [Full runner output](acceptance-results.txt)
- **240,012/240,012 correct labels** at 12, 24, 25, 30, 60 and 120 fps for both
  `f / fps` and `(f + 1e-9) / fps`, inclusive from 0 through 20000. The previous CPU
  mislabelled 119,645 of those requests. The exhaustive fixture has empty layers for fast
  numeric checks. [Every corrected grid label (gzipped CSV)](grid-label-changes.csv.gz)
- **H23 reproducer.** At 30 fps with the old `+0.0001` frame offset, labels changed from
  648→649, 671→672 and 675→676. Of the 726 PNGs, only frame 672 changed. Its one-frame
  layer is now visible. On the separate in-point 328 probe, request indices 2, 3 and 4
  changed label and indices 2 and 4 changed pixels. A ten-frame fractional-in-point job also passed
  its label and one-frame pixel assertions. [Per-request changes](comparison.json)
- **Regression comparison.** The existing suite retained all 757 frame labels and 73 rendered
  PNGs. The two cleanup sentinels with a PNG extension were compared separately. All six
  contract jobs matched the previous host, including 70 byte-identical PNGs, equal
  measurements and equal render reports excluding tool identity and timings.
  [Per-job comparison](comparison.json)

Publication used the previous release as the Android source and the clean runner output as
the acceptance log. A render with the published executable and bundled product-card job
reproduced the candidate frame PNGs.

```sh
python3 skottie_player/wskottie_render_tool/publish_release.py \
  docs/wmotion/delivery/releases/m160-20261120-02/release.json \
  --host-dir skottie_player/wskottie_render_tool/dist/linux-x64/cpu \
  --android-dir skottie_player/releases/m160-20261119-01 \
  --acceptance-results docs/wmotion/delivery/releases/m160-20261120-02/acceptance-results.txt
```
