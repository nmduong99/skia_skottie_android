#!/usr/bin/env python3
"""Builds libskottie_android.so (wmotion Skottie runtime) for Android.

    python skottie_player/wmotion/build.py                 # all default ABIs
    python skottie_player/wmotion/build.py --abi arm64-v8a
    python skottie_player/wmotion/build.py --sync          # fetch gn/ninja and third_party first

The build uses its own GN root target (//skottie_player/wmotion), so no upstream Skia file is
edited. Outputs:

    out/wmotion/<abi>/libskottie_android.so        unstripped, keep for symbolization
    skottie_player/wmotion/dist/<abi>/...so        stripped, the file to ship

The NDK is taken from --ndk, then ANDROID_NDK_HOME / ANDROID_NDK_ROOT / NDK_HOME, then the
newest NDK under the Android SDK. r28 or newer is required for 16 KB page alignment.
"""

import argparse
import gzip
import os
import platform
import re
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SKIA = os.path.normpath(os.path.join(HERE, "..", ".."))
ROOT_TARGET = "//skottie_player/wmotion"
LIBRARY = "libskottie_android.so"

ABIS = {
    "arm64-v8a": "arm64",
    "armeabi-v7a": "arm",
    "x86_64": "x64",
}
DEFAULT_ABIS = ["arm64-v8a", "armeabi-v7a", "x86_64"]

# GN arguments shared by every ABI. Keep: GL Ganesh, Skottie, skshaper + HarfBuzz, skunicode
# (ICU), FreeType, PNG/JPEG/GIF/WebP decoders. Everything else is switched off.
COMMON_ARGS = """\
is_official_build = true
is_component_build = false
is_trivial_abi = false
target_os = "android"
ndk_api = 24

skia_enable_tools = false
skia_enable_ganesh = true
skia_enable_graphite = false
skia_use_gl = true
skia_use_vulkan = false
skia_use_dawn = false

skia_enable_skottie = true
skia_enable_pdf = false
skia_enable_svg = false
skia_enable_skparagraph = false
skia_use_xps = false
skia_use_dng_sdk = false
skia_use_piex = false
skia_use_perfetto = false
skia_use_libavif = false
skia_use_libjxl_decode = false
skia_use_lua = false
skia_use_partition_alloc = false

skia_use_libjpeg_turbo_decode = true
skia_use_libpng_decode = true
skia_use_libwebp_decode = true
skia_use_wuffs = true
skia_use_libjpeg_turbo_encode = false
skia_use_libpng_encode = false
skia_use_libwebp_encode = false

skia_use_freetype = true
skia_use_harfbuzz = true
skia_use_icu = true
skia_use_expat = false
skia_enable_fontmgr_android = false
skia_enable_fontmgr_android_ndk = false
skia_enable_fontmgr_custom_empty = true

skia_use_system_expat = false
skia_use_system_freetype2 = false
skia_use_system_harfbuzz = false
skia_use_system_icu = false
skia_use_system_libjpeg_turbo = false
skia_use_system_libpng = false
skia_use_system_libwebp = false
skia_use_system_zlib = false
"""


def run(command, **kwargs):
    print("+ " + " ".join(command), flush=True)
    subprocess.check_call(command, **kwargs)


def exe(name):
    return name + (".exe" if os.name == "nt" else "")


def find_ndk(explicit):
    candidates = [explicit] + [os.environ.get(v) for v in
                               ("ANDROID_NDK_HOME", "ANDROID_NDK_ROOT", "NDK_HOME")]
    for candidate in candidates:
        if candidate and os.path.isdir(candidate):
            return candidate
    sdk_roots = [os.environ.get("ANDROID_HOME"), os.environ.get("ANDROID_SDK_ROOT")]
    if os.name == "nt":
        sdk_roots.append(os.path.join(os.environ.get("LOCALAPPDATA", ""), "Android", "Sdk"))
    else:
        sdk_roots += [os.path.expanduser("~/Android/Sdk"),
                      os.path.expanduser("~/Library/Android/sdk")]
    for sdk in sdk_roots:
        ndk_dir = os.path.join(sdk, "ndk") if sdk else None
        if ndk_dir and os.path.isdir(ndk_dir):
            def key(version):
                return [int(p) for p in re.findall(r"\d+", version)]
            versions = sorted(os.listdir(ndk_dir), key=key)
            if versions:
                return os.path.join(ndk_dir, versions[-1])
    sys.exit("Android NDK not found; pass --ndk or set ANDROID_NDK_HOME.")


def ndk_tool(ndk, tool):
    host = {"Windows": "windows-x86_64", "Linux": "linux-x86_64",
            "Darwin": "darwin-x86_64"}[platform.system()]
    return os.path.join(ndk, "toolchains", "llvm", "prebuilt", host, "bin", exe(tool))


def find_tool(name, bundled):
    if os.path.isfile(bundled):
        return bundled
    found = shutil.which(name)
    if not found:
        sys.exit("%s not found; run with --sync or put it on PATH." % name)
    return found


def sync():
    run([sys.executable, os.path.join(SKIA, "tools", "git-sync-deps")], cwd=SKIA)
    run([sys.executable, os.path.join(SKIA, "bin", "fetch-ninja")], cwd=SKIA)


def check_alignment(readelf, library):
    """Every LOAD segment and the end of RELRO must sit on a 16 KB boundary."""
    output = subprocess.check_output([readelf, "-lW", library], text=True)
    ok = True
    for line in output.splitlines():
        fields = line.split()
        if not fields:
            continue
        if fields[0] == "LOAD" and int(fields[-1], 16) < 0x4000:
            ok = False
        if fields[0] == "GNU_RELRO":
            end = int(fields[2], 16) + int(fields[5], 16)
            if end % 0x4000:
                ok = False
    return ok


def build(abi, ndk, gn, ninja):
    out_dir = os.path.join(SKIA, "out", "wmotion", abi)
    os.makedirs(out_dir, exist_ok=True)
    args = COMMON_ARGS + 'target_cpu = "%s"\nndk = "%s"\n' % (ABIS[abi], ndk.replace("\\", "/"))
    args_path = os.path.join(out_dir, "args.gn")
    if not os.path.isfile(args_path) or open(args_path).read() != args:
        with open(args_path, "w", newline="\n") as f:
            f.write(args)
    # The committed copy only differs by the machine-specific NDK path.
    with open(os.path.join(HERE, "args", abi + ".gn"), "w", newline="\n") as f:
        f.write(COMMON_ARGS + 'target_cpu = "%s"\n# ndk = "<path to NDK r28+>"\n' % ABIS[abi])

    run([gn, "gen", out_dir, "--root-target=" + ROOT_TARGET], cwd=SKIA)
    run([ninja, "-C", out_dir, LIBRARY], cwd=SKIA)

    unstripped = os.path.join(out_dir, LIBRARY)
    dist_dir = os.path.join(HERE, "dist", abi)
    os.makedirs(dist_dir, exist_ok=True)
    stripped = os.path.join(dist_dir, LIBRARY)
    run([ndk_tool(ndk, "llvm-strip"), "--strip-unneeded", "-o", stripped, unstripped])

    exported = subprocess.check_output(
        [ndk_tool(ndk, "llvm-nm"), "-D", "--defined-only", stripped], text=True).split("\n")
    symbols = [line.split()[-1] for line in exported if line.strip()]
    foreign = [s for s in symbols if not s.startswith(("Java_", "JNI_On"))]
    with open(stripped, "rb") as f:
        gz_size = len(gzip.compress(f.read(), 9))
    return {
        "abi": abi,
        "unstripped": os.path.getsize(unstripped),
        "stripped": os.path.getsize(stripped),
        "gzip": gz_size,
        "exports": len(symbols),
        "foreign": foreign,
        "aligned": check_alignment(ndk_tool(ndk, "llvm-readelf"), stripped),
    }


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("--abi", action="append", choices=sorted(ABIS),
                        help="ABI to build; repeatable (default: %s)" % ", ".join(DEFAULT_ABIS))
    parser.add_argument("--ndk", help="path to the Android NDK (r28 or newer)")
    parser.add_argument("--sync", action="store_true",
                        help="run tools/git-sync-deps and fetch ninja before building")
    options = parser.parse_args()

    if options.sync:
        sync()
    ndk = find_ndk(options.ndk)
    gn = find_tool("gn", os.path.join(SKIA, "bin", exe("gn")))
    ninja = find_tool("ninja", os.path.join(SKIA, "third_party", "ninja", exe("ninja")))
    print("NDK: %s" % ndk)
    os.makedirs(os.path.join(HERE, "args"), exist_ok=True)

    results = [build(abi, ndk, gn, ninja) for abi in (options.abi or DEFAULT_ABIS)]

    print("\n%-12s %12s %12s %12s %8s %6s" %
          ("abi", "unstripped", "stripped", "gzip", "exports", "16KB"))
    failed = False
    for r in results:
        print("%-12s %12d %12d %12d %8d %6s" % (r["abi"], r["unstripped"], r["stripped"],
                                               r["gzip"], r["exports"],
                                               "ok" if r["aligned"] else "FAIL"))
        if r["foreign"]:
            failed = True
            print("  non-JNI exports: %s" % ", ".join(r["foreign"][:10]))
        failed |= not r["aligned"]
    sys.exit(1 if failed else 0)


if __name__ == "__main__":
    main()
