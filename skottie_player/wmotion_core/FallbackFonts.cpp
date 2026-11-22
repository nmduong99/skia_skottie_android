#include "skottie_player/wmotion_core/FallbackFonts.h"
#include "include/core/SkData.h"
#include "include/core/SkStream.h"

namespace wmotion {
namespace {
class CharacterManager final : public SkFontMgr {
public:
    CharacterManager(std::vector<sk_sp<SkTypeface>> faces, sk_sp<SkFontMgr> system)
            : fFaces(std::move(faces)), fSystem(std::move(system)) {}

private:
    sk_sp<SkTypeface> onMatchFamilyStyleCharacter(const char name[],
                                                  const SkFontStyle& style,
                                                  const char* languages[],
                                                  int count,
                                                  SkUnichar character) const override {
        for (const auto& face : fFaces) {
            if (face->unicharToGlyph(character))
                return face;
        }
        return fSystem ? fSystem->matchFamilyStyleCharacter(
                                 name, style, languages, count, character)
                       : nullptr;
    }
    int onCountFamilies() const override { return 0; }
    void onGetFamilyName(int, SkString*) const override {}
    sk_sp<SkFontStyleSet> onCreateStyleSet(int) const override { return nullptr; }
    sk_sp<SkFontStyleSet> onMatchFamily(const char[]) const override { return nullptr; }
    sk_sp<SkTypeface> onMatchFamilyStyle(const char[], const SkFontStyle&) const override {
        return nullptr;
    }
    sk_sp<SkTypeface> onLegacyMakeTypeface(const char[], SkFontStyle) const override {
        return nullptr;
    }
    sk_sp<SkTypeface> onMakeFromData(sk_sp<SkData>, int) const override { return nullptr; }
    sk_sp<SkTypeface> onMakeFromStreamIndex(std::unique_ptr<SkStreamAsset>, int) const override {
        return nullptr;
    }
    sk_sp<SkTypeface> onMakeFromStreamArgs(std::unique_ptr<SkStreamAsset>,
                                           const SkFontArguments&) const override {
        return nullptr;
    }
    sk_sp<SkTypeface> onMakeFromFile(const char[], int) const override { return nullptr; }
    const std::vector<sk_sp<SkTypeface>> fFaces;
    const sk_sp<SkFontMgr> fSystem;
};
}  // namespace

sk_sp<SkFontMgr> CharacterFallback(std::vector<sk_sp<SkTypeface>> faces, sk_sp<SkFontMgr> system) {
    if (faces.empty() && !system)
        return nullptr;
    return sk_make_sp<CharacterManager>(std::move(faces), std::move(system));
}
}  // namespace wmotion
