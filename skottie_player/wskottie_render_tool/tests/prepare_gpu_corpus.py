#!/usr/bin/env python3
"""Freeze CPU/GPU comparison inputs under a new output directory; foundation is read-only."""

import argparse
import copy
import json
from pathlib import Path
import shutil

from PIL import Image

from compare_revisions import digest
import harness as h


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--foundation", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    out = args.out.resolve()
    out.mkdir(parents=True, exist_ok=False)
    assets, jobs = out / "assets", out / "jobs"
    assets.mkdir()
    jobs.mkdir()
    sources, entries = {}, []

    def freeze(path):
        path = Path(path).resolve()
        checksum = digest(path)
        target = assets / (checksum[:16] + "-" + path.name)
        if not target.exists():
            shutil.copy2(path, target)
        sources[str(path)] = {"sha256": checksum, "copy": str(target.relative_to(out))}
        return str(target)

    def add(name, group, body, base, benchmark=False, command="render"):
        body = copy.deepcopy(body)
        if "document" in body:
            body["document"] = freeze(base / body["document"])
        for kind in ("fonts", "images"):
            for item in body.get(kind, []):
                path = base / item["file"]
                # Contract samples deliberately supply only a font README; use the pinned fixture.
                if not path.exists() and kind == "fonts" and path.name == "NotoSerif-Regular.ttf":
                    path = Path(h.FONT)
                item["file"] = freeze(path)
        path = jobs / (name + ".json")
        path.write_text(json.dumps(body, indent=2, ensure_ascii=False) + "\n")
        entries.append({"name": name, "group": group, "command": command,
                        "job": str(path.relative_to(out)), "benchmark": benchmark})

    samples = Path(h.CONTRACT_SAMPLES)
    for path in sorted(samples.glob("job-*.json")):
        original = json.loads(path.read_text())
        sources[str(path)] = {"sha256": digest(path)}
        name = path.stem.removeprefix("job-")
        if name == "measure":
            add("contract-measure", "contract", original, samples, command="measure")
            continue
        for scale in (0.25, 0.5, 1.0):
            body = dict(original, scale=scale)
            add("contract-%s-%g" % (name, scale), "contract", body, samples,
                benchmark=name in ("film-fashion", "film-fashion-numbers"))

    foundation = args.foundation.resolve()
    review = foundation / "wmotion-demo/build"
    for study in ("diversity-study-review", "product-promo-review"):
        paths = sorted((review / study).glob("*/job.json"))
        if not paths:
            raise RuntimeError("no foundation review jobs in " + str(review / study))
        for path in paths:
            sources[str(path)] = {"sha256": digest(path)}
            original = json.loads(path.read_text())
            name = study.removesuffix("-review") + "-" + path.parent.name
            is_default = path.parent.name.endswith("default")
            benchmark = name in ("diversity-study-editorial-collection-default",
                                 "product-promo-default")
            add("foundation-" + name, "foundation", original, path.parent, benchmark)
            if is_default and original.get("scale", 1) != 1:
                add("foundation-" + name + "-1", "foundation", dict(original, scale=1),
                    path.parent, benchmark)

    picture = out / "checker.png"
    image = Image.new("RGB", (1024, 1024))
    image.putdata([(18, 86, 188) if (x // 8 + y // 8) % 2 == 0 else (243, 92, 32)
                   for y in range(1024) for x in range(1024)])
    image.save(picture)
    cases = foundation / "wmotion-demo/src/debug/resources/wmotion/bench"
    for path in sorted(cases.glob("*.json")):
        body = {"contract": 1, "document": str(path), "scale": 1,
                "frames": {"times": [0.3, 0.5, 0.7]}, "outputs": {"frames": True},
                "fonts": [{"name": "bench-font", "file": h.FONT}],
                "images": [{"assetId": "bench-image", "file": str(picture)}]}
        add("graphics-" + path.stem, "graphics", body, cases)
        if path.stem in ("gaussian-blur-effect", "outer-glow-style-supported-keys"):
            # Synthetic 1080x1080 stress case: wrap the unchanged 360x360 probe in a
            # 3x precomposition. Job scale remains within the existing (0,1] contract.
            original = json.loads(path.read_text())
            large = copy.deepcopy(original)
            large["w"], large["h"] = original["w"] * 3, original["h"] * 3
            large.setdefault("assets", []).append(
                {"id": "wmotion-stress-precomp", "layers": original["layers"]})
            large["layers"] = [{"ty": 0, "ind": 1, "refId": "wmotion-stress-precomp",
                "nm": "3x graphics probe", "w": original["w"], "h": original["h"],
                "ip": original["ip"], "op": original["op"], "st": 0, "sr": 1,
                "ks": {key: {"a": 0, "k": value} for key, value in
                       {"o": 100, "r": 0, "p": [0, 0, 0], "a": [0, 0, 0],
                        "s": [300, 300, 100]}.items()}}]
            generated = out / ("large-" + path.name)
            generated.write_text(json.dumps(large) + "\n")
            add("large-" + path.stem, "large-effects",
                dict(body, document=str(generated), frames={"all": True}), cases, benchmark=True)
    if not list(cases.glob("*.json")):
        raise RuntimeError("no foundation graphics probes in " + str(cases))
    add("transparent-rect", "alpha", h.render_job(h.fixture("transparent-rect.json"),
        frames={"times": [0, 0.5]}, outputs={"frames": True}), Path(h.FIXTURES))

    manifest = {"description": "identical frozen inputs for both backends",
                "sources": sources, "jobs": entries,
                "files": {str(p.relative_to(out)): digest(p)
                          for p in sorted(out.rglob("*")) if p.is_file()}}
    (out / "corpus.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print("%d jobs, %d benchmark jobs: %s" %
          (len(entries), sum(e["benchmark"] for e in entries), out / "corpus.json"))


if __name__ == "__main__":
    main()
