#include "skottie_player/wskottie_render_tool/src/Png.h"

#include "include/core/SkData.h"
#include "include/encode/SkPngEncoder.h"
#include "skottie_player/wskottie_render_tool/src/Files.h"

namespace wmr {

bool WritePng(const std::string& path, const SkPixmap& pixels) {
    SkPngEncoder::Options options;
    options.fFilterFlags = SkPngEncoder::FilterFlag::kAll;
    options.fZLibLevel = 6;
    const sk_sp<SkData> encoded = SkPngEncoder::Encode(pixels, options);
    if (!encoded) return false;
    return WriteFile(path, encoded->data(), encoded->size());
}

}  // namespace wmr
