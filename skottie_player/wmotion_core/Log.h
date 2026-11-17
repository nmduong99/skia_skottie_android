/*
 * wmotion core: log seam shared by the Android runtime and the host render tool.
 *
 * The core reports what happened; each product decides how it is stored and shown. The Android
 * sink keeps the flat text nTakeLog returns, the host sink keeps structured entries.
 */

#ifndef WMOTION_CORE_LOG_H
#define WMOTION_CORE_LOG_H

#include "include/core/SkRefCnt.h"
#include "include/core/SkTypes.h"
#include "modules/skottie/include/Skottie.h"

namespace wmotion {

class LogSink : public SkRefCnt {
public:
    // A message from Skottie's own logger. |json| is the offending fragment, or null.
    virtual void onSkottie(skottie::Logger::Level level, const char message[], const char* json) = 0;

    // A complete message from the shared runtime code (missing resource, duplicate layer name).
    virtual void onRuntime(const char message[]) = 0;

    // Formats without a length limit, then forwards to onRuntime.
    void runtimef(const char* format, ...) SK_PRINTF_LIKE(2, 3);
};

// Forwards Skottie's logger to a sink.
class SkottieLogger final : public skottie::Logger {
public:
    explicit SkottieLogger(sk_sp<LogSink> sink) : fSink(std::move(sink)) {}

    void log(Level level, const char message[], const char* json) override {
        fSink->onSkottie(level, message ? message : "", json);
    }

private:
    const sk_sp<LogSink> fSink;
};

}  // namespace wmotion

#endif  // WMOTION_CORE_LOG_H
