"""Exercise H40 through the shipped job interface, including edits before the first seek."""
from pathlib import Path

import harness as h


def patch(kind, sid, value):
    return {"type": kind, "id": sid, "value": value}


def render(ctx, doc, edits=(), fonts=None, times=(0,), images=()):
    fonts = [h.font_entry("serif")] if fonts is None else fonts
    job = h.render_job(ctx.ws.job(doc), frames={"times": list(times)}, fonts=fonts,
                       slots=list(edits), images=list(images))
    out = Path(ctx.ws.out("h40"))
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", str(out))
    h.expect(code == 0, err)
    report = h.read_report(out)
    return report, [h.load_rgba(out / row["file"]) for row in report["frames"]]


def document():
    return h.read_json(h.fixture("runtime-hooks.json"))


def ascent(ctx):
    for pct in (None, 75):
        for change_font in (False, True):
            doc = document()
            fonts = [h.font_entry("serif"), {"name": "blocks", "file": str(Path(h.ROOT) / "resources/fonts/ahem.ttf")}]
            entry = doc["fonts"]["list"][0]
            if pct is None:
                entry.pop("ascent")
            doc["fonts"]["list"].append(dict(entry, fName="blocks", fFamily="Ahem"))
            value = {"fontSize": 24, "text": "Hi\nA"}
            if change_font:
                value.update(fontName="blocks", fontFamily="Ahem")
                if pct is not None:
                    value["ascentPercent"] = pct
            _, live = render(ctx, doc, [patch("text", "caption", value)], fonts)
            for prop in [doc["slots"]["caption"]["p"], doc["layers"][0]["t"]["d"]]:
                prop["k"][0]["s"].update(s=24, lh=30, t="Hi\rA",
                                         f="blocks" if change_font else "serif")
            _, rebuilt = render(ctx, doc, fonts=fonts)
            h.expect(live[0].tobytes() == rebuilt[0].tobytes(),
                     f"slot/rebuild mismatch for ascent={pct}, font change={change_font}")
    return "four multiline pixel comparisons, with and without declared ascent"


def fallback(ctx):
    fonts = [{"name": "serif", "file": str(Path(h.ROOT) / "resources/fonts/ahem.ttf")},
             dict(h.font_entry("second"), fallback=True)]
    doc = document()

    def pixels(text, fonts):
        return render(ctx, doc, [patch("text", "caption", {"text": text})], fonts)[1][0].tobytes()

    h.expect(pixels("A", fonts) == pixels("A", fonts[:1]), "available glyph must use primary")
    h.expect(pixels("ế", fonts) != pixels("ế", fonts[:1]), "missing glyph must use fallback")
    item = dict(id="item", fontName="serif", text="Aế", fontSize=24, lineHeight=30,
                boxWidth=100, boxHeight=80)
    missing = []
    for entries in [fonts[:1], fonts]:
        job = ctx.ws.job(dict(contract=1, fonts=entries, items=[item]))
        out = Path(ctx.ws.out("h40-measure"))
        code, _, err = ctx.tool.run("measure", "--job", job, "--out", str(out))
        h.expect(code == 0, err)
        missing.append(h.read_json(out / "measure.json")["items"][0]["missingGlyphs"])
    h.expect(missing == [1, 0], f"missing glyphs {missing}")
    return "Ahem primary preserved, explicit fallback supplies Vietnamese glyph in render and measure"


def decorators(ctx):
    doc = document()
    spec = dict(name="progressUnderline", color="#FF00FF00", thickness=2, offset=1,
                startSeconds=0, endSeconds=1)
    edits = [patch("text", "caption", {"text": "AB CD\nEF", "decorator": spec})]
    report, frames = render(ctx, doc, edits, times=[1, 0, 0.5, 1])
    h.expect(report["markers"] == [
        dict(name='cut "A" 🎬', startSeconds=0.5, durationSeconds=0.5),
        dict(name='cut "A" 🎬', startSeconds=0, durationSeconds=0)], "marker inventory")
    counts = [h.matching_box(frame, lambda r, g, b, a: g > 180 and r < 50 and b < 50)[0]
              for frame in frames]
    h.expect(counts[1] == 0 < counts[2] < counts[0] == counts[3], f"underline coverage {counts}")
    spec = dict(name="underline", color="#FF00FF00", thickness=2, offset=1)
    edits[0]["value"]["decorator"] = spec
    _, plain = render(ctx, doc, edits)
    h.expect(plain[0].tobytes() == frames[0].tobytes(), "complete underline")
    return "markers, fixed underline and multiline karaoke at four out-of-order seeks"


def slots(ctx):
    edits = [patch("vec2", "center", [35, 24]), patch("scalar", "opacity", 50),
             patch("color", "ink", "#FF00FF00"), patch("image", "photo", "demo"),
             patch("text", "caption", {"text": "H40", "fillColor": "#FF00FFFF"})]
    images = [dict(assetId="demo", file=str(Path(ctx.ws.samples) / "images/square.png"))]
    report, frames = render(ctx, document(), edits, images=images)
    frame = frames[0]
    h.expect(frame.getpixel((35, 24)) == (0, 128, 0, 255) and frame.getpixel((20, 20))[:3] == (0, 0, 0),
             "moved half-opacity green shape")
    h.expect(h.matching_box(frame, lambda r,g,b,a: r == 0 and g > 128 and b > 128)[0] > 0, "text patch")
    h.expect("demo" not in report["unusedImages"] and frame.crop((80,16,92,28)).getbbox() is not None
             and len(frame.crop((80,16,92,28)).getcolors()) > 1, "bound image")
    for edit in [patch("color", "caption", "#FFFFFFFF"), patch("text", "caption", {"bad": 1})]:
        job = h.render_job(ctx.ws.job(document()), slots=[edit], fonts=[h.font_entry("serif")])
        code, _, _ = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", ctx.ws.out("h40-bad"))
        h.expect(code == 2 and not h.read_report(ctx.ws.out("h40-bad"))["ok"], "invalid edit")
    return "all five typed edits before seek, invalid type and field rejected"


CHECKS = [("Slot jobs", slots), ("Text ascent", ascent), ("Fallback", fallback),
          ("Decorators and markers", decorators)]


def highlight_scene(ctx):
    from PIL import Image
    doc = document()
    doc["layers"] = [doc["layers"][0], doc["layers"][2]]
    doc["layers"][1]["ks"] = {}
    doc["assets"] = [{"id": "picture", "w": 128, "h": 96, "p": "", "u": ""}]
    path = Path(ctx.ws.jobs) / "backdrop.png"
    image = Image.new("RGB", (128, 96))
    image.putdata([(16 if x % 8 < 4 else 64, 20, 70 + y) for y in range(96) for x in range(128)])
    image.save(path)
    return doc, [dict(assetId="picture", file=str(path))]


def highlight(ctx):
    doc, images = highlight_scene(ctx)
    value = dict(text="AB  CD\nEF", fontSize=18)
    def draw(opacity, name=None):
        doc["layers"][0]["ks"] = {"o": {"k": opacity}}
        edit = dict(value)
        if name:
            edit["decorator"] = dict(name=name, color="#FF00FF00", padding=2, radius=2)
        report, frames = render(ctx, doc, [patch("text", "caption", edit)], images=images)
        skipped = [entry for entry in report["log"] if "highlight skipped" in entry["message"]]
        return frames[0], skipped
    opaque, _ = draw(100)
    skipped, logs = draw(100, "wordHighlight")
    h.expect(opaque.tobytes() == skipped.tobytes() and len(logs) == 1, "unisolated skip + log")
    bare, _ = draw(80)
    word, logs = draw(80, "wordHighlight")
    line, line_logs = draw(80, "lineHighlight")
    h.expect(not logs and not line_logs, "isolated highlights should draw")
    def greens(image):
        return {(x,y) for y in range(image.height) for x in range(image.width)
                if image.getpixel((x,y))[1] > 170 and image.getpixel((x,y))[0] < 32}
    word_box, line_box = greens(word), greens(line)
    h.expect(len(word_box) > 80 and len(line_box - word_box) > 10, "word gaps and line highlight")
    white = [(x,y) for y in range(96) for x in range(128)
             if opaque.getpixel((x,y))[:3] == (255, 255, 255)]
    h.expect(len(white) > 15 and all(word.getpixel(p) == bare.getpixel(p) for p in white),
             "highlight stays behind glyph interiors")
    h.expect(bare.crop((0,0,128,35)).tobytes() == word.crop((0,0,128,35)).tobytes(),
             "background image outside the boxes is intact")
    return "word/line DstOver on patterned image, glyph interiors intact, unisolated skip + log"


CHECKS.append(("Highlight isolation", highlight))
