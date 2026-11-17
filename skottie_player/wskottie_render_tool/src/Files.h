/*
 * wmotion-render: the only file access the tool performs. Inputs are the paths a job names;
 * outputs stay inside the output directory and touch only the tool's own products.
 */

#ifndef WMOTION_RENDER_FILES_H
#define WMOTION_RENDER_FILES_H

#include <cstddef>
#include <string>

namespace wmr {

// Reads a whole regular file. Returns false when it is missing or unreadable.
bool ReadFile(const std::string& path, std::string* out);

bool FileExists(const std::string& path);

// Directory holding |path|, "." when it has none.
std::string DirectoryOf(const std::string& path);

// |path| unchanged when absolute, otherwise relative to |baseDirectory|.
std::string ResolvePath(const std::string& baseDirectory, const std::string& path);

std::string JoinPath(const std::string& directory, const std::string& name);

// Creates |directory| with its parents and checks that it can be written.
bool PrepareOutputDirectory(const std::string& directory, std::string* error);

// Removes frames/NNNN.png (and frames/ when that leaves it empty) and sheet-NN.png left by an
// earlier run. Nothing else in the directory is touched.
bool RemoveRenderProducts(const std::string& directory, std::string* error);

bool MakeDirectory(const std::string& directory);

// Writes through a temporary sibling and renames, so a reader never sees a partial file.
bool WriteFile(const std::string& path, const void* data, size_t size);

}  // namespace wmr

#endif  // WMOTION_RENDER_FILES_H
