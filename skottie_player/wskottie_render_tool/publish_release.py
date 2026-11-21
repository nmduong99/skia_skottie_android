#!/usr/bin/env python3
"""Publish the pinned CPU host/Android pair named by a reviewed release manifest."""

import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[2]
TOOL = "skottie_player/wskottie_render_tool"
CONTRACT = "docs/wmotion/contracts"
ABIS = ("arm64-v8a", "armeabi-v7a", "x86_64")
HOST = Path("linux-x64/cpu")


def git(*args):
    return subprocess.check_output(["git", "-C", ROOT, *args])


def release_root():
    # Linked worktrees share the main checkout's local release store.
    common = Path(git("rev-parse", "--path-format=absolute", "--git-common-dir").decode().strip())
    return common.parent / "skottie_player/releases"


def fingerprint(path):
    with path.open("rb") as stream:
        return {"bytes": path.stat().st_size, "sha256": hashlib.file_digest(stream, "sha256").hexdigest()}


def stage_payload(stage, commit, host, android, acceptance=None):
    def copy(source, relative):
        dest = stage / relative
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, dest)

    for name in ("wmotion-render", "build-info.json"):
        copy(host / name, HOST / name)
    (stage / HOST / "wmotion-render").chmod(0o755)
    for abi in ABIS:
        for folder in ("android", "symbols/android"):
            path = Path(folder) / abi / "libskottie_android.so"
            copy(android / path, path)

    # Use the CPU build revision even when publishing from a newer checkout.
    samples = f"{CONTRACT}/skottie-host-render-tool/samples/"
    sources = {name: f"{TOOL}/{name}" for name in
               ("SUPPORTED_FEATURES.md", "supported-features.json", "acceptance-results.txt")}
    for path in git("ls-tree", "-r", "--name-only", commit, "--", samples).decode().splitlines():
        if path.endswith((".json", ".png")):
            sources["samples/" + path.removeprefix(samples)] = path
    for name in ("NotoSerif-Regular.ttf", "OFL.txt"):
        sources["samples/fonts/" + name] = f"{TOOL}/tests/fixtures/fonts/{name}"
    sources["samples/skottie-native-runtime-sample.json"] = f"{CONTRACT}/samples/skottie-native-runtime-sample.json"
    hook_fixture = f"{TOOL}/tests/fixtures/runtime-hooks.json"
    if git("ls-tree", "--name-only", commit, "--", hook_fixture).strip():
        sources["samples/runtime-hooks.json"] = hook_fixture
    if acceptance is not None:
        copy(acceptance, "acceptance-results.txt")
        del sources["acceptance-results.txt"]
    for relative, source in sources.items():
        dest = stage / relative
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(git("show", f"{commit}:{source}"))


def verify(stage, manifest):
    files = {p.relative_to(stage).as_posix(): fingerprint(p)
             for p in stage.rglob("*") if p.is_file() and p != stage / "release.json"}
    if files != manifest["files"]:
        raise ValueError("release payload differs from manifest: " + ", ".join(
            k for k in sorted(files.keys() | manifest["files"].keys())
            if files.get(k) != manifest["files"].get(k)))
    exe = stage / HOST / "wmotion-render"
    version = json.loads(subprocess.check_output([exe, "version"]))
    info = json.loads((exe.parent / "build-info.json").read_bytes())
    if (version != info["version"] or version != manifest["hostVersion"]
            or version["backend"] != "cpu" or version["forkCommit"] != manifest["forkCommit"]
            or version["skiaMilestone"] != manifest["skiaMilestone"]
            or info["forkCommit"] != version["forkCommit"] or info["executable"] != exe.name
            or any(version["contract"] != manifest["contracts"][k] for k in ("cli", "job", "report"))
            or any(info[k] != v for k, v in files[(HOST / exe.name).as_posix()].items())):
        raise ValueError("CPU version or build-info differs from release manifest")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--host-dir", type=Path, required=True, help="CPU executable and build-info.json")
    parser.add_argument("--android-dir", type=Path, required=True, help="contains android/ and symbols/android/")
    parser.add_argument("--acceptance-results", type=Path,
                        help="acceptance output for the built CPU executable")
    args = parser.parse_args()
    raw = args.manifest.read_bytes()
    manifest = json.loads(raw)
    rid = manifest["releaseId"]
    if (manifest["channel"] != "cpu" or not re.fullmatch(r"m[0-9]+-[0-9]{8}-[0-9]+", rid)
            or not re.fullmatch(r"[0-9a-f]{40}", manifest["forkCommit"])):
        parser.error("expected a CPU release ID m<milestone>-YYYYMMDD-<sequence> and a full source SHA")
    root = release_root()
    root.mkdir(parents=True, exist_ok=True)
    dest = root / rid
    if dest.exists():
        parser.error(f"release already exists: {dest}")
    with tempfile.TemporaryDirectory(prefix=".publish-", dir=root) as temp:
        stage = Path(temp) / "bundle"
        stage_payload(stage, manifest["forkCommit"], args.host_dir, args.android_dir, args.acceptance_results)
        verify(stage, manifest)
        (stage / "release.json").write_bytes(raw)
        for path in stage.rglob("*"):
            if path.is_file():
                path.chmod(0o555 if path == stage / HOST / "wmotion-render" else 0o444)
        # Same filesystem. A concurrent publish cannot replace a populated directory.
        stage.rename(dest)
    print(dest)


if __name__ == "__main__":
    main()
