#include "skottie_player/wmotion_core/Resources.h"

#include "include/codec/SkCodec.h"
#include "include/codec/SkGifDecoder.h"
#include "include/codec/SkJpegDecoder.h"
#include "include/codec/SkPngDecoder.h"
#include "include/codec/SkWebpDecoder.h"
#include "include/core/SkMatrix.h"
#include "include/core/SkSamplingOptions.h"
#include "include/ports/SkFontMgr_empty.h"

#include <utility>

namespace wmotion {

sk_sp<SkFontMgr> FontManager() {
    static SkFontMgr* manager = SkFontMgr_New_Custom_Empty().release();
    return sk_ref_sp(manager);
}

void RegisterCodecsOnce() {
    static std::once_flag once;
    std::call_once(once, []() {
        SkCodecs::Register(SkPngDecoder::Decoder());
        SkCodecs::Register(SkJpegDecoder::Decoder());
        SkCodecs::Register(SkGifDecoder::Decoder());
        SkCodecs::Register(SkWebpDecoder::Decoder());
    });
}

skresources::ImageAsset::FrameData LiveImageAsset::getFrameData(float /*t*/) {
    std::lock_guard<std::mutex> lock(fMutex);
    return {fImage, SkSamplingOptions(SkFilterMode::kLinear), SkMatrix::I(), SizeFit::kCenter};
}

sk_sp<SkImage> LiveImageAsset::getFrame(float /*t*/) {
    std::lock_guard<std::mutex> lock(fMutex);
    return fImage;
}

void LiveImageAsset::setImage(sk_sp<SkImage> image) {
    std::lock_guard<std::mutex> lock(fMutex);
    fImage = std::move(image);
}

bool LiveImageAsset::hasImage() {
    std::lock_guard<std::mutex> lock(fMutex);
    return fImage != nullptr;
}

std::optional<std::string> Resources::fontName(const SkTypeface* face) {
    std::lock_guard<std::mutex> lock(fMutex);
    for (const auto& [name, font] : fFonts) {
        if (font.get() == face)
            return name;
    }
    return std::nullopt;
}

std::optional<std::string> Resources::imageName(const skresources::ImageAsset* asset) {
    std::lock_guard<std::mutex> lock(fMutex);
    for (const auto& [id, slot] : fImages) {
        if (slot.get() == asset)
            return id;
    }
    return std::nullopt;
}

sk_sp<SkTypeface> Resources::font(const std::string& name) {
    std::lock_guard<std::mutex> lock(fMutex);
    auto it = fFonts.find(name);
    return it == fFonts.end() ? nullptr : it->second;
}

void Resources::setFont(const std::string& name, sk_sp<SkTypeface> typeface) {
    std::lock_guard<std::mutex> lock(fMutex);
    fFonts[name] = std::move(typeface);
}

sk_sp<LiveImageAsset> Resources::imageSlot(const std::string& id) {
    std::lock_guard<std::mutex> lock(fMutex);
    auto& slot = fImages[id];
    if (!slot) slot = sk_make_sp<LiveImageAsset>();
    return slot;
}

sk_sp<LiveImageAsset> Resources::findImageSlot(const std::string& id) {
    std::lock_guard<std::mutex> lock(fMutex);
    auto it = fImages.find(id);
    return it == fImages.end() ? nullptr : it->second;
}

RuntimeResourceProvider::RuntimeResourceProvider(sk_sp<Resources> resources, sk_sp<LogSink> log,
                                                 ResourceLookupListener* listener)
        : fResources(std::move(resources))
        , fLog(std::move(log))
        , fDataUri(skresources::DataURIResourceProviderProxy::Make(
                  nullptr, skresources::ImageDecodeStrategy::kPreDecode, FontManager()))
        , fListener(listener) {}

sk_sp<skresources::ImageAsset> RuntimeResourceProvider::loadImageAsset(const char path[],
                                                                       const char name[],
                                                                       const char id[]) const {
    const std::string key = id ? id : "";
    if (auto slot = fResources->findImageSlot(key)) {
        if (slot->hasImage()) {
            if (fListener) fListener->onImageLookup(key, ResourceSource::kRegistered, slot);
            return slot;
        }
    }
    if (auto embedded = fDataUri->loadImageAsset(path, name, id)) {
        if (fListener) fListener->onImageLookup(key, ResourceSource::kEmbedded, embedded);
        fEmbeddedNames[embedded.get()] = key;
        return embedded;
    }
    fLog->runtimef("missing image: asset id '%s' is not registered and has no embedded data",
                   key.c_str());
    if (fListener) fListener->onImageLookup(key, ResourceSource::kMissing, nullptr);
    // Bind to an empty slot so a later registration for this id shows up without a rebuild.
    return fResources->imageSlot(key);
}

std::optional<std::string> RuntimeResourceProvider::embeddedImageName(
        const skresources::ImageAsset* asset) const {
    auto it = fEmbeddedNames.find(asset);
    if (it != fEmbeddedNames.end())
        return it->second;
    return std::nullopt;
}

sk_sp<SkTypeface> RuntimeResourceProvider::loadTypeface(const char name[], const char url[]) const {
    const std::string key = name ? name : "";
    if (auto typeface = fResources->font(key)) {
        if (fListener) fListener->onFontLookup(key, ResourceSource::kRegistered);
        return typeface;
    }
    if (auto embedded = fDataUri->loadTypeface(name, url)) {
        if (fListener) fListener->onFontLookup(key, ResourceSource::kEmbedded);
        return embedded;
    }
    fLog->runtimef("missing font: fName '%s' is not registered and has no embedded data",
                   key.c_str());
    if (fListener) fListener->onFontLookup(key, ResourceSource::kMissing);
    return nullptr;
}

}  // namespace wmotion
