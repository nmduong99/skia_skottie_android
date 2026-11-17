"""Focused cases for the tool's hard rules. They complement the 20 contract checks."""

import os

import harness as h
from harness import expect


def rejected(ctx, label, job, name):
    out = ctx.ws.out(name)
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", out)
    expect(code == 2, "%s: exit %d, expected 2" % (label, code))
    report = h.read_report(out)
    expect(report["ok"] is False and report["error"], "%s: report %r" % (label, report))
    expect(not h.image_files(out), "%s: images were written" % label)


def rule_output_directory(ctx):
    out = ctx.ws.out("rule-clean")
    os.makedirs(os.path.join(out, "frames"))
    stale = [os.path.join(out, "frames", "0099.png"), os.path.join(out, "sheet-09.png")]
    kept = [os.path.join(out, "keep.txt"), os.path.join(out, "frames", "notes.txt"),
            os.path.join(out, "sheet-notes.png"), os.path.join(out, "other.png")]
    for path in stale + kept:
        with open(path, "w") as f:
            f.write("earlier run or somebody else's file\n")
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(h.render_job(h.ANDROID_SAMPLE)),
                                "--out", out)
    expect(code == 0, "render exited %d: %s" % (code, err.strip()))
    expect(not any(os.path.exists(p) for p in stale), "an earlier run's products remain")
    expect(all(os.path.exists(p) for p in kept), "a file the tool does not own was removed")
    return "earlier frames and sheets removed, four unrelated files untouched"


def rule_limits(ctx):
    sample = h.ANDROID_SAMPLE
    cases = [
        ("output wider than 4096", h.render_job(h.fixture("too-wide.json"), frames={"times": [0.0]})),
        ("more than 20000 times", h.render_job(sample, frames={"times": [0.0] * 20001})),
        ("count above the frame count", h.render_job(sample, frames={"count": 91})),
        ("count below 2", h.render_job(sample, frames={"count": 1})),
        ("scale 0", h.render_job(sample, scale=0)),
        ("scale above 1", h.render_job(sample, scale=1.5)),
    ]
    for index, (label, job) in enumerate(cases):
        rejected(ctx, label, job, "rule-limit-%d" % index)
    return "%d over-limit requests end with exit 2 and a report" % len(cases)


def rule_strict_job(ctx):
    sample = h.ANDROID_SAMPLE
    cases = [
        ("contract 2", dict(h.render_job(sample), contract=2)),
        ("two frame forms", h.render_job(sample, frames={"all": True, "count": 4})),
        ("no frame form", h.render_job(sample, frames={})),
        ("malformed background", h.render_job(sample, background="black")),
        ("unknown output field", h.render_job(sample, outputs={"frame": True})),
        ("font registered twice", h.render_job(
            sample, fonts=[h.font_entry("brand-regular"), h.font_entry("brand-regular")])),
        ("sheet too narrow for its columns", h.render_job(
            sample, frames={"count": 12}, scale=0.25,
            outputs={"frames": False, "sheet": {"columns": 16, "maxEdge": 256}})),
    ]
    for index, (label, job) in enumerate(cases):
        rejected(ctx, label, job, "rule-strict-%d" % index)
    return "%d invalid jobs end with exit 2 and a report" % len(cases)


def rule_text_lines(ctx):
    cases = [("one line", "Áo thun", 1), ("newline", "Dòng một\nDòng hai\nDòng ba", 3),
             ("carriage return", "Dòng một\rDòng hai", 2), ("both", "Dòng một\r\nDòng hai", 2),
             ("wrapped", "Giày thể thao nữ đế êm, thoáng khí", 2)]
    job = {"contract": 1, "fonts": [h.font_entry("probe-font")], "items": [
        {"id": label, "fontName": "probe-font", "text": text, "fontSize": 84, "lineHeight": 100.8,
         "boxWidth": 960, "boxHeight": 600, "align": 2, "resize": 0}
        for label, text, _ in cases]}
    out = ctx.ws.out("rule-lines")
    code, _, err = ctx.tool.run("measure", "--job", ctx.ws.job(job), "--out", out)
    expect(code == 0, "measure exited %d: %s" % (code, err.strip()))
    items = {i["id"]: i for i in h.read_json(os.path.join(out, "measure.json"))["items"]}
    for label, _, lines in cases:
        item = items[label]
        expect(item["lineCount"] == lines, "%s: lineCount %r, expected %d" % (
            label, item["lineCount"], lines))
        expect(item["missingGlyphs"] == 0, "%s: %d missing glyphs" % (label, item["missingGlyphs"]))
    return "line counts 1, 3, 2, 2, 2 for plain, newline, carriage return, both and wrapped text"


RULES = [
    ("Output directory", rule_output_directory),
    ("Limits", rule_limits),
    ("Strict job", rule_strict_job),
    ("Text lines", rule_text_lines),
]
