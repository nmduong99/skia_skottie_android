#include "skottie_player/wskottie_render_tool/src/Commands.h"

#include "skottie_player/wmotion_core/Resources.h"
#include "skottie_player/wmotion_core/TextMeasure.h"
#include "skottie_player/wskottie_render_tool/src/Files.h"
#include "skottie_player/wskottie_render_tool/src/Inputs.h"
#include "skottie_player/wskottie_render_tool/src/Job.h"
#include "skottie_player/wskottie_render_tool/src/Json.h"
#include "skottie_player/wskottie_render_tool/src/Report.h"

#include <cmath>
#include <cstdio>

namespace wmr {

namespace {

// "\n", "\r\n" and "\r" all mean the paragraph break Lottie writes as "\r".
std::string lottie_line_breaks(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\r') {
            out.push_back('\r');
            if (i + 1 < text.size() && text[i + 1] == '\n') ++i;
        } else if (text[i] == '\n') {
            out.push_back('\r');
        } else {
            out.push_back(text[i]);
        }
    }
    return out;
}

}  // namespace

int RunVersion() {
    const std::string text = VersionJson();
    fwrite(text.data(), 1, text.size(), stdout);
    return kExitOk;
}

int RunMeasure(const std::string& jobPath, const std::string& outputDirectory) {
    std::string error;
    if (!PrepareOutputDirectory(outputDirectory, &error)) {
        fprintf(stderr, "wmotion-render: %s\n", error.c_str());
        return kExitUsage;
    }
    MeasureJob job;
    if (!LoadMeasureJob(jobPath, &job, &error)) return FailJob(outputDirectory, error);
    auto resources = sk_make_sp<wmotion::Resources>();
    if (!RegisterFonts(job.fFonts, resources.get(), &error)) return FailJob(outputDirectory, error);

    JsonWriter json;
    json.beginObject();
    json.memberInteger("contract", kContractVersion);
    json.key("items");
    json.beginArray(job.fItems.empty());
    for (const MeasureItem& item : job.fItems) {
        json.beginObject(true);
        json.member("id", item.fId);
        const sk_sp<SkTypeface> typeface = resources->font(item.fFontName);
        json.memberBoolean("ok", typeface != nullptr);
        if (typeface) {
            wmotion::TextMeasureRequest request;
            request.fText = lottie_line_breaks(item.fText);
            request.fFontSize = item.fFontSize;
            request.fLineHeight = item.fLineHeight;
            request.fBoxWidth = item.fBoxWidth;
            request.fBoxHeight = item.fBoxHeight;
            request.fAlign = item.fAlign;
            request.fResize = item.fResize;
            const wmotion::TextMeasureResult result = wmotion::MeasureText(typeface, request);
            json.memberNumber("left", result.fLeft);
            json.memberNumber("top", result.fTop);
            json.memberNumber("right", result.fRight);
            json.memberNumber("bottom", result.fBottom);
            json.memberNumber("scale", result.fScale);
            json.memberInteger("lineCount", std::llround(result.fLineCount));
            json.memberInteger("missingGlyphs", std::llround(result.fMissingGlyphs));
        } else {
            for (const char* name : {"left", "top", "right", "bottom", "scale", "lineCount",
                                     "missingGlyphs"}) {
                json.memberNull(name);
            }
        }
        json.endObject();
    }
    json.endArray();
    json.endObject();

    const std::string text = json.take();
    if (!WriteFile(JoinPath(outputDirectory, "measure.json"), text.data(), text.size())) {
        fprintf(stderr, "wmotion-render: measure.json cannot be written\n");
        return kExitUsage;
    }
    return kExitOk;
}

}  // namespace wmr
