#include "skottie_player/wmotion_core/Log.h"

#include <cstdarg>
#include <cstdio>
#include <string>

namespace wmotion {

void LogSink::runtimef(const char* format, ...) {
    va_list args;
    va_start(args, format);
    va_list copy;
    va_copy(copy, args);
    const int length = vsnprintf(nullptr, 0, format, copy);
    va_end(copy);
    std::string text;
    if (length > 0) {
        text.resize(static_cast<size_t>(length) + 1);
        vsnprintf(&text[0], text.size(), format, args);
        text.resize(static_cast<size_t>(length));
    }
    va_end(args);
    this->onRuntime(text.c_str());
}

}  // namespace wmotion
