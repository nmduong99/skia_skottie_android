/*
 * Skottie native runtime, contract v1 (JNI class com.dw.skottie.gl.SkottieRuntimeNative).
 *
 * Specification: HDD-Foundation docs/contracts/skottie-native-runtime.md.
 * The legacy com.dw.skottie.gl.SkottieNative surface lives in glSkottie.cpp and is untouched.
 */

#include "include/codec/SkCodec.h"
#include "include/codec/SkGifDecoder.h"
#include "include/codec/SkJpegDecoder.h"
#include "include/codec/SkPngDecoder.h"
#include "include/codec/SkWebpDecoder.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkData.h"
#include "include/core/SkFontMgr.h"
#include "include/core/SkImage.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkRefCnt.h"
#include "include/core/SkSamplingOptions.h"
#include "include/core/SkStream.h"
#include "include/core/SkString.h"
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
#include "include/ports/SkFontMgr_empty.h"
#include "modules/skottie/include/Skottie.h"
#include "modules/skottie/include/SkottieProperty.h"
#include "modules/skottie/include/TextShaper.h"
#include "modules/skresources/include/SkResources.h"
#include "modules/skshaper/utils/FactoryHelpers.h"

#include <android/bitmap.h>
#include <jni.h>

#include <GLES2/gl2.h>
#include <GLES3/gl3.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

constexpr jint kRuntimeVersion = 1;
constexpr size_t kMaxLogBytes = 64 * 1024;

// ---------------------------------------------------------------------------------------------
// Logging
// ---------------------------------------------------------------------------------------------

class LogSink final : public SkRefCnt {
public:
    void add(const char* message) {
        if (!message) return;
        std::lock_guard<std::mutex> lock(fMutex);
        if (fText.size() >= kMaxLogBytes) return;
        fText.append(message);
        fText.push_back('\n');
    }

    void addf(const char* format, ...) SK_PRINTF_LIKE(2, 3) {
        char buffer[512];
        va_list args;
        va_start(args, format);
        vsnprintf(buffer, sizeof(buffer), format, args);
        va_end(args);
        this->add(buffer);
    }

    std::string take() {
        std::lock_guard<std::mutex> lock(fMutex);
        std::string out;
        out.swap(fText);
        return out;
    }

private:
    std::mutex  fMutex;
    std::string fText;
};

// Messages that cannot be attributed to an animation handle (nTakeLog(0)).
LogSink* global_log() {
    static LogSink* sink = new LogSink();
    return sink;
}

class SkottieLogger final : public skottie::Logger {
public:
    explicit SkottieLogger(sk_sp<LogSink> sink) : fSink(std::move(sink)) {}

    void log(Level level, const char message[], const char* /*json*/) override {
        fSink->addf("%s: %s", level == Level::kError ? "error" : "warning", message ? message : "");
    }

private:
    const sk_sp<LogSink> fSink;
};

// ---------------------------------------------------------------------------------------------
// JNI helpers
// ---------------------------------------------------------------------------------------------

// Converts a Java string to real UTF-8 (GetStringUTFChars yields modified UTF-8, which breaks
// characters outside the BMP).
bool to_utf8(JNIEnv* env, jstring string, std::string* out) {
    out->clear();
    if (!string) return false;
    const jsize length = env->GetStringLength(string);
    const jchar* chars = env->GetStringChars(string, nullptr);
    if (!chars) return false;
    out->reserve(static_cast<size_t>(length));
    for (jsize i = 0; i < length; ++i) {
        uint32_t cp = chars[i];
        if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < length) {
            const uint32_t low = chars[i + 1];
            if (low >= 0xDC00 && low <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                ++i;
            }
        }
        if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;  // unpaired surrogate
        if (cp < 0x80) {
            out->push_back(static_cast<char>(cp));
        } else if (cp < 0x800) {
            out->push_back(static_cast<char>(0xC0 | (cp >> 6)));
            out->push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            out->push_back(static_cast<char>(0xE0 | (cp >> 12)));
            out->push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out->push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        } else {
            out->push_back(static_cast<char>(0xF0 | (cp >> 18)));
            out->push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
            out->push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
            out->push_back(static_cast<char>(0x80 | (cp & 0x3F)));
        }
    }
    env->ReleaseStringChars(string, chars);
    return true;
}

// NewStringUTF expects modified UTF-8; go through UTF-16 to stay correct for any input.
jstring to_jstring(JNIEnv* env, const std::string& utf8) {
    std::vector<jchar> utf16;
    utf16.reserve(utf8.size());
    const auto* p = reinterpret_cast<const unsigned char*>(utf8.data());
    const auto* end = p + utf8.size();
    while (p < end) {
        uint32_t cp = 0xFFFD;
        int extra = 0;
        const unsigned char lead = *p++;
        if (lead < 0x80) {
            cp = lead;
        } else if ((lead & 0xE0) == 0xC0) {
            cp = lead & 0x1F;
            extra = 1;
        } else if ((lead & 0xF0) == 0xE0) {
            cp = lead & 0x0F;
            extra = 2;
        } else if ((lead & 0xF8) == 0xF0) {
            cp = lead & 0x07;
            extra = 3;
        }
        for (int i = 0; i < extra; ++i) {
            if (p >= end || (*p & 0xC0) != 0x80) {
                cp = 0xFFFD;
                break;
            }
            cp = (cp << 6) | (*p++ & 0x3F);
        }
        if (cp >= 0x10000 && cp <= 0x10FFFF) {
            cp -= 0x10000;
            utf16.push_back(static_cast<jchar>(0xD800 + (cp >> 10)));
            utf16.push_back(static_cast<jchar>(0xDC00 + (cp & 0x3FF)));
        } else {
            utf16.push_back(static_cast<jchar>(cp > 0xFFFF ? 0xFFFD : cp));
        }
    }
    return env->NewString(utf16.data(), static_cast<jsize>(utf16.size()));
}

void register_codecs_once() {
    static std::once_flag once;
    std::call_once(once, []() {
        SkCodecs::Register(SkPngDecoder::Decoder());
        SkCodecs::Register(SkJpegDecoder::Decoder());
        SkCodecs::Register(SkGifDecoder::Decoder());
        SkCodecs::Register(SkWebpDecoder::Decoder());
    });
}

// ---------------------------------------------------------------------------------------------
// Engine
// ---------------------------------------------------------------------------------------------

// Ref-counted so that animations keep the (possibly already released) engine record alive:
// deleting an engine before its animations is a caller error that must not crash.
struct Engine final : public SkRefCnt {
    sk_sp<GrDirectContext> fContext;  // null once deleted or abandoned
};

// ---------------------------------------------------------------------------------------------
// Resources
// ---------------------------------------------------------------------------------------------

// A live image slot: animations bind to the slot, the slot's image can be swapped at any time.
class LiveImageAsset final : public skresources::ImageAsset {
public:
    bool isMultiFrame() override { return true; }

    FrameData getFrameData(float /*t*/) override {
        std::lock_guard<std::mutex> lock(fMutex);
        return {fImage, SkSamplingOptions(SkFilterMode::kLinear), SkMatrix::I(), SizeFit::kCenter};
    }

    sk_sp<SkImage> getFrame(float /*t*/) override {
        std::lock_guard<std::mutex> lock(fMutex);
        return fImage;
    }

    void setImage(sk_sp<SkImage> image) {
        std::lock_guard<std::mutex> lock(fMutex);
        fImage = std::move(image);
    }

    bool hasImage() {
        std::lock_guard<std::mutex> lock(fMutex);
        return fImage != nullptr;
    }

private:
    std::mutex     fMutex;
    sk_sp<SkImage> fImage;
};

sk_sp<SkFontMgr> font_manager() {
    static SkFontMgr* manager = SkFontMgr_New_Custom_Empty().release();
    return sk_ref_sp(manager);
}

struct Resources final : public SkRefCnt {
    sk_sp<SkTypeface> font(const std::string& name) {
        std::lock_guard<std::mutex> lock(fMutex);
        auto it = fFonts.find(name);
        return it == fFonts.end() ? nullptr : it->second;
    }

    void setFont(const std::string& name, sk_sp<SkTypeface> typeface) {
        std::lock_guard<std::mutex> lock(fMutex);
        fFonts[name] = std::move(typeface);
    }

    // Returns the slot for |id|, creating an empty one when needed.
    sk_sp<LiveImageAsset> imageSlot(const std::string& id) {
        std::lock_guard<std::mutex> lock(fMutex);
        auto& slot = fImages[id];
        if (!slot) slot = sk_make_sp<LiveImageAsset>();
        return slot;
    }

    sk_sp<LiveImageAsset> findImageSlot(const std::string& id) {
        std::lock_guard<std::mutex> lock(fMutex);
        auto it = fImages.find(id);
        return it == fImages.end() ? nullptr : it->second;
    }

private:
    std::mutex                                             fMutex;
    std::unordered_map<std::string, sk_sp<SkTypeface>>     fFonts;
    std::unordered_map<std::string, sk_sp<LiveImageAsset>> fImages;
};

// Per-animation provider. Lookup order, images: registered image, data: URI, empty live slot.
// Fonts: registered typeface, data:font/ URI, none.
class RuntimeResourceProvider final : public skresources::ResourceProvider {
public:
    RuntimeResourceProvider(sk_sp<Resources> resources, sk_sp<LogSink> log)
            : fResources(std::move(resources))
            , fLog(std::move(log))
            , fDataUri(skresources::DataURIResourceProviderProxy::Make(
                      nullptr, skresources::ImageDecodeStrategy::kPreDecode, font_manager())) {}

    sk_sp<skresources::ImageAsset> loadImageAsset(const char path[],
                                                  const char name[],
                                                  const char id[]) const override {
        const std::string key = id ? id : "";
        if (auto slot = fResources->findImageSlot(key)) {
            if (slot->hasImage()) return slot;
        }
        if (auto embedded = fDataUri->loadImageAsset(path, name, id)) {
            return embedded;
        }
        fLog->addf("missing image: asset id '%s' is not registered and has no embedded data",
                   key.c_str());
        // Bind to an empty slot so a later nSetImage* for this id shows up without a rebuild.
        return fResources->imageSlot(key);
    }

    sk_sp<SkTypeface> loadTypeface(const char name[], const char url[]) const override {
        const std::string key = name ? name : "";
        if (auto typeface = fResources->font(key)) {
            return typeface;
        }
        if (auto embedded = fDataUri->loadTypeface(name, url)) {
            return embedded;
        }
        fLog->addf("missing font: fName '%s' is not registered and has no embedded data",
                   key.c_str());
        return nullptr;
    }

private:
    const sk_sp<Resources>                                 fResources;
    const sk_sp<LogSink>                                   fLog;
    const sk_sp<skresources::ResourceProvider>             fDataUri;
};

// ---------------------------------------------------------------------------------------------
// Editable layer handles
// ---------------------------------------------------------------------------------------------

struct LayerHandles {
    std::unique_ptr<skottie::TransformPropertyHandle> fTransform;
    std::unique_ptr<skottie::OpacityPropertyHandle>   fOpacity;
    std::unique_ptr<skottie::ColorPropertyHandle>     fColor;
    std::unique_ptr<skottie::TextPropertyHandle>      fText;
    bool                                              fDuplicateReported = false;
};

class LayerObserver final : public skottie::PropertyObserver {
public:
    explicit LayerObserver(sk_sp<LogSink> log) : fLog(std::move(log)) {}

    void onEnterNode(const char node_name[], NodeType node_type) override {
        fStack.push_back({node_type, node_name ? node_name : ""});
    }

    void onLeavingNode(const char /*node_name*/[], NodeType /*node_type*/) override {
        if (!fStack.empty()) fStack.pop_back();
    }

    // Transform and opacity count only when they belong to the layer itself, i.e. the innermost
    // open node is the layer (shape groups open their own OTHER node).
    void onTransformProperty(const char /*node_name*/[],
                             const LazyHandle<skottie::TransformPropertyHandle>& lazy) override {
        if (auto* layer = this->ownLayer()) {
            if (layer->fTransform) {
                this->reportDuplicate(layer);
            } else {
                layer->fTransform = lazy();
            }
        }
    }

    void onOpacityProperty(const char /*node_name*/[],
                           const LazyHandle<skottie::OpacityPropertyHandle>& lazy) override {
        if (auto* layer = this->ownLayer()) {
            if (!layer->fOpacity) layer->fOpacity = lazy();
        }
    }

    // First color found anywhere inside the layer's content, effects excluded.
    void onColorProperty(const char /*node_name*/[],
                         const LazyHandle<skottie::ColorPropertyHandle>& lazy) override {
        if (auto* layer = this->enclosingLayer()) {
            if (!layer->fColor) layer->fColor = lazy();
        }
    }

    void onTextProperty(const char /*node_name*/[],
                        const LazyHandle<skottie::TextPropertyHandle>& lazy) override {
        if (auto* layer = this->enclosingLayer()) {
            if (!layer->fText) layer->fText = lazy();
        }
    }

    LayerHandles* find(const std::string& name) {
        auto it = fLayers.find(name);
        return it == fLayers.end() ? nullptr : &it->second;
    }

    std::string describe() const {
        std::string out;
        for (const auto& name : fOrder) {
            const auto it = fLayers.find(name);
            if (it == fLayers.end()) continue;
            const auto& layer = it->second;
            auto line = [&](const char* prefix) {
                out.append(prefix).append(name).push_back('\n');
            };
            if (layer.fTransform) line("T:");
            if (layer.fOpacity) line("O:");
            if (layer.fColor) line("C:");
            if (layer.fText) line("X:");
        }
        return out;
    }

private:
    struct Frame {
        NodeType    fType;
        std::string fName;
    };

    LayerHandles* layerNamed(const std::string& name) {
        if (name.empty()) return nullptr;
        auto it = fLayers.find(name);
        if (it == fLayers.end()) {
            fOrder.push_back(name);
            it = fLayers.emplace(name, LayerHandles()).first;
        }
        return &it->second;
    }

    LayerHandles* ownLayer() {
        if (fStack.empty() || fStack.back().fType != NodeType::LAYER) return nullptr;
        return this->layerNamed(fStack.back().fName);
    }

    LayerHandles* enclosingLayer() {
        for (auto it = fStack.rbegin(); it != fStack.rend(); ++it) {
            if (it->fType == NodeType::EFFECT) return nullptr;
            if (it->fType == NodeType::LAYER) return this->layerNamed(it->fName);
        }
        return nullptr;
    }

    void reportDuplicate(LayerHandles* layer) {
        if (layer->fDuplicateReported) return;
        layer->fDuplicateReported = true;
        fLog->addf("duplicate layer name '%s': edits act on the first occurrence",
                   fStack.back().fName.c_str());
    }

    const sk_sp<LogSink>                          fLog;
    std::vector<Frame>                            fStack;
    std::unordered_map<std::string, LayerHandles> fLayers;
    std::vector<std::string>                      fOrder;
};

// ---------------------------------------------------------------------------------------------
// Animation
// ---------------------------------------------------------------------------------------------

struct Animation {
    sk_sp<Engine>             fEngine;
    sk_sp<Resources>          fResources;
    sk_sp<LogSink>            fLog;
    sk_sp<LayerObserver>      fObserver;
    sk_sp<skottie::Animation> fAnimation;
    sk_sp<SkSurface>          fInternalSurface;
    int                       fInternalWidth = 0;
    int                       fInternalHeight = 0;
};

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

LayerHandles* find_layer(JNIEnv* env, jlong handle, jstring layerName) {
    if (!handle) return nullptr;
    auto* animation = reinterpret_cast<Animation*>(handle);
    std::string name;
    if (!animation->fObserver || !to_utf8(env, layerName, &name)) return nullptr;
    return animation->fObserver->find(name);
}

}  // namespace

#define RT(name) Java_com_dw_skottie_gl_SkottieRuntimeNative_##name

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
    sk_sp<GrDirectContext> context = GrDirectContexts::MakeGL(std::move(interface), options);
    if (!context) {
        global_log()->add("nCreateEngine: GrDirectContext creation failed");
        return 0;
    }
    auto* engine = new Engine();
    engine->fContext = std::move(context);
    return reinterpret_cast<jlong>(engine);
}

JNIEXPORT void JNICALL RT(nDeleteEngine)(JNIEnv*, jobject, jlong handle) {
    if (!handle) return;
    auto* engine = reinterpret_cast<Engine*>(handle);
    if (engine->fContext) {
        engine->fContext->releaseResourcesAndAbandonContext();
        engine->fContext.reset();
    }
    engine->unref();
}

JNIEXPORT void JNICALL RT(nAbandonEngine)(JNIEnv*, jobject, jlong handle) {
    if (!handle) return;
    auto* engine = reinterpret_cast<Engine*>(handle);
    if (engine->fContext) {
        engine->fContext->abandonContext();
        engine->fContext.reset();
    }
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
    return reinterpret_cast<jlong>(new Resources());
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
    sk_sp<SkTypeface> typeface = font_manager()->makeFromData(std::move(data));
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

    register_codecs_once();

    auto animation = std::make_unique<Animation>();
    animation->fEngine = sk_ref_sp(engine);
    animation->fLog = sk_make_sp<LogSink>();
    animation->fObserver = sk_make_sp<LayerObserver>(animation->fLog);

    sk_sp<skresources::ResourceProvider> provider;
    if (resourcesHandle) {
        animation->fResources = sk_ref_sp(reinterpret_cast<Resources*>(resourcesHandle));
        provider = sk_make_sp<RuntimeResourceProvider>(animation->fResources, animation->fLog);
    } else {
        provider = skresources::DataURIResourceProviderProxy::Make(
                nullptr, skresources::ImageDecodeStrategy::kPreDecode, font_manager());
    }

    animation->fAnimation = skottie::Animation::Builder()
                                    .setResourceProvider(std::move(provider))
                                    .setTextShapingFactory(sk_make_sp<SkShapers::HarfbuzzFactory>())
                                    .setPropertyObserver(animation->fObserver)
                                    .setLogger(sk_make_sp<SkottieLogger>(animation->fLog))
                                    .make(static_cast<const char*>(data->data()), data->size());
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

// ---- In-place edits ------------------------------------------------------------------------

JNIEXPORT jboolean JNICALL RT(nSetLayerTransform)(JNIEnv* env, jobject, jlong handle,
                                                  jstring layerName, jfloatArray values) {
    auto* layer = find_layer(env, handle, layerName);
    if (!layer || !layer->fTransform || !values || env->GetArrayLength(values) < 7) {
        return JNI_FALSE;
    }
    jfloat v[7];
    env->GetFloatArrayRegion(values, 0, 7, v);
    auto transform = layer->fTransform->get();  // keeps skew as authored
    transform.fAnchorPoint = {v[0], v[1]};
    transform.fPosition = {v[2], v[3]};
    transform.fScale = {v[4] * 100.0f, v[5] * 100.0f};  // Skottie uses percent
    transform.fRotation = v[6];
    layer->fTransform->set(transform);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL RT(nSetLayerOpacity)(JNIEnv* env, jobject, jlong handle,
                                                jstring layerName, jfloat opacity) {
    auto* layer = find_layer(env, handle, layerName);
    if (!layer || !layer->fOpacity) return JNI_FALSE;
    layer->fOpacity->set(std::min(std::max(opacity, 0.0f), 1.0f) * 100.0f);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL RT(nSetLayerFillColor)(JNIEnv* env, jobject, jlong handle,
                                                  jstring layerName, jint argb) {
    auto* layer = find_layer(env, handle, layerName);
    if (!layer || !layer->fColor) return JNI_FALSE;
    layer->fColor->set(static_cast<SkColor>(argb));
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL RT(nSetLayerText)(JNIEnv* env, jobject, jlong handle, jstring layerName,
                                             jstring text, jfloat fontSize, jint fillArgb) {
    auto* layer = find_layer(env, handle, layerName);
    if (!layer || !layer->fText) return JNI_FALSE;
    auto value = layer->fText->get();
    std::string utf8;
    if (text && to_utf8(env, text, &utf8)) {
        value.fText.set(utf8.data(), utf8.size());
    }
    if (!std::isnan(fontSize) && fontSize > 0) {
        if (value.fTextSize > 0) {
            // Line height and ascent are authored relative to the size.
            const float ratio = fontSize / value.fTextSize;
            value.fLineHeight *= ratio;
            value.fAscent *= ratio;
        }
        value.fTextSize = fontSize;
    }
    if (fillArgb != 0) {
        value.fFillColor = static_cast<SkColor>(fillArgb);
        value.fHasFill = true;
    }
    layer->fText->set(value);
    return JNI_TRUE;
}

JNIEXPORT jstring JNICALL RT(nListEditableLayers)(JNIEnv* env, jobject, jlong handle) {
    std::string out;
    if (handle) {
        if (const auto& observer = reinterpret_cast<Animation*>(handle)->fObserver) {
            out = observer->describe();
        }
    }
    return to_jstring(env, out);
}

// ---- Text measurement ----------------------------------------------------------------------

JNIEXPORT jboolean JNICALL RT(nMeasureText)(JNIEnv* env, jobject, jlong handle, jstring fontName,
                                            jstring text, jfloat fontSize, jfloat lineHeight,
                                            jfloat boxWidth, jfloat boxHeight, jint align,
                                            jint resize, jfloatArray out) {
    std::string name, utf8;
    if (!handle || !out || env->GetArrayLength(out) < 7 || !to_utf8(env, fontName, &name) ||
        !to_utf8(env, text, &utf8)) {
        return JNI_FALSE;
    }
    const sk_sp<SkTypeface> typeface = reinterpret_cast<Resources*>(handle)->font(name);
    if (!typeface) return JNI_FALSE;

    static constexpr SkTextUtils::Align kAligns[] = {
            SkTextUtils::kLeft_Align, SkTextUtils::kRight_Align, SkTextUtils::kCenter_Align};
    static constexpr skottie::Shaper::ResizePolicy kResize[] = {
            skottie::Shaper::ResizePolicy::kNone,
            skottie::Shaper::ResizePolicy::kScaleToFit,
            skottie::Shaper::ResizePolicy::kDownscaleToFit,
    };
    // Same clamps the renderer applies (TextAdapter).
    static constexpr float kMinSize = 0.1f, kMaxSize = 1296.0f;

    const SkRect box = SkRect::MakeWH(boxWidth, boxHeight);
    const skottie::Shaper::TextDesc desc = {
            typeface,
            std::min(std::max(fontSize, kMinSize), kMaxSize),
            kMinSize,
            kMaxSize,
            lineHeight,
            /*fLineShift=*/0,
            /*fAscent=*/0,
            kAligns[std::min(std::max(align, 0), 2)],
            skottie::Shaper::VAlign::kVisualCenter,
            kResize[std::min(std::max(resize, 0), 2)],
            box.isEmpty() ? skottie::Shaper::LinebreakPolicy::kExplicit
                          : skottie::Shaper::LinebreakPolicy::kParagraph,
            skottie::Shaper::Direction::kLTR,
            skottie::Shaper::Capitalization::kNone,
            /*fMaxLines=*/0,
            /*fFlags=*/0,
            /*fLocale=*/nullptr,
            /*fFontFamily=*/nullptr,
    };
    const auto result = skottie::Shaper::Shape(SkString(utf8.data(), utf8.size()), desc, box,
                                               font_manager(),
                                               sk_make_sp<SkShapers::HarfbuzzFactory>());
    const SkRect bounds = result.computeVisualBounds();
    uint32_t lines = 0;
    for (const auto& fragment : result.fFragments) {
        lines = std::max(lines, fragment.fLineIndex + 1);
    }
    const jfloat values[7] = {
            bounds.left(),
            bounds.top(),
            bounds.right(),
            bounds.bottom(),
            result.fScale,
            static_cast<jfloat>(lines),
            static_cast<jfloat>(result.fMissingGlyphCount),
    };
    env->SetFloatArrayRegion(out, 0, 7, values);
    return JNI_TRUE;
}

// ---- Log -----------------------------------------------------------------------------------

JNIEXPORT jstring JNICALL RT(nTakeLog)(JNIEnv* env, jobject, jlong handle) {
    LogSink* sink = handle ? reinterpret_cast<Animation*>(handle)->fLog.get() : global_log();
    return to_jstring(env, sink ? sink->take() : std::string());
}

}  // extern "C"
