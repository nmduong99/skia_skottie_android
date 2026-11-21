// Optional per-animation state shared by Android and the host runtime-hook test.
#ifndef WMOTION_CORE_RUNTIME_HOOKS_H
#define WMOTION_CORE_RUNTIME_HOOKS_H

#include "modules/skottie/include/Skottie.h"
#include "skottie_player/wmotion_core/Resources.h"

#include <optional>

namespace wmotion {

struct TextSlotEdit {
    std::optional<std::string> text;
    std::optional<std::string> fontName;
    std::optional<float> size;
    std::optional<SkRect> box;
    int horizontalAlign = -1;
    int verticalAlign = -1;
};

class RuntimeHooks final : public skottie::MarkerObserver {
public:
    void onMarker(const char name[], float start, float end) override;
    void attach(const skottie::Animation& animation, sk_sp<skottie::SlotManager> slots);

    std::string listSlots() const;
    std::string listMarkers() const;
    bool setText(const SkString& id, const TextSlotEdit&, Resources*);
    bool setColor(const SkString& id, SkColor);
    bool setScalar(const SkString& id, float);
    bool setVec2(const SkString& id, float x, float y);
    bool setImage(const SkString& id, const std::string& assetId, Resources*);

private:
    struct Marker {
        std::string name;
        double start;
        double end;
    };
    std::vector<Marker> fMarkers;
    sk_sp<skottie::SlotManager> fSlots;
    double fDuration = 0;
    double fInPointSeconds = 0;
};

}  // namespace wmotion
#endif
