#include "skottie_player/wskottie_render_tool/src/RenderSurface.h"

#include "include/core/SkSurface.h"

namespace wmr {
namespace {
class RasterSurface final : public RenderSurface {
public:
    explicit RasterSurface(sk_sp<SkSurface> surface) : fSurface(std::move(surface)) {}
    SkCanvas* canvas() override { return fSurface->getCanvas(); }
    bool pixels(SkPixmap* pixels, std::string* error) override {
        if (fSurface->peekPixels(pixels)) return true;
        *error = "the raster frame buffer cannot be read";
        return false;
    }
private:
    sk_sp<SkSurface> fSurface;
};
}  // namespace

std::unique_ptr<RenderSurface> MakeRenderSurface(const SkImageInfo& info, std::string* error) {
    auto surface = SkSurfaces::Raster(info, info.minRowBytes(), nullptr);
    if (!surface) {
        *error = "the frame buffer cannot be allocated";
        return nullptr;
    }
    return std::make_unique<RasterSurface>(std::move(surface));
}
const char* RenderBackend() { return "cpu"; }
}  // namespace wmr
