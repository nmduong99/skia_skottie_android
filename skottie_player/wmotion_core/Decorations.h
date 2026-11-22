#pragma once
#include "skottie_player/SkottiePlayer/json11.hpp"
#include "skottie_player/wmotion_core/HighlightIsolation.h"

namespace wmotion {
struct DecorationClock final : SkRefCnt {
    double seconds = 0;
};

// An animation owns the clock. Decorators may outlive the hooks via Skottie's text value.
class Decoration final : public skottie::GlyphDecorator {
public:
    static sk_sp<Decoration> Make(const json11::Json&,
                                  sk_sp<DecorationClock>,
                                  std::weak_ptr<HighlightIsolation>,
                                  std::string slot);
    void onDecorate(SkCanvas*, const TextInfo&) override;
    const json11::Json& spec() const { return fSpec; }

private:
    Decoration(json11::Json spec, sk_sp<DecorationClock> clock)
            : fSpec(std::move(spec)), fClock(std::move(clock)) {}
    enum class Kind { Underline, Progress, Word, Line };
    Kind fKind = Kind::Underline;
    SkColor fColor = SK_ColorBLACK;
    float fThickness = 0, fOffset = 0, fPadding = 0, fRadius = 0;
    double fStart = 0, fEnd = 1;
    std::weak_ptr<HighlightIsolation> fIsolation;
    std::string fSlot;
    bool fLoggedSkip = false;
    const json11::Json fSpec;
    const sk_sp<DecorationClock> fClock;
};
bool ReadArgb(const json11::Json&, SkColor*);
std::string WriteArgb(SkColor);
}  // namespace wmotion
