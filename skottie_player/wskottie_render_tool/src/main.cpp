/*
 * wmotion-render: renders a Lottie document with the Skottie the Android library ships and
 * reports what was drawn. Contract: docs/contracts/skottie-host-render-tool/README.md (v1).
 *
 *   wmotion-render version
 *   wmotion-render render  --job <job.json> --out <directory>
 *   wmotion-render measure --job <job.json> --out <directory>
 *
 * Standard output carries nothing except for `version`; diagnostics go to standard error.
 */

#include "skottie_player/wskottie_render_tool/src/Commands.h"

#include <cstdio>
#include <string>

namespace {

int usage(const char* problem) {
    fprintf(stderr,
            "wmotion-render: %s\n"
            "usage: wmotion-render version\n"
            "       wmotion-render render  --job <job.json> --out <directory>\n"
            "       wmotion-render measure --job <job.json> --out <directory>\n",
            problem);
    return wmr::kExitUsage;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 2) return usage("a command is required");
    const std::string command = argv[1];

    if (command == "version") {
        if (argc != 2) return usage("'version' takes no arguments");
        return wmr::RunVersion();
    }
    if (command != "render" && command != "measure") {
        return usage(("unknown command '" + command + "'").c_str());
    }

    std::string job, out;
    bool hasJob = false, hasOut = false;
    for (int i = 2; i < argc; ++i) {
        const std::string argument = argv[i];
        std::string* target = nullptr;
        bool* seen = nullptr;
        if (argument == "--job") {
            target = &job;
            seen = &hasJob;
        } else if (argument == "--out") {
            target = &out;
            seen = &hasOut;
        } else {
            return usage(("unknown argument '" + argument + "'").c_str());
        }
        if (*seen) return usage(("'" + argument + "' is given twice").c_str());
        if (i + 1 >= argc) return usage(("'" + argument + "' needs a value").c_str());
        *target = argv[++i];
        *seen = true;
    }
    if (!hasJob || job.empty()) return usage("'--job <job.json>' is required");
    if (!hasOut || out.empty()) return usage("'--out <directory>' is required");

    return command == "render" ? wmr::RunRender(job, out) : wmr::RunMeasure(job, out);
}
