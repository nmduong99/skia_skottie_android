#include "skottie_player/wmotion_core/HighlightIsolation.h"
#include "modules/jsonreader/SkJSONReader.h"

namespace wmotion {
namespace {
using namespace skjson;
std::string string(const Value& value) {
    const StringValue* s = value;
    return s ? std::string(s->str()) : "";
}

using Counts = std::unordered_map<std::string, size_t>;
void countBindings(const Value& value, Counts& slots, Counts& names) {
    // Walk explicitly: author data can contain deeply nested arrays and objects.
    std::vector<const Value*> pending{&value};
    while (!pending.empty()) {
        const Value& v = *pending.back();
        pending.pop_back();
        if (const ObjectValue* object = v) {
            for (const auto& m : *object) {
                if (m.fKey.str() == "sid")
                    ++slots[string(m.fValue)];
                if (m.fKey.str() == "nm")
                    ++names[string(m.fValue)];
                pending.push_back(&m.fValue);
            }
        } else if (const ArrayValue* array = v) {
            for (const auto& child : *array) pending.push_back(&child);
        }
    }
}
}  // namespace

HighlightIsolation::HighlightIsolation(const char* bytes,
                                       size_t size,
                                       sk_sp<LayerObserver> observer,
                                       sk_sp<LogSink> log)
        : fObserver(std::move(observer)), fLog(std::move(log)) {
    skjson::DOM doc(bytes, size);
    const skjson::ArrayValue* layers = doc.root()["layers"];
    if (!layers || !fObserver)
        return;
    Counts slots, names;
    countBindings(doc.root(), slots, names);
    for (const auto& layer : *layers) {
        const auto name = string(layer["nm"]);
        const auto id = string(layer["t"]["d"]["sid"]);
        const skjson::NumberValue* type = layer["ty"];
        if (!type || **type != 5 || name.empty() || id.empty() || slots[id] != 1 ||
            names[name] != 1)
            continue;
        // A plain text layer passes its own opacity through its transform to GlyphDecoratorNode.
        // Effects, masks and styles can consume that opacity at an intermediate node instead.
        bool plain = true;
        for (const char* key : {"ef", "sy", "masksProperties", "tt", "td", "w", "h"}) {
            if (!layer[key].is<skjson::NullValue>())
                plain = false;
        }
        if (plain)
            fLayers.emplace(id, name);
    }
}

bool HighlightIsolation::isolated(const std::string& slot,
                                  const skottie::GlyphDecorator* decorator) const {
    auto it = fLayers.find(slot);
    if (it == fLayers.end())
        return false;
    const auto* layer = fObserver->find(it->second);
    if (!layer || !layer->fOpacity || !layer->fText || layer->fDuplicateReported)
        return false;
    const float opacity = layer->fOpacity->get();  // live percentage after seek or an editor change
    return opacity > 0 && opacity <= 99 && layer->fText->get().fDecorator.get() == decorator;
}

void HighlightIsolation::skipped(const std::string& slot) const {
    fLog->runtimef("highlight skipped: text slot '%s' has no verified isolated layer",
                   slot.c_str());
}
}  // namespace wmotion
