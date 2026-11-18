#include "skottie_player/wskottie_render_tool/src/RenderSurface.h"
#include "skottie_player/wskottie_render_tool/src/gpu/EglContext.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkSurface.h"
#include "include/gpu/ganesh/GrDirectContext.h"
#include "include/gpu/ganesh/SkSurfaceGanesh.h"
#include "include/gpu/ganesh/gl/GrGLAssembleInterface.h"
#include "include/gpu/ganesh/gl/GrGLDirectContext.h"

namespace wmr {
namespace {
class GpuSurface final : public RenderSurface {
public:
    bool initialize(const SkImageInfo& info, std::string* error) {
        fEgl = EglContext::Make(error);
        if (!fEgl) return false;
        auto interface = GrGLMakeAssembledGLInterface(fEgl.get(), [](void* ctx, const char* name) {
            return reinterpret_cast<GrGLFuncPtr>(static_cast<EglContext*>(ctx)->proc(name));
        });
        if (interface) fContext = GrDirectContexts::MakeGL(std::move(interface));
        if (!fContext) { *error = "Ganesh cannot create the OpenGL context"; return false; }
        fSurface = SkSurfaces::RenderTarget(fContext.get(), skgpu::Budgeted::kYes, info,
                                            0, kTopLeft_GrSurfaceOrigin, nullptr);
        if (!fSurface || !fReadback.tryAllocPixels(info, info.minRowBytes())) {
            *error = "cannot allocate the GPU surface or its readback buffer";
            return false;
        }
        return true;
    }
    SkCanvas* canvas() override { return fSurface->getCanvas(); }
    bool pixels(SkPixmap* pixels, std::string* error) override {
        // readPixels submits pending Ganesh work and completes the transfer before returning.
        // Never use peekPixels on a GPU surface or time queue submission as completed rendering.
        if (fContext->abandoned() || !fSurface->readPixels(fReadback.pixmap(), 0, 0)) {
            *error = "GPU readback failed or the context was lost";
            return false;
        }
        *pixels = fReadback.pixmap();
        return true;
    }
    std::string renderer() const override { return fEgl->renderer(); }
    bool retainPixels(SkBitmap* previous, std::string* error) override {
        const auto info = fReadback.info();
        if (!previous->getPixels() && !previous->tryAllocPixels(info, info.minRowBytes())) {
            *error = "cannot allocate the previous GPU frame buffer";
            return false;
        }
        // Previous frame remains CPU-owned; the next readback overwrites the older buffer.
        // Both buffers have identical info/stride, and all consumers finished synchronously.
        fReadback.swap(*previous);
        return true;
    }

private:
    // Reverse destruction: readback, SkSurface, Ganesh, then the still-current EGL context.
    std::unique_ptr<EglContext> fEgl;
    sk_sp<GrDirectContext> fContext;
    sk_sp<SkSurface> fSurface;
    SkBitmap fReadback;
};
}  // namespace

std::unique_ptr<RenderSurface> MakeRenderSurface(const SkImageInfo& info, std::string* error) {
    auto surface = std::make_unique<GpuSurface>();
    if (!surface->initialize(info, error)) return nullptr;
    return surface;
}
const char* RenderBackend() { return "ganesh-gl-experimental"; }
}  // namespace wmr
