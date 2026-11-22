#!/usr/bin/env python3
"""Runs the acceptance checks of the host render tool contract (v1).

    python3 skottie_player/wskottie_render_tool/tests/run_acceptance.py
        [--tool <wmotion-render>]      default: $WMOTION_RENDER, then the build script's dist/
        [--ndk <Android NDK>]          builds the Android library and compares its exports (20)
        [--clean-image <image>]        runs the executable in that container image (19)
        [--runtime-hooks-test <path>]  H35A test built in the host GN tree by default
        [--keep]                       keep the scratch directory

Prints one line per check: PASS, FAIL or NOT-RUN. A check whose prerequisite is missing is
NOT-RUN, never a pass. Exit code 0 when every check passed, 1 when one failed, 3 when none
failed but some did not run. Needs Python 3 with Pillow.
"""

import argparse
import hashlib
import os
import platform
import subprocess
import sys
import traceback

import checks_content
import checks_h40
import checks_core
import checks_rules
import checks_times
import checks_upgrade
import harness as h


class Context:
    def __init__(self, tool, workspace, options):
        self.tool = tool
        self.ws = workspace
        self.options = options


def run_one(function, ctx):
    try:
        return "PASS", function(ctx)
    except h.NotRun as reason:
        return "NOT-RUN", str(reason)
    except h.Failure as reason:
        return "FAIL", str(reason)
    except Exception:  # A broken check is a failed check, with its cause shown.
        return "FAIL", "the check itself raised: " + traceback.format_exc().strip().splitlines()[-1]


def headless(ctx, results):
    """Check 2: everything above ran with no display, on an executable that cannot open one."""
    if any(name in os.environ for name in ("DISPLAY", "WAYLAND_DISPLAY")):
        hidden = "DISPLAY removed from the tool's environment"
    else:
        hidden = "no DISPLAY in this session"
    linked = [l for l in ctx.tool.ldd() if any(name in l for name in h.GPU_LIBRARIES)]
    h.expect(not linked, "the executable links display or GPU libraries: %r" % linked)
    failed = [number for number, (status, _) in results.items()
              if status == "FAIL" and number not in (19, 20)]
    h.expect(not failed, "checks %r failed under these conditions" % sorted(failed))
    return "%s; no GL, EGL, Vulkan, X11, Wayland or fontconfig library is linked" % hidden


def runtime_hooks(ctx):
    test = os.path.abspath(ctx.options.runtime_hooks_test)
    if not os.path.isfile(test):
        raise h.NotRun("build the wmotion-runtime-hooks-test target or pass --runtime-hooks-test")
    result = subprocess.run([test], cwd=h.ROOT, env=ctx.tool.env, capture_output=True, text=True)
    h.expect(result.returncode == 0, result.stderr.strip() or "runtime hook test failed")
    return result.stdout.strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--tool", default=os.environ.get("WMOTION_RENDER", h.DEFAULT_TOOL))
    parser.add_argument("--runtime-hooks-test", default=os.path.join(
        h.ROOT, "out/wskottie_render_tool/linux-x64/wmotion-runtime-hooks-test"))
    parser.add_argument("--ndk")
    parser.add_argument("--clean-image", dest="clean_image")
    parser.add_argument("--keep", action="store_true")
    options = parser.parse_args()

    if not os.path.isfile(options.tool):
        sys.exit("wmotion-render not found at %s; build it or pass --tool" % options.tool)
    tool = h.Tool(options.tool)
    with open(tool.path, "rb") as f:
        digest = hashlib.sha256(f.read()).hexdigest()
    print("tool     %s" % tool.path)
    print("sha256   %s" % digest)
    print("version  %s" % tool.run("version")[1].strip())
    print("machine  %s, %s, Python %s" % (platform.platform(), platform.machine(),
                                          platform.python_version()))
    print()

    workspace = h.Workspace()
    ctx = Context(tool, workspace, options)
    results, titles = {}, {2: "Headless"}
    try:
        for number, title, function in checks_core.CHECKS + checks_content.CHECKS:
            titles[number] = title
            results[number] = run_one(function, ctx)
        results[2] = run_one(lambda c: headless(c, results), ctx)
        for number in sorted(results):
            status, detail = results[number]
            print("%-7s AC-%02d %s: %s" % (status, number, titles[number], detail))
        print()
        rules = []
        for title, function in checks_rules.RULES:
            status, detail = run_one(function, ctx)
            rules.append(status)
            print("%-7s RULE  %s: %s" % (status, title, detail))
        for title, function in checks_upgrade.CHECKS:
            status, detail = run_one(function, ctx)
            rules.append(status)
            print("%-7s UPGRADE %s: %s" % (status, title, detail))
        for title, function in checks_times.CHECKS:
            status, detail = run_one(function, ctx)
            rules.append(status)
            print("%-7s H26   %s: %s" % (status, title, detail))
        for title, function in checks_h40.CHECKS:
            status, detail = run_one(function, ctx)
            rules.append(status)
            print("%-7s H40   %s: %s" % (status, title, detail))
        status, detail = run_one(runtime_hooks, ctx)
        rules.append(status)
        print("%-7s H35A  Runtime hooks: %s" % (status, detail))
    finally:
        if options.keep:
            print("\nscratch directory kept: %s" % workspace.root)
        else:
            workspace.close()

    statuses = [status for status, _ in results.values()] + rules
    counts = {s: statuses.count(s) for s in ("PASS", "FAIL", "NOT-RUN")}
    print("\n%d passed, %d failed, %d not run" % (counts["PASS"], counts["FAIL"], counts["NOT-RUN"]))
    return 1 if counts["FAIL"] else 3 if counts["NOT-RUN"] else 0


if __name__ == "__main__":
    sys.exit(main())
