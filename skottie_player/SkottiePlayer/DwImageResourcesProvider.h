#pragma once
#ifndef DW_IMAGE_RESOURCES_PROVIDER_H
#define DW_IMAGE_RESOURCES_PROVIDER_H

#include "src/base/SkBase64.h"
#include "modules/skresources/include/SkResources.h"
#include "src/utils/SkOSPath.h"
#include "src/core/SkOSFile.h"
#include "include/codec/SkAndroidCodec.h"
#include "include/core/SkStream.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkImage.h"
#include "include/core/SkCanvas.h"
#include <mutex>
#include <iostream>
#include <unordered_map>
#include "json11.hpp"
#include <include/private/base/SkDebug.h>
namespace skresources {

// A resource provider that uses a per-instance id->path map instead of globals.
class DwImageResourcesProvider final : public ResourceProvider {
public:
    using IdToPathMap = std::unordered_map<std::string, std::string>;

    
// Build an id->path map from your JSON string.
    // For now we keep the "image_N" convention you already rely on.
    static DwImageResourcesProvider::IdToPathMap buildIdToPathMapFromJson(
            const std::string& jsonText) {
        DwImageResourcesProvider::IdToPathMap map;
        std::string err;
        const auto json = json11::Json::parse(jsonText, err);
        if (!err.empty()) {
            SkDEBUGF("buildIdToPathMapFromJson: parse error: %s\n", err.c_str());
            return map;
        }
        if (!json.is_array()) {
            SkDEBUGF("buildIdToPathMapFromJson: JSON is not an array\n");
            return map;
        }
        int count = 0;
        for (const auto& value : json.array_items()) {
            const std::string path = value.string_value();
            if (path.empty()) {
                continue;
            }
            std::string id = "image_" + std::to_string(count++);
            map.emplace(std::move(id), path);
        }
        return map;
    }

    //static sk_sp<DwImageResourcesProvider> Make(
    //        SkString base_dir,
    //        IdToPathMap idToPath,
    //        ImageDecodeStrategy strat = ImageDecodeStrategy::kLazyDecode);

    static sk_sp<DwImageResourcesProvider> Make(
            const std::string& jsonListImg,
            ImageDecodeStrategy strat = ImageDecodeStrategy::kLazyDecode);

    sk_sp<SkData> load(const char resource_path[], const char resource_name[]) const override;

    // (resource_path, resource_name, id)
    sk_sp<ImageAsset> loadImageAsset(const char resource_path[],
                                     const char resource_name[],
                                     const char id[]) const override;

private:
    DwImageResourcesProvider(SkString base_dir, IdToPathMap idToPath, ImageDecodeStrategy strat);

    const SkString fDir;
    const ImageDecodeStrategy fStrategy;
    const IdToPathMap fIdToPath;

    using INHERITED = ResourceProvider;

    // Optional: keep this if you want to downsample big images later.
    static sk_sp<SkData> downsample_image(SkAndroidCodec* codec,
                                          int desiredWidth,
                                          int desiredHeight);
    //{
    //    SkImageInfo info = codec->getInfo();
    //    SkBitmap originalBitmap;
    //    originalBitmap.allocPixels(info);

    //    if (codec->getAndroidPixels(info, originalBitmap.getPixels(), originalBitmap.rowBytes()) !=
    //        SkCodec::kSuccess) {
    //        return nullptr;  // Handle decoding failure
    //    }

    //    SkBitmap downsampledBitmap;
    //    downsampledBitmap.allocPixels(info.makeWH(desiredWidth, desiredHeight));

    //    SkCanvas canvas(downsampledBitmap);
    //    canvas.scale(desiredWidth / (float)info.width(), desiredHeight / (float)info.height());
    //    canvas.drawImage(SkImages::RasterFromBitmap(originalBitmap), 0, 0);

    //    SkPixmap sampledPixmap;

    //    if (!downsampledBitmap.peekPixels(&sampledPixmap)) {
    //        return nullptr;  // Handle failure
    //    }

    //    return SkData::MakeWithCopy(sampledPixmap.addr(), sampledPixmap.computeByteSize());
    //}
};

}  // namespace skresources
#endif // !DW_IMAGE_RESOURCES_PROVIDER_H
