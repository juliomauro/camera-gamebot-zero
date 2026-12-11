// SPDX-License-Identifier: MIT

#include "looks/look_library.h"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <system_error>
#include <utility>
#include <variant>

namespace kcam::looks {
namespace {

namespace fs = std::filesystem;

bool has_cube_extension(const fs::path& path) {
  std::string extension = path.extension().string();
  std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return extension == ".cube";
}

// Reads a whole file, refusing anything above MAX_CUBE_FILE_BYTES.
std::variant<std::string, CubeError> read_cube_file(const fs::path& path) {
  std::error_code error;
  const std::uintmax_t size = fs::file_size(path, error);
  if (error) {
    return CubeError{0, "cannot read file: " + error.message()};
  }
  if (size > MAX_CUBE_FILE_BYTES) {
    return CubeError{0, "file too large (limit " + std::to_string(MAX_CUBE_FILE_BYTES) + " bytes)"};
  }
  std::ifstream file(path, std::ios::binary);
  std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
  if (file.bad()) {
    return CubeError{0, "cannot read file"};
  }
  return text;
}

// Candidate files of one folder, sorted so that loading order never depends on the filesystem.
std::variant<std::vector<fs::path>, CubeError> list_cube_files(const fs::path& folder) {
  std::error_code error;
  std::vector<fs::path> files;
  for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
    if (has_cube_extension(it->path()) && !it->is_directory(error)) {
      files.push_back(it->path());
    }
  }
  if (error) {
    return CubeError{0, "cannot list folder: " + error.message()};
  }
  std::sort(files.begin(), files.end());
  return files;
}

}  // namespace

LookLibrary load_looks(const std::vector<fs::path>& folders) {
  LookLibrary library;
  std::map<std::string, Look> by_id;  // sorted by id; later folders overwrite

  for (const fs::path& folder : folders) {
    std::error_code error;
    if (!fs::exists(folder, error)) {
      continue;
    }
    auto listing = list_cube_files(folder);
    if (const auto* problem = std::get_if<CubeError>(&listing)) {
      library.problems.push_back({folder, *problem});
      continue;
    }
    for (const fs::path& path : std::get<std::vector<fs::path>>(listing)) {
      auto text = read_cube_file(path);
      if (const auto* problem = std::get_if<CubeError>(&text)) {
        library.problems.push_back({path, *problem});
        continue;
      }
      auto parsed = parse_cube(std::get<std::string>(text));
      if (auto* problem = std::get_if<CubeError>(&parsed)) {
        library.problems.push_back({path, std::move(*problem)});
        continue;
      }
      Look look;
      look.id   = path.stem().string();
      look.lut  = std::get<CubeLut>(std::move(parsed));
      look.name = look.lut.title.empty() ? look.id : look.lut.title;
      by_id.insert_or_assign(look.id, std::move(look));
    }
  }

  for (auto& entry : by_id) {
    library.looks.push_back(std::move(entry.second));
  }
  return library;
}

}  // namespace kcam::looks
