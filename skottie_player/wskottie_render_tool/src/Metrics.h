/*
 * wmotion-render: per-frame numbers computed on the premultiplied RGBA8 pixels Skottie drew.
 */

#ifndef WMOTION_RENDER_METRICS_H
#define WMOTION_RENDER_METRICS_H

#include "include/core/SkPixmap.h"

#include <cstdint>

namespace wmr {

struct Coverage {
    double fFraction = 0;   // pixels differing from the cleared background in any channel
    bool   fEmpty = true;
    int    fLeft = 0;       // smallest rectangle holding those pixels, in output pixels,
    int    fTop = 0;        // right and bottom exclusive
    int    fRight = 0;
    int    fBottom = 0;
};

struct Difference {
    double fMeanDiff = 0;          // mean absolute channel difference divided by 255
    double fChangedFraction = 0;   // pixels where any channel differs by more than 2
};

struct FrameMetrics {
    Coverage fCoverage;
    Difference fPrevious;
};

// One traversal for coverage and (when non-null) previous-frame difference. All inputs are
// RGBA8 with equal dimensions; each pixmap may have its own row stride. Integer accumulation
// preserves the separate functions' exact thresholds and final floating-point normalization.
FrameMetrics MeasureFrame(const SkPixmap& frame, uint32_t background,
                          const SkPixmap* previous = nullptr);

// |background| is the pixel value a cleared frame holds, in the pixmap's own layout.
Coverage MeasureCoverage(const SkPixmap& frame, uint32_t background);

// Both pixmaps must have the same size and layout.
Difference MeasureDifference(const SkPixmap& a, const SkPixmap& b);

}  // namespace wmr

#endif  // WMOTION_RENDER_METRICS_H
