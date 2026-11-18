#ifndef WMOTION_RENDER_SURFACE_H
#define WMOTION_RENDER_SURFACE_H

#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"

#include <memory>
#include <string>

class SkCanvas;
class SkBitmap;

namespace wmr {

// Each executable links exactly one implementation. The GPU implementation owns its context
// on the calling thread; keep it alive until animations/resources have been destroyed.
class RenderSurface {
public:
    virtual ~RenderSurface() = default;
    virtual SkCanvas* canvas() = 0;
    // Pixels remain valid until the next draw/read/retain or destruction. GPU reads wait.
    virtual bool pixels(SkPixmap*, std::string* error) = 0;
    // After consuming pixels, retain this frame for the next frame's metrics. The bitmap is
    // initially empty or has this job's image info. GPU exchanges readback storage; CPU copies.
    // Do not use the earlier pixmap after this call. No GL work moves to another thread.
    virtual bool retainPixels(SkBitmap* previous, std::string* error) = 0;
    virtual std::string renderer() const { return "cpu"; }
};

std::unique_ptr<RenderSurface> MakeRenderSurface(const SkImageInfo&, std::string* error);
const char* RenderBackend();

}  // namespace wmr
#endif
