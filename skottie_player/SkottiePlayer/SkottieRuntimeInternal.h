/*
 * Skottie native runtime, contract v1: declarations shared by the runtime's translation units.
 * Android-only. The JNI-free semantics live in skottie_player/wmotion_core.
 */

#ifndef SKOTTIE_RUNTIME_INTERNAL_H
#define SKOTTIE_RUNTIME_INTERNAL_H

#include "include/core/SkRefCnt.h"
#include "include/core/SkSurface.h"
#include "include/gpu/ganesh/GrDirectContext.h"
#include "include/gpu/ganesh/gl/GrGLInterface.h"
#include "include/core/SkTypes.h"
#include "modules/skottie/include/Skottie.h"
#include "skottie_player/wmotion_core/LayerObserver.h"
#include "skottie_player/wmotion_core/Log.h"
#include "skottie_player/wmotion_core/Resources.h"
#include "skottie_player/wmotion_core/RuntimeHooks.h"

#include <jni.h>

#include <mutex>
#include <string>

#define RT(name) Java_com_dw_skottie_gl_SkottieRuntimeNative_##name

namespace wmotion_android {

// The flat text nTakeLog returns: one line per message, formatted lines cut at 511 bytes,
// nothing added once 64 KB are held.
class TextLogSink final : public wmotion::LogSink {
public:
    void add(const char* message);
    void addf(const char* format, ...) SK_PRINTF_LIKE(2, 3);
    std::string take();

    void onSkottie(skottie::Logger::Level level, const char message[], const char* json) override;
    void onRuntime(const char message[]) override;

private:
    std::mutex  fMutex;
    std::string fText;
};

// Messages that cannot be attributed to an animation handle (nTakeLog(0)).
TextLogSink* global_log();

// Converts a Java string to real UTF-8 (GetStringUTFChars yields modified UTF-8, which breaks
// characters outside the BMP).
bool to_utf8(JNIEnv* env, jstring string, std::string* out);

// NewStringUTF expects modified UTF-8; go through UTF-16 to stay correct for any input.
jstring to_jstring(JNIEnv* env, const std::string& utf8);

// Ref-counted so that animations keep the (possibly already released) engine record alive:
// deleting an engine before its animations is a caller error that must not crash.
struct Engine final : public SkRefCnt {
    sk_sp<GrDirectContext>     fContext;    // null once deleted or abandoned
    sk_sp<const GrGLInterface> fInterface;  // the GL entry points fContext uses; null with it
    int                        fMaxVertexAttribs = 0;
};

struct Animation {
    sk_sp<Engine>                 fEngine;
    sk_sp<wmotion::Resources>     fResources;
    sk_sp<TextLogSink>            fLog;
    sk_sp<wmotion::LayerObserver> fObserver;
    sk_sp<skottie::Animation>     fAnimation;
    sk_sp<wmotion::RuntimeHooks>  fHooks;
    sk_sp<SkSurface>              fInternalSurface;
    int                           fInternalWidth = 0;
    int                           fInternalHeight = 0;
};

}  // namespace wmotion_android

#endif  // SKOTTIE_RUNTIME_INTERNAL_H
