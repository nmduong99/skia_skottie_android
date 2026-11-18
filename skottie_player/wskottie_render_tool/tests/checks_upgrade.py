"""Behavior added by the paired m151 -> m160 upgrade."""

import copy
import os

import harness as h
from harness import expect


def render(ctx, name, document, fonts=None):
    job = h.render_job(ctx.ws.job(document), fonts=fonts or [],
                       frames={"times": [0.0]}, background="#00000000")
    out = ctx.ws.out(name)
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", out)
    expect(code == 0, "%s: exit %d: %s" % (name, code, err.strip()))
    report = h.read_report(out)
    expect(report["ok"] and not report["log"], "%s: %r" % (name, report["log"]))
    return report["frames"][0], h.load_rgba(os.path.join(out, "frames", "0000.png"))


def document_tracking(ctx):
    document = h.read_json(h.fixture("text-only.json"))
    text = document["layers"][0]["t"]["d"]["k"][0]["s"]
    text.update(t="ABCD", tr=0)
    fonts = [h.font_entry("probe-font")]
    zero, _ = render(ctx, "upgrade-tracking-zero", document, fonts)
    text["tr"] = 250
    tracked, _ = render(ctx, "upgrade-tracking-250", document, fonts)
    width = lambda frame: frame["bounds"][2] - frame["bounds"][0]
    delta = width(tracked) - width(zero)
    # Tracking is in thousandths of an em, applied between four glyphs at size 84.
    expect(abs(delta - 63) <= 2, "tracking width delta is %r, expected 63 +/- 2" % delta)
    return "document tr=250 increases ABCD width by %d pixels; measure API remains zero-tracking" % delta


def color_overlay(ctx):
    document = h.read_json(h.fixture("transparent-rect.json"))
    base_frame, base_image = render(ctx, "upgrade-overlay-base", document)
    styled = copy.deepcopy(document)
    style = {"ty": 7, "c": {"a": 0, "k": [0, 1, 0, 1]},
             "so": {"a": 0, "k": 100}}
    styled["layers"][0]["sy"] = [style]
    green_frame, green_image = render(ctx, "upgrade-overlay-green", styled)
    expect(green_frame["bounds"] == base_frame["bounds"], "overlay changed coverage bounds")
    expect(green_image.getpixel((180, 120)) == (0, 255, 0, 255), "overlay did not recolor center")
    expect(green_image.getchannel("A").tobytes() == base_image.getchannel("A").tobytes(),
           "opaque overlay changed source alpha")
    style["so"]["k"] = 0
    _, unchanged = render(ctx, "upgrade-overlay-zero", styled)
    expect(unchanged.tobytes() == base_image.tobytes(), "zero-opacity overlay changed pixels")
    return "style 7 recolors at 100%, preserves alpha/bounds, and leaves pixels unchanged at 0%"


def zero_glyph_runs(ctx):
    document = h.read_json(h.fixture("text-only.json"))
    document["layers"][0]["t"]["d"]["k"][0]["s"]["t"] = "\u200e\u200f"
    _, image = render(ctx, "upgrade-zero-glyph", document, [h.font_entry("probe-font")])
    expect(image.getchannel("A").getbbox() is None, "bidi control characters drew visible pixels")
    return "bidi controls shape to invisible content without errors or a crash"


CHECKS = [("Document tracking", document_tracking),
          ("Color Overlay style", color_overlay),
          ("Zero-glyph runs", zero_glyph_runs)]
