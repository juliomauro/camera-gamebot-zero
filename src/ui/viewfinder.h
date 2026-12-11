// SPDX-License-Identifier: MIT
//
// Fits a camera viewfinder frame to the on-screen viewfinder, whatever size the camera
// actually delivers.

#pragma once

#include <cstdint>
#include <vector>

#include "camera/camera_backend.h"

namespace kcam::ui {

// Crops `frame` (packed RGB565) to the aspect ratio of width x height around its centre and
// scales it with nearest-neighbour sampling into `out` (width * height pixels).
// Returns false, leaving `out` alone, when the frame is empty or its bytes do not match its size.
bool fit_frame(const camera::Frame& frame, int width, int height, std::vector<std::uint16_t>& out);

}  // namespace kcam::ui
