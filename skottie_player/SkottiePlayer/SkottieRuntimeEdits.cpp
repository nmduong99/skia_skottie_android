/*
 * Skottie native runtime, contract v1: in-place layer edits, text measurement and log access.
 */

#include "include/core/SkColor.h"
#include "skottie_player/SkottiePlayer/SkottieRuntimeInternal.h"
#include "skottie_player/wmotion_core/TextMeasure.h"

#include <algorithm>
#include <cmath>

using namespace wmotion_android;

namespace {

wmotion::LayerHandles* find_layer(JNIEnv* env, jlong handle, jstring layerName) {
    if (!handle) return nullptr;
    auto* animation = reinterpret_cast<Animation*>(handle);
    std::string name;
    if (!animation->fObserver || !to_utf8(env, layerName, &name)) return nullptr;
    return animation->fObserver->find(name);
}

}  // namespace

extern "C" {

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

JNIEXPORT jboolean JNICALL RT(nSetLayerSkew)(
        JNIEnv* env, jobject, jlong handle, jstring layerName, jfloat degrees, jfloat axisDegrees) {
    auto* layer = find_layer(env, handle, layerName);
    if (!layer || !layer->fTransform || !std::isfinite(degrees) || !std::isfinite(axisDegrees))
        return JNI_FALSE;
    auto transform = layer->fTransform->get();
    transform.fSkew = degrees;
    transform.fSkewAxis = axisDegrees;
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
        // Text from an Android text field carries "\n"; Skottie only breaks lines on "\r".
        utf8 = wmotion::NormalizeLineBreaks(utf8);
        value.fText.set(utf8.data(), utf8.size());
    }
    if (!std::isnan(fontSize) && fontSize > 0) {
        wmotion::ResizeText(value, fontSize);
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
static jboolean measure(JNIEnv* env,
                        jlong handle,
                        jstring fontName,
                        jstring text,
                        jfloat fontSize,
                        jfloat lineHeight,
                        jfloat boxWidth,
                        jfloat boxHeight,
                        jint align,
                        jint resize,
                        jfloat ascent,
                        jfloatArray out) {
    std::string name;
    wmotion::TextMeasureRequest request;
    if (!handle || !out || env->GetArrayLength(out) < 7 || !to_utf8(env, fontName, &name) ||
        !to_utf8(env, text, &request.fText)) {
        return JNI_FALSE;
    }
    const sk_sp<SkTypeface> typeface = reinterpret_cast<wmotion::Resources*>(handle)->font(name);
    if (!typeface) return JNI_FALSE;

    request.fAscent = ascent;
    request.fFallback = reinterpret_cast<wmotion::Resources*>(handle)->fallback;
    request.fFontSize = fontSize;
    request.fLineHeight = lineHeight;
    request.fBoxWidth = boxWidth;
    request.fBoxHeight = boxHeight;
    request.fAlign = align;
    request.fResize = resize;
    const wmotion::TextMeasureResult result = wmotion::MeasureText(typeface, request);
    const jfloat values[7] = {
            result.fLeft,  result.fTop,       result.fRight,         result.fBottom,
            result.fScale, result.fLineCount, result.fMissingGlyphs,
    };
    env->SetFloatArrayRegion(out, 0, 7, values);
    return JNI_TRUE;
}

JNIEXPORT jboolean JNICALL RT(nMeasureText)(JNIEnv* env,
                                            jobject,
                                            jlong handle,
                                            jstring fontName,
                                            jstring text,
                                            jfloat fontSize,
                                            jfloat lineHeight,
                                            jfloat boxWidth,
                                            jfloat boxHeight,
                                            jint align,
                                            jint resize,
                                            jfloatArray out) {
    return measure(env,
                   handle,
                   fontName,
                   text,
                   fontSize,
                   lineHeight,
                   boxWidth,
                   boxHeight,
                   align,
                   resize,
                   0,
                   out);
}

JNIEXPORT jboolean JNICALL RT(nMeasureTextWithAscent)(JNIEnv* env,
                                                      jobject,
                                                      jlong handle,
                                                      jstring fontName,
                                                      jstring text,
                                                      jfloat fontSize,
                                                      jfloat lineHeight,
                                                      jfloat boxWidth,
                                                      jfloat boxHeight,
                                                      jint align,
                                                      jint resize,
                                                      jfloat ascent,
                                                      jfloatArray out) {
    if (!std::isfinite(ascent))
        return JNI_FALSE;
    return measure(env,
                   handle,
                   fontName,
                   text,
                   fontSize,
                   lineHeight,
                   boxWidth,
                   boxHeight,
                   align,
                   resize,
                   ascent,
                   out);
}

// ---- Log -----------------------------------------------------------------------------------

JNIEXPORT jstring JNICALL RT(nTakeLog)(JNIEnv* env, jobject, jlong handle) {
    TextLogSink* sink = handle ? reinterpret_cast<Animation*>(handle)->fLog.get() : global_log();
    return to_jstring(env, sink ? sink->take() : std::string());
}

}  // extern "C"
