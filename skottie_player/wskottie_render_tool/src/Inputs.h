/*
 * wmotion-render: turns a job's font and image files into registered resources, the way nSetFont
 * and nSetImageBitmap do on the device, and describes what the document found.
 */

#ifndef WMOTION_RENDER_INPUTS_H
#define WMOTION_RENDER_INPUTS_H

#include "include/core/SkSize.h"
#include "skottie_player/wmotion_core/Resources.h"
#include "skottie_player/wskottie_render_tool/src/DocumentScan.h"
#include "skottie_player/wskottie_render_tool/src/HostLog.h"
#include "skottie_player/wskottie_render_tool/src/Job.h"
#include "skottie_player/wskottie_render_tool/src/Report.h"

#include <map>
#include <string>
#include <vector>

namespace wmr {

// Decoded pixel size of each registered image, by asset id.
using ImageSizes = std::map<std::string, SkISize>;

// A file that cannot be read or decoded fails the job; |error| holds one sentence.
bool RegisterFonts(const std::vector<FontEntry>& fonts, wmotion::Resources* resources,
                   std::string* error);
bool RegisterImages(const std::vector<ImageEntry>& images, wmotion::Resources* resources,
                    ImageSizes* sizes, std::string* error);

// Records every lookup Skottie makes while it builds the animation.
class LookupRecorder final : public wmotion::ResourceLookupListener {
public:
    void onImageLookup(const std::string& assetId, wmotion::ResourceSource source,
                       const sk_sp<skresources::ImageAsset>& asset) override;
    void onFontLookup(const std::string& fontName, wmotion::ResourceSource source) override;

    std::map<std::string, wmotion::ResourceSource> fFonts;
    std::map<std::string, wmotion::ResourceSource> fImages;
    ImageSizes                                     fEmbeddedSizes;
};

// Fills the report's fonts, images, unusedFonts and unusedImages, and adds the tool's own log
// entries: a resource nothing supplies, an image whose aspect ratio is off by more than 1%, a
// text layer naming a missing font.
void DescribeResources(const DocumentScan& scan, const RenderJob& job, const ImageSizes& registered,
                       const LookupRecorder& lookups, HostLog* log, ReportData* report);

}  // namespace wmr

#endif  // WMOTION_RENDER_INPUTS_H
