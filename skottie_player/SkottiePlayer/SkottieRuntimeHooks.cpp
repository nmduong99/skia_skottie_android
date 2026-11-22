// Additive JNI for composition markers and author-defined slot IDs.
#include "skottie_player/SkottiePlayer/SkottieRuntimeInternal.h"

#include <cmath>

using namespace wmotion_android;

namespace {
std::optional<SkString> slotId(JNIEnv* env, jstring string) {
    std::string utf8;
    if (!to_utf8(env, string, &utf8))
        return std::nullopt;
    return SkString(utf8.data(), utf8.size());
}
}  // namespace

extern "C" {

JNIEXPORT jstring JNICALL RT(nListSlots)(JNIEnv* env, jobject, jlong handle) {
    auto* a = reinterpret_cast<Animation*>(handle);
    return to_jstring(env, a ? a->fHooks->listSlots() : "[]");
}

JNIEXPORT jstring JNICALL RT(nListMarkers)(JNIEnv* env, jobject, jlong handle) {
    auto* a = reinterpret_cast<Animation*>(handle);
    return to_jstring(env, a ? a->fHooks->listMarkers() : "[]");
}

JNIEXPORT jboolean JNICALL
RT(nSetSlotColor)(JNIEnv* env, jobject, jlong handle, jstring sid, jint argb) {
    auto* a = reinterpret_cast<Animation*>(handle);
    auto id = slotId(env, sid);
    return a && id && a->fHooks->setColor(*id, static_cast<SkColor>(argb));
}

JNIEXPORT jboolean JNICALL
RT(nSetSlotScalar)(JNIEnv* env, jobject, jlong handle, jstring sid, jfloat value) {
    auto* a = reinterpret_cast<Animation*>(handle);
    auto id = slotId(env, sid);
    return a && id && a->fHooks->setScalar(*id, value);
}

JNIEXPORT jboolean JNICALL
RT(nSetSlotVec2)(JNIEnv* env, jobject, jlong handle, jstring sid, jfloat x, jfloat y) {
    auto* a = reinterpret_cast<Animation*>(handle);
    auto id = slotId(env, sid);
    return a && id && a->fHooks->setVec2(*id, x, y);
}

JNIEXPORT jboolean JNICALL
RT(nSetSlotImage)(JNIEnv* env, jobject, jlong handle, jstring sid, jstring assetId) {
    auto* a = reinterpret_cast<Animation*>(handle);
    auto id = slotId(env, sid);
    std::string asset;
    return a && id && to_utf8(env, assetId, &asset) &&
           a->fHooks->setImage(*id, asset, a->fResources.get());
}

JNIEXPORT jboolean JNICALL RT(nSetSlotText)(JNIEnv* env,
                                            jobject,
                                            jlong handle,
                                            jstring sid,
                                            jstring text,
                                            jstring fontName,
                                            jfloat fontSize,
                                            jfloatArray box,
                                            jint horizontalAlign,
                                            jint verticalAlign) {
    auto* a = reinterpret_cast<Animation*>(handle);
    auto id = slotId(env, sid);
    if (!a || !id)
        return JNI_FALSE;
    wmotion::TextSlotEdit edit;
    if (text && !to_utf8(env, text, &edit.text.emplace()))
        return JNI_FALSE;
    if (fontName && !to_utf8(env, fontName, &edit.fontName.emplace()))
        return JNI_FALSE;
    if (!std::isnan(fontSize))
        edit.size = fontSize;
    if (box) {
        if (env->GetArrayLength(box) != 4)
            return JNI_FALSE;
        jfloat xywh[4];
        env->GetFloatArrayRegion(box, 0, 4, xywh);
        if (env->ExceptionCheck() || xywh[2] < 0 || xywh[3] < 0)
            return JNI_FALSE;
        edit.box = SkRect::MakeXYWH(xywh[0], xywh[1], xywh[2], xywh[3]);
    }
    edit.horizontalAlign = horizontalAlign;
    edit.verticalAlign = verticalAlign;
    return a->fHooks->setText(*id, edit, a->fResources.get());
}

JNIEXPORT jboolean JNICALL
RT(nSetSlotTextValue)(JNIEnv* env, jobject, jlong handle, jstring sid, jstring patch) {
    auto* a = reinterpret_cast<Animation*>(handle);
    auto id = slotId(env, sid);
    std::string bytes, error;
    if (!a || !id || !to_utf8(env, patch, &bytes))
        return JNI_FALSE;
    auto value = json11::Json::parse(bytes, error, json11::UNIQUE_KEYS);
    return error.empty() && a->fHooks->setValue("text", *id, value, a->fResources.get());
}

JNIEXPORT jstring JNICALL
RT(nGetSlotValue)(JNIEnv* env, jobject, jlong handle, jstring type, jstring sid) {
    auto* a = reinterpret_cast<Animation*>(handle);
    auto id = slotId(env, sid);
    std::string kind;
    if (!a || !id || !to_utf8(env, type, &kind))
        return nullptr;
    auto value = a->fHooks->getValue(kind, *id, a->fResources.get());
    return value ? to_jstring(env, value->dump()) : nullptr;
}

}  // extern "C"
