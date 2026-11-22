/*
 * wmotion-render: report.json (contract v1). The data is plain values; nothing here refers to a
 * Skia object.
 */

#ifndef WMOTION_RENDER_REPORT_H
#define WMOTION_RENDER_REPORT_H

#include "skottie_player/wskottie_render_tool/src/HostLog.h"
#include "skottie_player/wskottie_render_tool/src/Metrics.h"

#include <string>
#include <vector>

namespace wmr {

struct FontRow {
    std::string fName;
    std::string fSource;   // registered, embedded, missing
};

struct ImageRow {
    std::string fAssetId;
    double      fDeclaredWidth = 0;
    double      fDeclaredHeight = 0;
    std::string fSource;
    bool        fHasSize = false;
    int         fWidth = 0;
    int         fHeight = 0;
};

struct LayerRow {
    std::string fName;
    std::string fKinds;
};

struct FrameRow {
    int         fIndex = 0;
    int         fFrame = 0;
    double      fTimeSeconds = 0;
    std::string fFile;        // empty when no image was written
    double      fCoverage = 0;
    bool        fHasBounds = false;
    int         fBounds[4] = {0, 0, 0, 0};   // left, top, right, bottom in composition pixels
    bool        fHasPrev = false;
    Difference  fPrev;
};

struct ReportData {
    bool        fOk = false;
    std::string fError;

    std::string fDocumentFile;
    size_t      fDocumentBytes = 0;
    bool        fHasDocumentFacts = false;
    double      fWidth = 0, fHeight = 0, fFrameRate = 0, fInPointSeconds = 0, fDurationSeconds = 0;
    int         fFrameCount = 0;

    bool        fHasOutput = false;
    int         fOutputWidth = 0, fOutputHeight = 0;
    double      fScale = 1;
    std::string fBackground;

    std::vector<LogEntry>    fLog;
    std::vector<FontRow>     fFonts;
    std::vector<ImageRow>    fImages;
    std::vector<std::string> fUnusedFonts;
    std::vector<std::string> fUnusedImages;

    std::string fMarkers = "[]";
    bool                  fHasLayers = false;
    std::vector<LayerRow> fLayers;

    std::vector<FrameRow> fFrames;
    bool                  fHasLoop = false;
    Difference            fLoop;

    std::vector<std::string> fSheets;
    double fLoadMs = 0, fRenderMs = 0, fTotalMs = 0;
};

std::string ToolCommit();
const char* UnicodeBackend();

// The one-line object `version` prints.
std::string VersionJson();

std::string RenderReportJson(const ReportData& data);

// The report of a job that could not be used at all: contract, ok false and the error sentence.
std::string ErrorReportJson(const std::string& error);

}  // namespace wmr

#endif  // WMOTION_RENDER_REPORT_H
