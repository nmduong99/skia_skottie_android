#include "skottie_player/wmotion_core/Decorations.h"
#include "include/core/SkCanvas.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace wmotion {
using json11::Json;

bool ReadArgb(const Json& json, SkColor* color) {
    const auto& text = json.string_value();
    if (text.size() != 9 || text[0] != '#')
        return false;
    SkColor value = 0;
    for (size_t i = 1; i < text.size(); ++i) {
        const char c = text[i];
        int digit;
        if (c >= '0' && c <= '9')
            digit = c - '0';
        else if (c >= 'A' && c <= 'F')
            digit = c - 'A' + 10;
        else if (c >= 'a' && c <= 'f')
            digit = c - 'a' + 10;
        else
            return false;
        value = value * 16 + digit;
    }
    *color = value;
    return true;
}

std::string WriteArgb(SkColor color) {
    char text[10];
    snprintf(text, sizeof(text), "#%08X", static_cast<unsigned>(color));
    return text;
}

sk_sp<Decoration> Decoration::Make(const Json& spec,
                                   sk_sp<DecorationClock> clock,
                                   std::weak_ptr<HighlightIsolation> isolation,
                                   std::string slot) {
    auto d = sk_sp<Decoration>(new Decoration(spec, std::move(clock)));
    const auto& name = spec["name"].string_value();
    if (name == "wordHighlight")
        d->fKind = Kind::Word;
    else if (name == "lineHighlight")
        d->fKind = Kind::Line;
    else if (name == "progressUnderline")
        d->fKind = Kind::Progress;
    else if (name != "underline")
        return nullptr;
    if (!ReadArgb(spec["color"], &d->fColor))
        return nullptr;
    const bool highlight = d->fKind == Kind::Word || d->fKind == Kind::Line;
    for (const auto& [key, value] : spec.object_items()) {
        if (key == "name" || key == "color")
            continue;
        const double n = value.number_value();
        if (!value.is_number() || std::abs(n) > std::numeric_limits<float>::max() ||
            !std::isfinite(n))
            return nullptr;
        if (highlight && key == "padding" && n >= 0)
            d->fPadding = n;
        else if (highlight && key == "radius" && n >= 0)
            d->fRadius = n;
        else if (!highlight && key == "offset")
            d->fOffset = n;
        else if (!highlight && key == "thickness" && n > 0)
            d->fThickness = n;
        else if (d->fKind == Kind::Progress && key == "startSeconds")
            d->fStart = n;
        else if (d->fKind == Kind::Progress && key == "endSeconds")
            d->fEnd = n;
        else
            return nullptr;
    }
    if (!highlight && d->fThickness <= 0)
        return nullptr;
    if (d->fKind == Kind::Progress && (!spec["startSeconds"].is_number() ||
                                       !spec["endSeconds"].is_number() || d->fEnd <= d->fStart))
        return nullptr;
    d->fIsolation = std::move(isolation);
    d->fSlot = std::move(slot);
    return d;
}

void Decoration::onDecorate(SkCanvas* canvas, const TextInfo& info) {
    SkPaint paint;
    paint.setAntiAlias(true);
    paint.setColor(fColor);
    if (fKind == Kind::Word || fKind == Kind::Line) {
        auto guard = fIsolation.lock();
        if (!guard || !guard->isolated(fSlot, this)) {
            if (guard && !fLoggedSkip)
                guard->skipped(fSlot);
            fLoggedSkip = true;
            return;
        }
        fLoggedSkip = false;
        paint.setBlendMode(SkBlendMode::kDstOver);
        const float padding = fPadding * info.fScale, radius = fRadius * info.fScale;
        SkRect bounds = SkRect::MakeEmpty();
        auto flush = [&] {
            if (!bounds.isEmpty()) {
                bounds.outset(padding, padding);
                canvas->drawRoundRect(bounds, radius, radius, paint);
                bounds.setEmpty();
            }
        };
        float baseline = 0;
        for (const auto& glyph : info.fGlyphs) {
            const float y = glyph.fMatrix.mapOrigin().y();
            if (std::abs(y - baseline) > 0.5f || (fKind == Kind::Word && glyph.fBounds.isEmpty()))
                flush();
            baseline = y;
            bounds.join(glyph.fMatrix.mapRect(glyph.fBounds));
        }
        flush();
        return;
    }
    struct Line {
        float baseline, left, right;
    };
    std::vector<Line> lines;
    for (const auto& glyph : info.fGlyphs) {
        const auto origin = glyph.fMatrix.mapOrigin();
        const auto end = glyph.fMatrix.mapPoint({glyph.fAdvance, 0});
        const float left = std::min(origin.x(), end.x());
        const float right = std::max(origin.x(), end.x());
        if (lines.empty() || std::abs(lines.back().baseline - origin.y()) > 0.5f) {
            lines.push_back({origin.y(), left, right});
        } else {
            lines.back().left = std::min(lines.back().left, left);
            lines.back().right = std::max(lines.back().right, right);
        }
    }
    float fraction = 1;
    if (fKind == Kind::Progress) {
        fraction = std::clamp((fClock->seconds - fStart) / (fEnd - fStart), 0., 1.);
    }
    float remaining = 0;
    for (const auto& line : lines) remaining += (line.right - line.left) * fraction;
    const float thickness = fThickness * info.fScale;
    const float offset = fOffset * info.fScale;
    for (const auto& line : lines) {
        const float width = std::min(remaining, line.right - line.left);
        if (width <= 0)
            continue;
        canvas->drawRect(SkRect::MakeXYWH(line.left, line.baseline + offset, width, thickness),
                         paint);
        remaining -= width;
    }
}
}  // namespace wmotion
