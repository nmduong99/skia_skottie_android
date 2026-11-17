#!/usr/bin/env python3
"""Writes the small Lottie documents the acceptance checks need into fixtures/.

The files are committed; run this only to change them. Everything is plain Lottie that the
foundation's compiler could have written, except where a check needs something else on purpose.
"""

import json
import os

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "fixtures")

LINEAR = {"o": {"x": [0.167], "y": [0.167]}, "i": {"x": [0.833], "y": [0.833]}}


def static(value):
    return {"a": 0, "k": value}


def keyed(points):
    """points: [(frame, value), ...] with linear timing between them."""
    frames = []
    for index, (frame, value) in enumerate(points):
        entry = {"t": frame, "s": value}
        if index + 1 < len(points):
            entry.update(LINEAR)
        frames.append(entry)
    return {"a": 1, "k": frames}


def transform(position=None, opacity=None):
    return {
        "o": opacity if opacity is not None else static(100),
        "r": static(0),
        "p": position if position is not None else static([0, 0, 0]),
        "a": static([0, 0, 0]),
        "s": static([100, 100, 100]),
    }


def rect_layer(name, index, size, color, frames, ks):
    return {
        "ddd": 0, "ind": index, "ty": 4, "nm": name, "sr": 1, "ks": ks, "ao": 0,
        "shapes": [{
            "ty": "gr", "nm": "group",
            "it": [
                {"ty": "rc", "d": 1, "s": static(size), "p": static([0, 0]), "r": static(0),
                 "nm": "rect"},
                {"ty": "fl", "c": static(color), "o": static(100), "r": 1, "nm": "fill"},
                {"ty": "tr", "p": static([0, 0]), "a": static([0, 0]), "s": static([100, 100]),
                 "r": static(0), "o": static(100)},
            ],
        }],
        "ip": 0, "op": frames, "st": 0, "bm": 0,
    }


def document(name, width, height, frames, layers, fonts=None, assets=None):
    doc = {"v": "5.7.4", "fr": 30, "ip": 0, "op": frames, "w": width, "h": height, "nm": name,
           "ddd": 0, "assets": assets or [], "layers": layers}
    if fonts is not None:
        doc["fonts"] = {"list": fonts}
    return doc


def write(name, doc):
    path = os.path.join(OUT, name)
    with open(path, "w", encoding="utf-8") as f:
        json.dump(doc, f, ensure_ascii=False, separators=(",", ":"))
        f.write("\n")


def text_layer(name, index, font, text, frames):
    # A 960x220 box whose top-left corner is at (60, 90) on the canvas.
    return {
        "ddd": 0, "ind": index, "ty": 5, "nm": name, "sr": 1,
        "ks": transform(position=static([540, 200, 0])), "ao": 0, "ip": 0, "op": frames,
        "st": 0, "bm": 0,
        "t": {
            "d": {"k": [{"t": 0, "s": {
                "f": font, "t": text, "s": 84, "lh": 100.8, "ls": 0, "tr": 0, "j": 2,
                "fc": [1, 1, 1], "sz": [960, 220], "ps": [-480, -110], "rs": 2, "vj": 4}}]},
            "p": {}, "m": {"g": 1, "a": static([0, 0])}, "a": [],
        },
    }


def main():
    os.makedirs(OUT, exist_ok=True)
    white = [1, 1, 1, 1]

    # Moves for 20 frames, stands still for 20, returns in 15, rests: frame 59 equals frame 0.
    loop = keyed([(0, [50, 100, 0]), (20, [150, 100, 0]), (40, [150, 100, 0]),
                  (55, [50, 100, 0]), (60, [50, 100, 0])])
    write("still-loop.json", document("still-loop", 200, 200, 60, [
        rect_layer("box", 1, [40, 40], white, 60, transform(position=loop))]))

    # Keeps moving: the last frame is far from the first.
    write("no-loop.json", document("no-loop", 200, 200, 60, [
        rect_layer("box", 1, [40, 40], white, 60,
                   transform(position=keyed([(0, [50, 100, 0]), (60, [150, 100, 0])])))]))

    # One 160x120 rectangle with its top-left corner at (100, 60) on a transparent 400x300 canvas.
    write("transparent-rect.json", document("transparent-rect", 400, 300, 30, [
        rect_layer("box", 1, [160, 120], white, 30, transform(position=static([180, 120, 0])))]))

    # Wider than the tool's output limit at scale 1.
    write("too-wide.json", document("too-wide", 5000, 100, 30, [
        rect_layer("box", 1, [40, 40], white, 30, transform(position=static([50, 50, 0])))]))

    # An expression on opacity and an effect Skottie does not implement.
    expression = static(100)
    expression["x"] = "var $bm_rt; $bm_rt = time * 10;"
    layer = rect_layer("box", 1, [80, 80], white, 30, transform(position=static([100, 100, 0]),
                                                               opacity=expression))
    layer["ef"] = [{"ty": 5, "nm": "Lens Flare", "mn": "ADBE Lens Flare", "np": 1, "en": 1,
                    "ef": [{"ty": 0, "nm": "Flare Brightness", "mn": "ADBE Lens Flare-0002",
                            "v": static(100)}]}]
    write("unsupported.json", document("unsupported", 200, 200, 30, [layer]))

    # Text only, on a transparent canvas.
    font = {"fName": "probe-font", "fFamily": "NotoSerif", "fStyle": "Regular", "fPath": "",
            "ascent": 75, "origin": 3}
    write("text-only.json", document("text-only", 1080, 400, 30, [
        text_layer("title", 1, "probe-font", "Áo thun cổ tròn", 30)], fonts=[font]))

    # Loads, but is not a Lottie document.
    with open(os.path.join(OUT, "not-lottie.json"), "w", encoding="utf-8") as f:
        f.write('{"hello": "world", "items": [1, 2, 3]}\n')
    # Empty file.
    open(os.path.join(OUT, "empty.json"), "w").close()
    # A real document cut in the middle.
    whole = json.dumps(document("truncated", 200, 200, 30, [
        rect_layer("box", 1, [40, 40], white, 30, transform(position=static([100, 100, 0])))]))
    with open(os.path.join(OUT, "truncated.json"), "w", encoding="utf-8") as f:
        f.write(whole[: len(whole) // 2])


if __name__ == "__main__":
    main()
