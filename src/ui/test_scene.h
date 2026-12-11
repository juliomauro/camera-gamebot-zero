// SPDX-License-Identifier: MIT
//
// What the viewfinder shows without a camera (the desktop simulator): sky, sun, hills and a
// field, colourful enough to show what a look does, drawn in code so no image is needed.

#pragma once

#include <cstdint>
#include <vector>

namespace kcam::ui {

std::vector<std::uint16_t> make_test_scene(int width, int height);  // RGB565, row by row

}  // namespace kcam::ui
