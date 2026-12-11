// SPDX-License-Identifier: MIT
//
// Remembers the look in use between runs: a file holding one look id ("" for Natural).

#pragma once

#include <filesystem>
#include <string>

namespace kcam::looks {

// The id saved in `file`, or "" when there is none or it cannot be read.
std::string read_last_look(const std::filesystem::path& file);

// Saves `id`, creating the folder if needed. Returns false if it cannot be written.
bool write_last_look(const std::filesystem::path& file, const std::string& id);

}  // namespace kcam::looks
