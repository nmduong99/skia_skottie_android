/*
 * wmotion core: text measurement with the shaper Skottie uses when it draws a text layer.
 */

#ifndef WMOTION_CORE_TEXT_MEASURE_H
#define WMOTION_CORE_TEXT_MEASURE_H

#include "include/core/SkRefCnt.h"
#include "include/core/SkTypeface.h"

#include <string>
#include "include/core/SkFontMgr.h"

namespace wmotion {

// Lottie writes a paragraph break as "\r", and that is the only character Skottie breaks a line
// on: a "\n" would be drawn as a missing glyph. Returns |text| with "\r\n" and "\n" turned
// into "\r". Apply it to any text that comes from a caller rather than from a document.
std::string NormalizeLineBreaks(const std::string& text);

struct TextMeasureRequest {
    std::string fText;         // UTF-8; line breaks are normalized by MeasureText
    float       fFontSize = 0;
    float       fLineHeight = 0;
    float fAscent = 0;
    sk_sp<SkFontMgr> fFallback;
    float       fBoxWidth = 0;
    float       fBoxHeight = 0;
    int         fAlign = 0;    // 0 start, 1 end, 2 center; clamped
    int         fResize = 0;   // 0 none, 1 scale to fit, 2 downscale to fit; clamped
};

// Visual bounds are relative to the box's top-left corner.
struct TextMeasureResult {
    float fLeft = 0;
    float fTop = 0;
    float fRight = 0;
    float fBottom = 0;
    float fScale = 1;
    float fLineCount = 0;
    float fMissingGlyphs = 0;
};

// |typeface| must not be null.
TextMeasureResult MeasureText(const sk_sp<SkTypeface>& typeface, const TextMeasureRequest& request);

}  // namespace wmotion

#endif  // WMOTION_CORE_TEXT_MEASURE_H
