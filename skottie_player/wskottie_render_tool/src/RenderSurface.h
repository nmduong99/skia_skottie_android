#ifndef WMOTION_RENDER_SURFACE_H
#define WMOTION_RENDER_SURFACE_H

#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"

#include <memory>
#include <string>

class SkCanvas;

namespace wmr {

// Each executable links exactly one implementation. The GPU implementation owns its context
// on the calling thread; keep it alive until animations/resources have been destroyed.
class RenderSurface {
public:
    virtual ~RenderSurface() = default;
    virtual SkCanvas* canvas() = 0;
    // Pixels remain valid until the next read or destruction. GPU reads wait for completion.
    virtual bool pixels(SkPixmap*, std::string* error) = 0;
    virtual std::string renderer() const { return "cpu"; }
};

std::unique_ptr<RenderSurface> MakeRenderSurface(const SkImageInfo&, std::string* error);
const char* RenderBackend();

}  // namespace wmr
#endif
