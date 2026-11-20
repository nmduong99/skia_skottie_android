#include "skottie_player/wskottie_render_tool/src/Sheet.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkColor.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkImage.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkPaint.h"
#include "include/core/SkRect.h"
#include "include/core/SkSamplingOptions.h"
#include "skottie_player/wskottie_render_tool/src/Files.h"
#include "skottie_player/wskottie_render_tool/src/Png.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>

namespace wmr {

namespace {

constexpr SkColor kGround = 0xFF808080;       // gutter, unused cells, behind transparent frames
constexpr SkColor kLabelStrip = 0xFF202020;
constexpr SkColor kLabelText = 0xFFF0F0F0;

constexpr int kGlyphWidth = 5, kGlyphHeight = 7, kGlyphAdvance = 6;
constexpr int kLabelChars = 16;   // "#03  f24  0.800s"

struct Glyph {
    char    fChar;
    uint8_t fRows[kGlyphHeight];   // five bits per row, most significant bit on the left
};

// The characters a label can hold, drawn as dots so no font is involved.
constexpr Glyph kGlyphs[] = {
        {'0', {0x0E, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0E}},
        {'1', {0x04, 0x0C, 0x04, 0x04, 0x04, 0x04, 0x0E}},
        {'2', {0x0E, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1F}},
        {'3', {0x1E, 0x01, 0x01, 0x0E, 0x01, 0x01, 0x1E}},
        {'4', {0x02, 0x06, 0x0A, 0x12, 0x1F, 0x02, 0x02}},
        {'5', {0x1F, 0x10, 0x1E, 0x01, 0x01, 0x11, 0x0E}},
        {'6', {0x06, 0x08, 0x10, 0x1E, 0x11, 0x11, 0x0E}},
        {'7', {0x1F, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08}},
        {'8', {0x0E, 0x11, 0x11, 0x0E, 0x11, 0x11, 0x0E}},
        {'9', {0x0E, 0x11, 0x11, 0x0F, 0x01, 0x02, 0x0C}},
        {'#', {0x0A, 0x0A, 0x1F, 0x0A, 0x1F, 0x0A, 0x0A}},
        {'f', {0x06, 0x09, 0x08, 0x1C, 0x08, 0x08, 0x08}},
        {'s', {0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E}},
        {'.', {0x00, 0x00, 0x00, 0x00, 0x00, 0x0C, 0x0C}},
        {'-', {0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x00}},
};

void draw_label(SkCanvas* canvas, const std::string& text, int left, int top, int scale) {
    SkPaint paint;
    paint.setColor(kLabelText);
    paint.setAntiAlias(false);
    int x = left;
    for (const char c : text) {
        for (const Glyph& glyph : kGlyphs) {
            if (glyph.fChar != c) continue;
            for (int row = 0; row < kGlyphHeight; ++row) {
                for (int column = 0; column < kGlyphWidth; ++column) {
                    if (glyph.fRows[row] & (0x10 >> column)) {
                        canvas->drawRect(SkRect::MakeXYWH(x + column * scale, top + row * scale,
                                                          scale, scale),
                                         paint);
                    }
                }
            }
        }
        x += kGlyphAdvance * scale;
    }
}

std::string sheet_name(size_t number) {
    char buffer[32];
    snprintf(buffer, sizeof(buffer), "sheet-%02zu.png", number);
    return buffer;
}

}  // namespace

bool PlanSheet(int frameWidth, int frameHeight, const SheetOptions& options, SheetLayout* layout,
               std::string* error) {
    SheetLayout plan;
    plan.fColumns = options.fColumns;
    const int gutter = plan.fGutter;
    const int smallest = std::min(kMinCellWidth, frameWidth);
    // Stays set on every failing return below.
    *error = "sheet: " + std::to_string(options.fColumns) + " columns of cells at least " +
             std::to_string(smallest) + " pixels wide do not fit maxEdge " +
             std::to_string(options.fMaxEdge);

    const int available = options.fMaxEdge - (plan.fColumns + 1) * gutter;
    if (available < plan.fColumns * smallest) return false;

    // Cells are scaled down to fit, never up.
    plan.fCellWidth = std::min(frameWidth, available / plan.fColumns);
    auto height_for = [&](int width) {
        return std::max(1, static_cast<int>(std::lround(
                                   static_cast<double>(width) * frameHeight / frameWidth)));
    };
    auto plan_label = [&]() {
        if (!options.fLabels) {
            plan.fLabelScale = 0;
            plan.fLabelHeight = 0;
            return;
        }
        const int wide = kLabelChars * kGlyphAdvance * 2 + 8;
        plan.fLabelScale = plan.fCellWidth >= wide ? 2 : 1;
        plan.fLabelHeight = std::max(14, kGlyphHeight * plan.fLabelScale + 6);
    };
    plan.fCellHeight = height_for(plan.fCellWidth);
    plan_label();

    const int vertical = options.fMaxEdge - gutter;
    plan.fRowsPerSheet = vertical / (plan.fLabelHeight + plan.fCellHeight + gutter);
    if (plan.fRowsPerSheet < 1) {
        // One row of shorter cells.
        const int height = options.fMaxEdge - 2 * gutter - plan.fLabelHeight;
        if (height < 1) return false;
        plan.fCellWidth = static_cast<int>(
                std::floor(static_cast<double>(height) * frameWidth / frameHeight));
        if (plan.fCellWidth < smallest) return false;
        plan.fCellHeight = std::min(height, height_for(plan.fCellWidth));
        plan_label();
        plan.fRowsPerSheet = 1;
    }
    error->clear();
    *layout = plan;
    return true;
}

SheetWriter::SheetWriter(const SheetLayout& layout, int totalFrames, std::string outputDirectory)
        : fLayout(layout), fTotal(totalFrames), fDirectory(std::move(outputDirectory)) {}

bool SheetWriter::begin() {
    const int capacity = fLayout.fColumns * fLayout.fRowsPerSheet;
    const int here = std::min(capacity, fTotal - fPlaced);
    const int rows = (here + fLayout.fColumns - 1) / fLayout.fColumns;
    const int width = fLayout.fColumns * fLayout.fCellWidth + (fLayout.fColumns + 1) * fLayout.fGutter;
    const int height = rows * (fLayout.fLabelHeight + fLayout.fCellHeight) +
                       (rows + 1) * fLayout.fGutter;
    fSurface = SkSurfaces::Raster(SkImageInfo::Make(width, height, kRGBA_8888_SkColorType,
                                                    kOpaque_SkAlphaType, SkColorSpace::MakeSRGB()));
    if (!fSurface) return false;
    fSurface->getCanvas()->clear(kGround);
    fOnSheet = 0;
    return true;
}

bool SheetWriter::add(const SkPixmap& frame, int requestIndex, int compositionFrame,
                      double timeSeconds) {
    if (!fSurface && !this->begin()) return false;
    SkCanvas* canvas = fSurface->getCanvas();
    const int column = fOnSheet % fLayout.fColumns, row = fOnSheet / fLayout.fColumns;
    const int left = fLayout.fGutter + column * (fLayout.fCellWidth + fLayout.fGutter);
    const int top = fLayout.fGutter +
                    row * (fLayout.fLabelHeight + fLayout.fCellHeight + fLayout.fGutter);

    if (fLayout.fLabelHeight > 0) {
        SkPaint strip;
        strip.setColor(kLabelStrip);
        canvas->drawRect(SkRect::MakeXYWH(left, top, fLayout.fCellWidth, fLayout.fLabelHeight),
                         strip);
        char text[std::numeric_limits<double>::max_exponent10 + 48];
        snprintf(text, sizeof(text), "#%02d  f%d  %.3fs", requestIndex, compositionFrame,
                 timeSeconds);
        canvas->save();
        canvas->clipRect(SkRect::MakeXYWH(left, top, fLayout.fCellWidth, fLayout.fLabelHeight));
        draw_label(canvas, text, left + 4,
                   top + (fLayout.fLabelHeight - kGlyphHeight * fLayout.fLabelScale) / 2,
                   fLayout.fLabelScale);
        canvas->restore();
    }

    const sk_sp<SkImage> image = SkImages::RasterFromPixmapCopy(frame);
    if (!image) return false;
    const SkRect cell = SkRect::MakeXYWH(left, top + fLayout.fLabelHeight, fLayout.fCellWidth,
                                         fLayout.fCellHeight);
    const bool sameSize =
            frame.width() == fLayout.fCellWidth && frame.height() == fLayout.fCellHeight;
    const SkSamplingOptions sampling = sameSize
            ? SkSamplingOptions(SkFilterMode::kNearest)
            : SkSamplingOptions(SkFilterMode::kLinear, SkMipmapMode::kLinear);
    canvas->drawImageRect(image, cell, sampling);

    ++fOnSheet;
    ++fPlaced;
    if (fOnSheet == fLayout.fColumns * fLayout.fRowsPerSheet) return this->flush();
    return true;
}

bool SheetWriter::flush() {
    if (!fSurface || fOnSheet == 0) return true;
    SkPixmap pixels;
    if (!fSurface->peekPixels(&pixels)) return false;
    const std::string name = sheet_name(fFiles.size() + 1);
    if (!WritePng(JoinPath(fDirectory, name), pixels)) return false;
    fFiles.push_back(name);
    fSurface.reset();
    fOnSheet = 0;
    return true;
}

bool SheetWriter::finish() { return this->flush(); }

}  // namespace wmr
