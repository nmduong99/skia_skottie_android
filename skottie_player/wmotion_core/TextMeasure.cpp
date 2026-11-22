#include "skottie_player/wmotion_core/TextMeasure.h"

#include "include/core/SkRect.h"
#include "include/core/SkString.h"
#include "modules/skottie/include/TextShaper.h"
#include "modules/skshaper/utils/FactoryHelpers.h"
#include "skottie_player/wmotion_core/Resources.h"

#include <algorithm>
#include <cstdint>

namespace wmotion {

std::string NormalizeLineBreaks(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            out.push_back('\r');
            if (i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else if (text[i] == '\n') {
            out.push_back('\r');
        } else {
            out.push_back(text[i]);
        }
    }
    return out;
}

TextMeasureResult MeasureText(const sk_sp<SkTypeface>& typeface,
                              const TextMeasureRequest& request) {
    static constexpr SkTextUtils::Align kAligns[] = {
            SkTextUtils::kLeft_Align, SkTextUtils::kRight_Align, SkTextUtils::kCenter_Align};
    static constexpr skottie::Shaper::ResizePolicy kResize[] = {
            skottie::Shaper::ResizePolicy::kNone,
            skottie::Shaper::ResizePolicy::kScaleToFit,
            skottie::Shaper::ResizePolicy::kDownscaleToFit,
    };
    // Same clamps the renderer applies (TextAdapter).
    static constexpr float kMinSize = 0.1f, kMaxSize = 1296.0f;

    const SkRect box = SkRect::MakeWH(request.fBoxWidth, request.fBoxHeight);
    const skottie::Shaper::TextDesc desc = {
            typeface,
            std::min(std::max(request.fFontSize, kMinSize), kMaxSize),
            kMinSize,
            kMaxSize,
            request.fLineHeight,
            /*fLineShift=*/0,
            request.fAscent,
            kAligns[std::min(std::max(request.fAlign, 0), 2)],
            skottie::Shaper::VAlign::kVisualCenter,
            kResize[std::min(std::max(request.fResize, 0), 2)],
            box.isEmpty() ? skottie::Shaper::LinebreakPolicy::kExplicit
                          : skottie::Shaper::LinebreakPolicy::kParagraph,
            skottie::Shaper::Direction::kLTR,
            skottie::Shaper::Capitalization::kNone,
            /*fMaxLines=*/0,
            // Line indices exist only when glyphs are fragmented; the bounds are the same.
            /*fFlags=*/skottie::Shaper::Flags::kFragmentGlyphs,
            /*fLocale=*/nullptr,
            /*fFontFamily=*/nullptr,
    };
    const std::string text = NormalizeLineBreaks(request.fText);
    const auto result =
            skottie::Shaper::Shape(SkString(text.data(), text.size()),
                                   desc,
                                   box,
                                   request.fFallback ? request.fFallback : FontManager(),
                                   sk_make_sp<SkShapers::HarfbuzzFactory>());
    const SkRect bounds = result.computeVisualBounds();
    uint32_t lines = 0;
    for (const auto& fragment : result.fFragments) {
        lines = std::max(lines, fragment.fLineIndex + 1);
    }
    TextMeasureResult out;
    out.fLeft = bounds.left();
    out.fTop = bounds.top();
    out.fRight = bounds.right();
    out.fBottom = bounds.bottom();
    out.fScale = result.fScale;
    out.fLineCount = static_cast<float>(lines);
    out.fMissingGlyphs = static_cast<float>(result.fMissingGlyphCount);
    return out;
}

}  // namespace wmotion
