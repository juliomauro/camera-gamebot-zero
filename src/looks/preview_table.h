// SPDX-License-Identifier: MIT
//
// A lookup table that applies a look to RGB565 viewfinder pixels with one read per pixel.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "looks/cube_lut.h"

namespace kcam::looks {

// One entry for every RGB565 colour.
constexpr std::size_t PREVIEW_TABLE_SIZE = 65536;

// Returns a table where entry c is rgb_to_rgb565(apply_lut(lut, rgb565_to_rgb(c))),
// so the viewfinder shows exactly what the full-quality path would produce at 16 bits.
// Precondition: `lut` comes from parse_cube().
std::vector<std::uint16_t> build_preview_table(const CubeLut& lut);

}  // namespace kcam::looks
