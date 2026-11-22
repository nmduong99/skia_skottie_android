/*
 * Skottie native runtime, contract v1 (JNI class com.dw.skottie.gl.SkottieRuntimeNative).
 *
 * Specification: HDD-Foundation docs/contracts/skottie-native-runtime.md.
 * The legacy com.dw.skottie.gl.SkottieNative surface lives in glSkottie.cpp and is untouched.
 *
 * This file holds the engine, resource registration, animation and draw entry points. Layer
 * edits, text measurement and log access are in SkottieRuntimeEdits.cpp; resource lookup, the
 * layer observer and animation construction are shared with the host tool in wmotion_core.
 */

#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkData.h"
#include "include/core/SkFontMgr.h"
#include "include/core/SkImage.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkRefCnt.h"
#include "include/core/SkSurface.h"
#include "include/core/SkTypeface.h"
#include "include/gpu/ganesh/GrBackendSurface.h"
#include "include/gpu/ganesh/GrContextOptions.h"
#include "include/gpu/ganesh/GrDirectContext.h"
#include "include/gpu/ganesh/SkImageGanesh.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"
#include "include/gpu/ganesh/gl/GrGLDirectContext.h"
#include "include/gpu/ganesh/gl/GrGLInterface.h"
#include "include/gpu/ganesh/gl/GrGLTypes.h"
#include "modules/skottie/include/Skottie.h"
#include "skottie_player/SkottiePlayer/SkottieRuntimeInternal.h"
#include "skottie_player/wmotion_core/AnimationBuilder.h"

#include "include/ports/SkFontMgr_android.h"
#include "include/ports/SkFontScanner_FreeType.h"
#include "skottie_player/wmotion_core/FallbackFonts.h"

#include <android/bitmap.h>
#include <jni.h>

#include <GLES2/gl2.h>
#include <GLES3/gl3.h>

#include <algorithm>
#include <memory>
#include <string>
#include <utility>

using namespace wmotion_android;
using wmotion::Resources;

namespace {

sk_sp<SkFontMgr> systemFallback() {
    static auto manager = wmotion::CharacterFallback(
            {}, SkFontMgr_New_Android(nullptr, SkFontScanner_Make_FreeType()));
    return manager;
}

constexpr jint kRuntimeVersion = 1;

SkSurface* internal_surface(Animation* animation, GrDirectContext* context, int width, int height) {
    if (animation->fInternalSurface && animation->fInternalWidth == width &&
        animation->fInternalHeight == height) {
        return animation->fInternalSurface.get();
    }
    animation->fInternalSurface = SkSurfaces::RenderTarget(context,
                                                           skgpu::Budgeted::kNo,
                                                           SkImageInfo::MakeN32Premul(width, height),
                                                           /*sampleCount=*/1,
                                                           kBottomLeft_GrSurfaceOrigin,
                                                           /*surfaceProps=*/nullptr);
    animation->fInternalWidth = animation->fInternalSurface ? width : 0;
    animation->fInternalHeight = animation->fInternalSurface ? height : 0;
    return animation->fInternalSurface.get();
}

sk_sp<SkSurface> wrap_target(GrDirectContext* context, int fbo, int width, int height,
                             int stencilBits) {
    GrGLFramebufferInfo info;
    info.fFBOID = static_cast<GrGLuint>(fbo);
    info.fFormat = GL_RGBA8;
    info.fProtected = skgpu::Protected::kNo;
    const auto target =
            GrBackendRenderTargets::MakeGL(width, height, /*sampleCnt=*/0, stencilBits, info);
    const SkSurfaceProps props(0, kUnknown_SkPixelGeometry);
    return SkSurfaces::WrapBackendRenderTarget(context, target, kTopLeft_GrSurfaceOrigin,
                                               kRGBA_8888_SkColorType, nullptr, &props);
}

// Ganesh draws strokes and some paths instanced and leaves a divisor of 1 on the vertex
// attributes it used, on the default vertex array when it had no reason to bind its own. A
// caller that draws next with plain ES 2 style attribute pointers never sets a divisor, so all
// its vertices would read the first element. On leaving nDraw this binds vertex array 0 and
// sets the divisor of every attribute index to 0, where the context has those features, then
// tells Ganesh its cached vertex state is stale. Other GL state is the caller's to set.
class VertexStateRestore {
public:
    explicit VertexStateRestore(Engine* engine) : fEngine(engine) {}

    ~VertexStateRestore() {
        const GrGLInterface* gl = fEngine ? fEngine->fInterface.get() : nullptr;
        if (!gl || !fEngine->fContext) return;
        if (gl->fFunctions.fBindVertexArray) {
            gl->fFunctions.fBindVertexArray(0);
        }
        if (gl->fFunctions.fVertexAttribDivisor) {
            for (int index = 0; index < fEngine->fMaxVertexAttribs; ++index) {
                gl->fFunctions.fVertexAttribDivisor(static_cast<GrGLuint>(index), 0);
            }
        }
        fEngine->fContext->resetContext(kVertex_GrGLBackendState);
    }

private:
    Engine* const fEngine;
};

}  // namespace

extern "C" {

JNIEXPORT jint JNICALL RT(nGetRuntimeVersion)(JNIEnv*, jobject) { return kRuntimeVersion; }

// ---- Engine --------------------------------------------------------------------------------

JNIEXPORT jlong JNICALL RT(nCreateEngine)(JNIEnv*, jobject) {
    sk_sp<const GrGLInterface> interface = GrGLMakeNativeInterface();
    if (!interface) {
        global_log()->add("nCreateEngine: no GL interface (is a GL context current?)");
        return 0;
    }
    GrContextOptions options;
    options.fDisableDistanceFieldPaths = true;
    sk_sp<GrDirectContext> context = GrDirectContexts::MakeGL(interface, options);
    if (!context) {
        global_log()->add("nCreateEngine: GrDirectContext creation failed");
        return 0;
    }
    auto* engine = new Engine();
    engine->fContext = std::move(context);
    if (interface->fFunctions.fVertexAttribDivisor && interface->fFunctions.fGetIntegerv) {
        GrGLint count = 0;
        interface->fFunctions.fGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &count);
        engine->fMaxVertexAttribs = std::min(std::max(static_cast<int>(count), 0), 64);
    }
    engine->fInterface = std::move(interface);
    return reinterpret_cast<jlong>(engine);
}

JNIEXPORT void JNICALL RT(nDeleteEngine)(JNIEnv*, jobject, jlong handle) {
    if (!handle) return;
    auto* engine = reinterpret_cast<Engine*>(handle);
    if (engine->fContext) {
        engine->fContext->releaseResourcesAndAbandonContext();
        engine->fContext.reset();
    }
    engine->fInterface.reset();
    engine->unref();
}

JNIEXPORT void JNICALL RT(nAbandonEngine)(JNIEnv*, jobject, jlong handle) {
    if (!handle) return;
    auto* engine = reinterpret_cast<Engine*>(handle);
    if (engine->fContext) {
        engine->fContext->abandonContext();
        engine->fContext.reset();
    }
    engine->fInterface.reset();
    engine->unref();
}

JNIEXPORT void JNICALL RT(nSetResourceCacheLimit)(JNIEnv*, jobject, jlong handle, jlong bytes) {
    if (!handle || bytes < 0) return;
    auto* engine = reinterpret_cast<Engine*>(handle);
    if (engine->fContext) {
        engine->fContext->setResourceCacheLimit(static_cast<size_t>(bytes));
    }
}

// ---- Resources -----------------------------------------------------------------------------

JNIEXPORT jlong JNICALL RT(nCreateResources)(JNIEnv*, jobject) {
    auto resources = sk_make_sp<Resources>();
    resources->fallback = systemFallback();
    return reinterpret_cast<jlong>(resources.release());
}

JNIEXPORT jboolean JNICALL RT(nSetSystemFontFallback)(JNIEnv*,
                                                      jobject,
                                                      jlong handle,
                                                      jboolean enabled) {
    if (!handle)
        return JNI_FALSE;
    reinterpret_cast<Resources*>(handle)->fallback = enabled ? systemFallback() : nullptr;
    return JNI_TRUE;
}

JNIEXPORT void JNICALL RT(nDeleteResources)(JNIEnv*, jobject, jlong handle) {
    if (!handle) return;
    reinterpret_cast<Resources*>(handle)->unref();
}

JNIEXPORT jboolean JNICALL RT(nSetFont)(JNIEnv* env, jobject, jlong handle, jstring fontName,
                                        jobject buffer) {
    std::string name;
    if (!handle || !buffer || !to_utf8(env, fontName, &name)) return JNI_FALSE;
    const void* address = env->GetDirectBufferAddress(buffer);
    const jlong capacity = env->GetDirectBufferCapacity(buffer);
    if (!address || capacity <= 0) {
        global_log()->addf("nSetFont('%s'): a direct ByteBuffer is required", name.c_str());
        return JNI_FALSE;
    }
    auto data = SkData::MakeWithCopy(address, static_cast<size_t>(capacity));
    sk_sp<SkTypeface> typeface = wmotion::FontManager()->makeFromData(std::move(data));
    if (!typeface) {
        global_log()->addf("nSetFont('%s'): not a usable TTF/OTF file", name.c_str());
        return JNI_FALSE;
    }
    reinterpret_cast<Resources*>(handle)->setFont(name, std::move(typeface));
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL RT(nSetImageBitmap)(JNIEnv* env, jobject, jlong handle, jstring assetId,
                                               jobject bitmap) {
    std::string id;
    if (!handle || !bitmap || !to_utf8(env, assetId, &id)) return JNI_FALSE;

    AndroidBitmapInfo info;
    if (AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS ||
        info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 || info.width == 0 || info.height == 0) {
        global_log()->addf("nSetImageBitmap('%s'): an ARGB_8888 bitmap is required", id.c_str());
        return JNI_FALSE;
    }
    void* pixels = nullptr;
    if (AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS || !pixels) {
        global_log()->addf("nSetImageBitmap('%s'): cannot lock pixels", id.c_str());
        return JNI_FALSE;
    }
    SkAlphaType alpha = kPremul_SkAlphaType;
    const uint32_t alphaFlags = info.flags & ANDROID_BITMAP_FLAGS_ALPHA_MASK;
    if (alphaFlags == ANDROID_BITMAP_FLAGS_ALPHA_OPAQUE) {
        alpha = kOpaque_SkAlphaType;
    } else if (alphaFlags == ANDROID_BITMAP_FLAGS_ALPHA_UNPREMUL) {
        alpha = kUnpremul_SkAlphaType;
    }
    const auto imageInfo = SkImageInfo::Make(static_cast<int>(info.width),
                                             static_cast<int>(info.height),
                                             kRGBA_8888_SkColorType, alpha);
    sk_sp<SkImage> image = SkImages::RasterFromPixmapCopy(SkPixmap(imageInfo, pixels, info.stride));
    AndroidBitmap_unlockPixels(env, bitmap);
    if (!image) {
        global_log()->addf("nSetImageBitmap('%s'): pixel copy failed", id.c_str());
        return JNI_FALSE;
    }
    reinterpret_cast<Resources*>(handle)->imageSlot(id)->setImage(std::move(image));
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL RT(nSetImageTexture)(JNIEnv* env, jobject, jlong handle,
                                                jlong engineHandle, jstring assetId,
                                                jint textureId, jint width, jint height,
                                                jboolean originTopLeft, jboolean premultiplied) {
    std::string id;
    if (!handle || !engineHandle || !to_utf8(env, assetId, &id)) return JNI_FALSE;
    auto* engine = reinterpret_cast<Engine*>(engineHandle);
    if (!engine->fContext || textureId <= 0 || width <= 0 || height <= 0) {
        global_log()->addf("nSetImageTexture('%s'): invalid engine, texture or size", id.c_str());
        return JNI_FALSE;
    }
    GrGLTextureInfo textureInfo;
    textureInfo.fTarget = GL_TEXTURE_2D;
    textureInfo.fID = static_cast<GrGLuint>(textureId);
    textureInfo.fFormat = GL_RGBA8;
    const auto backendTexture =
            GrBackendTextures::MakeGL(width, height, skgpu::Mipmapped::kNo, textureInfo);
    // A new SkImage per call, so Skottie sees a change even when the texture id is reused.
    sk_sp<SkImage> image = SkImages::BorrowTextureFrom(
            engine->fContext.get(), backendTexture,
            originTopLeft ? kTopLeft_GrSurfaceOrigin : kBottomLeft_GrSurfaceOrigin,
            kRGBA_8888_SkColorType, premultiplied ? kPremul_SkAlphaType : kUnpremul_SkAlphaType,
            nullptr);
    if (!image) {
        global_log()->addf("nSetImageTexture('%s'): texture %d cannot be wrapped", id.c_str(),
                           textureId);
        return JNI_FALSE;
    }
    reinterpret_cast<Resources*>(handle)->imageSlot(id)->setImage(std::move(image));
    return JNI_TRUE;
}

JNIEXPORT void JNICALL RT(nRemoveImage)(JNIEnv* env, jobject, jlong handle, jstring assetId) {
    std::string id;
    if (!handle || !to_utf8(env, assetId, &id)) return;
    // The slot stays so that animations bound to it keep following later registrations.
    if (auto slot = reinterpret_cast<Resources*>(handle)->findImageSlot(id)) {
        slot->setImage(nullptr);
    }
}

// ---- Animation -----------------------------------------------------------------------------

JNIEXPORT jlong JNICALL RT(nCreateAnimation)(JNIEnv* env, jobject, jlong engineHandle,
                                             jlong resourcesHandle, jbyteArray json) {
    if (!engineHandle || !json) {
        global_log()->add("nCreateAnimation: engine and json are required");
        return 0;
    }
    auto* engine = reinterpret_cast<Engine*>(engineHandle);
    const jsize size = env->GetArrayLength(json);
    if (size <= 0) {
        global_log()->add("nCreateAnimation: empty json");
        return 0;
    }
    sk_sp<SkData> data = SkData::MakeUninitialized(static_cast<size_t>(size));
    env->GetByteArrayRegion(json, 0, size, static_cast<jbyte*>(data->writable_data()));

    auto animation = std::make_unique<Animation>();
    animation->fEngine = sk_ref_sp(engine);
    animation->fLog = sk_make_sp<TextLogSink>();
    animation->fObserver = sk_make_sp<wmotion::LayerObserver>(animation->fLog);
    if (resourcesHandle) {
        animation->fResources = sk_ref_sp(reinterpret_cast<Resources*>(resourcesHandle));
    } else {
        animation->fResources = sk_make_sp<Resources>();
        animation->fResources->fallback = systemFallback();
    }

    animation->fHooks = sk_make_sp<wmotion::RuntimeHooks>();
    animation->fAnimation = wmotion::BuildAnimation(static_cast<const char*>(data->data()),
                                                    data->size(), animation->fResources,
                                                    animation->fLog, animation->fObserver,
                                                    nullptr, animation->fHooks);
    if (!animation->fAnimation) {
        global_log()->add("nCreateAnimation: the document could not be built");
        const std::string details = animation->fLog->take();
        if (!details.empty()) {
            global_log()->add(details.c_str());
        }
        return 0;
    }
    return reinterpret_cast<jlong>(animation.release());
}

JNIEXPORT void JNICALL RT(nDeleteAnimation)(JNIEnv*, jobject, jlong handle) {
    if (!handle) return;
    delete reinterpret_cast<Animation*>(handle);
}

JNIEXPORT jboolean JNICALL RT(nGetInfo)(JNIEnv* env, jobject, jlong handle, jfloatArray out) {
    if (!handle || !out || env->GetArrayLength(out) < 5) return JNI_FALSE;
    const auto& animation = reinterpret_cast<Animation*>(handle)->fAnimation;
    const double fps = animation->fps();
    const jfloat values[5] = {
            animation->size().width(),
            animation->size().height(),
            static_cast<jfloat>(fps),
            static_cast<jfloat>(fps > 0 ? animation->inPoint() / fps : 0),
            static_cast<jfloat>(animation->duration()),
    };
    env->SetFloatArrayRegion(out, 0, 5, values);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL RT(nDraw)(JNIEnv*, jobject, jlong handle, jint targetFbo,
                                     jint targetWidth, jint targetHeight, jint stencilBits,
                                     jdouble timeSeconds, jint clearColorArgb) {
    if (!handle) return JNI_FALSE;
    auto* animation = reinterpret_cast<Animation*>(handle);
    GrDirectContext* context = animation->fEngine ? animation->fEngine->fContext.get() : nullptr;
    if (!context || targetFbo < 0 || targetWidth <= 0 || targetHeight <= 0) return JNI_FALSE;

    // The caller's GL state is unknown.
    context->resetContext();
    // Whatever happens below, hand vertex attribute state back clean.
    const VertexStateRestore restoreVertexState(animation->fEngine.get());

    animation->fHooks->setTime(timeSeconds);
    animation->fAnimation->seekFrameTime(timeSeconds);

    const SkRect destination = SkRect::MakeWH(targetWidth, targetHeight);
    const auto clearColor = static_cast<SkColor>(clearColorArgb);

    // Direct path: Ganesh needs a stencil attachment on the target for path rendering.
    if (stencilBits == 8 || stencilBits == 16) {
        if (auto surface = wrap_target(context, targetFbo, targetWidth, targetHeight, stencilBits)) {
            SkCanvas* canvas = surface->getCanvas();
            canvas->clear(clearColor);
            {
                SkAutoCanvasRestore restore(canvas, true);
                animation->fAnimation->render(canvas, &destination);
            }
            context->flushAndSubmit();
            return JNI_TRUE;
        }
        animation->fLog->add("nDraw: direct target wrap failed, using the indirect path");
    }

    // Indirect path: render into a Ganesh-owned surface, then blit into the caller's FBO.
    SkSurface* internal = internal_surface(animation, context, targetWidth, targetHeight);
    if (!internal) {
        animation->fLog->add("nDraw: internal surface allocation failed");
        return JNI_FALSE;
    }
    SkCanvas* internalCanvas = internal->getCanvas();
    internalCanvas->clear(SK_ColorTRANSPARENT);
    {
        SkAutoCanvasRestore restore(internalCanvas, true);
        animation->fAnimation->render(internalCanvas, &destination);
    }
    const GrBackendTexture backing = SkSurfaces::GetBackendTexture(
            internal, SkSurfaces::BackendHandleAccess::kFlushRead);
    if (!backing.isValid()) return JNI_FALSE;
    sk_sp<SkImage> frame = SkImages::BorrowTextureFrom(context, backing,
                                                       kBottomLeft_GrSurfaceOrigin,
                                                       kRGBA_8888_SkColorType, kPremul_SkAlphaType,
                                                       nullptr);
    if (!frame) return JNI_FALSE;

    sk_sp<SkSurface> target = wrap_target(context, targetFbo, targetWidth, targetHeight, 0);
    if (!target) {
        animation->fLog->add("nDraw: target framebuffer cannot be wrapped");
        return JNI_FALSE;
    }
    SkCanvas* canvas = target->getCanvas();
    canvas->clear(clearColor);
    canvas->drawImage(frame, 0, 0);
    context->flushAndSubmit();
    return JNI_TRUE;
}

}  // extern "C"
