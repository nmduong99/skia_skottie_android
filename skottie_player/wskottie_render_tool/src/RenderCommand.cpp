#include "skottie_player/wskottie_render_tool/src/Commands.h"

#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkColorSpace.h"
#include "include/core/SkImageInfo.h"
#include "include/core/SkPixmap.h"
#include "include/core/SkRect.h"
#include "modules/skottie/include/Skottie.h"
#include "skottie_player/wmotion_core/AnimationBuilder.h"
#include "skottie_player/wskottie_render_tool/src/DocumentScan.h"
#include "skottie_player/wskottie_render_tool/src/Files.h"
#include "skottie_player/wskottie_render_tool/src/Inputs.h"
#include "skottie_player/wskottie_render_tool/src/Job.h"
#include "skottie_player/wskottie_render_tool/src/Json.h"
#include "skottie_player/wskottie_render_tool/src/RenderSurface.h"
#include "skottie_player/wskottie_render_tool/src/Png.h"
#include "skottie_player/wskottie_render_tool/src/Report.h"
#include "skottie_player/wskottie_render_tool/src/Sheet.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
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

// Experimental diagnostics stay on stderr; v1 report fields and CPU output are unchanged.
struct RenderProfile {
    Clock::time_point fStarted = Clock::now();
    double fLoadMs = 0, fSetupMs = 0, fDrawMs = 0, fReadbackMs = 0, fMetricsMs = 0, fOutputMs = 0;
    int fRenderedFrames = 0;
    std::string fRenderer;
    ~RenderProfile() {
        const char* enabled = std::getenv("WMOTION_RENDER_PROFILE");
        if (strcmp(RenderBackend(), "cpu") == 0 && (!enabled || strcmp(enabled, "1"))) return;
        JsonWriter json;
        json.beginObject(true);
        json.member("backend", RenderBackend());
        json.member("renderer", fRenderer);
        json.memberInteger("renderedFrames", fRenderedFrames);
        json.memberNumber("loadMs", fLoadMs, 3);
        json.memberNumber("setupMs", fSetupMs, 3);
        json.memberNumber("drawMs", fDrawMs, 3);
        json.memberNumber("readbackMs", fReadbackMs, 3);
        json.memberNumber("metricsMs", fMetricsMs, 3);
        json.memberNumber("outputMs", fOutputMs, 3);
        json.memberNumber("jobMs", ms_since(fStarted), 3);
        json.endObject();
        fprintf(stderr, "wmotion-profile %s\n", json.take().c_str());
    }
};

class FrameRenderer {
public:
    FrameRenderer(sk_sp<skottie::Animation> animation,
                  wmotion::RuntimeHooks& hooks,
                  RenderSurface& surface,
                  const SkImageInfo& info,
                  SkColor background,
                  RenderProfile& profile)
            : fHooks(hooks)
            , fAnimation(std::move(animation))
            , fSurface(surface)
            , fBackground(background)
            , fDestination(SkRect::MakeWH(info.width(), info.height()))
            , fProfile(profile) {}

    bool initialize(std::string* error) {
        fSurface.canvas()->clear(fBackground);
        SkPixmap pixels;
        if (!fSurface.pixels(&pixels, error)) return false;
        fBackgroundPixel = *pixels.addr32(0, 0);
        return true;
    }

    // Mirrors nDraw: clear, seek in seconds from the in-point, draw the whole composition.
    bool render(double timeSeconds, SkPixmap* pixels, std::string* error) {
        auto started = Clock::now();
        SkCanvas* canvas = fSurface.canvas();
        canvas->clear(fBackground);
        fHooks.setTime(timeSeconds);
        fAnimation->seekFrameTime(timeSeconds);
        {
            SkAutoCanvasRestore restore(canvas, true);
            fAnimation->render(canvas, &fDestination);
        }
        fProfile.fDrawMs += ms_since(started);
        started = Clock::now();
        const bool ok = fSurface.pixels(pixels, error);
        fProfile.fReadbackMs += ms_since(started);
        ++fProfile.fRenderedFrames;
        return ok;
    }
    uint32_t backgroundPixel() const { return fBackgroundPixel; }
private:
    wmotion::RuntimeHooks& fHooks;
    const sk_sp<skottie::Animation> fAnimation;
    RenderSurface& fSurface;
    const SkColor fBackground;
    const SkRect fDestination;
    RenderProfile& fProfile;
    uint32_t fBackgroundPixel = 0;
};

bool write_report(const std::string& outputDirectory, const ReportData& report) {
    const std::string text = RenderReportJson(report);
    return WriteFile(JoinPath(outputDirectory, "report.json"), text.data(), text.size());
}

// Composition frames a request covers. False with |error| when the request is over a limit.
bool plan_frames(const RenderJob& job, const skottie::Animation& animation, int frameCount,
                 std::vector<FrameRequest>* frames, std::string* error) {
    const double frameRate = animation.fps();
    switch (job.fSelection) {
        case FrameSelection::kTimes: {
            // Match Animation::seekFrameTime / seekFrame: animators sample absolute
            // binary32 composition time, with an exclusive out-point.
            const double lastLabel = std::max(0, frameCount - 1);
            const double ip = animation.inPoint();
            const double last = std::nextafterf(animation.outPoint(), ip);
            for (const double time : job.fTimes) {
                const double relative = time * frameRate;
                const float sampled = static_cast<float>(std::clamp(ip + relative, ip, last));
                // Compare in the same absolute binary32 coordinates as a layer's
                // start. Subtracting a fractional ip after rounding can lose a frame.
                int frame = static_cast<int>(std::clamp(std::round(relative), 0.0, lastLabel));
                if (frame > 0 && sampled < static_cast<float>(ip + frame)) --frame;
                frames->push_back({frame, time});
            }
            return true;
        }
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
    RenderProfile profile;
    // Declared before animation/resources, so EGL/Ganesh are destroyed after their users.
    std::unique_ptr<RenderSurface> surface;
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
    auto hooks = sk_make_sp<wmotion::RuntimeHooks>();
    if (scan.fIsObject) {
        animation = wmotion::BuildAnimation(
                document.data(), document.size(), resources, log, observer, &lookups, hooks);
    }
    DescribeResources(scan, job, registeredSizes, lookups, log.get(), &report);
    report.fLoadMs = ms_since(started);
    profile.fLoadMs = report.fLoadMs;

    auto finish = [&](int exitCode) {
        report.fLog = log->entries();
        report.fTotalMs = ms_since(started);
        const auto outputStarted = Clock::now();
        const bool written = write_report(outputDirectory, report);
        profile.fOutputMs += ms_since(outputStarted);
        if (!written) {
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

    report.fMarkers = hooks->listMarkers();
    for (const auto& slot : job.fSlots) {
        const auto& type = slot["type"].string_value();
        const auto& id = slot["id"].string_value();
        if (!hooks->setValue(
                    type, SkString(id.data(), id.size()), slot["value"], resources.get())) {
            report.fError = "invalid " + type + " slot edit for '" + id + "'";
            fprintf(stderr, "wmotion-render: %s\n", report.fError.c_str());
            return finish(kExitUsage);
        }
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
    if (!plan_frames(job, *animation, report.fFrameCount, &requests, &error)) return reject(error);

    SheetLayout layout;
    const bool sheets = job.fWriteSheet && !requests.empty();
    if (sheets && !PlanSheet(outWidth, outHeight, job.fSheet, &layout, &error)) return reject(error);

    report.fOk = true;
    if (requests.empty()) return finish(kExitOk);   // load and report, render nothing

    const SkImageInfo info = SkImageInfo::Make(outWidth, outHeight, kRGBA_8888_SkColorType,
                                               kPremul_SkAlphaType, SkColorSpace::MakeSRGB());
    auto internalError = [&]() {
        report.fOk = false;
        report.fError = error;
        fprintf(stderr, "wmotion-render: %s\n", error.c_str());
        return finish(kExitInternal);
    };
    const auto setupStarted = Clock::now();
    surface = MakeRenderSurface(info, &error);
    if (!surface) return internalError();
    profile.fRenderer = surface->renderer();
    FrameRenderer renderer(animation, *hooks, *surface, info, job.fBackground, profile);
    if (!renderer.initialize(&error)) return internalError();
    profile.fSetupMs = ms_since(setupStarted);
    if (job.fWriteFrames && !MakeDirectory(JoinPath(outputDirectory, "frames"))) {
        return reject("directory 'frames' cannot be created in the output directory");
    }

    const Clock::time_point renderStarted = Clock::now();
    std::unique_ptr<SheetWriter> sheetWriter;
    if (sheets) {
        sheetWriter = std::make_unique<SheetWriter>(layout, static_cast<int>(requests.size()),
                                                    outputDirectory);
    }
    const int lastFrame = std::max(0, report.fFrameCount - 1);
    // Only exact composition frames can stand in for the loop comparison.
    const bool exactFrames = job.fSelection != FrameSelection::kTimes;
    SkBitmap previous;
    Snapshot first, last;

    for (size_t i = 0; i < requests.size(); ++i) {
        const FrameRequest& request = requests[i];
        SkPixmap pixels;
        if (!renderer.render(request.fTimeSeconds, &pixels, &error)) return internalError();
        auto metricsStarted = Clock::now();

        FrameRow row;
        row.fIndex = static_cast<int>(i);
        row.fFrame = request.fFrame;
        row.fTimeSeconds = request.fTimeSeconds;
        const SkPixmap previousPixels = previous.pixmap();
        const bool hasPrevious = previous.getPixels() != nullptr;
        const auto metrics = MeasureFrame(pixels, renderer.backgroundPixel(),
                                          hasPrevious ? &previousPixels : nullptr);
        fill_bounds(metrics.fCoverage, job.fScale, report.fWidth,
                    report.fHeight, &row);
        if (hasPrevious) {
            row.fHasPrev = true;
            row.fPrev = metrics.fPrevious;
        }
        profile.fMetricsMs += ms_since(metricsStarted);
        const auto outputStarted = Clock::now();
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
        profile.fOutputMs += ms_since(outputStarted);
        metricsStarted = Clock::now();
        if (exactFrames && request.fFrame == 0 && !first.fValid) first.store(pixels);
        if (exactFrames && request.fFrame == lastFrame) last.store(pixels);
        if (i + 1 < requests.size() && !surface->retainPixels(&previous, &error)) {
            return internalError();
        }
        report.fFrames.push_back(std::move(row));
        profile.fMetricsMs += ms_since(metricsStarted);
    }
    if (sheetWriter) {
        const auto outputStarted = Clock::now();
        if (!sheetWriter->finish()) return reject("a contact sheet cannot be written");
        report.fSheets = sheetWriter->files();
        profile.fOutputMs += ms_since(outputStarted);
    }

    // Last composition frame against the first, rendered here when the request left them out.
    SkPixmap loopPixels;
    if (!first.fValid) {
        if (!renderer.render(0.0, &loopPixels, &error)) return internalError();
        first.store(loopPixels);
    }
    if (!last.fValid) {
        if (!renderer.render(frameRate > 0 ? lastFrame / frameRate : 0.0, &loopPixels, &error)) {
            return internalError();
        }
        last.store(loopPixels);
    }
    const auto metricsStarted = Clock::now();
    report.fHasLoop = true;
    report.fLoop = MeasureDifference(last.pixmap(info), first.pixmap(info));
    profile.fMetricsMs += ms_since(metricsStarted);

    report.fRenderMs = ms_since(renderStarted);
    return finish(kExitOk);
}

}  // namespace wmr
