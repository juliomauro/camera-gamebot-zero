// SPDX-License-Identifier: MIT
//
// Colour helpers shared by the looks library.
//
// RGB565 here is a native 16-bit value: red in bits 15-11, green in 10-5, blue in 4-0.
// Byte order towards the display or camera is handled where those buffers are read.

#pragma once

#include <cstdint>

#include "looks/cube_lut.h"

namespace kcam::looks {

// Clamps to [0, 1]; NaN fails both comparisons and becomes 0.
inline float clamp_unit(float value) {
  if (!(value > 0.0F)) {
    return 0.0F;
  }
  return value < 1.0F ? value : 1.0F;
}

// Expands each channel to [0, 1]: 0 maps to 0.0 and the channel maximum to 1.0.
Rgb rgb565_to_rgb(std::uint16_t colour);

// Clamps each channel to [0, 1] (NaN counts as 0) and rounds it to the nearest level.
std::uint16_t rgb_to_rgb565(Rgb colour);

}  // namespace kcam::looks
