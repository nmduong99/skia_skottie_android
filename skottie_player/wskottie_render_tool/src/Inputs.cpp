#include "skottie_player/wskottie_render_tool/src/Inputs.h"

#include "include/codec/SkCodec.h"
#include "include/core/SkBitmap.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkData.h"
#include "include/core/SkImage.h"
#include "include/core/SkImageInfo.h"
#include "skottie_player/wskottie_render_tool/src/Files.h"
#include "skottie_player/wskottie_render_tool/src/Json.h"

#include "skottie_player/wmotion_core/FallbackFonts.h"

#include <cmath>
#include <set>

namespace wmr {

namespace {

// Stored size, no rescaling, no rotation: EXIF orientation is deliberately not applied.
sk_sp<SkImage> decode_image(const std::string& bytes) {
    wmotion::RegisterCodecsOnce();
    std::unique_ptr<SkCodec> codec =
            SkCodec::MakeFromData(SkData::MakeWithCopy(bytes.data(), bytes.size()));
    if (!codec) return nullptr;
    SkImageInfo info = codec->getInfo()
                               .makeColorType(kRGBA_8888_SkColorType)
                               .makeColorSpace(SkColorSpace::MakeSRGB());
    if (info.alphaType() == kUnpremul_SkAlphaType) info = info.makeAlphaType(kPremul_SkAlphaType);
    SkBitmap bitmap;
    if (!bitmap.tryAllocPixels(info)) return nullptr;
    if (codec->getPixels(bitmap.pixmap()) != SkCodec::kSuccess) return nullptr;
    bitmap.setImmutable();
    return bitmap.asImage();
}

const char* source_name(wmotion::ResourceSource source) {
    switch (source) {
        case wmotion::ResourceSource::kRegistered: return "registered";
        case wmotion::ResourceSource::kEmbedded:   return "embedded";
        case wmotion::ResourceSource::kMissing:    return "missing";
    }
    return "missing";
}

}  // namespace

bool RegisterFonts(const std::vector<FontEntry>& fonts, wmotion::Resources* resources,
                   std::string* error) {
    std::vector<sk_sp<SkTypeface>> fallback;
    for (const FontEntry& font : fonts) {
        std::string bytes;
        if (!ReadFile(font.fPath, &bytes)) {
            *error = "font file '" + font.fFile + "' cannot be read";
            return false;
        }
        sk_sp<SkTypeface> typeface = wmotion::FontManager()->makeFromData(
                SkData::MakeWithCopy(bytes.data(), bytes.size()));
        if (!typeface) {
            *error = "font file '" + font.fFile + "' is not a usable TTF/OTF file";
            return false;
        }
        if (font.fFallback)
            fallback.push_back(typeface);
        resources->setFont(font.fName, std::move(typeface));
    }
    resources->fallback = wmotion::CharacterFallback(std::move(fallback));
    return true;
}

bool RegisterImages(const std::vector<ImageEntry>& images, wmotion::Resources* resources,
                    ImageSizes* sizes, std::string* error) {
    for (const ImageEntry& entry : images) {
        std::string bytes;
        if (!ReadFile(entry.fPath, &bytes)) {
            *error = "image file '" + entry.fFile + "' cannot be read";
            return false;
        }
        sk_sp<SkImage> image = decode_image(bytes);
        if (!image) {
            *error = "image file '" + entry.fFile + "' cannot be decoded";
            return false;
        }
        (*sizes)[entry.fAssetId] = image->dimensions();
        resources->imageSlot(entry.fAssetId)->setImage(std::move(image));
    }
    return true;
}

void LookupRecorder::onImageLookup(const std::string& assetId, wmotion::ResourceSource source,
                                   const sk_sp<skresources::ImageAsset>& asset) {
    fImages[assetId] = source;
    if (source == wmotion::ResourceSource::kEmbedded && asset) {
        if (const sk_sp<SkImage> image = asset->getFrameData(0).image) {
            fEmbeddedSizes[assetId] = image->dimensions();
        }
    }
}

void LookupRecorder::onFontLookup(const std::string& fontName, wmotion::ResourceSource source) {
    fFonts[fontName] = source;
}

void DescribeResources(const DocumentScan& scan, const RenderJob& job, const ImageSizes& registered,
                       const LookupRecorder& lookups, HostLog* log, ReportData* report) {
    std::set<std::string> jobFonts, jobImages;
    for (const FontEntry& font : job.fFonts) jobFonts.insert(font.fName);
    for (const ImageEntry& image : job.fImages) jobImages.insert(image.fAssetId);

    // Fonts, in fonts.list order.
    std::map<std::string, std::string> fontSources;
    for (const DeclaredFont& declared : scan.fFonts) {
        if (fontSources.count(declared.fName)) continue;
        std::string source;
        const auto looked = lookups.fFonts.find(declared.fName);
        if (looked != lookups.fFonts.end()) {
            source = source_name(looked->second);
        } else if (jobFonts.count(declared.fName)) {
            source = "registered";
        } else if (declared.fEmbedded) {
            source = "embedded";
        } else {
            // Skottie never asked (the document failed earlier); say what the lookup would say.
            source = "missing";
            log->tool("missing font: fName '" + declared.fName +
                      "' is not registered and has no embedded data");
        }
        fontSources[declared.fName] = source;
        report->fFonts.push_back({declared.fName, source});
    }

    // Images, in assets order.
    std::set<std::string> declaredImages;
    for (const DeclaredImage& declared : scan.fImages) {
        if (!declaredImages.insert(declared.fAssetId).second) continue;
        ImageRow row;
        row.fAssetId = declared.fAssetId;
        row.fDeclaredWidth = declared.fWidth;
        row.fDeclaredHeight = declared.fHeight;
        const auto looked = lookups.fImages.find(declared.fAssetId);
        if (looked != lookups.fImages.end()) {
            row.fSource = source_name(looked->second);
        } else if (jobImages.count(declared.fAssetId)) {
            row.fSource = "registered";
        } else if (declared.fEmbedded) {
            row.fSource = "embedded";
        } else {
            // No layer refers to this asset, so Skottie never asked for it.
            row.fSource = "missing";
            log->tool("missing image: asset id '" + declared.fAssetId +
                      "' is not registered and has no embedded data");
        }
        const ImageSizes& sizes = row.fSource == "registered" ? registered : lookups.fEmbeddedSizes;
        const auto size = sizes.find(declared.fAssetId);
        if (row.fSource != "missing" && size != sizes.end()) {
            row.fHasSize = true;
            row.fWidth = size->second.width();
            row.fHeight = size->second.height();
            if (declared.fWidth > 0 && declared.fHeight > 0 && row.fHeight > 0) {
                const double declaredRatio = declared.fWidth / declared.fHeight;
                const double actualRatio = static_cast<double>(row.fWidth) / row.fHeight;
                if (std::fabs(actualRatio / declaredRatio - 1.0) > 0.01) {
                    log->tool("image '" + declared.fAssetId + "': aspect ratio of the " +
                              std::to_string(row.fWidth) + "x" + std::to_string(row.fHeight) +
                              " pixels differs from the declared " +
                              FormatNumber(declared.fWidth, 2) + "x" +
                              FormatNumber(declared.fHeight, 2) + " by more than 1%");
                }
            }
        }
        report->fImages.push_back(std::move(row));
    }

    for (const TextLayerUse& use : scan.fTextLayers) {
        const auto source = fontSources.find(use.fFontName);
        if (source == fontSources.end() || source->second == "missing") {
            log->tool("text layer '" + use.fLayerName + "' names font '" + use.fFontName +
                      "', which is missing");
        }
    }

    std::set<std::string> slotFonts, slotImages;
    for (const auto& slot : job.fSlots) {
        if (slot["type"].string_value() == "text")
            slotFonts.insert(slot["value"]["fontName"].string_value());
        if (slot["type"].string_value() == "image")
            slotImages.insert(slot["value"].string_value());
    }
    for (const FontEntry& font : job.fFonts) {
        if (!font.fFallback && !slotFonts.count(font.fName) && !fontSources.count(font.fName))
            report->fUnusedFonts.push_back(font.fName);
    }
    for (const ImageEntry& image : job.fImages) {
        if (!slotImages.count(image.fAssetId) && !declaredImages.count(image.fAssetId))
            report->fUnusedImages.push_back(image.fAssetId);
    }
}

}  // namespace wmr
