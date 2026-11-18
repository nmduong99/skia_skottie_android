#!/usr/bin/env python3
"""Experimental GPU checks; these do not confer CPU contract or consumer acceptance.

Runs unchanged semantic checks AC-03..18, rules and upgrade probes, plus GPU identity and
failure checks. Requires a hardware EGLDevice accessible without DISPLAY/Wayland and Pillow.
Use --renderer to require a particular GL_RENDERER substring (e.g. 'Quadro P1000').
"""

import argparse
import json
from pathlib import Path
import sys

import checks_content
import checks_core
import checks_rules
import checks_upgrade
from compare_revisions import digest
import harness as h
from run_acceptance import Context, run_one

BACKEND = "ganesh-gl-experimental"


def probe(ctx, name, frames=None):
    job = h.render_job(h.fixture("transparent-rect.json"),
                       frames={"times": [0]} if frames is None else frames)
    out = ctx.ws.out(name)
    result = ctx.tool.run("render", "--job", ctx.ws.job(job), "--out", out)
    return result, h.read_report(out), out


def identity(ctx):
    version = ctx.tool.version()
    h.expect(version["backend"] == BACKEND, "wrong version backend")
    (code, _, err), report, _ = probe(ctx, "gpu-identity")
    h.expect(code == 0 and report["ok"], "GPU render failed: " + err)
    h.expect(report["tool"]["backend"] == BACKEND, "wrong report backend")
    rows = [json.loads(line.removeprefix("wmotion-profile ")) for line in err.splitlines()
            if line.startswith("wmotion-profile ")]
    h.expect(len(rows) == 1, "expected one profile line")
    row = rows[0]
    h.expect(row["backend"] == BACKEND and row["renderedFrames"] > 0, "no GPU frames")
    h.expect(ctx.options.renderer in row["renderer"], "selected the wrong renderer")
    h.expect(not any(v in row["renderer"].lower()
                     for v in ("llvmpipe", "softpipe", "swrast", "software")), "software GPU")
    h.expect(row["readbackMs"] > 0 and row["jobMs"] > 0, "missing completed-work timings")
    return "headless EGL + " + row["renderer"]


def unavailable(ctx, name, variable, value):
    previous = ctx.tool.env.copy()
    try:
        ctx.tool.env[variable] = value
        (code, _, err), report, out = probe(ctx, name)
        h.expect(code == 3 and not report["ok"], "unavailable GPU must exit 3, report.ok=false")
        h.expect(bool(report.get("error")), "failure has no explanation")
        h.expect(not h.image_files(out), "unavailable GPU silently rendered frames")
        return report["error"]
    finally:
        ctx.tool.env = previous


def no_gpu_needed(ctx):
    previous = ctx.tool.env.copy()
    try:
        ctx.tool.env["__EGL_VENDOR_LIBRARY_FILENAMES"] = "/nonexistent-wmotion-vendor.json"
        h.expect(ctx.tool.version()["backend"] == BACKEND, "version needs GPU")
        (code, _, err), report, _ = probe(ctx, "no-gpu-load-only", {"times": []})
        h.expect(code == 0 and report["ok"], "load-only needs GPU: " + err)
        job = {"contract": 1, "fonts": [h.font_entry("probe-font")], "items": [
            {"id": "probe", "fontName": "probe-font", "text": "Hello", "fontSize": 40,
             "lineHeight": 48, "boxWidth": 200, "boxHeight": 60, "align": 0, "resize": 0}]}
        code, _, err = ctx.tool.run("measure", "--job", ctx.ws.job(job),
                                    "--out", ctx.ws.out("no-gpu-measure"))
        h.expect(code == 0, "measure needs GPU: " + err)
        return "version, load-only and measure work with no EGL vendor"
    finally:
        ctx.tool.env = previous


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tool", required=True)
    parser.add_argument("--renderer", required=True)
    parser.add_argument("--keep", action="store_true")
    options = parser.parse_args()
    tool = h.Tool(options.tool)
    tool.env["WMOTION_GPU_RENDERER"] = options.renderer
    print("sha256", digest(tool.path))
    print("version", json.dumps(tool.version()), flush=True)
    workspace = h.Workspace()
    ctx = Context(tool, workspace, options)
    checks = [("GPU identity", identity),
              ("GPU missing renderer", lambda c: unavailable(c, "missing-renderer",
                  "WMOTION_GPU_RENDERER", "NO-SUCH-WMOTION-GPU")),
              ("GPU missing vendor", lambda c: unavailable(c, "missing-vendor",
                  "__EGL_VENDOR_LIBRARY_FILENAMES", "/nonexistent-wmotion-vendor.json")),
              ("GPU lazy initialization", no_gpu_needed)]
    checks += [("AC-%02d %s" % (number, title), function)
               for number, title, function in checks_core.CHECKS + checks_content.CHECKS
               if 3 <= number <= 18]
    checks += [("RULE " + title, function) for title, function in checks_rules.RULES]
    checks += [("UPGRADE " + title, function) for title, function in checks_upgrade.CHECKS]
    statuses = []
    try:
        for title, function in checks:
            status, detail = run_one(function, ctx)
            statuses.append(status)
            print("%-7s %s: %s" % (status, title, detail), flush=True)
    finally:
        if options.keep:
            print("scratch", workspace.root)
        else:
            workspace.close()
    print("%d passed, %d failed, %d not run" % tuple(statuses.count(s)
          for s in ("PASS", "FAIL", "NOT-RUN")))
    return 0 if all(s == "PASS" for s in statuses) else 1


if __name__ == "__main__":
    sys.exit(main())
