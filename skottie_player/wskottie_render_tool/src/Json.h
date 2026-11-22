/*
 * wmotion-render: deterministic JSON output. Numbers are always formatted the same way, so two
 * runs compare equal as text.
 */

#ifndef WMOTION_RENDER_JSON_H
#define WMOTION_RENDER_JSON_H

#include <string>
#include <string_view>
#include <vector>

namespace wmr {

// Fixed notation with up to |decimals| digits, trailing zeros removed, one decimal kept: 30.0.
std::string FormatNumber(double value, int decimals);

class JsonWriter {
public:
    // A compact container is written on one line; containers inside it are compact as well.
    void beginObject(bool compact = false);
    void endObject();
    void beginArray(bool compact = false);
    void endArray();

    void key(std::string_view name);

    void string(std::string_view value);
    void number(double value, int decimals = 4);
    void integer(long long value);
    void boolean(bool value);
    void null();
    void encodedValue(std::string_view json) {
        beforeValue();
        fOut.append(json);
    }

    // Convenience for "name": value members.
    void member(std::string_view name, std::string_view value) { key(name); string(value); }
    void member(std::string_view name, const char* value) { key(name); string(value); }
    void memberNumber(std::string_view name, double value, int decimals = 4) {
        key(name);
        number(value, decimals);
    }
    void memberInteger(std::string_view name, long long value) { key(name); integer(value); }
    void memberBoolean(std::string_view name, bool value) { key(name); boolean(value); }
    void memberNull(std::string_view name) { key(name); null(); }

    // The document followed by a newline.
    std::string take();

private:
    struct Scope {
        bool fArray;
        bool fCompact;
        int  fCount;
    };

    void beforeValue();
    void open(char bracket, bool array, bool compact);
    void close(char bracket);
    void newline();
    void quote(std::string_view value);

    std::string        fOut;
    std::vector<Scope> fScopes;
    bool               fAfterKey = false;
};

}  // namespace wmr

#endif  // WMOTION_RENDER_JSON_H
