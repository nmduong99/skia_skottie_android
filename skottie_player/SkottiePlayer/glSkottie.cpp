
/*
 * Copyright 2018 Google Inc.
 *
 * Use of this source code is governed by a BSD-style license that can be
 * found in the LICENSE file.
 */

#include "include/codec/SkCodec.h"
#include "include/codec/SkGifDecoder.h"
#include "include/codec/SkJpegDecoder.h"
#include "include/codec/SkPngDecoder.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkData.h"
#include "include/core/SkFontMgr.h"
#include "include/core/SkImage.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkStream.h"
#include "include/core/SkSurface.h"
#include "include/ports/SkFontMgr_empty.h"

#include "include/gpu/ganesh/GrBackendSurface.h"
#include "include/gpu/ganesh/GrContextOptions.h"
#include "include/gpu/ganesh/GrDirectContext.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLBackendSurface.h"
#include "include/gpu/ganesh/gl/GrGLDirectContext.h"
#include "include/gpu/ganesh/gl/GrGLInterface.h"
#include "include/gpu/ganesh/gl/GrGLTypes.h"
#include "include/gpu/ganesh/gl/egl/GrGLMakeEGLInterface.h"

#include "modules/skottie/include/Skottie.h"
#include "modules/skresources/include/SkResources.h"
#include "modules/sksg/include/SkSGInvalidationController.h"
#include "modules/skshaper/utils/FactoryHelpers.h"

#include <jni.h>
#include <math.h>
#include <mutex>
#include <string>
#include <utility>

#include "skottie_player/SkottiePlayer/DwImageResourcesProvider.h"
#include "skottie_player/SkottiePlayer/logger.h"

#include <GLES2/gl2.h>
#include <GLES2/gl2ext.h>

#include <GLES3/gl3.h>


#define FOUNDATION_DESTINATION_STENCIL_BITS 0

/*#define ATRACE_NAME(name) ScopedTrace ___tracer(name)

// ATRACE_CALL is an ATRACE_NAME that uses the current function name.
#define ATRACE_CALL() ATRACE_NAME(__FUNCTION__)
namespace {
    class ScopedTrace {
    public:
        inline ScopedTrace(const char *name) {
            ATrace_beginSection(name);
        }

        inline ~ScopedTrace() {
            ATrace_endSection();
        }
    };

}*/

//disable atrace
#define ATRACE_NAME(name)
#define ATRACE_CALL()

struct SkottieRunner {
    sk_sp<GrDirectContext> mDContext;
};

static JavaVM* sJVM = nullptr;

static void release_global_jni_ref(const void* /*data*/, void* context) {
    JNIEnv* env;
    if (sJVM->GetEnv((void**) &env, JNI_VERSION_1_4) != JNI_OK) {
        SK_ABORT("Attempting to release a JNI ref on a thread without a JVM attached.");
    }
    jobject obj = reinterpret_cast<jobject>(context);
    env->DeleteGlobalRef(obj);
}

extern "C" JNIEXPORT jlong
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nCreateEngine(JNIEnv *env, jclass clazz) {
    sk_sp<const GrGLInterface> glInterface = GrGLMakeNativeInterface();
    if (!glInterface.get()) {
        return 0;
    }

    GrContextOptions options;
    options.fDisableDistanceFieldPaths = true;
    sk_sp<GrDirectContext> dContext = GrDirectContexts::MakeGL(std::move(glInterface), options);
    if (!dContext.get()) {
        return 0;
    }

    SkottieRunner* skottie = new SkottieRunner();
    skottie->mDContext = std::move(dContext);

    return (jlong) skottie;
}

extern "C" JNIEXPORT void
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nDeleteEngine(JNIEnv *env, jclass clazz, jlong nativeProxy) {
    if (!nativeProxy) {
        return;
    }
    SkottieRunner* skottie = reinterpret_cast<SkottieRunner*>(nativeProxy);
    if (skottie->mDContext) {
        skottie->mDContext->releaseResourcesAndAbandonContext();
        skottie->mDContext.reset();
    }
    delete skottie;
}


extern "C" JNIEXPORT void
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nSetMaxCacheSize(JNIEnv *env, jclass clazz, jint maxCacheSize,
                                                                                jlong nativeProxy) {
    if (!nativeProxy) {
            return;
    }
    SkottieRunner* skottie = reinterpret_cast<SkottieRunner*>(nativeProxy);
    if (skottie->mDContext) {
        skottie->mDContext->setResourceCacheLimit(maxCacheSize);
    }
}

struct SkottieAnimation {
    SkottieRunner *mRunner;
    std::unique_ptr<SkStream> mStream;
    sk_sp<skottie::Animation> mAnimation;
    sk_sp<SkSurface>          mInternalSurface;
    sk_sp<SkSurface>          mDestinationSurface;
    long                      mTimeBase;
    float                     mDuration; //in milliseconds
    int                       mInternalWidth = 0;
    int                       mInternalHeight = 0;
    int                       mDestinationWidth = 0;
    int                       mDestinationHeight = 0;
    int                       mDestinationFboId = 0;
    bool                      mDestinationWideColorGamut = false;
};

namespace {

void register_default_codecs_once() {
    static std::once_flag once;
    std::call_once(once, []() {
        SkCodecs::Register(SkPngDecoder::Decoder());
        SkCodecs::Register(SkGifDecoder::Decoder());
        SkCodecs::Register(SkJpegDecoder::Decoder());
    });
}

sk_sp<skottie::Animation> make_default_animation(SkStream* stream) {
    register_default_codecs_once();

    sk_sp<SkFontMgr> fontMgr = SkFontMgr_New_Custom_Empty();
    return skottie::Animation::Builder()
        // Foundation consumes neutral Lottie JSON. This default provider supports
        // embedded data URI images/fonts without app-specific resource mapping.
        .setResourceProvider(skresources::DataURIResourceProviderProxy::Make(
            nullptr,
            skresources::ImageDecodeStrategy::kPreDecode,
            fontMgr))
        .setTextShapingFactory(sk_make_sp<SkShapers::HarfbuzzFactory>())
        .make(stream);
}

sk_sp<SkSurface> get_or_create_internal_surface(SkottieAnimation* animation,
                                                GrDirectContext* dContext,
                                                int width,
                                                int height) {
    if (animation->mInternalSurface &&
        animation->mInternalWidth == width &&
        animation->mInternalHeight == height) {
        return animation->mInternalSurface;
    }

    animation->mInternalSurface.reset();
    animation->mInternalWidth = 0;
    animation->mInternalHeight = 0;

    animation->mInternalSurface = SkSurfaces::RenderTarget(
            dContext,
            skgpu::Budgeted::kNo,
            SkImageInfo::MakeN32Premul(width, height));

    if (animation->mInternalSurface) {
        animation->mInternalWidth = width;
        animation->mInternalHeight = height;
    }
    return animation->mInternalSurface;
}

sk_sp<SkSurface> get_or_create_destination_surface(SkottieAnimation* animation,
                                                   GrDirectContext* dContext,
                                                   int width,
                                                   int height,
                                                   int fboId,
                                                   bool wideColorGamut) {
    if (animation->mDestinationSurface &&
        animation->mDestinationWidth == width &&
        animation->mDestinationHeight == height &&
        animation->mDestinationFboId == fboId &&
        animation->mDestinationWideColorGamut == wideColorGamut) {
        return animation->mDestinationSurface;
    }

    animation->mDestinationSurface.reset();
    animation->mDestinationWidth = 0;
    animation->mDestinationHeight = 0;
    animation->mDestinationFboId = 0;
    animation->mDestinationWideColorGamut = false;

    SkColorType colorType;
    GrGLFramebufferInfo fboInfo;
    fboInfo.fFBOID = (GrGLuint) fboId;
    if (wideColorGamut) {
        fboInfo.fFormat = GL_RGBA16F;
        colorType = kRGBA_F16_SkColorType;
    } else {
        fboInfo.fFormat = GL_RGBA8;
        colorType = kRGBA_8888_SkColorType;
    }
    fboInfo.fProtected = skgpu::Protected::kNo;

    auto backendRT = GrBackendRenderTargets::MakeGL(
            width, height, 0, FOUNDATION_DESTINATION_STENCIL_BITS, fboInfo);
    SkSurfaceProps props(0, kUnknown_SkPixelGeometry);
    animation->mDestinationSurface = SkSurfaces::WrapBackendRenderTarget(
            dContext, backendRT, kTopLeft_GrSurfaceOrigin, colorType, nullptr, &props);

    if (animation->mDestinationSurface) {
        animation->mDestinationWidth = width;
        animation->mDestinationHeight = height;
        animation->mDestinationFboId = fboId;
        animation->mDestinationWideColorGamut = wideColorGamut;
    }
    return animation->mDestinationSurface;
}

} // namespace

extern "C" JNIEXPORT jlong
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nCreateAnimation(JNIEnv *env,
                                                    jobject clazz,
                                                    jlong runner,
                                                    jbyteArray jsonBytes) {

    if (!runner || !jsonBytes) {
        return 0;
    }
    SkottieRunner *skottieRunner = reinterpret_cast<SkottieRunner*>(runner);

    jsize bufferSize = env->GetArrayLength(jsonBytes);
    if (bufferSize <= 0) {
        return 0;
    }

    jbyte* buffer = env->GetByteArrayElements(jsonBytes, nullptr);
    if (!buffer) {
        return 0;
    }

    sk_sp<SkData> data = SkData::MakeWithCopy(buffer, bufferSize);
    env->ReleaseByteArrayElements(jsonBytes, buffer, JNI_ABORT);
    if (!data) {
        return 0;
    }

    std::unique_ptr<SkStream> stream = SkMemoryStream::Make(data);
    if (!stream) {
        return 0;
    }

    SkottieAnimation* skottieAnimation = new SkottieAnimation();
    skottieAnimation->mRunner = skottieRunner;
    skottieAnimation->mStream = std::move(stream);
    skottieAnimation->mAnimation = make_default_animation(skottieAnimation->mStream.get());

    if (!skottieAnimation->mAnimation) {
        delete skottieAnimation;
        return 0;
    }

    skottieAnimation->mTimeBase = 0.0f;
    skottieAnimation->mDuration = 1000.0f * skottieAnimation->mAnimation->duration();

    return (jlong) skottieAnimation;
}

extern "C" JNIEXPORT jlong
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nCreateAnimation2(JNIEnv *env,
                                                    jobject clazz,
                                                    jlong runner,
                                                    jobject bufferObj, 
                                                    jstring listImgs) {

    if (!runner) {
        return 0;
    }
    SkottieRunner *skottieRunner = reinterpret_cast<SkottieRunner*>(runner);

    const void* buffer = env->GetDirectBufferAddress(bufferObj);
    jlong bufferSize = env->GetDirectBufferCapacity(bufferObj);
    if (buffer == nullptr || bufferSize <= 0) {
        return 0;
    }

    env->GetJavaVM(&sJVM);
    jobject bufferRef = env->NewGlobalRef(bufferObj);
    if (bufferRef == nullptr) {
        return 0;
    }

    sk_sp<SkData> data(SkData::MakeWithProc(buffer, bufferSize, release_global_jni_ref,
                                            reinterpret_cast<void*>(bufferRef)));
    std::unique_ptr<SkStream> stream = SkMemoryStream::Make(data);
    if (!stream.get()) {
        // Cannot create a stream
        return 0;
    }

    SkottieAnimation* skottieAnimation = new SkottieAnimation();
    skottieAnimation->mRunner = skottieRunner;
    skottieAnimation->mStream = std::move(stream);

    const char* imgListJson_c = (env)->GetStringUTFChars(listImgs, 0);
    const std::string imgInputs1(imgListJson_c);
    //DwSkottieSingleton::getInstance().initImgList(imgInputs1);


    auto fRs2 = skresources::DwImageResourcesProvider::Make(
            imgInputs1,
            skresources::ImageDecodeStrategy::kPreDecode);
    (env)->ReleaseStringUTFChars(listImgs, imgListJson_c);

    skottieAnimation->mAnimation = skottie::Animation::Builder()
        .setResourceProvider(fRs2)
        .make(skottieAnimation->mStream.get());

    if (!skottieAnimation->mAnimation) {
        //failed to load Bodymovin animation
        delete skottieAnimation;
        return 0;
    }

    skottieAnimation->mTimeBase  = 0.0f; // force a time reset
    skottieAnimation->mDuration = 1000.0f * skottieAnimation->mAnimation->duration();

    return (jlong) skottieAnimation;
}

extern "C" JNIEXPORT void
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nDeleteAnimation(JNIEnv *env, jclass clazz,
                                                    jlong nativeProxy) {
    if (!nativeProxy) {
        return;
    }
    SkottieAnimation* skottieAnimation = reinterpret_cast<SkottieAnimation*>(nativeProxy);
    delete skottieAnimation;
}

extern "C" JNIEXPORT bool
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nDrawFrameToCurrentFbo(JNIEnv *env, jclass clazz,
                                                  jlong nativeProxy, jint width,
                                                  jint height,
                                                  jint fboId,
                                                  jboolean wideColorGamut,
                                                  jfloat progress,
                                                  jint backgroundColor,
                                                  jboolean forceDraw) {
    ATRACE_NAME("SkottieDrawFrame");
    if (!nativeProxy) {
        return false;
    }
    SkottieAnimation* skottieAnimation = reinterpret_cast<SkottieAnimation*>(nativeProxy);
    if (!skottieAnimation->mAnimation || width <= 0 || height <= 0 || fboId <= 0) {
        return false;
    }

    auto dContext = skottieAnimation->mRunner->mDContext.get();

    if (!dContext) {
        return false;
    }
    // 🔥 Báo Skia GL state đã bị đổi
    dContext->resetContext();

    sksg::InvalidationController ic;

    skottieAnimation->mAnimation->seek(progress, &ic);
    if (!forceDraw && ic.bounds().isEmpty()) {
        return false;
    }

    sk_sp<SkSurface> internalSurface = get_or_create_internal_surface(
            skottieAnimation, dContext, width, height);
    if (!internalSurface) return false;
    sk_sp<SkSurface> destinationSurface = get_or_create_destination_surface(
            skottieAnimation, dContext, width, height, fboId, wideColorGamut);
    if (!destinationSurface) return false;

    auto internalCanvas = internalSurface->getCanvas();
    internalCanvas->clear(backgroundColor);

    SkAutoCanvasRestore acr(internalCanvas, true);
    SkRect bounds = SkRect::MakeWH(width, height);
    skottieAnimation->mAnimation->render(internalCanvas, &bounds);

    sk_sp<SkImage> frameImage = internalSurface->makeImageSnapshot();
    if (!frameImage) return false;

    auto destinationCanvas = destinationSurface->getCanvas();
    destinationCanvas->clear(backgroundColor);
    destinationCanvas->drawImage(frameImage, 0, 0);
    dContext->flushAndSubmit();
    
    // 🔥 Tránh ảnh hưởng frame sau
    // glUseProgram(0);
    return true;
}

extern "C" JNIEXPORT jlong
JNICALL
Java_com_dw_skottie_gl_SkottieNative_nGetDuration(JNIEnv *env,
                                                    jclass clazz,
                                                    jlong nativeProxy) {
    if (!nativeProxy) {
        return 0;
    }
    SkottieAnimation* skottieAnimation = reinterpret_cast<SkottieAnimation*>(nativeProxy);
    return (jlong) skottieAnimation->mDuration;
}
