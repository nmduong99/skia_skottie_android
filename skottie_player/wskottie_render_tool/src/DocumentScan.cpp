#include "skottie_player/wskottie_render_tool/src/DocumentScan.h"

#include "modules/jsonreader/SkJSONReader.h"

#include <set>
#include <string_view>

namespace wmr {

namespace {

using skjson::ArrayValue;
using skjson::NumberValue;
using skjson::ObjectValue;
using skjson::StringValue;
using skjson::Value;

std::string text_of(const Value& value) {
    const StringValue* text = value;
    return text ? std::string(text->begin(), text->size()) : std::string();
}

double number_of(const Value& value) {
    const NumberValue* number = value;
    return number ? **number : 0.0;
}

bool is_data_uri(const Value& value) {
    const StringValue* text = value;
    return text && text->str().substr(0, 5) == "data:";
}

void scan_layers(const Value& layers, DocumentScan* scan) {
    const ArrayValue* list = layers;
    if (!list) return;
    for (const Value& item : *list) {
        const ObjectValue* layer = item;
        if (!layer) continue;
        const std::string name = text_of((*layer)["nm"]);
        if (!name.empty()) scan->fLayerNames.push_back(name);

        if (number_of((*layer)["ty"]) != 5) continue;
        const ObjectValue* text = (*layer)["t"];
        const ObjectValue* document = text ? static_cast<const ObjectValue*>((*text)["d"]) : nullptr;
        const ArrayValue* keys = document ? static_cast<const ArrayValue*>((*document)["k"]) : nullptr;
        if (!keys) continue;
        std::set<std::string> seen;
        for (const Value& key : *keys) {
            const ObjectValue* keyframe = key;
            const ObjectValue* state =
                    keyframe ? static_cast<const ObjectValue*>((*keyframe)["s"]) : nullptr;
            if (!state) continue;
            const std::string font = text_of((*state)["f"]);
            if (!font.empty() && seen.insert(font).second) {
                scan->fTextLayers.push_back({name, font});
            }
        }
    }
}

}  // namespace

DocumentScan ScanDocument(const char json[], size_t size) {
    DocumentScan scan;
    const skjson::DOM dom(json, size);
    const ObjectValue* root = dom.root();
    if (!root) return scan;
    scan.fIsObject = true;

    if (const ObjectValue* fonts = (*root)["fonts"]) {
        if (const ArrayValue* list = (*fonts)["list"]) {
            for (const Value& item : *list) {
                const ObjectValue* font = item;
                if (!font) continue;
                DeclaredFont declared;
                declared.fName = text_of((*font)["fName"]);
                declared.fEmbedded = is_data_uri((*font)["fPath"]);
                if (!declared.fName.empty()) scan.fFonts.push_back(std::move(declared));
            }
        }
    }

    scan_layers((*root)["layers"], &scan);

    if (const ArrayValue* assets = (*root)["assets"]) {
        for (const Value& item : *assets) {
            const ObjectValue* asset = item;
            if (!asset) continue;
            if ((*asset)["layers"].is<ArrayValue>()) {
                scan_layers((*asset)["layers"], &scan);   // a precomposition
                continue;
            }
            DeclaredImage declared;
            declared.fAssetId = text_of((*asset)["id"]);
            declared.fWidth = number_of((*asset)["w"]);
            declared.fHeight = number_of((*asset)["h"]);
            declared.fEmbedded = is_data_uri((*asset)["p"]);
            if (!declared.fAssetId.empty()) scan.fImages.push_back(std::move(declared));
        }
    }
    return scan;
}

}  // namespace wmr
