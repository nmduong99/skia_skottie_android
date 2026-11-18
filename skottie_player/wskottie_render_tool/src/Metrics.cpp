#include "skottie_player/wskottie_render_tool/src/Metrics.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>

// SSE2 is part of the x86_64 host baseline; no AVX/POPCNT or machine-specific build flags.
// The scalar build is also exercised by the native differential test.
#if defined(__SSE2__) && !defined(WMOTION_METRICS_SCALAR)
#include <emmintrin.h>
#define WMOTION_METRICS_SSE2 1
#else
#define WMOTION_METRICS_SSE2 0
#endif

namespace wmr {
namespace {

template <bool CoverageEnabled, bool DifferenceEnabled>
FrameMetrics measure(const SkPixmap& frame, uint32_t background, const SkPixmap* previous) {
    FrameMetrics out;
    const int width = frame.width(), height = frame.height();
    if (width <= 0 || height <= 0) return out;
    int left = width, top = height, right = -1, bottom = -1;
    uint64_t covered = 0, sum = 0, changed = 0;
#if WMOTION_METRICS_SSE2
    const auto zero = _mm_setzero_si128();
    const auto ground = _mm_set1_epi32(static_cast<int>(background));
    const auto two = _mm_set1_epi8(2);
    auto coveredCounts = zero, changedCounts = zero, sums = zero;
#endif
    for (int y = 0; y < height; ++y) {
        const auto* row = static_cast<const uint8_t*>(frame.addr()) + y * frame.rowBytes();
        const auto* prev = DifferenceEnabled
                ? static_cast<const uint8_t*>(previous->addr()) + y * previous->rowBytes()
                : nullptr;
        int first = -1, last = -1, x = 0;
#if WMOTION_METRICS_SSE2
        for (; x + 4 <= width; x += 4) {
            const auto a = _mm_loadu_si128(reinterpret_cast<const __m128i*>(row + x * 4));
            if constexpr (CoverageEnabled) {
                const auto equal = _mm_cmpeq_epi32(a, ground);
                // Each 32-bit lane is one pixel; accumulate 1 for every unequal pixel.
                coveredCounts = _mm_add_epi32(coveredCounts, _mm_add_epi32(equal,
                                                                         _mm_set1_epi32(1)));
                const unsigned mask = (~_mm_movemask_ps(_mm_castsi128_ps(equal))) & 15;
                if (mask) {
                    if (first < 0) first = x + __builtin_ctz(mask);
                    last = x + 31 - __builtin_clz(mask);
                }
            }
            if constexpr (DifferenceEnabled) {
                const auto b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(prev + x * 4));
                // SAD supplies two 64-bit sums; 4096x4096 RGBA differences exceed 32 bits.
                sums = _mm_add_epi64(sums, _mm_sad_epu8(a, b));
                const auto delta = _mm_or_si128(_mm_subs_epu8(a, b), _mm_subs_epu8(b, a));
                const auto withinTwo = _mm_cmpeq_epi32(_mm_subs_epu8(delta, two), zero);
                changedCounts = _mm_add_epi32(changedCounts,
                                              _mm_add_epi32(withinTwo, _mm_set1_epi32(1)));
            }
        }
#endif
        // Scalar tail never reads padding or crosses the end of a row.
        for (; x < width; ++x) {
            if constexpr (CoverageEnabled) {
                uint32_t pixel;
                memcpy(&pixel, row + x * 4, sizeof(pixel));
                if (pixel != background) {
                    if (first < 0) first = x;
                    last = x;
                    ++covered;
                }
            }
            if constexpr (DifferenceEnabled) {
                int largest = 0;
                for (int c = 0; c < 4; ++c) {
                    const int delta = std::abs(int(row[x * 4 + c]) - int(prev[x * 4 + c]));
                    sum += static_cast<uint64_t>(delta);
                    largest = std::max(largest, delta);
                }
                if (largest > 2) ++changed;
            }
        }
        if constexpr (CoverageEnabled) {
            if (first >= 0) {
                left = std::min(left, first);
                right = std::max(right, last);
                if (top == height) top = y;
                bottom = y;
            }
        }
    }
#if WMOTION_METRICS_SSE2
    alignas(16) uint64_t totals[2];
    alignas(16) uint32_t counts[4];
    if constexpr (CoverageEnabled) {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(counts), coveredCounts);
        for (uint32_t count : counts) covered += count;
    }
    if constexpr (DifferenceEnabled) {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(totals), sums);
        sum += totals[0] + totals[1];
        _mm_storeu_si128(reinterpret_cast<__m128i*>(counts), changedCounts);
        for (uint32_t count : counts) changed += count;
    }
#endif
    // Per-lane pixel counts fit 32 bits at the host's 4096x4096 limit; totals use 64 bits.
    const uint64_t total = static_cast<uint64_t>(width) * static_cast<uint64_t>(height);
    if constexpr (CoverageEnabled) {
        out.fCoverage.fFraction = static_cast<double>(covered) / static_cast<double>(total);
        out.fCoverage.fEmpty = covered == 0;
        if (covered) {
            out.fCoverage.fLeft = left;
            out.fCoverage.fTop = top;
            out.fCoverage.fRight = right + 1;
            out.fCoverage.fBottom = bottom + 1;
        }
    }
    if constexpr (DifferenceEnabled) {
        const double pixels = static_cast<double>(width) * static_cast<double>(height);
        out.fPrevious.fMeanDiff = static_cast<double>(sum) / (pixels * 4.0 * 255.0);
        out.fPrevious.fChangedFraction = static_cast<double>(changed) / pixels;
    }
    return out;
}
}  // namespace

FrameMetrics MeasureFrame(const SkPixmap& frame, uint32_t background, const SkPixmap* previous) {
    return previous ? measure<true, true>(frame, background, previous)
                    : measure<true, false>(frame, background, nullptr);
}

Coverage MeasureCoverage(const SkPixmap& frame, uint32_t background) {
    return measure<true, false>(frame, background, nullptr).fCoverage;
}

Difference MeasureDifference(const SkPixmap& a, const SkPixmap& b) {
    return measure<false, true>(a, 0, &b).fPrevious;
}
}  // namespace wmr
