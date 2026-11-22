#pragma once
#include <vector>
#include "include/core/SkFontMgr.h"
#include "include/core/SkTypeface.h"

namespace wmotion {
// Only character fallback is exposed. A missing primary registration stays missing.
sk_sp<SkFontMgr> CharacterFallback(std::vector<sk_sp<SkTypeface>> faces,
                                   sk_sp<SkFontMgr> system = nullptr);
}  // namespace wmotion
