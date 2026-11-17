/*
 * wmotion-render: the three commands and their exit codes (contract v1).
 */

#ifndef WMOTION_RENDER_COMMANDS_H
#define WMOTION_RENDER_COMMANDS_H

#include <string>

namespace wmr {

enum ExitCode {
    kExitOk = 0,         // the command ran; warnings and missing resources do not change this
    kExitDocument = 1,   // render: the document could not be loaded
    kExitUsage = 2,      // bad arguments, job, input file, limit or output directory
    kExitInternal = 3,
};

int RunVersion();
int RunRender(const std::string& jobPath, const std::string& outputDirectory);
int RunMeasure(const std::string& jobPath, const std::string& outputDirectory);

// One line on standard error, then the report a caller that only reads files will find.
// Returns kExitUsage.
int FailJob(const std::string& outputDirectory, const std::string& error);

}  // namespace wmr

#endif  // WMOTION_RENDER_COMMANDS_H
