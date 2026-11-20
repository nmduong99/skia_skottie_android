"""H26 timestamp checks through the published render job/report interface."""

from pathlib import Path

import harness as h


def timeline(ctx, fps, ip, op, visible=()):
    document = h.read_json(h.fixture("transparent-rect.json"))
    document.update(w=1, h=1, fr=fps, ip=ip, op=op)
    layer = document["layers"][0]
    layer["ks"]["p"]["k"] = [0, 0, 0]
    document["layers"] = [dict(layer, ind=i + 1, ip=f, op=f + 1) for i, f in enumerate(visible)]
    return ctx.ws.job(document)


def render(ctx, name, path, times, images=False):
    job = h.render_job(path, frames={"times": times}, outputs={"frames": images})
    out = ctx.ws.out(name)
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", out)
    h.expect(code == 0, "%s: exit %d: %s" % (name, code, err))
    return h.read_report(out)["frames"]


def exhaustive(ctx):
    for fps in (12, 24, 25, 30, 60, 120):
        path = timeline(ctx, fps, 0, 20001)
        for offset in (0, 1e-9):
            # Include both endpoints while respecting the 20000-entry job limit.
            for start, stop in ((0, 20000), (20000, 20001)):
                indices = range(start, stop)
                name = "h26-grid-%s-%s-%s" % (fps, offset, start)
                rows = render(ctx, name, path, [(f + offset) / fps for f in indices])
                h.expect(len(rows) == len(indices), "%s: wrong row count" % name)
                for f, row in zip(indices, rows):
                    h.expect(row["frame"] == f, "%s: requested %d, got %d" % (name, f, row["frame"]))
    return "240012 labels across frames 0..20000, six rates, exact and +1e-9 frame"


def layer_boundaries(ctx):
    visible = (649, 672, 676)
    doc = timeline(ctx, 30, 0, 726, visible)
    # The offset used by the original H23 reproducer lost all three layer starts.
    rows = render(ctx, "h26-h23", doc, [(f + 0.0001) / 30 for f in range(726)], True)
    for f, row in enumerate(rows):
        pixel = h.load_rgba(Path(ctx.ws.out("h26-h23")) / row["file"]).getpixel((0, 0))
        h.expect(row["frame"] == f and pixel[:3] == ((255,) * 3 if f in visible else (0,) * 3),
                 "H23 requested %d, label %d, pixel %r" % (f, row["frame"], pixel))

    # Absolute binary32 sampling at frame 1000 rounds -1e-5 up but keeps -1e-4 below.
    ip = 328
    doc = timeline(ctx, 30, ip, ip + 726, [ip + 672])
    offsets = [-1, -0.0001, -0.00001, 0, 1e-9, 0.5, 1]
    rows = render(ctx, "h26-inpoint", doc, [(672 + d) / 30 for d in offsets], True)
    labels = [671, 671, 672, 672, 672, 672, 673]
    for row, expected in zip(rows, labels):
        pixel = h.load_rgba(Path(ctx.ws.out("h26-inpoint")) / row["file"]).getpixel((0, 0))
        h.expect(row["frame"] == expected and (pixel[0] == 255) == (expected == 672),
                 "offset timeline: expected %d, got %r / %r" % (expected, row, pixel))
    # At this fractional in-point the binary32 starts of frames 2 and 3 are 2 and 3.
    doc = timeline(ctx, 30, 2**-25, 10, [2])
    rows = render(ctx, "h26-fractional-ip", doc, [f / 30 for f in range(10)], True)
    h.expect([r["frame"] for r in rows] == list(range(10)), "fractional in-point labels")
    for f, row in enumerate(rows):
        pixel = h.load_rgba(Path(ctx.ws.out("h26-fractional-ip")) / row["file"]).getpixel((0, 0))
        h.expect((pixel[0] == 255) == (f == 2), "fractional in-point pixel at frame %d" % f)
    return "726 H23 labels/PNGs and 17 integer/fractional in-point boundary samples"



def number_tokens(ctx):
    doc = timeline(ctx, 30, 0, 726)
    # Include nested siblings, quoted delimiters, an escaped quote, and escaped member names.
    job = Path(ctx.ws.job(h.render_job(doc)))
    template = (r'{"contract":1,"document":"%s","outputs":{"frames":false,"sheet":null},'
                r'"fonts":[{"name":"a\"},[times","file":"%s"}],"fr\u0061mes":{"tim\u0065s":%%s}}'
                % (doc, h.FONT))
    out = ctx.ws.out("h26-tokens")

    def run(tokens):
        job.write_text(template % tokens)
        code, _, err = ctx.tool.run("render", "--job", str(job), "--out", out)
        return code, err, h.read_report(out)

    code, err, report = run("[-1e300, 1e300, 1e-400, 2.2399999999999999E+1, 0.123450000001]")
    h.expect(code == 0, err)
    rows = report["frames"]
    h.expect([r["frame"] for r in rows] == [0, 725, 0, 672, 3], "range/escaped path labels")
    h.expect([r["timeSeconds"] for r in rows] == [-1e300, 1e300, 0, 22.4, 0.1235],
             "report time precision")
    for tokens in ('[0, "1"]', '[null]', '[{}]', '[1e309]', '[false]'):
        code, _, report = run(tokens)
        h.expect(code == 2 and report["error"] ==
                 "job.frames: field 'times' must be an array of finite numbers", tokens)
    return "escaped keys, exponent/range, report precision and finite-number diagnostics"


CHECKS = [("All frame labels", exhaustive), ("Layer start pixels", layer_boundaries),
          ("Job number tokens", number_tokens)]
