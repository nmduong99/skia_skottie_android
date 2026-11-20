#ifndef WMOTION_RENDER_JOB_TIMES_H
#define WMOTION_RENDER_JOB_TIMES_H

#include <string>
#include <vector>

namespace wmr {

// Extract frames.times before skjson narrows numbers. Leave numeric placeholders
// in the DOM input so normal schema, duplicate-key and array-limit checks still apply.
void ExtractJobTimes(std::string* text, std::vector<double>* times);

}  // namespace wmr
#endif
