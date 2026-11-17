#include "skottie_player/wskottie_render_tool/src/Files.h"

#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <vector>

namespace fs = std::filesystem;

namespace wmr {

namespace {

bool all_digits(const std::string& text) {
    if (text.empty()) return false;
    for (const char c : text) {
        if (!std::isdigit(static_cast<unsigned char>(c))) return false;
    }
    return true;
}

// frames/NNNN.png: four or more digits.
bool is_frame_name(const std::string& name) {
    const std::string suffix = ".png";
    if (name.size() < suffix.size() + 4) return false;
    if (name.compare(name.size() - suffix.size(), suffix.size(), suffix) != 0) return false;
    return all_digits(name.substr(0, name.size() - suffix.size()));
}

// sheet-NN.png: two or more digits.
bool is_sheet_name(const std::string& name) {
    const std::string prefix = "sheet-", suffix = ".png";
    if (name.size() < prefix.size() + suffix.size() + 2) return false;
    if (name.compare(0, prefix.size(), prefix) != 0) return false;
    if (name.compare(name.size() - suffix.size(), suffix.size(), suffix) != 0) return false;
    return all_digits(
            name.substr(prefix.size(), name.size() - prefix.size() - suffix.size()));
}

}  // namespace

bool ReadFile(const std::string& path, std::string* out) {
    out->clear();
    std::error_code ec;
    if (!fs::is_regular_file(fs::path(path), ec) || ec) return false;
    std::ifstream stream(path, std::ios::binary);
    if (!stream) return false;
    stream.seekg(0, std::ios::end);
    const std::streamoff size = stream.tellg();
    if (size < 0) return false;
    stream.seekg(0, std::ios::beg);
    out->resize(static_cast<size_t>(size));
    if (size > 0) stream.read(&(*out)[0], size);
    return static_cast<bool>(stream);
}

bool FileExists(const std::string& path) {
    std::error_code ec;
    return fs::exists(fs::path(path), ec) && !ec;
}

std::string DirectoryOf(const std::string& path) {
    const fs::path parent = fs::path(path).parent_path();
    return parent.empty() ? std::string(".") : parent.string();
}

std::string ResolvePath(const std::string& baseDirectory, const std::string& path) {
    const fs::path p(path);
    if (p.is_absolute()) return p.lexically_normal().string();
    return (fs::path(baseDirectory) / p).lexically_normal().string();
}

std::string JoinPath(const std::string& directory, const std::string& name) {
    return (fs::path(directory) / name).string();
}

bool MakeDirectory(const std::string& directory) {
    std::error_code ec;
    fs::create_directories(fs::path(directory), ec);
    return !ec && fs::is_directory(fs::path(directory), ec) && !ec;
}

bool PrepareOutputDirectory(const std::string& directory, std::string* error) {
    if (!MakeDirectory(directory)) {
        *error = "output directory '" + directory + "' cannot be created";
        return false;
    }
    // The permission bits do not tell the whole story (read-only mounts, ACLs): try a write.
    const std::string probe = JoinPath(directory, ".wmotion-render-probe");
    {
        std::ofstream stream(probe, std::ios::binary | std::ios::trunc);
        if (!stream) {
            *error = "output directory '" + directory + "' cannot be written";
            return false;
        }
    }
    std::error_code ec;
    fs::remove(fs::path(probe), ec);
    return true;
}

bool RemoveRenderProducts(const std::string& directory, std::string* error) {
    std::error_code ec;
    std::vector<fs::path> doomed;
    for (fs::directory_iterator it(fs::path(directory), ec), end; !ec && it != end;
         it.increment(ec)) {
        const std::string name = it->path().filename().string();
        if (is_sheet_name(name) && it->is_regular_file(ec)) doomed.push_back(it->path());
    }
    if (ec) {
        *error = "output directory '" + directory + "' cannot be listed";
        return false;
    }

    const fs::path frames = fs::path(directory) / "frames";
    const fs::file_status status = fs::symlink_status(frames, ec);
    if (!ec && fs::exists(status)) {
        if (!fs::is_directory(status)) {
            *error = "'" + frames.string() + "' exists and is not a directory";
            return false;
        }
        for (fs::directory_iterator it(frames, ec), end; !ec && it != end; it.increment(ec)) {
            const std::string name = it->path().filename().string();
            if (is_frame_name(name) && it->is_regular_file(ec)) doomed.push_back(it->path());
        }
    }
    for (const fs::path& path : doomed) {
        fs::remove(path, ec);
        if (ec) {
            *error = "'" + path.string() + "' cannot be removed";
            return false;
        }
    }
    // Only when the earlier run's frames were all it held.
    if (fs::is_directory(fs::symlink_status(frames, ec)) && fs::is_empty(frames, ec) && !ec) {
        fs::remove(frames, ec);
    }
    return true;
}

bool WriteFile(const std::string& path, const void* data, size_t size) {
    const std::string temporary = path + ".tmp";
    {
        std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
        if (!stream) return false;
        if (size > 0) stream.write(static_cast<const char*>(data), static_cast<std::streamsize>(size));
        stream.flush();
        if (!stream) {
            stream.close();
            std::remove(temporary.c_str());
            return false;
        }
    }
    std::error_code ec;
    fs::rename(fs::path(temporary), fs::path(path), ec);
    if (ec) {
        std::remove(temporary.c_str());
        return false;
    }
    return true;
}

}  // namespace wmr
