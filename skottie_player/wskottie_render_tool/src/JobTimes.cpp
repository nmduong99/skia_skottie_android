#include "skottie_player/wskottie_render_tool/src/JobTimes.h"

#include "modules/jsonreader/SkJSONReader.h"
#include "skottie_player/wskottie_render_tool/src/Job.h"

#include <algorithm>
#include <charconv>
#include <cstdlib>
#include <string_view>

namespace wmr {
namespace {

using Text = std::string_view;

// Locate tokens only. skjson owns syntax and schema diagnostics.
Text next_token(Text* input) {
    constexpr Text whitespace = " \t\r\n";
    constexpr Text punctuation = "{}[]:,";
    const size_t start = input->find_first_not_of(whitespace);
    if (start == Text::npos) return {};
    input->remove_prefix(start);
    size_t size = 1;
    if (input->front() == '"') {
        while (size < input->size()) {
            char c = (*input)[size++];
            if (c == '"') break;
            if (c == '\\' && size < input->size()) ++size;
        }
    } else if (punctuation.find(input->front()) == Text::npos) {
        size = input->find_first_of(" \t\r\n{}[]:,\"");
        if (size == Text::npos) size = input->size();
    }
    const Text token = input->substr(0, size);
    input->remove_prefix(size);
    return token;
}

bool key_matches(Text token, Text name) {
    if (token.size() < 2 || token.front() != '"') return false;
    if (token.find('\\') == Text::npos) return token.substr(1, token.size() - 2) == name;
    // Use skjson's own unescaping for spellings such as "fr\u0061mes".
    const std::string wrapped = "[" + std::string(token) + "]";
    const skjson::DOM dom(wrapped.data(), wrapped.size());
    const skjson::ArrayValue* array = dom.root();
    if (!array || array->size() != 1) return false;
    const skjson::StringValue* key = (*array)[0];
    return key && key->str() == name;
}

Text member(Text input, Text name) {
    if (next_token(&input) != "{") return {};
    while (!input.empty()) {
        const Text key = next_token(&input);
        if (next_token(&input) != ":") return {};
        if (key_matches(key, name)) return input;
        // Skip one sibling value including any nested objects and arrays.
        size_t depth = 0;
        do {
            const Text token = next_token(&input);
            if (token.empty()) return {};
            if (token == "{" || token == "[") ++depth;
            if (token == "}" || token == "]") {
                if (depth == 0) return {};
                --depth;
            }
        } while (depth);
        if (next_token(&input) != ",") break;
    }
    return {};
}

}  // namespace

void ExtractJobTimes(std::string* text, std::vector<double>* times) {
    Text input = member(member(*text, "frames"), "times");
    if (next_token(&input) != "[") return;
    for (;;) {
        const Text token = next_token(&input);
        if (token.empty() || token == "]") break;
        double value;
        const char* end = token.data() + token.size();
        auto parsed = std::from_chars(token.data(), end, value);
        if (parsed.ptr != end || parsed.ec == std::errc::invalid_argument) break;
        if (parsed.ec == std::errc::result_out_of_range) {
            // The CLI uses the C numeric locale. strtod distinguishes signed zero
            // on underflow from infinity on overflow, which schema validation rejects.
            value = std::strtod(token.data(), nullptr);
        }
        if (times->size() < kMaxFrames) times->push_back(value);
        // Some finite binary64 exponents would make skjson reject the whole job.
        // Keep the token's numeric type and delimiters, including on range errors.
        char* first = text->data() + (token.data() - text->data());
        *first = '0';
        std::fill(first + 1, first + token.size(), ' ');
        if (next_token(&input) != ",") break;
    }
}

}  // namespace wmr
