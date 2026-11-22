#include "skottie_player/wskottie_render_tool/src/Job.h"

#include "modules/jsonreader/SkJSONReader.h"
#include "skottie_player/wskottie_render_tool/src/Files.h"
#include "skottie_player/wskottie_render_tool/src/JobTimes.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <set>
#include <string_view>

namespace wmr {

namespace {

using skjson::ArrayValue;
using skjson::BoolValue;
using skjson::NumberValue;
using skjson::ObjectValue;
using skjson::StringValue;
using skjson::Value;

// Reads the members of one JSON object and reports the first problem found.
class Reader {
public:
    Reader(const ObjectValue& object, std::string where, std::string* error)
            : fObject(object), fWhere(std::move(where)), fError(error) {}

    bool ok() const { return fError->empty(); }

    // Every member must be one of |allowed| and appear once.
    bool checkKeys(std::initializer_list<std::string_view> allowed) {
        std::set<std::string_view> seen;
        for (const auto& member : fObject) {
            const std::string_view key = member.fKey.str();
            bool known = false;
            for (const auto name : allowed) known = known || name == key;
            if (!known) return this->fail("unknown field '" + std::string(key) + "'");
            if (!seen.insert(key).second) {
                return this->fail("field '" + std::string(key) + "' appears twice");
            }
        }
        return true;
    }

    const Value& get(const char* key) const { return fObject[key]; }
    bool string(const char* key, bool required, std::string* out) {
        const Value& value = fObject[key];
        if (this->absent(key)) return required ? this->fail(missing(key)) : true;
        const StringValue* text = value;
        if (!text) return this->fail(wrong(key, "a string"));
        out->assign(text->begin(), text->size());
        return true;
    }

    bool number(const char* key, bool required, double* out) {
        const Value& value = fObject[key];
        if (this->absent(key)) return required ? this->fail(missing(key)) : true;
        const NumberValue* number = value;
        if (!number || !std::isfinite(**number)) return this->fail(wrong(key, "a finite number"));
        *out = **number;
        return true;
    }

    bool integer(const char* key, bool required, int* out) {
        double value = *out;
        if (!this->number(key, required, &value)) return false;
        if (this->absent(key)) return true;
        if (value != std::floor(value) || std::fabs(value) > 1e9) {
            return this->fail(wrong(key, "a whole number"));
        }
        *out = static_cast<int>(value);
        return true;
    }

    bool boolean(const char* key, bool required, bool* out) {
        const Value& value = fObject[key];
        if (this->absent(key)) return required ? this->fail(missing(key)) : true;
        const BoolValue* flag = value;
        if (!flag) return this->fail(wrong(key, "true or false"));
        *out = **flag;
        return true;
    }

    // Member is not written at all (an explicit null counts as written).
    bool absent(const char* key) const {
        for (const auto& member : fObject) {
            if (member.fKey.str() == key) return false;
        }
        return true;
    }

    bool fail(const std::string& message) {
        if (fError->empty()) *fError = fWhere + ": " + message;
        return false;
    }

    const std::string& where() const { return fWhere; }

private:
    static std::string missing(const char* key) {
        return "field '" + std::string(key) + "' is required";
    }
    static std::string wrong(const char* key, const char* expected) {
        return "field '" + std::string(key) + "' must be " + expected;
    }

    const ObjectValue& fObject;
    const std::string  fWhere;
    std::string* const fError;
};

struct LoadedJob {
    std::string                  fText;
    std::unique_ptr<skjson::DOM> fDom;
    std::string                  fDirectory;
};

bool load_json(const std::string& jobPath, LoadedJob* loaded, std::string* error,
               std::vector<double>* times = nullptr) {
    if (!ReadFile(jobPath, &loaded->fText)) {
        *error = "job file '" + jobPath + "' cannot be read";
        return false;
    }
    if (times) ExtractJobTimes(&loaded->fText, times);
    loaded->fDom = std::make_unique<skjson::DOM>(loaded->fText.data(), loaded->fText.size());
    if (!loaded->fDom->root().is<ObjectValue>()) {
        *error = "job file '" + jobPath + "' is not a JSON object";
        return false;
    }
    loaded->fDirectory = DirectoryOf(jobPath);
    return true;
}

bool check_contract(Reader& reader) {
    int contract = 0;
    if (!reader.integer("contract", true, &contract)) return false;
    if (contract != kContractVersion) return reader.fail("field 'contract' must be 1");
    return true;
}

bool parse_fonts(Reader& job, const std::string& directory, std::vector<FontEntry>* fonts,
                 std::string* error) {
    if (job.absent("fonts")) return true;
    const ArrayValue* list = job.get("fonts");
    if (!list) return job.fail("field 'fonts' must be an array");
    std::set<std::string> names;
    for (const Value& item : *list) {
        const ObjectValue* object = item;
        if (!object) return job.fail("every entry of 'fonts' must be an object");
        Reader reader(*object, "job.fonts[" + std::to_string(fonts->size()) + "]", error);
        FontEntry entry;
        if (!reader.checkKeys({"name", "file", "fallback"}) ||
            !reader.boolean("fallback", false, &entry.fFallback) ||
            !reader.string("name", true, &entry.fName) ||
            !reader.string("file", true, &entry.fFile)) {
            return false;
        }
        if (entry.fName.empty() || entry.fFile.empty()) {
            return reader.fail("'name' and 'file' must not be empty");
        }
        if (!names.insert(entry.fName).second) {
            return reader.fail("font name '" + entry.fName + "' is registered twice");
        }
        entry.fPath = ResolvePath(directory, entry.fFile);
        fonts->push_back(std::move(entry));
    }
    return true;
}

bool parse_images(Reader& job, const std::string& directory, std::vector<ImageEntry>* images,
                  std::string* error) {
    if (job.absent("images")) return true;
    const ArrayValue* list = job.get("images");
    if (!list) return job.fail("field 'images' must be an array");
    std::set<std::string> ids;
    for (const Value& item : *list) {
        const ObjectValue* object = item;
        if (!object) return job.fail("every entry of 'images' must be an object");
        Reader reader(*object, "job.images[" + std::to_string(images->size()) + "]", error);
        ImageEntry entry;
        if (!reader.checkKeys({"assetId", "file"}) ||
            !reader.string("assetId", true, &entry.fAssetId) ||
            !reader.string("file", true, &entry.fFile)) {
            return false;
        }
        if (entry.fAssetId.empty() || entry.fFile.empty()) {
            return reader.fail("'assetId' and 'file' must not be empty");
        }
        if (!ids.insert(entry.fAssetId).second) {
            return reader.fail("asset id '" + entry.fAssetId + "' is registered twice");
        }
        entry.fPath = ResolvePath(directory, entry.fFile);
        images->push_back(std::move(entry));
    }
    return true;
}

bool parse_background(Reader& job, RenderJob* out) {
    if (job.absent("background")) return true;
    std::string text;
    if (!job.string("background", true, &text)) return false;
    if (text.size() != 9 || text[0] != '#') {
        return job.fail("field 'background' must have the form #AARRGGBB");
    }
    uint32_t value = 0;
    for (size_t i = 1; i < text.size(); ++i) {
        const char c = text[i];
        uint32_t digit;
        if (c >= '0' && c <= '9') digit = static_cast<uint32_t>(c - '0');
        else if (c >= 'a' && c <= 'f') digit = static_cast<uint32_t>(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') digit = static_cast<uint32_t>(c - 'A' + 10);
        else return job.fail("field 'background' must have the form #AARRGGBB");
        value = (value << 4) | digit;
    }
    out->fBackground = static_cast<SkColor>(value);
    static const char kHex[] = "0123456789ABCDEF";
    out->fBackgroundText = "#";
    for (int shift = 28; shift >= 0; shift -= 4) {
        out->fBackgroundText.push_back(kHex[(value >> shift) & 0xF]);
    }
    return true;
}

bool parse_frames(Reader& job, RenderJob* out, std::string* error) {
    const ObjectValue* object = job.get("frames");
    if (!object) return job.fail("field 'frames' is required and must be an object");
    Reader reader(*object, "job.frames", error);
    if (!reader.checkKeys({"times", "count", "all"})) return false;
    const int forms = (reader.absent("times") ? 0 : 1) + (reader.absent("count") ? 0 : 1) +
                      (reader.absent("all") ? 0 : 1);
    if (forms != 1) return reader.fail("exactly one of 'times', 'count' and 'all' is required");

    if (!reader.absent("times")) {
        const ArrayValue* list = reader.get("times");
        if (!list) return reader.fail("field 'times' must be an array of numbers");
        if (list->size() > static_cast<size_t>(kMaxFrames)) {
            return reader.fail("more than 20000 frames requested");
        }
        if (list->size() != out->fTimes.size() ||
            !std::all_of(out->fTimes.begin(), out->fTimes.end(),
                         [](double time) { return std::isfinite(time); })) {
            return reader.fail("field 'times' must be an array of finite numbers");
        }
        out->fSelection = FrameSelection::kTimes;
    } else if (!reader.absent("count")) {
        if (!reader.integer("count", true, &out->fCount)) return false;
        if (out->fCount < 2) return reader.fail("field 'count' must be at least 2");
        if (out->fCount > kMaxFrames) return reader.fail("more than 20000 frames requested");
        out->fSelection = FrameSelection::kCount;
    } else {
        bool all = false;
        if (!reader.boolean("all", true, &all)) return false;
        if (!all) return reader.fail("field 'all' must be true");
        out->fSelection = FrameSelection::kAll;
    }
    return true;
}

bool parse_outputs(Reader& job, RenderJob* out, std::string* error) {
    if (job.absent("outputs")) return true;
    const ObjectValue* object = job.get("outputs");
    if (!object) return job.fail("field 'outputs' must be an object");
    Reader reader(*object, "job.outputs", error);
    if (!reader.checkKeys({"frames", "sheet", "layers"}) ||
        !reader.boolean("frames", false, &out->fWriteFrames) ||
        !reader.boolean("layers", false, &out->fListLayers)) {
        return false;
    }
    if (reader.absent("sheet") || reader.get("sheet").is<skjson::NullValue>()) return true;
    const ObjectValue* sheetObject = reader.get("sheet");
    if (!sheetObject) return reader.fail("field 'sheet' must be an object or null");
    Reader sheet(*sheetObject, "job.outputs.sheet", error);
    if (!sheet.checkKeys({"columns", "maxEdge", "labels"}) ||
        !sheet.integer("columns", false, &out->fSheet.fColumns) ||
        !sheet.integer("maxEdge", false, &out->fSheet.fMaxEdge) ||
        !sheet.boolean("labels", false, &out->fSheet.fLabels)) {
        return false;
    }
    if (out->fSheet.fColumns < 1 || out->fSheet.fColumns > 64) {
        return sheet.fail("field 'columns' must be between 1 and 64");
    }
    if (out->fSheet.fMaxEdge < 64 || out->fSheet.fMaxEdge > 16384) {
        return sheet.fail("field 'maxEdge' must be between 64 and 16384");
    }
    out->fWriteSheet = true;
    return true;
}

}  // namespace

bool LoadRenderJob(const std::string& jobPath, RenderJob* job, std::string* error) {
    error->clear();
    LoadedJob loaded;
    if (!load_json(jobPath, &loaded, error, &job->fTimes)) return false;
    Reader reader(loaded.fDom->root().as<ObjectValue>(), "job", error);
    if (!reader.checkKeys({"contract",
                           "document",
                           "fonts",
                           "images",
                           "frames",
                           "scale",
                           "background",
                           "outputs",
                           "slots"}) ||
        !check_contract(reader) || !reader.string("document", true, &job->fDocumentFile)) {
        return false;
    }
    if (!reader.absent("slots")) {
        // Keep exact JSON numbers and strings in the same representation JNI receives.
        std::string parseError;
        auto parsed = json11::Json::parse(loaded.fText, parseError, json11::UNIQUE_KEYS);
        if (!parseError.empty())
            return reader.fail(parseError);
        if (!parsed["slots"].is_array())
            return reader.fail("slots must be an array");
        job->fSlots = parsed["slots"].array_items();
        for (const auto& slot : job->fSlots) {
            if (slot.object_items().size() != 3 || !slot["type"].is_string() ||
                !slot["id"].is_string() || !slot.object_items().count("value"))
                return reader.fail("each slot needs type, id and value");
        }
    }
    if (job->fDocumentFile.empty()) return reader.fail("field 'document' must not be empty");
    job->fDocumentPath = ResolvePath(loaded.fDirectory, job->fDocumentFile);

    if (!parse_fonts(reader, loaded.fDirectory, &job->fFonts, error) ||
        !parse_images(reader, loaded.fDirectory, &job->fImages, error) ||
        !parse_frames(reader, job, error) ||
        !reader.number("scale", false, &job->fScale) ||
        !parse_background(reader, job) ||
        !parse_outputs(reader, job, error)) {
        return false;
    }
    if (!(job->fScale > 0.0) || job->fScale > 1.0) {
        return reader.fail("field 'scale' must be greater than 0 and at most 1");
    }
    return true;
}

bool LoadMeasureJob(const std::string& jobPath, MeasureJob* job, std::string* error) {
    error->clear();
    LoadedJob loaded;
    if (!load_json(jobPath, &loaded, error)) return false;
    Reader reader(loaded.fDom->root().as<ObjectValue>(), "job", error);
    if (!reader.checkKeys({"contract", "fonts", "items"}) || !check_contract(reader) ||
        !parse_fonts(reader, loaded.fDirectory, &job->fFonts, error)) {
        return false;
    }
    const ArrayValue* items = reader.get("items");
    if (!items) return reader.fail("field 'items' is required and must be an array");
    std::set<std::string> ids;
    for (const Value& value : *items) {
        const ObjectValue* object = value;
        if (!object) return reader.fail("every entry of 'items' must be an object");
        Reader item(*object, "job.items[" + std::to_string(job->fItems.size()) + "]", error);
        MeasureItem out;
        double ascent = 0, fontSize = 0, lineHeight = 0, boxWidth = 0, boxHeight = 0;
        if (!item.checkKeys({"id",
                             "fontName",
                             "text",
                             "fontSize",
                             "lineHeight",
                             "boxWidth",
                             "boxHeight",
                             "align",
                             "resize",
                             "ascent"}) ||
            !item.string("id", true, &out.fId) || !item.string("fontName", true, &out.fFontName) ||
            !item.string("text", true, &out.fText) || !item.number("ascent", false, &ascent) ||
            !item.number("fontSize", true, &fontSize) ||
            !item.number("lineHeight", true, &lineHeight) ||
            !item.number("boxWidth", true, &boxWidth) ||
            !item.number("boxHeight", true, &boxHeight) ||
            !item.integer("align", false, &out.fAlign) ||
            !item.integer("resize", false, &out.fResize)) {
            return false;
        }
        if (out.fAlign < 0 || out.fAlign > 2) return item.fail("field 'align' must be 0, 1 or 2");
        if (out.fResize != 0 && out.fResize != 2) return item.fail("field 'resize' must be 0 or 2");
        if (fontSize <= 0) return item.fail("field 'fontSize' must be positive");
        if (boxWidth < 0 || boxHeight < 0) return item.fail("box size must not be negative");
        if (!ids.insert(out.fId).second) return item.fail("id '" + out.fId + "' appears twice");
        out.fAscent = static_cast<float>(ascent);
        out.fFontSize = static_cast<float>(fontSize);
        out.fLineHeight = static_cast<float>(lineHeight);
        out.fBoxWidth = static_cast<float>(boxWidth);
        out.fBoxHeight = static_cast<float>(boxHeight);
        job->fItems.push_back(std::move(out));
    }
    return true;
}

}  // namespace wmr
