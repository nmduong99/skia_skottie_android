// Run from the checkout root. Every frame below uses the same animation at the same time.
#include "include/core/SkBitmap.h"
#include "include/core/SkCanvas.h"
#include "include/core/SkData.h"
#include "skottie_player/wmotion_core/AnimationBuilder.h"
#include "skottie_player/wskottie_render_tool/src/HostLog.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <limits>

namespace {
void require(bool ok, const char* message) {
    if (!ok) {
        fprintf(stderr, "FAIL H35A %s\n", message);
        std::exit(1);
    }
}

sk_sp<SkImage> tile(SkColor color) {
    SkBitmap bitmap;
    bitmap.allocN32Pixels(12, 12);
    bitmap.eraseColor(color);
    return bitmap.asImage();
}

SkBitmap frame(skottie::Animation& animation) {
    SkBitmap bitmap;
    bitmap.allocN32Pixels(128, 96);
    bitmap.eraseColor(SK_ColorTRANSPARENT);
    SkCanvas canvas(bitmap);
    animation.seekFrameTime(0.5);
    animation.render(&canvas);
    return bitmap;
}

// The bottom portion of the fixture contains only the text layer.
std::vector<uint32_t> lettering(const SkBitmap& frame) {
    std::vector<uint32_t> pixels;
    for (int y = 40; y < frame.height(); ++y) {
        const auto* row = frame.getAddr32(0, y);
        pixels.insert(pixels.end(), row, row + frame.width());
    }
    return pixels;
}
}  // namespace

int main() {
    auto resources = sk_make_sp<wmotion::Resources>();
    auto serif = wmotion::FontManager()->makeFromFile(
            "skottie_player/wskottie_render_tool/tests/fixtures/fonts/NotoSerif-Regular.ttf");
    auto blocks = wmotion::FontManager()->makeFromFile("resources/fonts/ahem.ttf");
    require(serif && blocks, "fixture fonts");
    resources->setFont("serif", serif);
    resources->setFont("blocks", blocks);
    resources->imageSlot("original")->setImage(tile(SK_ColorMAGENTA));
    resources->imageSlot("replacement")->setImage(tile(SK_ColorYELLOW));
    auto log = sk_make_sp<wmr::HostLog>();
    auto observer = sk_make_sp<wmotion::LayerObserver>(log);
    auto hooks = sk_make_sp<wmotion::RuntimeHooks>();
    auto json = SkData::MakeFromFileName(
            "skottie_player/wskottie_render_tool/tests/fixtures/runtime-hooks.json");
    require(json != nullptr, "fixture document");
    auto animation = wmotion::BuildAnimation(static_cast<const char*>(json->data()),
                                             json->size(),
                                             resources,
                                             log,
                                             observer,
                                             nullptr,
                                             hooks);
    require(animation != nullptr, "build fixture");
    require(hooks->listSlots() ==
                    R"([{"type":"color","id":"ink"},{"type":"image","id":"photo"},{"type":"scalar","id":"opacity"},{"type":"text","id":"caption"},{"type":"vec2","id":"center"}])",
            "five typed slots");
    require(hooks->listMarkers() ==
                    R"([{"name":"cut \"A\" 🎬","startSeconds":0.5,"durationSeconds":0.5},{"name":"cut \"A\" 🎬","startSeconds":0,"durationSeconds":0}])",
            "marker order, duplicate names, escaping, timing from nonzero in-point and malformed entry");
    auto read = [&](const char* kind, const char* id) {
        return hooks->getValue(kind, SkString(id), resources.get());
    };
    using json11::Json;
    require(read("color", "ink") == Json("#FFFF0000") && read("scalar", "opacity") == Json(100) &&
                    read("vec2", "center") == Json(Json::array{20, 20}) &&
                    read("image", "photo") == Json("original") && !read("text", "photo"),
            "typed getters");
    const auto initial = read("text", "caption");
    require(initial && (*initial)["fontName"] == "serif" && (*initial)["ascent"] == -12,
            "authored text value");
    Json::object patch{
            {"text", "Hi"},
            {"fontSize", 18},
            {"fontName", "blocks"},
            {"fontFamily", "Ahem"},
            {"minFontSize", 8},
            {"maxFontSize", 24},
            {"maxLines", 2},
            {"lineHeight", 20},
            {"lineShift", 1},
            {"ascent", -12},
            {"tracking", 50},
            {"box", Json::array{2, 40, 110, 48}},
            {"horizontalAlign", 2},
            {"verticalAlign", 3},
            {"resizePolicy", 2},
            {"lineBreakPolicy", 0},
            {"direction", 1},
            {"capitalization", 1},
            {"locale", "vi"},
            {"fillColor", "#FE12ABCD"},
            {"hasFill", true},
            {"strokeColor", "#80214365"},
            {"strokeWidth", 2},
            {"hasStroke", true},
            {"strokeJoin", 1},
            {"paintOrder", 1},
            {"decorator",
             Json::object{{"name", "underline"}, {"color", "#FF112233"}, {"thickness", 1}}}};
    const SkString caption("caption");
    auto set = [&](const Json& v) { return hooks->setValue("text", caption, v, resources.get()); };
    require(set(patch) && read("text", "caption") == Json(patch), "full text round trip");
    require(!set(Json::object{{"text", "discard"}, {"strokeJoin", 4}}) &&
                    read("text", "caption") == Json(patch),
            "invalid patches are atomic");
    require(set(Json::object{{"maxFontSize", 16}}) &&
                    (*read("text", "caption"))["maxFontSize"] == 16,
            "independent auto-size limit");
    require(set(Json::object{{"hasFill", false}, {"hasStroke", false}}), "disable paints");
    auto noPaint = lettering(frame(*animation));
    require(std::all_of(noPaint.begin(), noPaint.end(), [](auto p) { return p == 0; }),
            "hide painted text");
    require(set(*initial) && read("text", "caption") == initial, "restore authored value");
    require(hooks->setVec2(SkString("center"), 22, 20) &&
                    frame(*animation).getColor(27, 20) == SK_ColorRED,
            "set before first draw");
    require(hooks->setVec2(SkString("center"), 20, 20), "reset center");
    auto before = frame(*animation);
    require(before.getColor(20, 20) == SK_ColorRED && before.getColor(86, 22) == SK_ColorMAGENTA,
            "initial shape and image");
    require(hooks->setColor(SkString("ink"), SK_ColorGREEN) &&
                    frame(*animation).getColor(20, 20) == SK_ColorGREEN,
            "live color");
    require(hooks->setScalar(SkString("opacity"), 50) &&
                    SkColorGetA(frame(*animation).getColor(20, 20)) == 128,
            "live scalar");
    require(hooks->setVec2(SkString("center"), 46, 20), "set vec2");
    auto moved = frame(*animation);
    require(moved.getColor(20, 20) == 0 && SkColorGetA(moved.getColor(46, 20)) == 128, "live vec2");
    require(hooks->setImage(SkString("photo"), "replacement", resources.get()) &&
                    frame(*animation).getColor(86, 22) == SK_ColorYELLOW,
            "live image rebinding");
    require(read("image", "photo") == Json("replacement") &&
                    read("color", "ink") == Json("#FF00FF00") &&
                    read("scalar", "opacity") == Json(50) &&
                    read("vec2", "center") == Json(Json::array{46, 20}),
            "live getter readback");
    resources->imageSlot("replacement")->setImage(tile(SK_ColorCYAN));
    require(frame(*animation).getColor(86, 22) == SK_ColorCYAN, "rebound image remains live");

    resources->imageSlot("replacement")->setImage(nullptr);
    require(frame(*animation).getColor(86, 22) == 0, "removed registration clears rebound image");

    const SkString id("caption");
    auto previous = lettering(before);
    auto textChange = [&](wmotion::TextSlotEdit edit, const char* label) {
        require(hooks->setText(id, edit, resources.get()), label);
        auto pixels = lettering(frame(*animation));
        require(previous != pixels, label);
        previous = std::move(pixels);
    };
    textChange({.text = "Hi\nA"}, "text characters");
    require(hooks->setText(id, {.text = "Hi\r\nA"}, resources.get()) &&
                    previous == lettering(frame(*animation)),
            "newline normalization");
    textChange({.fontName = "blocks"}, "registered typeface");
    textChange({.size = 20}, "text size");
    textChange({.box = SkRect::MakeXYWH(12, 42, 100, 44)}, "text box");
    textChange({.horizontalAlign = 2}, "horizontal alignment");
    textChange({.verticalAlign = 7}, "vertical alignment");
    require(!hooks->setText(id, {.text = "discard", .fontName = "missing"}, resources.get()) &&
                    !hooks->setText(id, {.horizontalAlign = 3}, resources.get()) &&
                    !hooks->setText(SkString("ink"), {}, resources.get()) &&
                    previous == lettering(frame(*animation)),
            "rejected text edits are atomic");
    require(!hooks->setColor(id, SK_ColorBLACK) && !hooks->setScalar(id, 1) &&
                    !hooks->setScalar(SkString("opacity"),
                                      std::numeric_limits<float>::infinity()) &&
                    !hooks->setVec2(id, 1, 2) &&
                    !hooks->setImage(id, "replacement", resources.get()) &&
                    !hooks->setImage(SkString("photo"), "missing", resources.get()),
            "typed failures");
    require(hooks->setText(id, {.text = ""}, resources.get()), "clear text");
    auto cleared = lettering(frame(*animation));
    require(std::all_of(cleared.begin(), cleared.end(), [](uint32_t pixel) { return pixel == 0; }),
            "clearing the text removes all glyph pixels");
    puts("five live slots and both listings, one build, fixed-time CPU pixel readback");
}
