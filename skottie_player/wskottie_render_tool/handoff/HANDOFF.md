# Paired m160 handoff to the foundation

This integration upgrades the Linux CPU tool and all three Android libraries together. Public
CLI/JNI/job/report schemas remain v1. The captured m151 work order is preserved; the owner-approved
baseline change is recorded in [ADR-007](../../../docs/wmotion/DECISIONS.md#adr-007-paired-skia-m160-integration).

## Identity and locations

| Item | Value |
|---|---|
| Accepted source branch | `main`, integrated from `integration/skia-m160` |
| Build source | `40615ba14709bb190e89300c1f0b19ecb08798be` |
| Upstream | `90f942bba5b7b919aedfa3ea05dcfe9c571325b1`, Skia m160 |
| Host | `linux-x64/cpu/wmotion-render`, relative to this handoff folder |
| Host SHA-256 | `da1fdaf83fe6dcc49a5989d4295c2bde788568224ffdba793e369b78f0863acf` |
| Host platform | Linux x86_64 CPU, glibc 2.38+, no display/GPU/fontconfig dependency |
| Android | `android/<abi>/libskottie_android.so`: arm64-v8a, armeabi-v7a, x86_64 |
| Symbols | `symbols/android/<abi>/libskottie_android.so` (unstripped) |
| All artifact hashes / build facts | [artifact manifest](../../../docs/wmotion/delivery/SKIA_M160_ARTIFACTS.json) and host `build-info.json` |

Foundation's bundle stays at `/home/dw/DevSpace/RND/skia_skottie_android/out/worktrees/skia-m160`.
The primary checkout's `host-render-tool` branch is also on m160 and has hash-identical bundle
copies. Its old m151 outputs are archived under `out/references/m151/`. Binaries and symbols are
ignored by Git; the manifest/evidence is versioned. Rebuilding another commit changes the reported
identity and hash; use the resulting `build-info.json` and `version` output.

## Consumer use

On this machine:

```sh
export WMOTION_RENDER=/home/dw/DevSpace/RND/skia_skottie_android/out/worktrees/skia-m160/skottie_player/wskottie_render_tool/handoff/linux-x64/cpu/wmotion-render
"$WMOTION_RENDER" version
"$WMOTION_RENDER" render --job job.json --out out/
"$WMOTION_RENDER" measure --job job.json --out out/
```

Expect contract 1, milestone 160, backend cpu and the build SHA above. Take the Android libraries
from this same bundle when updating the consumer. Foundation has staged both ARM libraries and
validated host output; its new APK/device check is still pending.
[Consumer acceptance](../../../docs/wmotion/delivery/SKIA_M160_CONSUMER_REVIEW.md) records the scope.

Ready contract inputs moved to `docs/wmotion/contracts/skottie-host-render-tool/samples/`.
Sample outputs are in [`../sample-outputs/`](../sample-outputs/README.md). Register every required
font explicitly; no system font fallback is used. The pinned test font is Noto Serif 2.004 (OFL).

Read [`../SUPPORTED_FEATURES.md`](../SUPPORTED_FEATURES.md) and
[`../supported-features.json`](../supported-features.json) before authoring Lottie. Supported
features are specific to the engine pin and configuration. Exit codes remain 0 success, 1 bad
animation, 2 bad job/input/limit/output, 3 internal error.

## Changes and compatibility scope

- New m160 behavior includes document tracking `tr`, Color Overlay style (`c`, `so`) and handling
  of zero-glyph shaping runs. Tracking affects wrapping and bounds. Current `measure` and
  `nMeasureText` still measure at zero tracking; neither accepts a tracking argument.
- Retained earlier fork fixes: real line counts; `nSetLayerText`/`nMeasureText` normalize `\n`
  and `\r\n` to `\r`; text written directly inside Lottie still follows Skottie's line-break rules.
- Retained H1: after `nDraw`, vertex array 0 and vertex attribute divisors 0 where supported,
  followed by Ganesh vertex-state invalidation. Other GL state is left as Skia left it. Keep the
  consumer-side workaround until the new library is verified on a device.
- All six supplied jobs match m151: 70 PNGs byte-identical, reports equal apart from tool identity
  and timings, measure results identical. This does not establish equality for all Lottie or
  CPU/GPU/device output.

## Verification and open gates

[Upgrade evidence](../../../docs/wmotion/delivery/SKIA_M160_UPGRADE.md) records build/ABI/alignment,
producer acceptance and comparison results: **26 passed, 0 failed, AC-19 not run**. The full runner output is
[`../acceptance-results.txt`](../acceptance-results.txt).

AC-19 clean Debian/container execution is still owner-deferred. Device checks and CPU/device visual
comparison, including H1 after a trimmed stroke, have not run here. The build machine is Mint 22.3;
it is separate from the intended Debian/K620 machine. No GPU host backend was added.

## Rebuild

```sh
python3 skottie_player/wskottie_render_tool/build.py --out skottie_player/wskottie_render_tool/handoff/linux-x64/cpu
python3 skottie_player/wmotion/build.py --ndk <NDK-r28-or-newer>
python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py --ndk <NDK-r28-or-newer>
```

Use `--sync` for fresh dependencies at the pinned revision. Android build staging is
`skottie_player/wmotion/dist/<abi>/`; unstripped files stay in `out/wmotion/<abi>/`. Package both
platforms and regenerate hashes together. Build outputs must remain independent per worktree.
