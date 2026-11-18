"""Shared pieces of the acceptance runner: running the tool, a scratch workspace, pixels."""

import json
import os
import shutil
import subprocess
import tempfile

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL_DIR = os.path.dirname(HERE)
ROOT = os.path.dirname(os.path.dirname(TOOL_DIR))
FIXTURES = os.path.join(HERE, "fixtures")
FONT = os.path.join(FIXTURES, "fonts", "NotoSerif-Regular.ttf")
CONTRACT_SAMPLES = os.path.join(ROOT, "docs", "wmotion", "contracts", "skottie-host-render-tool", "samples")
ANDROID_SAMPLE = os.path.join(ROOT, "docs", "wmotion", "contracts", "samples",
                              "skottie-native-runtime-sample.json")
DEFAULT_TOOL = os.path.join(TOOL_DIR, "dist", "linux-x64", "cpu", "wmotion-render")
GPU_LIBRARIES = ("libGL", "libEGL", "libGLES", "libvulkan", "libX11", "libxcb", "libwayland",
                 "libfontconfig", "libdrm", "libgbm")
RUNTIME_LIBRARIES = ("linux-vdso", "libc.so", "libm.so", "libstdc++", "libgcc_s", "ld-linux",
                     "libpthread", "libdl.so", "librt.so")


class Failure(Exception):
    """A check's condition does not hold."""


class NotRun(Exception):
    """A check's prerequisite is missing. This is not a pass."""


def expect(condition, message):
    if not condition:
        raise Failure(message)


class Tool:
    def __init__(self, path):
        self.path = os.path.abspath(path)
        # Every invocation runs without a display. CPU library isolation is checked separately;
        # the experimental GPU runner reuses this harness with headless EGLDevice access.
        self.env = {k: v for k, v in os.environ.items()
                    if k not in ("DISPLAY", "WAYLAND_DISPLAY", "XAUTHORITY")}

    def run(self, *args, timeout=600):
        done = subprocess.run([self.path, *args], env=self.env, capture_output=True, text=True,
                              timeout=timeout)
        return done.returncode, done.stdout, done.stderr

    def version(self):
        code, out, _ = self.run("version")
        expect(code == 0, "version exited %d" % code)
        return json.loads(out)

    def ldd(self):
        out = subprocess.run(["ldd", self.path], capture_output=True, text=True).stdout
        return [line.strip() for line in out.splitlines() if line.strip()]


class Workspace:
    """A temporary directory holding the contract samples as supplied, plus the font."""

    def __init__(self):
        self.root = tempfile.mkdtemp(prefix="wmotion-acceptance-")
        self.samples = os.path.join(self.root, "samples")
        shutil.copytree(CONTRACT_SAMPLES, self.samples)
        shutil.copy2(FONT, os.path.join(self.samples, "fonts", "NotoSerif-Regular.ttf"))
        self.jobs = os.path.join(self.root, "jobs")
        os.makedirs(self.jobs)
        self._counter = 0

    def close(self):
        shutil.rmtree(self.root, ignore_errors=True)

    def out(self, name):
        return os.path.join(self.root, "out", name)

    def job(self, body):
        """Writes a job file next to nothing: its paths must be absolute."""
        self._counter += 1
        path = os.path.join(self.jobs, "job-%03d.json" % self._counter)
        with open(path, "w", encoding="utf-8") as f:
            json.dump(body, f, ensure_ascii=False)
        return path


def render_job(document, **fields):
    job = {"contract": 1, "document": document, "frames": {"times": []}}
    job.update(fields)
    return job


def font_entry(name):
    return {"name": name, "file": FONT}


def fixture(name):
    return os.path.join(FIXTURES, name)


def read_json(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


def read_report(out_dir):
    return read_json(os.path.join(out_dir, "report.json"))


def image_files(out_dir):
    found = []
    for directory, _, files in os.walk(out_dir):
        found += [os.path.join(directory, f) for f in files if f.lower().endswith(".png")]
    return sorted(found)


def load_rgba(path):
    with Image.open(path) as image:
        return image.convert("RGBA")


def mean_difference(a, b):
    """Mean absolute channel difference of two same-size RGBA images, 0..255."""
    data_a, data_b = a.tobytes(), b.tobytes()
    return sum(abs(x - y) for x, y in zip(data_a, data_b)) / max(1, len(data_a))


def matching_box(image, predicate):
    """(count, left, top, right, bottom) of the pixels predicate(r, g, b, a) accepts."""
    width, height = image.size
    pixels = image.load()
    count, left, top, right, bottom = 0, width, height, -1, -1
    for y in range(height):
        for x in range(width):
            if predicate(*pixels[x, y]):
                count += 1
                left, right = min(left, x), max(right, x)
                top, bottom = min(top, y), max(bottom, y)
    return count, left, top, right + 1, bottom + 1


def centroid(image, predicate):
    width, height = image.size
    pixels = image.load()
    count = sum_x = sum_y = 0
    for y in range(height):
        for x in range(width):
            if predicate(*pixels[x, y]):
                count += 1
                sum_x += x
                sum_y += y
    return (count, sum_x / count, sum_y / count) if count else (0, 0.0, 0.0)


def _bezier_progress(x, x1, y1, x2, y2):
    """y of the cubic Bezier easing curve through (0,0) (x1,y1) (x2,y2) (1,1) at abscissa x."""
    low, high = 0.0, 1.0
    for _ in range(40):
        t = (low + high) / 2
        value = 3 * (1 - t) ** 2 * t * x1 + 3 * (1 - t) * t ** 2 * x2 + t ** 3
        low, high = (t, high) if value < x else (low, t)
    t = (low + high) / 2
    return 3 * (1 - t) ** 2 * t * y1 + 3 * (1 - t) * t ** 2 * y2 + t ** 3


def property_at(prop, frame):
    """Value of a Lottie property (static or keyframed, hold or Bezier timing) at a frame."""
    if not prop.get("a"):
        return prop["k"]
    keys = prop["k"]
    if frame <= keys[0]["t"]:
        return keys[0]["s"]
    for current, following in zip(keys, keys[1:]):
        if current["t"] <= frame < following["t"]:
            if current.get("h"):
                return current["s"]
            x = (frame - current["t"]) / (following["t"] - current["t"])
            o, i = current.get("o"), current.get("i")
            progress = x
            if o and i:
                progress = _bezier_progress(x, o["x"][0], o["y"][0], i["x"][0], i["y"][0])
            end = current.get("e", following["s"])
            return [a + (b - a) * progress for a, b in zip(current["s"], end)]
    return keys[-1]["s"]
