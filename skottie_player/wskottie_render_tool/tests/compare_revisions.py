#!/usr/bin/env python3
"""Render the six supplied jobs with two binaries and retain a migration comparison.

Pass --baseline <binary> --candidate <binary> --out <new-directory>. Pixel/report differences
are observations for review, not automatically failures. Tool failures are fatal. Both binaries
read the same copied inputs and font bytes; only tool identity and timings are excluded from
report comparison. The output includes both sets of frames/sheets/reports.
"""

import argparse
import hashlib
import json
from pathlib import Path
import shutil

from PIL import ImageChops, ImageStat

import harness as h


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def differences(a, b, path=""):
    if type(a) is not type(b):
        return [path]
    if isinstance(a, dict):
        found = []
        for key in sorted(a.keys() | b.keys()):
            child = path + "/" + key
            found.extend([child] if key not in a or key not in b
                         else differences(a[key], b[key], child))
        return found
    if isinstance(a, list):
        if len(a) != len(b):
            return [path + "/length"]
        return [p for i, (left, right) in enumerate(zip(a, b))
                for p in differences(left, right, path + "/" + str(i))]
    return [] if a == b else [path]


def image_difference(before, after):
    a, b = h.load_rgba(before), h.load_rgba(after)
    if a.size != b.size:
        return {"sameSize": False, "before": a.size, "after": b.size}
    diff = ImageChops.difference(a, b)
    changed = diff.getchannel("R")
    for channel in ("G", "B", "A"):
        changed = ImageChops.lighter(changed, diff.getchannel(channel))
    count = a.width * a.height
    return {"sameSize": True, "pngBytesEqual": digest(before) == digest(after),
            "changedFraction": 1 - changed.histogram()[0] / count,
            "meanAbsoluteChannelDifference": sum(ImageStat.Stat(diff).mean) / 4,
            "maxChannelDifference": max(high for _, high in diff.getextrema())}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--baseline", required=True)
    parser.add_argument("--candidate", required=True)
    parser.add_argument("--out", required=True)
    args = parser.parse_args()
    out = Path(args.out).resolve()
    out.mkdir(parents=True, exist_ok=False)
    inputs = out / "inputs"
    shutil.copytree(h.CONTRACT_SAMPLES, inputs)
    shutil.copy2(h.FONT, inputs / "fonts/NotoSerif-Regular.ttf")
    tools = {"baseline": h.Tool(args.baseline), "candidate": h.Tool(args.candidate)}
    summary = {
        "tools": {name: {"version": tool.version(), "sha256": digest(tool.path)}
                  for name, tool in tools.items()},
        "inputs": {str(p.relative_to(inputs)): digest(p)
                   for p in sorted(inputs.rglob("*")) if p.is_file()},
        "ignoredReportFields": ["tool", "timings"], "jobs": [],
    }
    for job in sorted(inputs.glob("job-*.json")):
        name = job.stem.removeprefix("job-")
        command = "measure" if name == "measure" else "render"
        results = {}
        for variant, tool in tools.items():
            folder = out / variant / name
            code, stdout, stderr = tool.run(command, "--job", str(job), "--out", str(folder))
            if code != 0:
                raise RuntimeError("%s/%s exited %d: %s" % (variant, name, code, stderr))
            report = h.read_json(folder / ("measure.json" if command == "measure" else "report.json"))
            report.pop("tool", None)
            report.pop("timings", None)
            results[variant] = report
        changed = differences(results["baseline"], results["candidate"])
        before, after = out / "baseline" / name, out / "candidate" / name
        images_a = {p.relative_to(before) for p in before.rglob("*.png")}
        images_b = {p.relative_to(after) for p in after.rglob("*.png")}
        images = {str(p): image_difference(before / p, after / p)
                  for p in sorted(images_a & images_b)}
        row = {"job": name, "reportDifferenceCount": len(changed),
               "reportDifferencePaths": changed[:100],
               "imagePathDifferences": sorted(str(p) for p in images_a ^ images_b),
               "images": images}
        summary["jobs"].append(row)
        different_images = sum(v.get("changedFraction", 1) != 0 for v in images.values())
        print("%s: %d report differences; %d/%d images differ" %
              (name, len(changed), different_images, len(images)), flush=True)
    (out / "comparison.json").write_text(json.dumps(summary, indent=2) + "\n")
    print("Evidence: %s" % (out / "comparison.json"))


if __name__ == "__main__":
    main()
