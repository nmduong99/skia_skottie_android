/*
 * wmotion core: registered fonts and images, and the resource provider Skottie asks.
 *
 * Lookup order, images: registered image, data: URI in the document, empty live slot.
 * Fonts: registered typeface, data:font/ URI, none. Character fallback is configured independently.
 */

#ifndef WMOTION_CORE_RESOURCES_H
#define WMOTION_CORE_RESOURCES_H

#include "include/core/SkFontMgr.h"
#include "include/core/SkImage.h"
#include "include/core/SkRefCnt.h"
#include "include/core/SkTypeface.h"
#include "modules/skresources/include/SkResources.h"
#include "skottie_player/wmotion_core/Log.h"

#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace wmotion {

// The process-wide custom empty FreeType font manager. It never sees system fonts.
sk_sp<SkFontMgr> FontManager();

// Registers the PNG, JPEG, GIF and WebP decoders once per process.
void RegisterCodecsOnce();

// A live image slot: animations bind to the slot, the slot's image can be swapped at any time.
class LiveImageAsset final : public skresources::ImageAsset {
public:
    bool isMultiFrame() override { return true; }
    FrameData getFrameData(float t) override;
    sk_sp<SkImage> getFrame(float t) override;

    void setImage(sk_sp<SkImage> image);
    bool hasImage();

private:
    std::mutex     fMutex;
    sk_sp<SkImage> fImage;
};

class Resources final : public SkRefCnt {
public:
    std::optional<std::string> fontName(const SkTypeface*);
    std::optional<std::string> imageName(const skresources::ImageAsset*);
    sk_sp<SkFontMgr> fallback;  // configured before build or measure, serialized by caller
    sk_sp<SkTypeface> font(const std::string& name);
    void setFont(const std::string& name, sk_sp<SkTypeface> typeface);

    // Returns the slot for |id|, creating an empty one when needed.
    sk_sp<LiveImageAsset> imageSlot(const std::string& id);
    sk_sp<LiveImageAsset> findImageSlot(const std::string& id);

private:
    std::mutex                                             fMutex;
    std::unordered_map<std::string, sk_sp<SkTypeface>>     fFonts;
    std::unordered_map<std::string, sk_sp<LiveImageAsset>> fImages;
};

// Where a resource the document asked for came from.
enum class ResourceSource { kRegistered, kEmbedded, kMissing };

// Optional witness of every lookup Skottie makes while building an animation.
class ResourceLookupListener {
public:
    virtual ~ResourceLookupListener() = default;
    virtual void onImageLookup(const std::string& assetId, ResourceSource source,
                               const sk_sp<skresources::ImageAsset>& asset) = 0;
    virtual void onFontLookup(const std::string& fontName, ResourceSource source) = 0;
};

// Per-animation provider implementing the lookup order above.
class RuntimeResourceProvider final : public skresources::ResourceProvider {
public:
    // |listener| may be null; when given it must outlive the provider.
    RuntimeResourceProvider(sk_sp<Resources> resources, sk_sp<LogSink> log,
                            ResourceLookupListener* listener = nullptr);

    std::optional<std::string> embeddedImageName(const skresources::ImageAsset*) const;
    sk_sp<skresources::ImageAsset> loadImageAsset(const char path[], const char name[],
                                                  const char id[]) const override;
    sk_sp<SkTypeface> loadTypeface(const char name[], const char url[]) const override;

private:
    mutable std::unordered_map<const skresources::ImageAsset*, std::string> fEmbeddedNames;
    const sk_sp<Resources>                     fResources;
    const sk_sp<LogSink>                       fLog;
    const sk_sp<skresources::ResourceProvider> fDataUri;
    ResourceLookupListener* const              fListener;
};

}  // namespace wmotion

#endif  // WMOTION_CORE_RESOURCES_H
