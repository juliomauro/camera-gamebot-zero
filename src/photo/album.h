// SPDX-License-Identifier: MIT
//
// The photos Keychain Camera has taken: where they are, which ones, and small previews.

#pragma once

#include <filesystem>
#include <string>
#include <variant>
#include <vector>

#include "camera/camera_backend.h"

namespace kcam::photo {

// The .jpg/.jpeg files directly in `folder`, newest first (photo names sort by time).
// A missing folder has no photos.
std::vector<std::filesystem::path> list_photos(const std::filesystem::path& folder);

// Decodes a JPEG at the smallest libjpeg scale (1, 1/2, 1/4 or 1/8) that is still at least
// min_width x min_height, as a packed native RGB565 frame. Returns an error message instead
// for a missing or damaged file.
std::variant<camera::Frame, std::string> read_preview(const std::filesystem::path& path,
                                                      int min_width,
                                                      int min_height);

}  // namespace kcam::photo
