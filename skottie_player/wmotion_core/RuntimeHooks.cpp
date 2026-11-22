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
    if (edit.horizontalAlign < -1 || edit.verticalAlign < -1)
        return false;
    json11::Json::object patch;
    if (edit.text)
        patch["text"] = *edit.text;
    if (edit.fontName)
        patch["fontName"] = *edit.fontName;
    if (edit.size)
        patch["fontSize"] = *edit.size;
    if (edit.box)
        patch["box"] = json11::Json::array{
                edit.box->x(), edit.box->y(), edit.box->width(), edit.box->height()};
    if (edit.horizontalAlign >= 0)
        patch["horizontalAlign"] = edit.horizontalAlign;
    if (edit.verticalAlign >= 0)
        patch["verticalAlign"] = edit.verticalAlign;
    return patchText(id, patch, resources);
}

}  // namespace wmotion
