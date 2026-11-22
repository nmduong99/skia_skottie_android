#!/usr/bin/env python3
"""Measure the CPU draw cost of text isolation and highlights with paired, rotating runs."""
import argparse
import json
import statistics
from types import SimpleNamespace

import checks_h40
import harness as h


def benchmark(tool, ws, text_only=False):
    doc, images = checks_h40.highlight_scene(SimpleNamespace(ws=ws))
    doc.update(w=720, h=1280, fr=30, ip=0, op=120)
    for layer in doc["layers"]:
        layer.update(ip=0, op=120)
    doc["layers"][1]["ks"] = {"s": {"k": [100 * 720/128, 100 * 1280/96]}}
    if text_only:
        doc["layers"] = doc["layers"][:1]
        doc["assets"] = []
        images = []
    jobs = {}
    for name, opacity, decorator in [
        ("underline100", 100, dict(name="underline", thickness=3)),
        ("underline80", 80, dict(name="underline", thickness=3)),
        ("wordHighlight80", 80, dict(name="wordHighlight", padding=4, radius=5)),
    ]:
        doc["layers"][0]["ks"] = {"o": {"k": opacity}}
        value = dict(fontSize=54, box=[40,450,640,400], text="Summer collection\nMade for you",
                     decorator=dict(decorator, color="#FF508834"))
        jobs[name] = ws.job(h.render_job(ws.job(doc), frames={"all": True}, outputs={"frames": False},
                            fonts=[h.font_entry("serif")], images=images,
                            slots=[checks_h40.patch("text", "caption", value)]))
    tool.env["WMOTION_RENDER_PROFILE"] = "1"
    samples = {name: [] for name in jobs}
    order = list(jobs)
    for round_id in range(8):
        for name in order:
            code, _, err = tool.run("render", "--job", jobs[name], "--out", ws.out("bench"))
            h.expect(code == 0, err)
            row = json.loads(err.split("wmotion-profile ")[-1])
            if round_id:
                samples[name].append(row["drawMs"] / row["renderedFrames"])
        order = order[1:] + order[:1]
    return dict(version=tool.version(), background="clear" if text_only else "image", size=[720,1280], frames=120, unit="draw ms/frame",
                samples=samples, median={name: statistics.median(v) for name,v in samples.items()})


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--tool", default=h.DEFAULT_TOOL)
    parser.add_argument("--text-only", action="store_true", help="measure with only the caption on the cleared surface")
    args = parser.parse_args()
    ws = h.Workspace()
    try:
        print(json.dumps(benchmark(h.Tool(args.tool), ws, args.text_only), indent=2))
    finally:
        ws.close()
