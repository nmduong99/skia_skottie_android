# Source size inventory

Verified 2026-11-17 by counting physical lines in overlay `.cpp/.h/.hpp/.c/.kt/.java/.py` files.
C5 governs authored changes. `SkottieRuntime.cpp` (954 lines at `a46b40d2b3`) was split on
2026-11-17 into three Android units and `wmotion_core`; its largest part is now 367 lines. The
host tool's largest authored file is `src/Job.cpp` at 364 lines.

| File | Lines | Classification / next action |
|---|---:|---|
| `skottie_player/SkottieAndroid/DwSkottie/src/main/java/com/dw/skottie/SkottieAnimation.java` | 525 | Existing wrapper debt. Separate animation state/control from surface/render integration when this path is substantively changed |
| `skottie_player/SkottiePlayer/json11.cpp` | 814 | Imported json11; vendor exemption, retain attribution and avoid line-count-driven churn |
| `skottie_player/SkottieAndroid/androidGpuImage/src/main/java/jp/co/cyberagent/android/gpuimage/GLTextureView.java` | 1809 | Imported GPUImage/GL implementation; vendor exemption |
| `skottie_player/SkottieAndroid/androidGpuImage/src/main/java/jp/co/cyberagent/android/gpuimage/GPUImage.java` | 785 | Imported GPUImage; vendor exemption |
| `skottie_player/SkottieAndroid/androidGpuImage/src/main/java/jp/co/cyberagent/android/gpuimage/GPUImageView.java` | 586 | Imported GPUImage; vendor exemption |

Existing first-party over-limit files are disclosed debt, not newly approved permanent exceptions.
Bootstrap scope is documentation; splitting them now would alter unrelated native/demo behavior.
An implementation that cannot split safely must explain the exact exception and validation in its
handoff. Upstream Skia, generated output and imported contract text are not authored implementation
files governed by this threshold. Build configuration copies are routing/maintenance debt separately.
