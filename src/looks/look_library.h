// SPDX-License-Identifier: MIT
//
// Finds and loads the looks (.cube files) available to the app.

#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#include "looks/cube_lut.h"

namespace kcam::looks {

// Larger files are reported as problems without being read. A 65-point table is about 8 MB.
constexpr std::uintmax_t MAX_CUBE_FILE_BYTES = 16U * 1024U * 1024U;

struct Look {
  std::string id;    // file name without extension; unique in a library
  std::string name;  // the file's TITLE, or the id when there is none
  CubeLut lut;
};

struct LoadProblem {
  std::filesystem::path path;
  CubeError error;  // line 0 for problems with the whole file or folder
};

struct LookLibrary {
  std::vector<Look> looks;  // sorted by id
  std::vector<LoadProblem> problems;
};

// Loads every *.cube file (extension in any case) directly inside each folder, in order.
// A look from a later folder replaces an earlier look with the same id, so user folders
// should come after built-in ones. Missing folders are skipped; unreadable, oversized or
// invalid files and unreadable folders are listed in `problems`. Never throws.
LookLibrary load_looks(const std::vector<std::filesystem::path>& folders);

}  // namespace kcam::looks
