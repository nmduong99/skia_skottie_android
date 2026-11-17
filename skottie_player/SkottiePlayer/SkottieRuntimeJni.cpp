/*
 * Skottie native runtime, contract v1: Android log text and Java string conversion.
 */

#include "skottie_player/SkottiePlayer/SkottieRuntimeInternal.h"

#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace wmotion_android {

namespace {
constexpr size_t kMaxLogBytes = 64 * 1024;
constexpr size_t kFormatBufferBytes = 512;
}  // namespace

void TextLogSink::add(const char* message) {
    if (!message) return;
    std::lock_guard<std::mutex> lock(fMutex);
    if (fText.size() >= kMaxLogBytes) return;
    fText.append(message);
    fText.push_back('\n');
}

void TextLogSink::addf(const char* format, ...) {
    char buffer[kFormatBufferBytes];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    this->add(buffer);
}

std::string TextLogSink::take() {
    std::lock_guard<std::mutex> lock(fMutex);
    std::string out;
    out.swap(fText);
    return out;
}

void TextLogSink::onSkottie(skottie::Logger::Level level, const char message[],
                            const char* /*json*/) {
    this->addf("%s: %s", level == skottie::Logger::Level::kError ? "error" : "warning",
               message ? message : "");
}

// The shared code formats without a limit; keep the length nTakeLog has always produced.
void TextLogSink::onRuntime(const char message[]) {
    this->addf("%s", message ? message : "");
}

TextLogSink* global_log() {
    static TextLogSink* sink = new TextLogSink();
    return sink;
}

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

}  // namespace wmotion_android
