/*
 * wmotion-render: contact sheets. Frames are tiled in request order, left to right then top to
 * bottom, on a mid grey ground, each under a label strip drawn without any font.
 */

#ifndef WMOTION_RENDER_SHEET_H
#define WMOTION_RENDER_SHEET_H

#include "include/core/SkPixmap.h"
#include "include/core/SkRefCnt.h"
#include "include/core/SkSurface.h"
#include "skottie_player/wskottie_render_tool/src/Job.h"

#include <string>
#include <vector>

namespace wmr {

struct SheetLayout {
    int fColumns = 0;
    int fRowsPerSheet = 0;
    int fCellWidth = 0;
    int fCellHeight = 0;
    int fLabelHeight = 0;   // 0 without labels
    int fLabelScale = 0;    // pixels per glyph dot
    int fGutter = 8;
};

// Smallest cell width a sheet may use, unless the frames themselves are narrower.
inline constexpr int kMinCellWidth = 160;

// Fails when |options| leaves no room for cells of the smallest allowed width.
bool PlanSheet(int frameWidth, int frameHeight, const SheetOptions& options, SheetLayout* layout,
               std::string* error);

class SheetWriter {
public:
    SheetWriter(const SheetLayout& layout, int totalFrames, std::string outputDirectory);

    // Adds the next frame. Writes a sheet file whenever one fills up.
    bool add(const SkPixmap& frame, int requestIndex, int compositionFrame, double timeSeconds);

    // Writes the last, partly filled sheet.
    bool finish();

    // "sheet-01.png", ... in order.
    const std::vector<std::string>& files() const { return fFiles; }

private:
    bool begin();
    bool flush();

    const SheetLayout        fLayout;
    const int                fTotal;
    const std::string        fDirectory;
    sk_sp<SkSurface>         fSurface;
    int                      fPlaced = 0;        // frames added so far
    int                      fOnSheet = 0;       // frames on the open sheet
    std::vector<std::string> fFiles;
};

}  // namespace wmr

#endif  // WMOTION_RENDER_SHEET_H
