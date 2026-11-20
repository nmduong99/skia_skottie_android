#include "skottie_player/wskottie_render_tool/src/Json.h"

#include <cmath>
#include <cstdio>
#include <limits>

namespace wmr {

std::string FormatNumber(double value, int decimals) {
    if (!std::isfinite(value)) return "null";
    char buffer[std::numeric_limits<double>::max_exponent10 + 48];
    snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
    std::string text(buffer);
    const size_t dot = text.find('.');
    if (dot == std::string::npos) {
        text.append(".0");
    } else {
        size_t last = text.size();
        while (last > dot + 2 && text[last - 1] == '0') --last;
        text.resize(last);
    }
    if (text == "-0.0") text = "0.0";
    return text;
}

void JsonWriter::newline() {
    fOut.push_back('\n');
    fOut.append(fScopes.size() * 2, ' ');
}

void JsonWriter::beforeValue() {
    if (fAfterKey) {
        fAfterKey = false;
        return;
    }
    if (fScopes.empty()) return;
    Scope& scope = fScopes.back();
    if (scope.fCount++ > 0) fOut.push_back(',');
    if (scope.fCompact) {
        if (scope.fCount > 1) fOut.push_back(' ');
    } else {
        this->newline();
    }
}

void JsonWriter::open(char bracket, bool array, bool compact) {
    this->beforeValue();
    const bool inherited = !fScopes.empty() && fScopes.back().fCompact;
    fOut.push_back(bracket);
    fScopes.push_back({array, compact || inherited, 0});
}

void JsonWriter::close(char bracket) {
    const Scope scope = fScopes.back();
    fScopes.pop_back();
    if (scope.fCount > 0 && !scope.fCompact) this->newline();
    fOut.push_back(bracket);
}

void JsonWriter::beginObject(bool compact) { this->open('{', false, compact); }
void JsonWriter::endObject() { this->close('}'); }
void JsonWriter::beginArray(bool compact) { this->open('[', true, compact); }
void JsonWriter::endArray() { this->close(']'); }

void JsonWriter::key(std::string_view name) {
    this->beforeValue();
    this->quote(name);
    fOut.append(": ");
    fAfterKey = true;
}

void JsonWriter::string(std::string_view value) {
    this->beforeValue();
    this->quote(value);
}

void JsonWriter::quote(std::string_view value) {
    static const char kHex[] = "0123456789abcdef";
    fOut.push_back('"');
    for (const char ch : value) {
        const auto c = static_cast<unsigned char>(ch);
        switch (c) {
            case '"':  fOut.append("\\\""); break;
            case '\\': fOut.append("\\\\"); break;
            case '\n': fOut.append("\\n"); break;
            case '\r': fOut.append("\\r"); break;
            case '\t': fOut.append("\\t"); break;
            default:
                if (c < 0x20) {
                    fOut.append("\\u00");
                    fOut.push_back(kHex[c >> 4]);
                    fOut.push_back(kHex[c & 0xF]);
                } else {
                    fOut.push_back(ch);
                }
        }
    }
    fOut.push_back('"');
}

void JsonWriter::number(double value, int decimals) {
    this->beforeValue();
    fOut.append(FormatNumber(value, decimals));
}

void JsonWriter::integer(long long value) {
    this->beforeValue();
    fOut.append(std::to_string(value));
}

void JsonWriter::boolean(bool value) {
    this->beforeValue();
    fOut.append(value ? "true" : "false");
}

void JsonWriter::null() {
    this->beforeValue();
    fOut.append("null");
}

std::string JsonWriter::take() {
    std::string out;
    out.swap(fOut);
    out.push_back('\n');
    fScopes.clear();
    fAfterKey = false;
    return out;
}

}  // namespace wmr
