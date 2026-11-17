# Source size inventory

Verified 2026-11-17 by counting physical lines in overlay `.cpp/.h/.hpp/.c/.kt/.java/.py` files.
No source edits were made by this documentation task. C5 governs future authored changes.

| File | Lines | Classification / next action |
|---|---:|---|
| `skottie_player/SkottiePlayer/SkottieRuntime.cpp` | 954 | First-party at `a46b40d2b3` only. Split actual resource/logger/observer/text responsibilities during host shared-core extraction; preserve JNI behavior |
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
