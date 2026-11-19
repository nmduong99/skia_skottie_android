#!/usr/bin/env python3
"""Build wmotion-render, the Linux host render tool.

    python3 skottie_player/wskottie_render_tool/build.py           # generate, build, copy
    python3 skottie_player/wskottie_render_tool/build.py --sync    # fresh clone: fetch deps first
    python3 skottie_player/wskottie_render_tool/build.py --backend gpu --jobs 6  # experiment

Outputs:
    out/wskottie_render_tool/linux-x64/wmotion-render              build tree (git-ignored)
    skottie_player/wskottie_render_tool/dist/linux-x64/cpu/        local build staging, with
                                                                   its SHA-256 and build facts

Requirements: Python 3, clang and clang++ on PATH, bin/gn and ninja (fetched by --sync).
--sync fetches the third-party sources pinned by DEPS; it never changes the Skia revision.
GPU uses the separate linux-x64-gpu build tree and dist/linux-x64/gpu/wmotion-render-gpu.
See GPU_EXPERIMENT.md for required runtime EGL/OpenGL and the provisional interface.
"""

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
TARGET = "//skottie_player/wskottie_render_tool"
EXECUTABLE = "wmotion-render"
PLATFORM = "linux-x64"
ARGS_FILE = os.path.join(HERE, "args", PLATFORM + ".gn")
OUT_DIR = os.path.join(ROOT, "out", "wskottie_render_tool", PLATFORM)
DIST_DIR = os.path.join(HERE, "dist", PLATFORM, "cpu")


def run(command, **kwargs):
    print("+ " + " ".join(command), flush=True)
    subprocess.check_call(command, **kwargs)


def output(command, **kwargs):
    return subprocess.check_output(command, text=True, **kwargs).strip()


def find_tool(name, bundled):
    for candidate in bundled:
        if os.path.isfile(candidate):
            return candidate
    found = shutil.which(name)
    if not found:
        sys.exit("%s not found; run with --sync or put it on PATH" % name)
    return found


def sync():
    env = dict(os.environ, GIT_SYNC_DEPS_SKIP_EMSDK="1")
    run([sys.executable, os.path.join(ROOT, "tools", "git-sync-deps")], cwd=ROOT, env=env)
    run([sys.executable, os.path.join(ROOT, "bin", "fetch-ninja")], cwd=ROOT)


def fork_commit():
    """The commit being built, marked when the tree has changes that are not committed."""
    commit = output(["git", "rev-parse", "HEAD"], cwd=ROOT)
    dirty = output(["git", "status", "--porcelain"], cwd=ROOT)
    return commit + ("-dirty" if dirty else "")


def read_args(args_file=ARGS_FILE):
    with open(args_file, encoding="utf-8") as f:
        lines = [line.strip() for line in f]
    return [line for line in lines if line and not line.startswith("#")]


def sha256(path):
    digest = hashlib.sha256()
    with open(path, "rb") as f:
        for block in iter(lambda: f.read(1 << 20), b""):
            digest.update(block)
    return digest.hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--backend", choices=("cpu", "gpu"), default="cpu",
                        help="GPU is experimental and uses separate binary/output directories")
    parser.add_argument("--jobs", type=int, help="parallel Ninja jobs")
    parser.add_argument("--sync", action="store_true",
                        help="fetch pinned third-party sources and ninja first")
    parser.add_argument("--out", help="also copy the executable into this directory")
    options = parser.parse_args()
    if options.jobs is not None and options.jobs < 1:
        parser.error("--jobs must be positive")

    if options.out:
        from pathlib import Path
        from publish_release import release_root

        dest = Path(options.out).resolve()
        if dest.is_relative_to(release_root()):
            parser.error("--out targets a published release directory; use publish_release.py")

    if options.sync:
        sync()
    gn = find_tool("gn", [os.path.join(ROOT, "bin", "gn")])
    ninja = find_tool("ninja", [os.path.join(ROOT, "third_party", "ninja", "ninja")])

    gpu = options.backend == "gpu"
    executable = "wmotion-render-gpu" if gpu else EXECUTABLE
    out_dir = OUT_DIR + "-gpu" if gpu else OUT_DIR
    dist_dir = os.path.join(HERE, "dist", PLATFORM, options.backend)
    args_file = os.path.join(HERE, "args", "linux-x64-gpu.gn") if gpu else ARGS_FILE
    commit = fork_commit()
    args = read_args(args_file) + ['wmotion_fork_commit = "%s"' % commit]
    run([gn, "gen", out_dir, "--root-target=" + TARGET, "--fail-on-unused-args", "--args=" + " ".join(args)], cwd=ROOT)
    run([ninja, "-C", out_dir] + (["-j", str(options.jobs)] if options.jobs else []) + [executable], cwd=ROOT)

    built = os.path.join(out_dir, executable)
    os.makedirs(dist_dir, exist_ok=True)
    shipped = os.path.join(dist_dir, executable)
    shutil.copy2(built, shipped)

    facts = {
        "executable": executable,
        "sha256": sha256(shipped),
        "bytes": os.path.getsize(shipped),
        "forkCommit": commit,
        "version": json.loads(output([shipped, "version"])),
        "compiler": output(["clang", "--version"]).split("\n")[0],
        "ldd": output(["ldd", shipped]).split("\n"),
        "args": read_args(args_file),
    }
    with open(os.path.join(dist_dir, "build-info.json"), "w", encoding="utf-8") as f:
        json.dump(facts, f, indent=2)
        f.write("\n")
    if options.out:
        os.makedirs(options.out, exist_ok=True)
        shutil.copy2(shipped, os.path.join(options.out, executable))
        shutil.copy2(os.path.join(dist_dir, "build-info.json"),
                     os.path.join(options.out, "build-info.json"))

    print()
    print("%s  %d bytes" % (shipped, facts["bytes"]))
    print("sha256 %s" % facts["sha256"])
    print("commit %s" % commit)
    for line in facts["ldd"]:
        print("  " + line.strip())


if __name__ == "__main__":
    main()
