"""Acceptance checks 1 and 3 to 10 of the host render tool contract (v1)."""

import os

import harness as h
from harness import expect

TITLE = "Giày thể thao nữ đế êm, thoáng khí"
SQUARE = os.path.join(h.CONTRACT_SAMPLES, "images", "square.png")

# Colors in the Android contract's sample and in the test pictures.
def is_title_ink(r, g, b, a):     return r < 90 and g < 100 and b < 120
def is_near_white(r, g, b, a):    return r >= 250 and g >= 250 and b >= 250
def is_mark_red(r, g, b, a):      return r > 200 and g < 70 and b < 70
def is_mark_green(r, g, b, a):    return g > 150 and r < 90 and b < 90
def is_mark_blue(r, g, b, a):     return b > 200 and r < 90 and g < 100


def sample_job(ctx, name, times, font=True, image=True, scale=0.5):
    job = h.render_job(h.ANDROID_SAMPLE, frames={"times": times}, scale=scale)
    if font:
        job["fonts"] = [h.font_entry("brand-regular")]
    if image:
        job["images"] = [{"assetId": "img_product", "file": SQUARE}]
    out = ctx.ws.out(name)
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", out)
    expect(code == 0, "render exited %d: %s" % (code, err.strip()))
    return out, h.read_report(out)


def title_ink(out, index=0, scale=0.5):
    image = h.load_rgba(os.path.join(out, "frames", "%04d.png" % index))
    # The title's 960x220 box spans y 90..310 on the canvas; stay above the badge.
    box = image.crop((0, int(90 * scale), image.width, int(285 * scale)))
    return h.matching_box(box, is_title_ink)[0]


def check_01_version(ctx):
    version = ctx.tool.version()
    expect(version.get("contract") == 1, "contract is %r" % version.get("contract"))
    expect(version.get("skiaMilestone") == 151, "milestone is %r" % version.get("skiaMilestone"))
    commit = version.get("forkCommit", "")
    expect(len(commit.split("-")[0]) == 40, "forkCommit %r is not a commit hash" % commit)
    expect(version.get("unicodeBackend"), "unicodeBackend is empty")
    expect(version.get("backend") == "cpu", "backend is %r" % version.get("backend"))
    note = " (built from a tree with uncommitted changes)" if commit.endswith("-dirty") else ""
    return "commit %s, unicode %s%s" % (commit[:12], version["unicodeBackend"], note)


def check_03_load_only(ctx):
    out, report = sample_job(ctx, "ac03", [], font=False, image=False)
    doc = report["document"]
    facts = (doc["width"], doc["height"], doc["frameRate"], doc["durationSeconds"],
             doc["frameCount"])
    expect(report["ok"] and facts == (1080, 1920, 30.0, 3.0, 90), "document facts %r" % (facts,))
    expect(report["frames"] == [] and report["loop"] is None, "frames were rendered")
    expect(not h.image_files(out), "image files were written")
    return "1080x1920, 30 fps, 3.0 s, 90 frames, no images"


def check_04_fonts(ctx):
    out, report = sample_job(ctx, "ac04", [2.0])
    ink = title_ink(out)
    expect(ink > 500, "only %d title pixels drawn" % ink)
    expect(report["fonts"] == [{"name": "brand-regular", "source": "registered"}],
           "fonts %r" % report["fonts"])

    measure_out = ctx.ws.out("ac04-measure")
    job = {"contract": 1, "fonts": [h.font_entry("brand-regular")], "items": [{
        "id": "title", "fontName": "brand-regular", "text": TITLE, "fontSize": 84,
        "lineHeight": 100.8, "boxWidth": 960, "boxHeight": 220, "align": 2, "resize": 2}]}
    code, _, err = ctx.tool.run("measure", "--job", ctx.ws.job(job), "--out", measure_out)
    expect(code == 0, "measure exited %d: %s" % (code, err.strip()))
    item = h.read_json(os.path.join(measure_out, "measure.json"))["items"][0]
    expect(item["ok"] and item["missingGlyphs"] == 0, "measure %r" % item)
    inside = (item["left"] >= -0.5 and item["top"] >= -0.5 and item["right"] <= 960.5 and
              item["bottom"] <= 220.5)
    expect(inside, "bounds %r leave the 960x220 box" % item)
    return "%d title pixels; measured %.0fx%.0f in the box, %d lines, 0 missing glyphs" % (
        ink, item["right"] - item["left"], item["bottom"] - item["top"], item["lineCount"])


def check_05_no_system_fonts(ctx):
    out, report = sample_job(ctx, "ac05", [2.0], font=False)
    expect(report["ok"], "creation failed without a font")
    expect(title_ink(out) == 0, "text was drawn without a font: a fallback font is in use")
    image = h.load_rgba(os.path.join(out, "frames", "0000.png"))
    expect(h.matching_box(image, is_near_white)[0] > 10000, "the card shape did not render")
    expect(report["fonts"] == [{"name": "brand-regular", "source": "missing"}],
           "fonts %r" % report["fonts"])
    entries = [e for e in report["log"] if e["source"] == "tool" and "brand-regular" in e["message"]]
    expect(entries, "no tool log entry names the missing font")
    return "no title pixels, shapes drawn, %d tool log entries for brand-regular" % len(entries)


def check_06_images(ctx):
    out, report = sample_job(ctx, "ac06", [2.0])
    image = h.load_rgba(os.path.join(out, "frames", "0000.png"))
    red, green, blue = (h.centroid(image, p) for p in (is_mark_red, is_mark_green, is_mark_blue))
    expect(red[0] and blue[0], "corner marks not found (%d red, %d blue)" % (red[0], blue[0]))
    # Red is the picture's top-left mark and blue its bottom-left one. The badge hides most of
    # the green top-right mark at this time, so green only has to be on the right if it shows.
    middle = image.width / 2
    upright = (red[1] < middle - 50 and abs(blue[1] - red[1]) < 10 and blue[2] - red[2] > 50 and
               (green[0] == 0 or green[1] > middle + 50))
    expect(upright, "picture is rotated or mirrored: red %r green %r blue %r" % (red, green, blue))
    expect(report["images"][0]["source"] == "registered", "images %r" % report["images"])

    out, report = sample_job(ctx, "ac06-missing", [2.0], image=False)
    row = report["images"][0]
    expect(row["source"] == "missing" and row["width"] is None, "images %r" % report["images"])
    bare = h.load_rgba(os.path.join(out, "frames", "0000.png"))
    expect(h.centroid(bare, is_mark_red)[0] == 0, "a picture was drawn without an image")
    expect(h.matching_box(bare, is_near_white)[0] > 10000, "the card shape did not render")
    return "picture upright at 2.0 s; without it the asset is missing and shapes still draw"


def check_07_time(ctx):
    out, _ = sample_job(ctx, "ac07", [0.0, 0.3, 2.0])
    start, arriving, settled = (h.load_rgba(os.path.join(out, "frames", "%04d.png" % i))
                                for i in range(3))
    white_start = h.matching_box(start, is_near_white)[0]
    white_settled = h.matching_box(settled, is_near_white)[0]
    expect(white_start == 0, "card visible at 0.0 s (%d white pixels)" % white_start)
    expect(h.centroid(start, is_mark_red)[0] == 0, "product visible at 0.0 s")
    expect(white_settled > 50000, "card not settled at 2.0 s (%d white pixels)" % white_settled)
    expect(h.centroid(settled, is_mark_red)[0] > 0, "product not visible at 2.0 s")
    moving = (h.mean_difference(arriving, start), h.mean_difference(arriving, settled))
    expect(min(moving) > 0.5, "frame at 0.3 s is not between the two states %r" % (moving,))
    return "hidden at 0.0 s, arriving at 0.3 s, settled at 2.0 s"


def check_08_determinism(ctx):
    job = os.path.join(ctx.ws.samples, "job-product-launch.json")
    runs = []
    for name in ("ac08-a", "ac08-b"):
        out = ctx.ws.out(name)
        code, _, err = ctx.tool.run("render", "--job", job, "--out", out)
        expect(code == 0, "render exited %d: %s" % (code, err.strip()))
        runs.append(out)
    names = [os.path.relpath(p, runs[0]) for p in h.image_files(runs[0])]
    expect(names == [os.path.relpath(p, runs[1]) for p in h.image_files(runs[1])],
           "the two runs wrote different files")
    for name in names:
        with open(os.path.join(runs[0], name), "rb") as a, open(os.path.join(runs[1], name), "rb") as b:
            expect(a.read() == b.read(), "%s differs between two runs" % name)
    reports = []
    for out in runs:
        with open(os.path.join(out, "report.json"), encoding="utf-8") as f:
            reports.append([line for line in f if '"timings"' not in line])
    expect(reports[0] == reports[1], "reports differ outside timings")
    return "%d PNG files byte-identical, reports equal apart from timings (single worker)" % len(names)


def check_09_scale(ctx):
    small_out, report = sample_job(ctx, "ac09-quarter", [2.0], scale=0.25)
    full_out, _ = sample_job(ctx, "ac09-full", [2.0], scale=1)
    small = h.load_rgba(os.path.join(small_out, "frames", "0000.png"))
    expect(small.size == (270, 480), "frame is %dx%d" % small.size)
    expect((report["output"]["width"], report["output"]["height"]) == (270, 480), "report output")
    full = h.load_rgba(os.path.join(full_out, "frames", "0000.png"))
    reduced = full.resize((270, 480), resample=h.Image.BOX)
    difference = h.mean_difference(small, reduced)
    expect(difference < 4.0, "quarter frame is not the whole composition (difference %.2f)"
           % difference)
    return "270x480, whole composition (mean difference from the reduced full frame %.2f/255)" % difference


def check_10_contact_sheet(ctx):
    out = ctx.ws.out("ac10")
    job = os.path.join(ctx.ws.samples, "job-product-card.json")
    code, _, err = ctx.tool.run("render", "--job", job, "--out", out)
    expect(code == 0, "render exited %d: %s" % (code, err.strip()))
    report = h.read_report(out)
    expect(report["sheets"] == ["sheet-01.png"], "sheets %r" % report["sheets"])
    sheet = h.load_rgba(os.path.join(out, "sheet-01.png"))
    expect(max(sheet.size) <= 1568, "sheet is %dx%d" % sheet.size)

    # The first cell's label strip starts at the gutter: dark ground with light glyph dots.
    strip_rows = 0
    while sheet.getpixel((9, 8 + strip_rows))[:3] in ((0x20, 0x20, 0x20), (0xF0, 0xF0, 0xF0)):
        strip_rows += 1
    expect(strip_rows >= 14, "label strip is %d pixels tall" % strip_rows)
    strip = sheet.crop((8, 8, 8 + 200, 8 + strip_rows))
    light = h.matching_box(strip, lambda r, g, b, a: (r, g, b) == (0xF0, 0xF0, 0xF0))
    expect(light[0] > 100 and light[4] - light[2] >= 7, "label glyphs missing or too small")

    many = h.render_job(os.path.join(ctx.ws.samples, "wmotion-product-card.json"),
                        fonts=[h.font_entry("probe-font")],
                        images=[{"assetId": "square", "file": SQUARE}],
                        frames={"count": 30}, scale=0.25,
                        outputs={"frames": False, "sheet": {"columns": 4, "maxEdge": 1568}})
    out = ctx.ws.out("ac10-overflow")
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(many), "--out", out)
    expect(code == 0, "render exited %d: %s" % (code, err.strip()))
    sheets = h.read_report(out)["sheets"]
    expect(sheets[:2] == ["sheet-01.png", "sheet-02.png"], "sheets %r" % sheets)
    for name in sheets:
        size = h.load_rgba(os.path.join(out, name)).size
        expect(max(size) <= 1568, "%s is %dx%d" % (name, size[0], size[1]))
    return "12 frames on one %dx%d sheet, %d-pixel label strip; 30 frames continue on %d sheets" % (
        sheet.size[0], sheet.size[1], strip_rows, len(sheets))


CHECKS = [
    (1, "Version", check_01_version),
    (3, "Load only", check_03_load_only),
    (4, "Fonts", check_04_fonts),
    (5, "No system fonts", check_05_no_system_fonts),
    (6, "Images", check_06_images),
    (7, "Time", check_07_time),
    (8, "Determinism", check_08_determinism),
    (9, "Scale", check_09_scale),
    (10, "Contact sheet", check_10_contact_sheet),
]
