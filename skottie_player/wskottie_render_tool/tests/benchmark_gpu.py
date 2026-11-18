#!/usr/bin/env python3
"""Compare frozen jobs and time CPU/GPU as complete fresh-process invocations.

Requires Pillow, numpy and GNU /usr/bin/time. Image differences are observations, not an
adoption gate. Graphics probes also report foundation's pre-existing opaque RGB criteria
(mean <= 2/255 and fraction of pixels with any RGB difference > 32 <= 2%). No tolerance is
applied to CPU acceptance. --repeats counts measured reruns after each first observed run;
these reuse OS/driver caches, not a persistent process or context. No fsync is requested.
"""

import argparse
import json
import os
from pathlib import Path
import platform
import statistics
import subprocess
import time

import numpy as np
from PIL import Image

from compare_revisions import digest, differences
import harness as h


def image_stats(left, right):
    with Image.open(left) as a, Image.open(right) as b:
        if a.size != b.size:
            return {"sameSize": False, "before": a.size, "after": b.size}
        diff = np.abs(np.asarray(a.convert("RGBA"), dtype=np.int16) -
                      np.asarray(b.convert("RGBA"), dtype=np.int16))
    return {"sameSize": True, "pngBytesEqual": digest(left) == digest(right),
            "changedFraction": float(np.mean(np.any(diff != 0, axis=2))),
            "meanRGBA": float(diff.mean()), "maxRGBA": int(diff.max()),
            "meanRGB": float(diff[:, :, :3].mean()),
            "fractionRGBOver32": float(np.mean(np.any(diff[:, :, :3] > 32, axis=2))),
            "meanAlpha": float(diff[:, :, 3].mean()), "maxAlpha": int(diff[:, :, 3].max())}


def compare(cpu, gpu, command, group):
    filename = "measure.json" if command == "measure" else "report.json"
    reports = [h.read_json(folder / filename) for folder in (cpu, gpu)]
    for report in reports:
        report.pop("tool", None)
        report.pop("timings", None)
    paths = differences(*reports)
    images_a = {p.relative_to(cpu) for p in cpu.rglob("*.png")}
    images_b = {p.relative_to(gpu) for p in gpu.rglob("*.png")}
    images = {str(p): image_stats(cpu / p, gpu / p) for p in sorted(images_a & images_b)}
    result = {"reportDifferenceCount": len(paths), "reportDifferencePaths": paths[:100],
              "imagePathDifferences": sorted(str(p) for p in images_a ^ images_b),
              "images": images}
    if group == "graphics":
        result["opaqueRGBProbeCriteriaMet"] = bool(images) and not result["imagePathDifferences"] and all(
            v.get("sameSize") and v["meanRGB"] <= 2 and v["fractionRGBOver32"] <= .02
            for v in images.values())
    return result


def invoke(tool, command, job, folder, run_index):
    folder.mkdir(parents=True, exist_ok=True)
    rss_file = folder / ("run-%02d-rss.txt" % run_index)
    started = time.perf_counter()
    done = subprocess.run(["/usr/bin/time", "-f", "%M", "-o", str(rss_file), tool.path,
                           command, "--job", str(job), "--out", str(folder)], env=tool.env,
                          capture_output=True, text=True, timeout=600)
    wall = (time.perf_counter() - started) * 1000
    (folder / ("run-%02d-stderr.txt" % run_index)).write_text(done.stderr)
    if done.returncode:
        raise RuntimeError("%s exited %d: %s" % (folder, done.returncode, done.stderr[-2000:]))
    profiles = [json.loads(line.removeprefix("wmotion-profile "))
                for line in done.stderr.splitlines() if line.startswith("wmotion-profile ")]
    row = {"wallMs": wall, "peakHostRssKiB": int(rss_file.read_text().strip())}
    if command == "render":
        if len(profiles) != 1:
            raise RuntimeError("missing profile: " + str(folder))
        row["profile"] = profiles[0]
        wanted = tool.env.get("WMOTION_GPU_RENDERER", "")
        if profiles[0]["backend"] != "cpu" and wanted not in profiles[0]["renderer"]:
            raise RuntimeError("unexpected hardware renderer: " + str(profiles[0]))
    return row


def distribution(runs):
    walls = [r["wallMs"] for r in runs]
    result = {"count": len(runs), "medianWallMs": statistics.median(walls),
              "maxWallMs": max(walls), "minWallMs": min(walls),
              "maxPeakHostRssKiB": max(r["peakHostRssKiB"] for r in runs)}
    if all("profile" in r for r in runs):
        result["medianProfileMs"] = {
            key: statistics.median(r["profile"][key] for r in runs)
            for key in runs[0]["profile"] if key.endswith("Ms")}
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--cpu", required=True)
    parser.add_argument("--gpu", required=True)
    parser.add_argument("--renderer", required=True)
    parser.add_argument("--corpus", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    parser.add_argument("--repeats", type=int, default=5)
    options = parser.parse_args()
    if options.repeats < 0:
        parser.error("--repeats must be nonnegative")
    corpus = options.corpus.resolve()
    manifest = json.loads((corpus / "corpus.json").read_text())
    for name, checksum in manifest["files"].items():
        if digest(corpus / name) != checksum:
            raise RuntimeError("frozen input changed: " + name)
    out = options.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    tools = {"cpu": h.Tool(options.cpu), "gpu": h.Tool(options.gpu)}
    for name, tool in tools.items():
        tool.env["WMOTION_RENDER_PROFILE"] = "1"
        if name == "gpu":
            tool.env["WMOTION_GPU_RENDERER"] = options.renderer
    summary = {"machine": platform.platform(), "rendererSelection": options.renderer,
               "method": "first observed run + alternating fresh-process reruns; caches retained",
               "memory": "GNU time process peak RSS, excludes driver/GPU VRAM",
               "corpusSha256": digest(corpus / "corpus.json"), "corpus": str(corpus),
               "ignoredReportFields": ["tool", "timings"],
               "tools": {name: {"path": t.path, "sha256": digest(t.path), "version": t.version()}
                         for name, t in tools.items()}, "jobs": []}
    for entry in manifest["jobs"]:
        name, command = entry["name"], entry["command"]
        job = corpus / entry["job"]
        row = dict(entry, firstRun={}, repeatedRuns={})
        for backend, tool in tools.items():
            row["firstRun"][backend] = invoke(tool, command, job, out / backend / name, 0)
        row["comparison"] = compare(out / "cpu" / name, out / "gpu" / name,
                                    command, entry["group"])
        if entry["benchmark"] and options.repeats:
            runs = {"cpu": [], "gpu": []}
            for index in range(1, options.repeats + 1):
                for backend in (("gpu", "cpu") if index % 2 else ("cpu", "gpu")):
                    runs[backend].append(invoke(tools[backend], command, job,
                        out / "reruns" / backend / name, index))
            row["repeatedRuns"] = runs
            row["statistics"] = {b: distribution(v) for b, v in runs.items()}
            row["cpuOverGpuMedianWall"] = (row["statistics"]["cpu"]["medianWallMs"] /
                                           row["statistics"]["gpu"]["medianWallMs"])
        summary["jobs"].append(row)
        (out / "results.json").write_text(json.dumps(summary, indent=2) + "\n")
        stats = row.get("statistics", {})
        print("%s: %d images, %d report differences%s" % (name,
            len(row["comparison"]["images"]), row["comparison"]["reportDifferenceCount"],
            "; CPU %.1f ms / GPU %.1f ms" % (stats["cpu"]["medianWallMs"],
                stats["gpu"]["medianWallMs"]) if stats else ""), flush=True)
    print("Evidence:", out / "results.json")


if __name__ == "__main__":
    main()
