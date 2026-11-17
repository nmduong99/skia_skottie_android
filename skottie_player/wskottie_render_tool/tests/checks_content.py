"""Acceptance checks 11 to 20 of the host render tool contract (v1)."""

import json
import os
import shutil
import subprocess
import sys

import harness as h
from harness import expect

COMPILER_DOCUMENTS = [("product-card", 90), ("product-launch", 270), ("collection", 409),
                      ("film-fashion", 540)]


def run_render(ctx, name, job, expected=0):
    out = ctx.ws.out(name)
    job_path = job if isinstance(job, str) else ctx.ws.job(job)
    code, _, err = ctx.tool.run("render", "--job", job_path, "--out", out)
    expect(code == expected, "render exited %d, expected %d: %s" % (code, expected, err.strip()))
    return out


def check_11_frame_numbers(ctx):
    out = run_render(ctx, "ac11-loop", h.render_job(
        h.fixture("still-loop.json"), frames={"all": True}, background="#00000000",
        outputs={"frames": False}))
    report = h.read_report(out)
    changed = [f["prev"]["changedFraction"] if f["prev"] else None for f in report["frames"]]
    expect(len(changed) == 60, "%d frame entries" % len(changed))
    still = changed[21:41] + changed[56:60]
    moving = changed[1:21] + changed[41:56]
    expect(all(v == 0 for v in still), "the still span reports motion: %r" % still)
    expect(all(v > 0 for v in moving), "a moving frame reports no motion: %r" % moving)
    loop = report["loop"]["changedFraction"]
    expect(loop < 0.001, "the looping fixture reports loop.changedFraction %r" % loop)

    out = run_render(ctx, "ac11-noloop", h.render_job(
        h.fixture("no-loop.json"), frames={"all": True}, background="#00000000",
        outputs={"frames": False}))
    apart = h.read_report(out)["loop"]["changedFraction"]
    expect(apart > 0.02, "the non-looping fixture reports loop.changedFraction %r" % apart)
    return "still span 0, moving frames above 0, loop %.4f; non-looping fixture %.4f" % (loop, apart)


def check_12_coverage_bounds(ctx):
    details = []
    for scale in (1, 0.5):
        out = run_render(ctx, "ac12-%s" % scale, h.render_job(
            h.fixture("transparent-rect.json"), frames={"times": [0.0]}, scale=scale,
            background="#00000000"))
        frame = h.read_report(out)["frames"][0]
        tolerance = 1 / scale
        expected = [100, 60, 260, 180]
        expect(frame["bounds"] is not None, "bounds are null")
        expect(all(abs(a - b) <= tolerance for a, b in zip(frame["bounds"], expected)),
               "bounds %r, expected %r at scale %s" % (frame["bounds"], expected, scale))
        # One output pixel of slack on every edge of the 160x120 rectangle.
        slack = (2 * (160 + 120) * scale + 4) / (400 * 300 * scale * scale)
        expect(abs(frame["coverage"] - 0.16) <= slack, "coverage %r" % frame["coverage"])
        details.append("scale %s: bounds %r coverage %.4f" % (scale, frame["bounds"],
                                                             frame["coverage"]))
    return "; ".join(details)


def check_13_compiler_documents(ctx):
    details = []
    for name, frame_count in COMPILER_DOCUMENTS:
        job = h.read_json(os.path.join(ctx.ws.samples, "job-%s.json" % name))
        job["frames"] = {"times": []}
        job.setdefault("outputs", {})["layers"] = True
        job_path = os.path.join(ctx.ws.samples, "ac13-%s.json" % name)
        with open(job_path, "w", encoding="utf-8") as f:
            json.dump(job, f)
        report = h.read_report(run_render(ctx, "ac13-%s" % name, job_path))
        expect(report["ok"], "%s did not load: %r" % (name, report["error"]))
        skottie = [e for e in report["log"] if e["source"] == "skottie"]
        expect(not skottie, "%s: Skottie logged %r" % (name, skottie))
        unresolved = [r for r in report["fonts"] + report["images"] if r["source"] != "registered"]
        expect(not unresolved and report["fonts"] and report["images"],
               "%s: resources not registered: %r" % (name, unresolved))
        expect(report["document"]["frameCount"] == frame_count,
               "%s has %r frames" % (name, report["document"]["frameCount"]))
        document = h.read_json(os.path.join(ctx.ws.samples, "wmotion-%s.json" % name))
        expected = [layer["nm"] for layer in document["layers"]]
        listed = [layer["name"] for layer in report["layers"]]
        expect(listed == expected, "%s: layers %r, document has %r" % (name, listed, expected))
        details.append("%s %d frames %d layers" % (name, frame_count, len(listed)))
    return "; ".join(details)


def check_14_mattes(ctx):
    document_path = os.path.join(ctx.ws.samples, "wmotion-product-launch.json")
    document = h.read_json(document_path)
    clip = next(layer for layer in document["layers"] if layer["nm"] == "product#clip")
    group = clip["shapes"][0]["it"]
    rect = next(item for item in group if item["ty"] == "rc")
    identity = (clip["ks"]["p"]["k"][:2] == [0, 0] and clip["ks"]["a"]["k"][:2] == [0, 0] and
                clip["ks"]["s"]["k"][:2] == [100, 100] and clip["ks"]["r"]["k"] == 0)
    expect(identity, "the clip layer is transformed; this check assumes canvas space")

    # A flat picture in a color nothing else in the document uses.
    magenta = os.path.join(ctx.ws.root, "magenta.png")
    h.Image.new("RGBA", (384, 512), (255, 0, 255, 255)).save(magenta)
    scale = 0.5
    out = run_render(ctx, "ac14", h.render_job(
        document_path, fonts=[h.font_entry("probe-font")],
        images=[{"assetId": "portrait", "file": magenta}], frames={"count": 12}, scale=scale))
    report = h.read_report(out)
    is_picture = lambda r, g, b, a: r > 200 and g < 80 and b > 200
    seen = 0
    for frame in report["frames"]:
        image = h.load_rgba(os.path.join(out, frame["file"]))
        count, left, top, right, bottom = h.matching_box(image, is_picture)
        if not count:
            continue
        seen += 1
        width, height = h.property_at(rect["s"], frame["frame"])[:2]
        cx, cy = h.property_at(rect["p"], frame["frame"])[:2]
        slack = 1 / scale + 0.5
        allowed = (cx - width / 2 - slack, cy - height / 2 - slack,
                   cx + width / 2 + slack, cy + height / 2 + slack)
        box = (left / scale, top / scale, right / scale, bottom / scale)
        inside = (box[0] >= allowed[0] and box[1] >= allowed[1] and box[2] <= allowed[2] and
                  box[3] <= allowed[3])
        expect(inside, "frame %d: picture pixels %r leave the clip %r" % (frame["frame"], box, allowed))
    expect(seen >= 3, "the picture was visible in only %d sampled frames" % seen)
    return "picture inside product#clip in all %d sampled frames that show it" % seen


def check_15_numbers_only(ctx):
    out = run_render(ctx, "ac15", os.path.join(ctx.ws.samples, "job-film-fashion-numbers.json"))
    report = h.read_report(out)
    expect(len(report["frames"]) == 540, "%d frame entries" % len(report["frames"]))
    expect(all(f["file"] is None for f in report["frames"]), "a frame names a file")
    expect(not h.image_files(out), "image files were written")
    return "540 frame entries, no image files, render %.0f ms" % report["timings"]["renderMs"]


def check_16_unsupported_content(ctx):
    out = run_render(ctx, "ac16", h.render_job(
        h.fixture("unsupported.json"), frames={"times": [0.5]}, background="#00000000"))
    report = h.read_report(out)
    expect(report["ok"], "loading failed: %r" % report["error"])
    features_path = os.path.join(h.TOOL_DIR, "supported-features.json")
    features = h.read_json(features_path)["entries"] if os.path.isfile(features_path) else []
    details = []
    for label, needle, category in (("expression", "expression", "expression"),
                                    ("unsupported effect", "ADBE Lens Flare", "effect")):
        logged = [e for e in report["log"] if needle.lower() in e["message"].lower()]
        silent = [f for f in features if f["category"] == category and f.get("logged") is False
                  and f["support"] != "full"]
        expect(logged or silent, "%s is neither logged nor documented as silent" % label)
        details.append("%s: %s" % (label, "logged" if logged else "documented as silent"))
    return "; ".join(details)


def check_17_bad_input(ctx):
    cases = [
        ("truncated JSON", h.render_job(h.fixture("truncated.json")), 1),
        ("empty file", h.render_job(h.fixture("empty.json")), 1),
        ("JSON that is not Lottie", h.render_job(h.fixture("not-lottie.json")), 1),
        ("unknown job field", dict(h.render_job(h.ANDROID_SAMPLE), scael=0.5), 2),
        ("missing font file", h.render_job(
            h.ANDROID_SAMPLE, fonts=[{"name": "brand-regular", "file": "/nonexistent/font.ttf"}]), 2),
        ("missing document file", h.render_job("/nonexistent/document.json"), 2),
    ]
    for index, (label, job, expected) in enumerate(cases):
        out = ctx.ws.out("ac17-%d" % index)
        code, stdout, err = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", out)
        expect(code == expected, "%s: exit %d, expected %d" % (label, code, expected))
        expect(stdout == "", "%s: wrote to standard output" % label)
        expect(err.strip(), "%s: nothing on standard error" % label)
        report = h.read_report(out)
        expect(report["ok"] is False and report["error"], "%s: report %r" % (label, report))
    # A regular file where the output directory's parent should be.
    blocked = os.path.join(h.fixture("not-lottie.json"), "out")
    code, _, err = ctx.tool.run("render", "--job", ctx.ws.job(h.render_job(h.ANDROID_SAMPLE)),
                                "--out", blocked)
    expect(code == 2 and err.strip(), "unwritable output directory: exit %d" % code)
    return "exit 1 for three bad documents, exit 2 for four bad jobs or outputs, no crash"


def check_18_measure_agrees(ctx):
    fonts = [h.font_entry("probe-font")]
    out = run_render(ctx, "ac18", h.render_job(
        h.fixture("text-only.json"), fonts=fonts, frames={"times": [0.0]},
        background="#00000000"))
    drawn = h.read_report(out)["frames"][0]["bounds"]
    expect(drawn is not None, "the text drew nothing")
    measure_out = ctx.ws.out("ac18-measure")
    job = {"contract": 1, "fonts": fonts, "items": [{
        "id": "title", "fontName": "probe-font", "text": "Áo thun cổ tròn", "fontSize": 84,
        "lineHeight": 100.8, "boxWidth": 960, "boxHeight": 220, "align": 2, "resize": 2}]}
    code, _, err = ctx.tool.run("measure", "--job", ctx.ws.job(job), "--out", measure_out)
    expect(code == 0, "measure exited %d: %s" % (code, err.strip()))
    item = h.read_json(os.path.join(measure_out, "measure.json"))["items"][0]
    # The fixture's box has its top-left corner at (60, 90) on the canvas.
    measured = (item["left"] + 60, item["top"] + 90, item["right"] + 60, item["bottom"] + 90)
    contained = (drawn[0] >= measured[0] - 1 and drawn[1] >= measured[1] - 1 and
                 drawn[2] <= measured[2] + 1 and drawn[3] <= measured[3] + 1)
    expect(contained, "render bounds %r are outside measure bounds %r" % (drawn, measured))

    supplied = ctx.ws.out("ac18-supplied")
    code, _, err = ctx.tool.run("measure", "--job", os.path.join(ctx.ws.samples, "job-measure.json"),
                                "--out", supplied)
    expect(code == 0, "job-measure.json exited %d: %s" % (code, err.strip()))
    items = h.read_json(os.path.join(supplied, "measure.json"))["items"]
    failed = [i["id"] for i in items if not i["ok"]]
    expect(failed == ["no-such-font"], "items not ok: %r" % failed)
    return "render %r inside measure (%.1f, %.1f, %.1f, %.1f); only no-such-font fails" % (
        (drawn,) + measured)


def check_19_packaging(ctx):
    lines = ctx.tool.ldd()
    foreign = [l for l in lines if not any(name in l for name in h.RUNTIME_LIBRARIES)]
    expect(not foreign, "ldd lists more than the C/C++ runtime: %r" % foreign)
    floor = "unknown"
    if shutil.which("objdump"):
        symbols = subprocess.run(["objdump", "-T", ctx.tool.path], capture_output=True,
                                 text=True).stdout
        versions = set()
        for word in symbols.replace("(", " ").replace(")", " ").split():
            if word.startswith("GLIBC_") and word[6:7].isdigit():
                versions.add(tuple(int(part) for part in word[6:].split(".")))
        if versions:
            floor = ".".join(str(part) for part in max(versions))
    summary = "ldd lists only the C/C++ runtime (%d entries), needs glibc %s" % (len(lines), floor)
    if not ctx.options.clean_image:
        raise h.NotRun(summary + "; the clean-container run needs --clean-image <image> and "
                       "docker or podman")
    engine = shutil.which("docker") or shutil.which("podman")
    if not engine:
        raise h.NotRun(summary + "; no docker or podman on this machine")
    done = subprocess.run([engine, "run", "--rm", "--network", "none", "-v",
                           "%s:/tool/wmotion-render:ro" % ctx.tool.path, ctx.options.clean_image,
                           "/tool/wmotion-render", "version"], capture_output=True, text=True)
    expect(done.returncode == 0, "clean image run failed: %s" % done.stderr.strip())
    return summary + "; runs on a clean %s" % ctx.options.clean_image


def check_20_android_untouched(ctx):
    if not ctx.options.ndk:
        raise h.NotRun("needs --ndk <path> to build the Android library and list its exports")
    build = os.path.join(h.ROOT, "skottie_player", "wmotion", "build.py")
    env = dict(os.environ)
    env["PATH"] = os.pathsep.join([os.path.join(h.ROOT, "bin"),
                                   os.path.join(h.ROOT, "third_party", "ninja"), env["PATH"]])
    done = subprocess.run([sys.executable, build, "--ndk", ctx.options.ndk], env=env,
                          capture_output=True, text=True)
    expect(done.returncode == 0, "the Android build failed:\n" + done.stdout[-2000:])
    with open(os.path.join(h.HERE, "android-exports.txt"), encoding="utf-8") as f:
        baseline = sorted(line.strip() for line in f if line.strip())
    nm = os.path.join(ctx.options.ndk, "toolchains", "llvm", "prebuilt", "linux-x86_64", "bin",
                      "llvm-nm")
    for abi in ("arm64-v8a", "armeabi-v7a", "x86_64"):
        library = os.path.join(h.ROOT, "skottie_player", "wmotion", "dist", abi,
                               "libskottie_android.so")
        listing = subprocess.run([nm, "-D", "--defined-only", library], capture_output=True,
                                 text=True, check=True).stdout
        exported = sorted(line.split()[-1] for line in listing.splitlines() if line.strip())
        expect(exported == baseline, "%s exports differ: %r" % (
            abi, sorted(set(exported) ^ set(baseline))))
    return ("three ABIs build from this tree and export exactly the %d baseline names; "
            "behavior on a device is owner evidence, not checked here" % len(baseline))


CHECKS = [
    (11, "Frame numbers", check_11_frame_numbers),
    (12, "Coverage and bounds", check_12_coverage_bounds),
    (13, "Compiler documents", check_13_compiler_documents),
    (14, "Mattes", check_14_mattes),
    (15, "Numbers only", check_15_numbers_only),
    (16, "Unsupported content", check_16_unsupported_content),
    (17, "Bad input", check_17_bad_input),
    (18, "Measure agrees with render", check_18_measure_agrees),
    (19, "Packaging", check_19_packaging),
    (20, "Android untouched", check_20_android_untouched),
]
