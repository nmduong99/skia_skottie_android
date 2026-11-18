// Differential checks for exact metrics, SIMD tails/strides, thresholds and accumulator width.
#include "skottie_player/wskottie_render_tool/src/Metrics.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <vector>
#include <sys/mman.h>
#include <unistd.h>

namespace {
int gCases = 0;

void require(bool value, const char* message) {
    if (!value) {
        fprintf(stderr, "case %d: %s\n", gCases, message);
        std::exit(1);
    }
}

// Deliberately simple byte-wise oracle, independent of the optimized masks/lanes/row bounds.
wmr::FrameMetrics reference(const SkPixmap& a, const SkPixmap& b, uint32_t background) {
    wmr::FrameMetrics result;
    uint64_t count = 0, changed = 0, sum = 0;
    int minX = a.width(), minY = a.height(), maxX = -1, maxY = -1;
    for (int y = 0; y < a.height(); ++y) {
        const auto* pa = static_cast<const uint8_t*>(a.addr()) + y * a.rowBytes();
        const auto* pb = static_cast<const uint8_t*>(b.addr()) + y * b.rowBytes();
        for (int x = 0; x < a.width(); ++x) {
            if (memcmp(pa + x * 4, &background, 4)) {
                ++count;
                minX = std::min(minX, x); maxX = std::max(maxX, x);
                minY = std::min(minY, y); maxY = std::max(maxY, y);
            }
            bool different = false;
            for (int channel = 0; channel < 4; ++channel) {
                int delta = int(pa[x * 4 + channel]) - int(pb[x * 4 + channel]);
                if (delta < 0) delta = -delta;
                sum += delta;
                different |= delta > 2;
            }
            changed += different;
        }
    }
    const double pixels = double(a.width()) * a.height();
    if (pixels) {
        result.fCoverage.fFraction = double(count) / pixels;
        result.fPrevious.fMeanDiff = double(sum) / (pixels * 4.0 * 255.0);
        result.fPrevious.fChangedFraction = double(changed) / pixels;
    }
    if (count) {
        result.fCoverage.fEmpty = false;
        result.fCoverage.fLeft = minX; result.fCoverage.fTop = minY;
        result.fCoverage.fRight = maxX + 1; result.fCoverage.fBottom = maxY + 1;
    }
    return result;
}

bool equal(const wmr::Coverage& a, const wmr::Coverage& b) {
    return a.fFraction == b.fFraction && a.fEmpty == b.fEmpty && a.fLeft == b.fLeft &&
           a.fTop == b.fTop && a.fRight == b.fRight && a.fBottom == b.fBottom;
}
bool equal(const wmr::Difference& a, const wmr::Difference& b) {
    return a.fMeanDiff == b.fMeanDiff && a.fChangedFraction == b.fChangedFraction;
}

void check(const SkPixmap& a, const SkPixmap& b, uint32_t background) {
    ++gCases;
    const auto expected = reference(a, b, background);
    const auto combined = wmr::MeasureFrame(a, background, &b);
    require(equal(combined.fCoverage, expected.fCoverage), "fused coverage differs");
    require(equal(combined.fPrevious, expected.fPrevious), "fused difference differs");
    require(equal(wmr::MeasureCoverage(a, background), expected.fCoverage), "coverage differs");
    require(equal(wmr::MeasureDifference(a, b), expected.fPrevious), "difference differs");
    const auto first = wmr::MeasureFrame(a, background);
    require(equal(first.fCoverage, expected.fCoverage), "first-frame coverage differs");
    require(equal(first.fPrevious, wmr::Difference{}), "first-frame difference must be empty");
}

SkImageInfo info(int width, int height) {
    return SkImageInfo::Make(width, height, kRGBA_8888_SkColorType, kPremul_SkAlphaType);
}

void mixed_cases() {
    std::mt19937 random(0x179a46);
    const int widths[] = {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 31, 32, 33,
                          63, 64, 65, 127, 128, 129, 4095, 4096};
    for (int width : widths) for (int height : {0, 1, 2, 7}) {
        for (int offset : {0, 1, 4, 12}) for (int padding : {0, 4, 28}) {
            const size_t strideA = width * 4 + padding, strideB = width * 4 + padding + 12;
            std::vector<uint8_t> a(strideA * height + offset + 32, 0xCD);
            std::vector<uint8_t> b(strideB * height + offset + 32, 0xEF);
            const uint32_t background = random();
            for (int pattern = 0; pattern < 4; ++pattern) {
                for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
                    auto* pa = a.data() + offset + y * strideA + x * 4;
                    auto* pb = b.data() + offset + y * strideB + x * 4;
                    uint32_t pixel = pattern == 0 || (pattern == 1 && (random() & 3))
                            ? background : random();
                    if (pattern == 3) pixel = background;
                    memcpy(pa, &pixel, 4);
                    memcpy(pb, &pixel, 4);
                    if (pattern == 2) {
                        for (int c = 0; c < 4; ++c) pb[c] = random() & 255;
                    } else if (pattern == 3 && width > 0) {
                        // Only the last pixel of the last row differs, sometimes alpha alone.
                        if (x == width - 1 && y == height - 1) pa[x % 4] ^= 0x80;
                    } else if (pattern == 1) {
                        // Probe exact threshold boundaries without byte overflow/wraparound.
                        const int c = x % 4, delta = (x + y) % 4;
                        pb[c] = pa[c] < 128 ? pa[c] + delta : pa[c] - delta;
                    }
                }
                const auto beforeA = a, beforeB = b;
                check(SkPixmap(info(width, height), a.data() + offset, strideA),
                      SkPixmap(info(width, height), b.data() + offset, strideB), background);
                require(a == beforeA && b == beforeB, "input/padding modified");
            }
        }
    }
}

void guarded_tails() {
    const size_t page = sysconf(_SC_PAGESIZE);
    for (int width = 1; width <= 33; ++width) {
        std::array<void*, 2> maps;
        std::array<uint8_t*, 2> pixels;
        for (int i = 0; i < 2; ++i) {
            maps[i] = mmap(nullptr, page * 2, PROT_READ | PROT_WRITE,
                           MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
            require(maps[i] != MAP_FAILED, "mmap failed");
            require(!mprotect(static_cast<uint8_t*>(maps[i]) + page, page, PROT_NONE),
                    "mprotect failed");
            pixels[i] = static_cast<uint8_t*>(maps[i]) + page - width * 4;
            for (int x = 0; x < width * 4; ++x) pixels[i][x] = (x * 17 + i * 3) & 255;
        }
        check(SkPixmap(info(width, 1), pixels[0], width * 4),
              SkPixmap(info(width, 1), pixels[1], width * 4), 0x80402010);
        for (void* map : maps) require(!munmap(map, page * 2), "munmap failed");
    }
}

void large_accumulator() {
    constexpr int edge = 4096;
    std::vector<uint8_t> a(edge * edge * 4, 255), b(a.size(), 0);
    const SkPixmap pa(info(edge, edge), a.data(), edge * 4);
    const SkPixmap pb(info(edge, edge), b.data(), edge * 4);
    check(pa, pb, 0);
    const auto result = wmr::MeasureFrame(pa, 0, &pb);
    require(result.fCoverage.fFraction == 1 && result.fPrevious.fMeanDiff == 1 &&
            result.fPrevious.fChangedFraction == 1, "large sum overflow");
    require(result.fCoverage.fRight == edge && result.fCoverage.fBottom == edge,
            "large bounds wrong");
}
}  // namespace

int main() {
    mixed_cases();
    guarded_tails();
    large_accumulator();
#if defined(__SSE2__) && !defined(WMOTION_METRICS_SCALAR)
    const char* backend = "SSE2";
#else
    const char* backend = "scalar";
#endif
    printf("PASS %s: %d exact differential cases, padded/unaligned rows, protected tails, "
           "4096x4096 overflow check\n", backend, gCases);
}
