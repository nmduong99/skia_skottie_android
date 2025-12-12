#include "DwImageResourcesProvider.h"

namespace skresources {

static const char* decode_datauri(const char prefix[], const char uri[]) {
    // For now we don't support real data: URIs, just return the string as is.
    (void)prefix;
    return uri;
}

//sk_sp<DwImageResourcesProvider> DwImageResourcesProvider::Make(
//        SkString base_dir,
//        IdToPathMap idToPath,
//        ImageDecodeStrategy strat) {
//
//    return sk_sp<DwImageResourcesProvider>(
//            new DwImageResourcesProvider(std::move(base_dir),
//                                          std::move(idToPath),
//                                          strat));
//}
sk_sp<DwImageResourcesProvider> DwImageResourcesProvider::Make(const std::string& jsonListImg,
                                                                ImageDecodeStrategy strat) {
#ifdef _WIN32
    auto base_dir = SkOSPath::Dirname("\\");
#else
    auto base_dir = SkOSPath::Dirname("/");
#endif
    auto idToPath = buildIdToPathMapFromJson(jsonListImg);

    return sk_isdir(base_dir.c_str())
                   ? sk_sp<DwImageResourcesProvider>(
                             new DwImageResourcesProvider(std::move(base_dir), idToPath, strat))
                   : nullptr;
}



DwImageResourcesProvider::DwImageResourcesProvider(SkString base_dir,
                                                     IdToPathMap idToPath,
                                                     ImageDecodeStrategy strat)
    : fDir(std::move(base_dir))
    , fStrategy(strat)
    , fIdToPath(std::move(idToPath)) {}

sk_sp<SkData> DwImageResourcesProvider::load(const char resource_path[],
                                              const char resource_name[]) const {
    SkDEBUGF("DwImageResourcesProvider::load name='%s' path='%s'\n",
             resource_name ? resource_name : "",
             resource_path ? resource_path : "");
    if (!resource_path || resource_path[0] == '\0') {
        return nullptr;
    }
    return SkData::MakeFromFileName(resource_path);
}

sk_sp<ImageAsset> DwImageResourcesProvider::loadImageAsset(const char resource_path[],
                                                            const char resource_name[],
                                                            const char id[]) const {
    // Prefer explicit Lottie id; fall back to resource_name.
    const char* keyCStr = (id && id[0] != '\0') ? id : resource_name;
    if (!keyCStr || keyCStr[0] == '\0') {
        SkDEBUGF("DwImageResourcesProvider: empty id/resource_name\n");
        return nullptr;
    }

    const std::string key(keyCStr);
    (void)resource_path; // we ignore Skottie's own path and use our own mapping

    // If you later support inline data URIs, decode them here.
    const char* decoded = decode_datauri("data:image/", keyCStr);
    (void)decoded;

    auto it = fIdToPath.find(key);
    if (it == fIdToPath.end()) {
        SkDEBUGF("DwImageResourcesProvider: no path mapped for key '%s'\n", key.c_str());
        return nullptr;
    }

    const std::string& fullPath = it->second;
    SkDEBUGF("DwImageResourcesProvider: loading key='%s' from '%s'\n",
             key.c_str(), fullPath.c_str());

    auto data = this->load(fullPath.c_str(), resource_name);
    if (!data) {
        SkDEBUGF("DwImageResourcesProvider: failed to load '%s'\n", fullPath.c_str());
        return nullptr;
    }

    if (auto image = MultiFrameImageAsset::Make(data, fStrategy)) {
        return std::move(image);
    }

#if defined(HAVE_VIDEO_DECODER)
    if (auto video = VideoAsset::Make(data)) {
        return std::move(video);
    }
#endif

    SkDEBUGF("DwImageResourcesProvider: failed to create ImageAsset for '%s'\n",
             fullPath.c_str());
    return nullptr;
}

sk_sp<SkData> DwImageResourcesProvider::downsample_image(
        SkAndroidCodec* codec, int desiredWidth, int desiredHeight) {
    if (!codec) {
        return nullptr;
    }

    SkImageInfo info = codec->getInfo();
    SkBitmap originalBitmap;
    originalBitmap.allocPixels(info);

    if (codec->getAndroidPixels(info,
                                originalBitmap.getPixels(),
                                originalBitmap.rowBytes()) != SkCodec::kSuccess) {
        return nullptr;
    }

    SkBitmap downsampledBitmap;
    downsampledBitmap.allocPixels(info.makeWH(desiredWidth, desiredHeight));

    SkCanvas canvas(downsampledBitmap);
    canvas.scale(desiredWidth  / (float)info.width(),
                 desiredHeight / (float)info.height());
    canvas.drawImage(SkImages::RasterFromBitmap(originalBitmap), 0, 0);

    SkPixmap pix;
    if (!downsampledBitmap.peekPixels(&pix)) {
        return nullptr;
    }

    return SkData::MakeWithCopy(pix.addr(), pix.computeByteSize());
}

} // namespace skresources