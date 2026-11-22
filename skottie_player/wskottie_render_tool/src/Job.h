/*
 * wmotion-render: job files (contract v1). Parsing is strict: an unknown or repeated field is an
 * error, so a misspelled option is noticed.
 */

#ifndef WMOTION_RENDER_JOB_H
#define WMOTION_RENDER_JOB_H

#include "include/core/SkColor.h"

#include <string>
#include <vector>
#include "skottie_player/SkottiePlayer/json11.hpp"

namespace wmr {

inline constexpr int kContractVersion = 1;
inline constexpr int kMaxOutputEdge = 4096;
inline constexpr int kMaxFrames = 20000;

struct FontEntry {
    bool fFallback = false;
    std::string fName;
    std::string fFile;      // as written in the job
    std::string fPath;      // resolved against the job's directory
};

struct ImageEntry {
    std::string fAssetId;
    std::string fFile;
    std::string fPath;
};

struct SheetOptions {
    int  fColumns = 4;
    int  fMaxEdge = 1568;
    bool fLabels = true;
};

enum class FrameSelection { kTimes, kCount, kAll };

struct RenderJob {
    std::string             fDocumentFile;   // as written in the job
    std::string             fDocumentPath;
    std::vector<FontEntry>  fFonts;
    std::vector<ImageEntry> fImages;

    json11::Json::array fSlots;

    FrameSelection      fSelection = FrameSelection::kTimes;
    std::vector<double> fTimes;
    int                 fCount = 0;

    double      fScale = 1.0;
    SkColor     fBackground = 0xFF000000;
    std::string fBackgroundText = "#FF000000";

    bool         fWriteFrames = true;
    bool         fWriteSheet = false;
    SheetOptions fSheet;
    bool         fListLayers = false;
};

struct MeasureItem {
    std::string fId;
    std::string fFontName;
    std::string fText;
    float       fFontSize = 0;
    float       fLineHeight = 0;
    float fAscent = 0;
    float       fBoxWidth = 0;
    float       fBoxHeight = 0;
    int         fAlign = 0;
    int         fResize = 0;
};

struct MeasureJob {
    std::vector<FontEntry>   fFonts;
    std::vector<MeasureItem> fItems;
};

// |jobPath| is read and validated. On failure |error| holds one sentence.
bool LoadRenderJob(const std::string& jobPath, RenderJob* job, std::string* error);
bool LoadMeasureJob(const std::string& jobPath, MeasureJob* job, std::string* error);

}  // namespace wmr

#endif  // WMOTION_RENDER_JOB_H
