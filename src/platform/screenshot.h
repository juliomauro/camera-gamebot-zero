// SPDX-License-Identifier: MIT
//
// Saves what is on screen as a PNG.

#pragma once

#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <variant>

#include "lvgl.h"

namespace platform {

// Writes an ARGB8888 snapshot as a PNG file; an error message if it cannot (a partly written
// file is removed).
std::optional<std::string> write_png(const std::filesystem::path& path,
                                     const lv_draw_buf_t& snapshot);

// Saves `screen` as kcam_YYYYMMDD_HHMMSS.png in `folder` (created if needed).
// Returns the new file, or why it could not be saved.
std::variant<std::filesystem::path, std::string>
save_screenshot(lv_obj_t* screen, const std::filesystem::path& folder, const std::tm& when);

}  // namespace platform
