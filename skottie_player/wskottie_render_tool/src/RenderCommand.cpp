#include "skottie_player/wskottie_render_tool/src/Commands.h"

#include "include/core/SkCanvas.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkRect.h"
#include "include/core/SkSurface.h"
#include "modules/skottie/include/Skottie.h"
#include "skottie_player/wmotion_core/AnimationBuilder.h"
#include "skottie_player/wskottie_render_tool/src/DocumentScan.h"
#include "skottie_player/wskottie_render_tool/src/Files.h"
#include "skottie_player/wskottie_render_tool/src/Inputs.h"
#include "skottie_player/wskottie_render_tool/src/Job.h"
#include "skottie_player/wskottie_render_tool/src/Png.h"
#include "skottie_player/wskottie_render_tool/src/Report.h"
#include "skottie_player/wskottie_render_tool/src/Sheet.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

namespace wmr {

namespace {

using Clock = std::chrono::steady_clock;

double ms_since(Clock::time_point start) {
    return std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}

struct FrameRequest {
    int    fFrame;         // composition frame the time falls on
    double fTimeSeconds;   // seconds from the in-point, passed to Skottie unchanged
};

// A copy of one frame's pixels, for comparing with a later frame.
struct Snapshot {
    std::vector<uint8_t> fBytes;
    bool                 fValid = false;

    void store(const SkPixmap& pixels) {
        const size_t size = pixels.computeByteSize();
        fBytes.resize(size);
        // The surface is allocated without row padding.
        memcpy(fBytes.data(), pixels.addr(), size);
        fValid = true;
    }

    SkPixmap pixmap(const SkImageInfo& info) const {
        return SkPixmap(info, fBytes.data(), info.minRowBytes());
    }
};

class FrameRenderer {
public:
    FrameRenderer(sk_sp<skottie::Animation> animation, sk_sp<SkSurface> surface, SkColor background)
            : fAnimation(std::move(animation))
            , fSurface(std::move(surface))
            , fBackground(background)
            , fDestination(SkRect::MakeWH(fSurface->width(), fSurface->height())) {
        // The value a cleared frame holds, read back rather than computed.
        fSurface->getCanvas()->clear(fBackground);
        SkPixmap pixels;
        fSurface->peekPixels(&pixels);
        fBackgroundPixel = *pixels.addr32(0, 0);
    }

    // Mirrors nDraw: clear, seek in seconds from the in-point, draw the whole composition.
    SkPixmap render(double timeSeconds) {
        SkCanvas* canvas = fSurface->getCanvas();
        canvas->clear(fBackground);
        fAnimation->seekFrameTime(timeSeconds);
        {
            SkAutoCanvasRestore restore(canvas, true);
            fAnimation->render(canvas, &fDestination);
        }
        SkPixmap pixels;
        fSurface->peekPixels(&pixels);
        return pixels;
    }

    uint32_t backgroundPixel() const { return fBackgroundPixel; }

private:
    const sk_sp<skottie::Animation> fAnimation;
    const sk_sp<SkSurface>          fSurface;
    const SkColor                   fBackground;
    const SkRect                    fDestination;
    uint32_t                        fBackgroundPixel = 0;
};

bool write_report(const std::string& outputDirectory, const ReportData& report) {
    const std::string text = RenderReportJson(report);
    return WriteFile(JoinPath(outputDirectory, "report.json"), text.data(), text.size());
}

// Composition frames a request covers. False with |error| when the request is over a limit.
bool plan_frames(const RenderJob& job, double frameRate, int frameCount,
                 std::vector<FrameRequest>* frames, std::string* error) {
    switch (job.fSelection) {
        case FrameSelection::kTimes:
            for (const double time : job.fTimes) {
                const int frame = static_cast<int>(std::floor(time * frameRate + 1e-6));
                frames->push_back({std::clamp(frame, 0, std::max(0, frameCount - 1)), time});
            }
            return true;
        case FrameSelection::kCount:
            if (job.fCount > frameCount) {
                *error = "job.frames: 'count' " + std::to_string(job.fCount) +
                         " is more than the document's " + std::to_string(frameCount) + " frames";
                return false;
            }
            for (int i = 0; i < job.fCount; ++i) {
                const int frame = static_cast<int>(std::lround(
                        static_cast<double>(i) * (frameCount - 1) / (job.fCount - 1)));
                frames->push_back({frame, frame / frameRate});
            }
            return true;
        case FrameSelection::kAll:
            if (frameCount > kMaxFrames) {
                *error = "job.frames: the document has more than 20000 frames";
                return false;
            }
            for (int frame = 0; frame < frameCount; ++frame) {
                frames->push_back({frame, frame / frameRate});
            }
            return true;
    }
    return true;
}

void fill_bounds(const Coverage& coverage, double scale, double width, double height,
                 FrameRow* row) {
    row->fCoverage = coverage.fFraction;
    row->fHasBounds = !coverage.fEmpty;
    if (coverage.fEmpty) return;
    const int maxX = static_cast<int>(std::ceil(width)), maxY = static_cast<int>(std::ceil(height));
    // Output pixels divided by scale; the small bias keeps exact quotients exact.
    row->fBounds[0] = std::clamp(static_cast<int>(std::floor(coverage.fLeft / scale + 1e-9)), 0, maxX);
    row->fBounds[1] = std::clamp(static_cast<int>(std::floor(coverage.fTop / scale + 1e-9)), 0, maxY);
    row->fBounds[2] = std::clamp(static_cast<int>(std::ceil(coverage.fRight / scale - 1e-9)), 0, maxX);
    row->fBounds[3] = std::clamp(static_cast<int>(std::ceil(coverage.fBottom / scale - 1e-9)), 0, maxY);
}

}  // namespace

int FailJob(const std::string& outputDirectory, const std::string& error) {
    fprintf(stderr, "wmotion-render: %s\n", error.c_str());
    const std::string text = ErrorReportJson(error);
    WriteFile(JoinPath(outputDirectory, "report.json"), text.data(), text.size());
    return kExitUsage;
}

int RunRender(const std::string& jobPath, const std::string& outputDirectory) {
    const Clock::time_point started = Clock::now();
    std::string error;
    if (!PrepareOutputDirectory(outputDirectory, &error) ||
        !RemoveRenderProducts(outputDirectory, &error)) {
        fprintf(stderr, "wmotion-render: %s\n", error.c_str());
        return kExitUsage;
    }

    RenderJob job;
    if (!LoadRenderJob(jobPath, &job, &error)) return FailJob(outputDirectory, error);

    std::string document;
    if (!FileExists(job.fDocumentPath) || !ReadFile(job.fDocumentPath, &document)) {
        return FailJob(outputDirectory,
                       "document file '" + job.fDocumentFile + "' cannot be read");
    }
    auto resources = sk_make_sp<wmotion::Resources>();
    ImageSizes registeredSizes;
    if (!RegisterFonts(job.fFonts, resources.get(), &error) ||
        !RegisterImages(job.fImages, resources.get(), &registeredSizes, &error)) {
        return FailJob(outputDirectory, error);
    }

    ReportData report;
    report.fDocumentFile = job.fDocumentFile;
    report.fDocumentBytes = document.size();
    report.fHasLayers = job.fListLayers;

    auto log = sk_make_sp<HostLog>();
    auto observer = sk_make_sp<wmotion::LayerObserver>(log);
    LookupRecorder lookups;
    const DocumentScan scan = ScanDocument(document.data(), document.size());
    sk_sp<skottie::Animation> animation;
    if (scan.fIsObject) {
        animation = wmotion::BuildAnimation(document.data(), document.size(), resources, log,
                                            observer, &lookups);
    }
    DescribeResources(scan, job, registeredSizes, lookups, log.get(), &report);
    report.fLoadMs = ms_since(started);

    auto finish = [&](int exitCode) {
        report.fLog = log->entries();
        report.fTotalMs = ms_since(started);
        if (!write_report(outputDirectory, report)) {
            fprintf(stderr, "wmotion-render: report.json cannot be written\n");
            return static_cast<int>(kExitUsage);
        }
        return exitCode;
    };

    if (!animation) {
        report.fError = scan.fIsObject ? "Skottie built no animation from the document"
                                       : "the document is not a JSON object";
        fprintf(stderr, "wmotion-render: %s\n", report.fError.c_str());
        return finish(kExitDocument);
    }

    const double frameRate = animation->fps();
    report.fHasDocumentFacts = true;
    report.fWidth = animation->size().width();
    report.fHeight = animation->size().height();
    report.fFrameRate = frameRate;
    report.fInPointSeconds = frameRate > 0 ? animation->inPoint() / frameRate : 0;
    report.fDurationSeconds = animation->duration();
    report.fFrameCount = static_cast<int>(std::lround(animation->duration() * frameRate));
    if (job.fListLayers) {
        for (const std::string& name : observer->order()) {
            report.fLayers.push_back({name, observer->kinds(name)});
        }
    }

    const int outWidth = std::max(1, static_cast<int>(std::lround(report.fWidth * job.fScale)));
    const int outHeight = std::max(1, static_cast<int>(std::lround(report.fHeight * job.fScale)));
    auto reject = [&](const std::string& message) {
        report.fError = message;
        fprintf(stderr, "wmotion-render: %s\n", message.c_str());
        return finish(kExitUsage);
    };
    if (outWidth > kMaxOutputEdge || outHeight > kMaxOutputEdge) {
        return reject("output of " + std::to_string(outWidth) + "x" + std::to_string(outHeight) +
                      " pixels is larger than 4096 on a side");
    }
    report.fHasOutput = true;
    report.fOutputWidth = outWidth;
    report.fOutputHeight = outHeight;
    report.fScale = job.fScale;
    report.fBackground = job.fBackgroundText;

    std::vector<FrameRequest> requests;
    if (!plan_frames(job, frameRate, report.fFrameCount, &requests, &error)) return reject(error);

    SheetLayout layout;
    const bool sheets = job.fWriteSheet && !requests.empty();
    if (sheets && !PlanSheet(outWidth, outHeight, job.fSheet, &layout, &error)) return reject(error);

    report.fOk = true;
    if (requests.empty()) return finish(kExitOk);   // load and report, render nothing

    const SkImageInfo info = SkImageInfo::Make(outWidth, outHeight, kRGBA_8888_SkColorType,
                                               kPremul_SkAlphaType, SkColorSpace::MakeSRGB());
    sk_sp<SkSurface> surface = SkSurfaces::Raster(info, info.minRowBytes(), nullptr);
    if (!surface) {
        fprintf(stderr, "wmotion-render: the frame buffer cannot be allocated\n");
        return kExitInternal;
    }
    if (job.fWriteFrames && !MakeDirectory(JoinPath(outputDirectory, "frames"))) {
        return reject("directory 'frames' cannot be created in the output directory");
    }

    const Clock::time_point renderStarted = Clock::now();
    FrameRenderer renderer(animation, surface, job.fBackground);
    std::unique_ptr<SheetWriter> sheetWriter;
    if (sheets) {
        sheetWriter = std::make_unique<SheetWriter>(layout, static_cast<int>(requests.size()),
                                                    outputDirectory);
    }
    const int lastFrame = std::max(0, report.fFrameCount - 1);
    // Only exact composition frames can stand in for the loop comparison.
    const bool exactFrames = job.fSelection != FrameSelection::kTimes;
    Snapshot previous, first, last;

    for (size_t i = 0; i < requests.size(); ++i) {
        const FrameRequest& request = requests[i];
        const SkPixmap pixels = renderer.render(request.fTimeSeconds);

        FrameRow row;
        row.fIndex = static_cast<int>(i);
        row.fFrame = request.fFrame;
        row.fTimeSeconds = request.fTimeSeconds;
        fill_bounds(MeasureCoverage(pixels, renderer.backgroundPixel()), job.fScale, report.fWidth,
                    report.fHeight, &row);
        if (previous.fValid) {
            row.fHasPrev = true;
            row.fPrev = MeasureDifference(pixels, previous.pixmap(info));
        }
        if (job.fWriteFrames) {
            char name[48];
            snprintf(name, sizeof(name), "frames/%04zu.png", i);
            if (!WritePng(JoinPath(outputDirectory, name), pixels)) {
                return reject(std::string("'") + name + "' cannot be written");
            }
            row.fFile = name;
        }
        if (sheetWriter &&
            !sheetWriter->add(pixels, row.fIndex, row.fFrame, row.fTimeSeconds)) {
            return reject("a contact sheet cannot be written");
        }
        if (exactFrames && request.fFrame == 0 && !first.fValid) first.store(pixels);
        if (exactFrames && request.fFrame == lastFrame) last.store(pixels);
        previous.store(pixels);
        report.fFrames.push_back(std::move(row));
    }
    if (sheetWriter) {
        if (!sheetWriter->finish()) return reject("a contact sheet cannot be written");
        report.fSheets = sheetWriter->files();
    }

    // Last composition frame against the first, rendered here when the request left them out.
    if (!first.fValid) first.store(renderer.render(0.0));
    if (!last.fValid) last.store(renderer.render(frameRate > 0 ? lastFrame / frameRate : 0.0));
    report.fHasLoop = true;
    report.fLoop = MeasureDifference(last.pixmap(info), first.pixmap(info));

    report.fRenderMs = ms_since(renderStarted);
    return finish(kExitOk);
}

}  // namespace wmr
