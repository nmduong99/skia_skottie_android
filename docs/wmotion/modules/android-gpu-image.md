# Gradle unit: :androidGpuImage

Owner: fork's Android integration maintainer; imported API/source from GPUImage.
Root: `skottie_player/SkottieAndroid/androidGpuImage/`. Included by settings, though no app project
dependency was found. Keep a guide because local Gradle/native integration exists.

- Android library/Kotlin Android/parcelize; namespace `jp.co.cyberagent.android.gpuimage`.
  debug/release, minify false; explicit ABI filters armv7/arm64/x86/x86_64.
- `GPUImage`, `GPUImageView`, `GPUImageRenderer`, `GLTextureView`, `filter/`, `util/` expose image
  filter/render operations and GL views. Preserve imported API/attribution.
- `src/main/cpp/CMakeLists.txt` builds `yuv-decoder` from C source, links log/GLESv2/jnigraphics;
  Gradle supplies 16 KB max-page-size linker arguments. Alignment was not verified this session.
- Manifest declares no components. GL thread/view lifecycle owns render objects; image/filter
  changes replace renderer inputs. Review imported queue/resource behavior when modifying it,
  rather than assuming native Skottie lifecycle contracts apply to GPUImage.
- This module does not own Skottie JNI v1, host rendering, or foundation document policy.

Build versions and duplicate Kotlin plugin declaration risk: [build guide](../BUILD_TOOLING.md).
Narrow Java check: `./gradlew :androidGpuImage:compileDebugJavaWithJavac`. C changes require
the native variant build and ABI/package inspection. UI/filter changes need actual GL-device evidence.

Imported over-limit files: `GLTextureView.java` 1809, `GPUImage.java` 785, `GPUImageView.java` 586;
vendor exemptions are in [SOURCE_SIZE.md](../SOURCE_SIZE.md). No arbitrary vendor splitting.
