#include "skottie_player/wskottie_render_tool/src/Metrics.h"

#include <algorithm>
#include <cstdlib>

namespace wmr {

Coverage MeasureCoverage(const SkPixmap& frame, uint32_t background) {
    Coverage out;
    const int width = frame.width(), height = frame.height();
    int left = width, top = height, right = -1, bottom = -1;
    uint64_t covered = 0;
    for (int y = 0; y < height; ++y) {
        const uint32_t* row = frame.addr32(0, y);
        int first = -1, last = -1;
        for (int x = 0; x < width; ++x) {
            if (row[x] != background) {
                if (first < 0) first = x;
                last = x;
                ++covered;
            }
        }
        if (first >= 0) {
            left = std::min(left, first);
            right = std::max(right, last);
            if (top == height) top = y;
            bottom = y;
        }
    }
    const uint64_t total = static_cast<uint64_t>(width) * static_cast<uint64_t>(height);
    out.fFraction = total ? static_cast<double>(covered) / static_cast<double>(total) : 0.0;
    out.fEmpty = covered == 0;
    if (!out.fEmpty) {
        out.fLeft = left;
        out.fTop = top;
        out.fRight = right + 1;
        out.fBottom = bottom + 1;
    }
    return out;
}

Difference MeasureDifference(const SkPixmap& a, const SkPixmap& b) {
    Difference out;
    const int width = a.width(), height = a.height();
    uint64_t sum = 0, changed = 0;
    for (int y = 0; y < height; ++y) {
        const auto* rowA = static_cast<const uint8_t*>(a.addr(0, y));
        const auto* rowB = static_cast<const uint8_t*>(b.addr(0, y));
        for (int x = 0; x < width; ++x) {
            int largest = 0;
            for (int c = 0; c < 4; ++c) {
                const int delta = std::abs(static_cast<int>(rowA[x * 4 + c]) -
                                           static_cast<int>(rowB[x * 4 + c]));
                sum += static_cast<uint64_t>(delta);
                largest = std::max(largest, delta);
            }
            if (largest > 2) ++changed;
        }
    }
    const double pixels = static_cast<double>(width) * static_cast<double>(height);
    if (pixels > 0) {
        out.fMeanDiff = static_cast<double>(sum) / (pixels * 4.0 * 255.0);
        out.fChangedFraction = static_cast<double>(changed) / pixels;
    }
    return out;
}

}  // namespace wmr
