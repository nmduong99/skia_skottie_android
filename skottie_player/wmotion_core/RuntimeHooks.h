// Optional per-animation state shared by Android and the host runtime-hook test.
#ifndef WMOTION_CORE_RUNTIME_HOOKS_H
#define WMOTION_CORE_RUNTIME_HOOKS_H

#include "modules/skottie/include/Skottie.h"
#include "skottie_player/wmotion_core/Resources.h"

#include <optional>
#include "skottie_player/SkottiePlayer/json11.hpp"
#include "skottie_player/wmotion_core/Decorations.h"

namespace wmotion {

struct TextSlotEdit {
    std::optional<std::string> text;
    std::optional<std::string> fontName;
    std::optional<float> size;
    std::optional<SkRect> box;
    int horizontalAlign = -1;
    int verticalAlign = -1;
};

void ResizeText(skottie::TextPropertyValue&, float size);

class RuntimeHooks final : public skottie::MarkerObserver {
public:
    void configureHighlight(const char* bytes,
                            size_t size,
                            sk_sp<LayerObserver> observer,
                            sk_sp<LogSink> log) {
        fIsolation = std::make_shared<HighlightIsolation>(
                bytes, size, std::move(observer), std::move(log));
    }
    void setProvider(sk_sp<RuntimeResourceProvider> p) { fProvider = std::move(p); }
    void onMarker(const char name[], float start, float end) override;
    void attach(const skottie::Animation& animation, sk_sp<skottie::SlotManager> slots);

    bool setValue(const std::string& type, const SkString& id, const json11::Json&, Resources*);
    std::optional<json11::Json> getValue(const std::string& type,
                                         const SkString& id,
                                         Resources*) const;
    void setTime(double seconds) { fClock->seconds = seconds; }

    std::string listSlots() const;
    std::string listMarkers() const;
    bool setText(const SkString& id, const TextSlotEdit&, Resources*);
    bool setColor(const SkString& id, SkColor);
    bool setScalar(const SkString& id, float);
    bool setVec2(const SkString& id, float x, float y);
    bool setImage(const SkString& id, const std::string& assetId, Resources*);

private:
    bool patchText(const SkString&, const json11::Json&, Resources*);
    std::shared_ptr<HighlightIsolation> fIsolation;
    sk_sp<RuntimeResourceProvider> fProvider;
    sk_sp<DecorationClock> fClock = sk_make_sp<DecorationClock>();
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
