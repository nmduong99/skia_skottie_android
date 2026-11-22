#include "skottie_player/wmotion_core/RuntimeHooks.h"
#include "skottie_player/wmotion_core/TextMeasure.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace wmotion {
using json11::Json;
using Text = skottie::TextPropertyValue;
namespace {

bool finite(const Json& value) {
    return value.is_number() && std::isfinite(value.number_value()) &&
           std::abs(value.number_value()) <= std::numeric_limits<float>::max();
}

bool integer(const Json& value, int max) {
    const double n = value.number_value();
    return finite(value) && n >= 0 && n <= max && std::floor(n) == n;
}

bool tuple(const Json& value, size_t size) {
    const auto& array = value.array_items();
    return array.size() == size && std::all_of(array.begin(), array.end(), finite);
}

struct ScalarField {
    const char* name;
    float Text::*member;
};
constexpr ScalarField scalars[] = {{"minFontSize", &Text::fMinTextSize},
                                   {"maxFontSize", &Text::fMaxTextSize},
                                   {"lineHeight", &Text::fLineHeight},
                                   {"lineShift", &Text::fLineShift},
                                   {"ascent", &Text::fAscent},
                                   {"tracking", &Text::fTextTracking},
                                   {"strokeWidth", &Text::fStrokeWidth}};
constexpr SkTextUtils::Align aligns[] = {
        SkTextUtils::kLeft_Align, SkTextUtils::kRight_Align, SkTextUtils::kCenter_Align};

template <class Visitor> void visitEnums(Text& text, Visitor visit) {
    visit("verticalAlign", text.fVAlign, 7);
    visit("resizePolicy", text.fResize, 2);
    visit("lineBreakPolicy", text.fLineBreak, 1);
    visit("direction", text.fDirection, 1);
    visit("capitalization", text.fCapitalization, 1);
    visit("strokeJoin", text.fStrokeJoin, 2);
    visit("paintOrder", text.fPaintOrder, 1);
}

std::string str(const SkString& s) { return {s.c_str(), s.size()}; }

Json describe(Text text, Resources* resources) {
    auto font = resources ? resources->fontName(text.fTypeface.get()) : std::nullopt;
    const auto& box = text.fBox;
    Json::object out{
            {"text", str(text.fText)},
            {"fontName", font ? Json(*font) : Json()},
            {"fontSize", text.fTextSize},
            {"fontFamily", str(text.fFontFamily)},
            {"locale", str(text.fLocale)},
            {"maxLines", static_cast<double>(text.fMaxLines)},
            {"fillColor", WriteArgb(text.fFillColor)},
            {"hasFill", text.fHasFill},
            {"strokeColor", WriteArgb(text.fStrokeColor)},
            {"hasStroke", text.fHasStroke},
            {"box", Json::array{box.x(), box.y(), box.width(), box.height()}},
            {"horizontalAlign",
             static_cast<int>(std::find(std::begin(aligns), std::end(aligns), text.fHAlign) -
                              std::begin(aligns))},
            {"decorator",
             text.fDecorator ? static_cast<Decoration*>(text.fDecorator.get())->spec() : Json()}};
    for (const auto& field : scalars) out[field.name] = text.*field.member;
    visitEnums(text,
               [&](const char* name, auto field, int) { out[name] = static_cast<int>(field); });
    return out;
}
}  // namespace

void ResizeText(Text& value, float size) {
    if (size == value.fTextSize)
        return;
    if (value.fTextSize > 0) {
        const double ratio = static_cast<double>(size) / value.fTextSize;
        value.fLineHeight *= ratio;
        value.fAscent *= ratio;
    }
    value.fTextSize = size;
}

bool RuntimeHooks::patchText(const SkString& id, const Json& patch, Resources* resources) {
    auto previous = fSlots->getTextSlot(id);
    if (!previous || !patch.is_object())
        return false;
    auto text = *previous;
    bool valid = true;
    size_t consumed = 0;
    auto read = [&](const char* key, auto action) {
        auto it = patch.object_items().find(key);
        if (it != patch.object_items().end()) {
            ++consumed;
            valid &= action(it->second);
        }
    };
    read("fontSize", [&](const Json& v) {
        if (!finite(v) || static_cast<float>(v.number_value()) <= 0)
            return false;
        ResizeText(text, v.number_value());
        return true;
    });
    read("fontName", [&](const Json& v) {
        if (v.is_null())
            return !resources || !resources->fontName(text.fTypeface.get());
        if (!v.is_string() || !resources)
            return false;
        auto font = resources->font(v.string_value());
        if (!font)
            return false;
        if (font != text.fTypeface)
            text.fAscent = 0;
        text.fTypeface = std::move(font);
        return true;
    });
    read("ascentPercent", [&](const Json& v) {
        if (!finite(v) || v.number_value() < 0 || patch.object_items().count("ascent"))
            return false;
        text.fAscent = static_cast<float>(v.number_value()) * -0.01f * text.fTextSize;
        return true;
    });
    for (const auto& field : scalars) {
        read(field.name, [&](const Json& v) {
            if (!finite(v))
                return false;
            text.*field.member = v.number_value();
            return true;
        });
    }
    visitEnums(text, [&](const char* name, auto& field, int max) {
        read(name, [&](const Json& v) {
            if (!integer(v, max))
                return false;
            field = static_cast<std::decay_t<decltype(field)>>(v.int_value());
            return true;
        });
    });
    read("horizontalAlign", [&](const Json& v) {
        if (!integer(v, 2))
            return false;
        text.fHAlign = aligns[v.int_value()];
        return true;
    });
    read("maxLines", [&](const Json& v) {
        if (!integer(v, std::numeric_limits<int>::max()))
            return false;
        text.fMaxLines = v.int_value();
        return true;
    });
    read("box", [&](const Json& v) {
        if (!tuple(v, 4))
            return false;
        text.fBox = SkRect::MakeXYWH(
                v[0].number_value(), v[1].number_value(), v[2].number_value(), v[3].number_value());
        return v[2].number_value() >= 0 && v[3].number_value() >= 0 && text.fBox.isFinite() &&
               std::isfinite(text.fBox.width()) && std::isfinite(text.fBox.height());
    });
    auto string = [&](const char* key, SkString& field, bool normalize) {
        read(key, [&](const Json& v) {
            if (!v.is_string())
                return false;
            auto s = normalize ? NormalizeLineBreaks(v.string_value()) : v.string_value();
            field.set(s.data(), s.size());
            return true;
        });
    };
    string("text", text.fText, true);
    string("fontFamily", text.fFontFamily, false);
    string("locale", text.fLocale, false);
    read("fillColor", [&](const Json& v) { return ReadArgb(v, &text.fFillColor); });
    read("strokeColor", [&](const Json& v) { return ReadArgb(v, &text.fStrokeColor); });
    read("hasFill", [&](const Json& v) {
        text.fHasFill = v.bool_value();
        return v.is_bool();
    });
    read("hasStroke", [&](const Json& v) {
        text.fHasStroke = v.bool_value();
        return v.is_bool();
    });
    read("decorator", [&](const Json& v) {
        text.fDecorator = v.is_null() ? nullptr : Decoration::Make(v, fClock, fIsolation, str(id));
        return v.is_null() || text.fDecorator;
    });
    if (!valid || consumed != patch.object_items().size() || !std::isfinite(text.fAscent) ||
        !std::isfinite(text.fLineHeight) || text.fMinTextSize < 0 ||
        text.fMaxTextSize < text.fMinTextSize || text.fStrokeWidth < 0)
        return false;
    // onSync returns before clearing old glyphs when both paints are disabled.
    if (!text.fHasFill && !text.fHasStroke && (previous->fHasFill || previous->fHasStroke)) {
        auto clear = *previous;
        clear.fText.reset();
        fSlots->setTextSlot(id, clear);
    }
    // m160's equality test omits the two auto-size limits. Force a reshape on a limit-only edit.
    if (text == *previous && (text.fMinTextSize != previous->fMinTextSize ||
                              text.fMaxTextSize != previous->fMaxTextSize)) {
        auto temporary = text;
        temporary.fText = text.fText.isEmpty() ? SkString(" ") : SkString();
        fSlots->setTextSlot(id, temporary);
    }
    return fSlots->setTextSlot(id, text);
}

bool RuntimeHooks::setValue(const std::string& type,
                            const SkString& id,
                            const Json& value,
                            Resources* resources) {
    if (type == "text")
        return patchText(id, value, resources);
    if (type == "image")
        return value.is_string() && setImage(id, value.string_value(), resources);
    if (type == "scalar")
        return finite(value) && setScalar(id, value.number_value());
    if (type == "vec2")
        return tuple(value, 2) && setVec2(id, value[0].number_value(), value[1].number_value());
    SkColor color;
    return type == "color" && ReadArgb(value, &color) && setColor(id, color);
}

std::optional<Json> RuntimeHooks::getValue(const std::string& type,
                                           const SkString& id,
                                           Resources* resources) const {
    if (type == "text") {
        if (auto text = fSlots->getTextSlot(id))
            return describe(*text, resources);
    } else if (type == "color") {
        if (auto color = fSlots->getColorSlot(id))
            return WriteArgb(*color);
    } else if (type == "scalar") {
        if (auto scalar = fSlots->getScalarSlot(id))
            return *scalar;
    } else if (type == "vec2") {
        if (auto vec = fSlots->getVec2Slot(id))
            return Json::array{vec->x, vec->y};
    } else if (type == "image") {
        auto asset = fSlots->getImageSlot(id);
        if (asset) {
            if (resources) {
                if (auto name = resources->imageName(asset.get()))
                    return *name;
            }
            if (fProvider) {
                if (auto name = fProvider->embeddedImageName(asset.get()))
                    return *name;
            }
            return Json();
        }
        for (const auto& known : fSlots->getSlotInfo().fImageSlotIDs)
            if (known == id)
                return Json();
    }
    return std::nullopt;
}

}  // namespace wmotion
