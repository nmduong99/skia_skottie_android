#pragma once
#ifndef DW_IMAGE_RESOURCES_PROVIDER_H
#define DW_IMAGE_RESOURCES_PROVIDER_H

#include "src/base/SkBase64.h"
#include "modules/skresources/include/SkResources.h"
#include "src/utils/SkOSPath.h"
#include "src/core/SkOSFile.h"
#include "DwSkottieSingleton.h"
#include "include/codec/SkAndroidCodec.h"
#include "include/core/SkStream.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkImage.h"
#include "include/core/SkCanvas.h"
namespace skresources {

class DwImageResourcesProvider final : public ResourceProvider {
public:
    static sk_sp<DwImageResourcesProvider> Make(ImageDecodeStrategy = ImageDecodeStrategy::kLazyDecode);

    sk_sp<SkData> load(const char resource_path[], const char resource_name[]) const override;

    sk_sp<ImageAsset> loadImageAsset(const char[], const char[], const char[]) const override;

private:
    DwImageResourcesProvider(SkString, ImageDecodeStrategy);

    const SkString fDir;
    const ImageDecodeStrategy fStrategy;

    using INHERITED = ResourceProvider;
    static sk_sp<SkData> downsample_image(SkAndroidCodec* codec, int desiredWidth, int desiredHeight) {
        SkImageInfo info = codec->getInfo();
        SkBitmap originalBitmap;
        originalBitmap.allocPixels(info);

        if (codec->getAndroidPixels(info, originalBitmap.getPixels(), originalBitmap.rowBytes()) != SkCodec::kSuccess) {
            return nullptr;  // Handle decoding failure
        }

        SkBitmap downsampledBitmap;
        downsampledBitmap.allocPixels(info.makeWH(desiredWidth, desiredHeight));

        SkCanvas canvas(downsampledBitmap);
        canvas.scale(desiredWidth / (float)info.width(), desiredHeight / (float)info.height());
        canvas.drawImage(SkImages::RasterFromBitmap(originalBitmap), 0, 0);

        SkPixmap sampledPixmap;

        if (!downsampledBitmap.peekPixels(&sampledPixmap)) {
            return nullptr;  // Handle failure
        }

        return SkData::MakeWithCopy(sampledPixmap.addr(), sampledPixmap.computeByteSize());
    }
};

}
#endif // !DW_IMAGE_RESOURCES_PROVIDER_H
