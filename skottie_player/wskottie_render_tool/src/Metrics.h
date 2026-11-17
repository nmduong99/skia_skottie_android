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

// |background| is the pixel value a cleared frame holds, in the pixmap's own layout.
Coverage MeasureCoverage(const SkPixmap& frame, uint32_t background);

// Both pixmaps must have the same size and layout.
Difference MeasureDifference(const SkPixmap& a, const SkPixmap& b);

}  // namespace wmr

#endif  // WMOTION_RENDER_METRICS_H
