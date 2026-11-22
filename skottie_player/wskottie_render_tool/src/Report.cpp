#include "skottie_player/wskottie_render_tool/src/Report.h"
#include "skottie_player/wskottie_render_tool/src/RenderSurface.h"

#include "include/core/SkMilestone.h"
#include "skottie_player/wskottie_render_tool/src/Job.h"
#include "skottie_player/wskottie_render_tool/src/Json.h"

#include <cmath>

#ifndef WMOTION_FORK_COMMIT
#define WMOTION_FORK_COMMIT "unknown"
#endif

namespace wmr {

namespace {

void write_difference(JsonWriter& json, const Difference& difference) {
    json.beginObject(true);
    json.memberNumber("meanDiff", difference.fMeanDiff);
    json.memberNumber("changedFraction", difference.fChangedFraction);
    json.endObject();
}

void write_strings(JsonWriter& json, const char* name, const std::vector<std::string>& values) {
    json.key(name);
    json.beginArray(values.empty());
    for (const std::string& value : values) json.string(value);
    json.endArray();
}

}  // namespace

std::string ToolCommit() { return WMOTION_FORK_COMMIT; }

const char* UnicodeBackend() {
#if defined(SK_UNICODE_ICU_IMPLEMENTATION)
    return "icu";
#elif defined(SK_UNICODE_ICU4X_IMPLEMENTATION)
    return "icu4x";
#elif defined(SK_UNICODE_LIBGRAPHEME_IMPLEMENTATION)
    return "libgrapheme";
#else
    return "none";
#endif
}

std::string VersionJson() {
    JsonWriter json;
    json.beginObject(true);
    json.memberInteger("contract", kContractVersion);
    json.memberInteger("skiaMilestone", SK_MILESTONE);
    json.member("forkCommit", ToolCommit());
    json.member("unicodeBackend", UnicodeBackend());
    json.member("backend", RenderBackend());
    json.endObject();
    return json.take();
}

std::string ErrorReportJson(const std::string& error) {
    JsonWriter json;
    json.beginObject();
    json.memberInteger("contract", kContractVersion);
    json.memberBoolean("ok", false);
    json.member("error", error);
    json.endObject();
    return json.take();
}

std::string RenderReportJson(const ReportData& data) {
    JsonWriter json;
    json.beginObject();
    json.memberInteger("contract", kContractVersion);

    json.key("tool");
    json.beginObject(true);
    json.member("forkCommit", ToolCommit());
    json.memberInteger("skiaMilestone", SK_MILESTONE);
    json.member("backend", RenderBackend());
    json.endObject();

    json.memberBoolean("ok", data.fOk);
    if (data.fError.empty()) {
        json.memberNull("error");
    } else {
        json.member("error", data.fError);
    }

    json.key("document");
    json.beginObject(true);
    json.member("file", data.fDocumentFile);
    json.memberInteger("bytes", static_cast<long long>(data.fDocumentBytes));
    if (data.fHasDocumentFacts) {
        json.memberInteger("width", std::llround(data.fWidth));
        json.memberInteger("height", std::llround(data.fHeight));
        json.memberNumber("frameRate", data.fFrameRate);
        json.memberNumber("inPointSeconds", data.fInPointSeconds);
        json.memberNumber("durationSeconds", data.fDurationSeconds);
        json.memberInteger("frameCount", data.fFrameCount);
    } else {
        for (const char* name : {"width", "height", "frameRate", "inPointSeconds",
                                 "durationSeconds", "frameCount"}) {
            json.memberNull(name);
        }
    }
    json.endObject();

    json.key("output");
    if (data.fHasOutput) {
        json.beginObject(true);
        json.memberInteger("width", data.fOutputWidth);
        json.memberInteger("height", data.fOutputHeight);
        json.memberNumber("scale", data.fScale);
        json.member("background", data.fBackground);
        json.endObject();
    } else {
        json.null();
    }

    json.key("markers");
    json.encodedValue(data.fMarkers);

    json.key("log");
    json.beginArray(data.fLog.empty());
    for (const LogEntry& entry : data.fLog) {
        json.beginObject(true);
        json.member("level", entry.fLevel);
        json.member("source", entry.fSource);
        json.member("message", entry.fMessage);
        if (entry.fHasDetail) {
            json.member("detail", entry.fDetail);
        } else {
            json.memberNull("detail");
        }
        json.memberInteger("count", entry.fCount);
        json.endObject();
    }
    json.endArray();

    json.key("fonts");
    json.beginArray(data.fFonts.empty());
    for (const FontRow& font : data.fFonts) {
        json.beginObject(true);
        json.member("name", font.fName);
        json.member("source", font.fSource);
        json.endObject();
    }
    json.endArray();

    json.key("images");
    json.beginArray(data.fImages.empty());
    for (const ImageRow& image : data.fImages) {
        json.beginObject(true);
        json.member("assetId", image.fAssetId);
        json.memberInteger("declaredWidth", std::llround(image.fDeclaredWidth));
        json.memberInteger("declaredHeight", std::llround(image.fDeclaredHeight));
        json.member("source", image.fSource);
        if (image.fHasSize) {
            json.memberInteger("width", image.fWidth);
            json.memberInteger("height", image.fHeight);
        } else {
            json.memberNull("width");
            json.memberNull("height");
        }
        json.endObject();
    }
    json.endArray();

    write_strings(json, "unusedFonts", data.fUnusedFonts);
    write_strings(json, "unusedImages", data.fUnusedImages);

    if (data.fHasLayers) {
        json.key("layers");
        json.beginArray(data.fLayers.empty());
        for (const LayerRow& layer : data.fLayers) {
            json.beginObject(true);
            json.member("name", layer.fName);
            json.member("kinds", layer.fKinds);
            json.endObject();
        }
        json.endArray();
    }

    json.key("frames");
    json.beginArray(data.fFrames.empty());
    for (const FrameRow& frame : data.fFrames) {
        json.beginObject(true);
        json.memberInteger("index", frame.fIndex);
        json.memberInteger("frame", frame.fFrame);
        json.memberNumber("timeSeconds", frame.fTimeSeconds);
        if (frame.fFile.empty()) {
            json.memberNull("file");
        } else {
            json.member("file", frame.fFile);
        }
        json.memberNumber("coverage", frame.fCoverage);
        json.key("bounds");
        if (frame.fHasBounds) {
            json.beginArray(true);
            for (const int edge : frame.fBounds) json.integer(edge);
            json.endArray();
        } else {
            json.null();
        }
        json.key("prev");
        if (frame.fHasPrev) {
            write_difference(json, frame.fPrev);
        } else {
            json.null();
        }
        json.endObject();
    }
    json.endArray();

    json.key("loop");
    if (data.fHasLoop) {
        write_difference(json, data.fLoop);
    } else {
        json.null();
    }

    write_strings(json, "sheets", data.fSheets);

    json.key("timings");
    json.beginObject(true);
    json.memberNumber("loadMs", data.fLoadMs, 1);
    json.memberNumber("renderMs", data.fRenderMs, 1);
    json.memberNumber("totalMs", data.fTotalMs, 1);
    json.endObject();

    json.endObject();
    return json.take();
}

}  // namespace wmr
