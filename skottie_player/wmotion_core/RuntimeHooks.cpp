#include "skottie_player/wmotion_core/RuntimeHooks.h"

#include "include/core/SkData.h"
#include "include/core/SkStream.h"
#include "skottie_player/wmotion_core/TextMeasure.h"
#include "src/utils/SkJSONWriter.h"

#include <algorithm>
#include <cmath>
#include <string_view>

namespace wmotion {
namespace {

std::string finishArray(SkJSONWriter& writer, SkDynamicMemoryWStream& stream) {
    writer.endArray();
    writer.flush();
    auto data = stream.detachAsData();
    return std::string(static_cast<const char*>(data->data()), data->size());
}

}  // namespace

void RuntimeHooks::onMarker(const char name[], float start, float end) {
    // A zero-length composition produces non-finite normalized times in m160.
    if (std::isfinite(start) && std::isfinite(end)) {
        fMarkers.push_back({name, start, end});
    }
}

void RuntimeHooks::attach(const skottie::Animation& animation, sk_sp<skottie::SlotManager> slots) {
    fDuration = animation.duration();
    fInPointSeconds = animation.inPoint() / animation.fps();
    fSlots = std::move(slots);
}

std::string RuntimeHooks::listMarkers() const {
    SkDynamicMemoryWStream stream;
    SkJSONWriter writer(&stream, {});
    writer.beginArray();
    for (const auto& m : fMarkers) {
        writer.beginObject();
        writer.appendString("name", m.name.data(), m.name.size());
        writer.appendDoubleDigits("startSeconds", m.start * fDuration - fInPointSeconds, 17);
        writer.appendDoubleDigits("durationSeconds", (m.end - m.start) * fDuration, 17);
        writer.endObject();
    }
    return finishArray(writer, stream);
}

std::string RuntimeHooks::listSlots() const {
    auto info = fSlots->getSlotInfo();
    SkDynamicMemoryWStream stream;
    SkJSONWriter writer(&stream, {});
    writer.beginArray();
    auto append = [&](const char* type, auto& ids) {
        if (ids.size() > 1) {
            std::sort(ids.begin(), ids.end(), [](const SkString& a, const SkString& b) {
                return std::string_view(a.c_str(), a.size()) <
                       std::string_view(b.c_str(), b.size());
            });
        }
        for (const auto& id : ids) {
            writer.beginObject();
            writer.appendCString("type", type);
            writer.appendString("id", id);
            writer.endObject();
        }
    };
    append("color", info.fColorSlotIDs);
    append("image", info.fImageSlotIDs);
    append("scalar", info.fScalarSlotIDs);
    append("text", info.fTextSlotIDs);
    append("vec2", info.fVec2SlotIDs);
    return finishArray(writer, stream);
}

bool RuntimeHooks::setColor(const SkString& id, SkColor color) {
    return fSlots->setColorSlot(id, color);
}

bool RuntimeHooks::setScalar(const SkString& id, float scalar) {
    return std::isfinite(scalar) && fSlots->setScalarSlot(id, scalar);
}

bool RuntimeHooks::setVec2(const SkString& id, float x, float y) {
    return std::isfinite(x) && std::isfinite(y) && fSlots->setVec2Slot(id, {x, y});
}

bool RuntimeHooks::setImage(const SkString& id, const std::string& assetId, Resources* resources) {
    auto image = resources ? resources->findImageSlot(assetId) : nullptr;
    return image && image->hasImage() && fSlots->setImageSlot(id, image);
}

bool RuntimeHooks::setText(const SkString& id, const TextSlotEdit& edit, Resources* resources) {
    using VAlign = skottie::Shaper::VAlign;
    constexpr SkTextUtils::Align aligns[] = {
            SkTextUtils::kLeft_Align, SkTextUtils::kRight_Align, SkTextUtils::kCenter_Align};
    auto value = fSlots->getTextSlot(id);
    if (!value || edit.horizontalAlign < -1 || edit.horizontalAlign > 2 ||
        edit.verticalAlign < -1 || edit.verticalAlign > static_cast<int>(VAlign::kVisualBottom)) {
        return false;
    }
    if (edit.size) {
        if (!std::isfinite(*edit.size) || *edit.size <= 0)
            return false;
        value->fTextSize = *edit.size;
    }
    if (edit.box) {
        if (!edit.box->isFinite() || !edit.box->isSorted() || !std::isfinite(edit.box->width()) ||
            !std::isfinite(edit.box->height()))
            return false;
        value->fBox = *edit.box;
    }
    if (edit.fontName) {
        value->fTypeface = resources ? resources->font(*edit.fontName) : nullptr;
        if (!value->fTypeface)
            return false;
    }
    if (edit.text) {
        auto text = NormalizeLineBreaks(*edit.text);
        value->fText.set(text.data(), text.size());
    }
    if (edit.horizontalAlign >= 0)
        value->fHAlign = aligns[edit.horizontalAlign];
    if (edit.verticalAlign >= 0)
        value->fVAlign = static_cast<VAlign>(edit.verticalAlign);
    return fSlots->setTextSlot(id, *value);
}

}  // namespace wmotion
