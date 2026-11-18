#!/usr/bin/env python3
"""Require exact per-backend output preservation, then interleave before/after CPU/GPU timings.

Uses a frozen prepare_gpu_corpus.py corpus and retained benchmark_gpu.py baseline results.
Both before binaries and every retained baseline report must match the baseline identity.
Fresh-process timings run sequentially after verification, with one unmeasured warmup and
rotating variant order. All input hashes, output hashes, profiles and timing samples are retained.
"""

import argparse
import json
from pathlib import Path
import platform
import sys

from benchmark_gpu import distribution, invoke
from compare_revisions import digest, differences
import harness as h


def stripped(report):
    return {k: v for k, v in report.items() if k not in ("tool", "timings")}


def exact(before, after, command, expected_version):
    filename = "measure.json" if command == "measure" else "report.json"
    a, b = (h.read_json(p / filename) for p in (before, after))
    expected_tool = {k: expected_version[k] for k in ("forkCommit", "skiaMilestone", "backend")}
    if command == "render" and a["tool"] != expected_tool:
        raise RuntimeError("retained baseline report identity differs: " + str(before))
    changed = differences(stripped(a), stripped(b))
    images_a = {p.relative_to(before) for p in before.rglob("*.png")}
    images_b = {p.relative_to(after) for p in after.rglob("*.png")}
    hashes, mismatches = {}, []
    for name in sorted(images_a & images_b):
        left, right = digest(before / name), digest(after / name)
        hashes[str(name)] = right
        if left != right:
            mismatches.append(str(name))
    result = {"reportDifferencePaths": changed, "imagePathDifferences": [
        str(p) for p in sorted(images_a ^ images_b)], "differentPngs": mismatches,
        "pngSha256": hashes}
    result["exact"] = not changed and not result["imagePathDifferences"] and not mismatches
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("cpu", "gpu", "baseline-cpu", "baseline-gpu", "renderer"):
        parser.add_argument("--" + name, required=True)
    for name in ("corpus", "baseline-results", "out"):
        parser.add_argument("--" + name, type=Path, required=True)
    parser.add_argument("--repeats", type=int, default=5)
    options = parser.parse_args()
    if options.repeats < 1:
        parser.error("--repeats must be positive")
    corpus, before, out = (getattr(options, k).resolve()
                           for k in ("corpus", "baseline_results", "out"))
    manifest = h.read_json(corpus / "corpus.json")
    baseline = h.read_json(before / "results.json")
    if digest(corpus / "corpus.json") != baseline["corpusSha256"]:
        raise RuntimeError("corpus differs from retained baseline")
    for name, checksum in manifest["files"].items():
        if digest(corpus / name) != checksum:
            raise RuntimeError("frozen input changed: " + name)
    tools = {"cpu_before": h.Tool(options.baseline_cpu),
             "gpu_before": h.Tool(options.baseline_gpu),
             "cpu_after": h.Tool(options.cpu), "gpu_after": h.Tool(options.gpu)}
    facts = {}
    for name, tool in tools.items():
        tool.env["WMOTION_RENDER_PROFILE"] = "1"
        if name.startswith("gpu"):
            tool.env["WMOTION_GPU_RENDERER"] = options.renderer
        facts[name] = {"path": tool.path, "sha256": digest(tool.path), "version": tool.version()}
        expected_backend = "cpu" if name.startswith("cpu") else "ganesh-gl-experimental"
        if facts[name]["version"]["backend"] != expected_backend:
            raise RuntimeError("wrong executable backend: " + name)
        if facts[name]["version"]["forkCommit"].endswith("-dirty"):
            raise RuntimeError("build clean source first: " + name)
        if name.endswith("_before"):
            old = baseline["tools"][name.split("_")[0]]
            if any(facts[name][key] != old[key] for key in ("sha256", "version")):
                raise RuntimeError("before artifact differs from retained baseline: " + name)
    if facts["cpu_after"]["version"]["forkCommit"] != facts["gpu_after"]["version"]["forkCommit"]:
        raise RuntimeError("CPU/GPU candidate sources differ")
    out.mkdir(parents=True, exist_ok=False)
    summary = {"tools": facts, "machine": platform.platform(),
        "corpusSha256": digest(corpus / "corpus.json"),
        "baselineResultsSha256": digest(before / "results.json"),
        "method": "exact per-backend parity, then interleaved fresh processes; caches retained; "
                  "one warmup plus measured reruns; whole-job wall, no fsync",
        "memory": "peak process RSS excludes GPU VRAM and driver memory",
        "verification": [], "benchmarks": []}

    def save():
        (out / "results.json").write_text(json.dumps(summary, indent=2) + "\n")

    # Every retained job must exist, including numbers-only and measure outputs.
    expected_jobs = {j["name"] for j in baseline["jobs"]}
    if expected_jobs != {j["name"] for j in manifest["jobs"]}:
        raise RuntimeError("baseline job set differs")
    for entry in manifest["jobs"]:
        name, command = entry["name"], entry["command"]
        row = {"job": name, "backends": {}}
        for backend in ("cpu", "gpu"):
            folder = out / "verification" / backend / name
            run = invoke(tools[backend + "_after"], command, corpus / entry["job"], folder, 0)
            comparison = exact(before / backend / name, folder, command,
                                facts[backend + "_before"]["version"])
            row["backends"][backend] = dict(comparison, run=run)
        summary["verification"].append(row)
        save()
        if not all(v["exact"] for v in row["backends"].values()):
            raise RuntimeError("output changed; inspect " + str(out / "results.json"))
        print("EXACT %s: CPU %d PNGs, GPU %d PNGs" % (name,
            len(row["backends"]["cpu"]["pngSha256"]),
            len(row["backends"]["gpu"]["pngSha256"])), flush=True)

    for entry in manifest["jobs"]:
        if not entry["benchmark"]:
            continue
        name = entry["name"]
        row = {"job": name, "warmup": {}, "runs": {k: [] for k in tools}}
        variants = list(tools)
        for index in range(options.repeats + 1):
            order = variants[index % len(variants):] + variants[:index % len(variants)]
            if index % 2:
                order.reverse()
            for variant in order:
                result = invoke(tools[variant], entry["command"], corpus / entry["job"],
                                out / "timings" / variant / name, index)
                if index == 0:
                    row["warmup"][variant] = result
                else:
                    row["runs"][variant].append(result)
        row["statistics"] = {k: distribution(v) for k, v in row["runs"].items()}
        stat = row["statistics"]
        row["speedup"] = {backend: stat[backend + "_before"]["medianWallMs"] /
                          stat[backend + "_after"]["medianWallMs"] for backend in ("cpu", "gpu")}
        row["optimizedCpuOverGpu"] = stat["cpu_after"]["medianWallMs"] / stat["gpu_after"]["medianWallMs"]
        summary["benchmarks"].append(row)
        save()
        print("TIMING %s: CPU %.1f -> %.1f ms; GPU %.1f -> %.1f ms; new CPU/GPU %.2fx" %
              (name, *(stat[k]["medianWallMs"] for k in
                       ("cpu_before", "cpu_after", "gpu_before", "gpu_after")),
               row["optimizedCpuOverGpu"]), flush=True)
    print("Evidence:", out / "results.json")


if __name__ == "__main__":
    sys.exit(main())
