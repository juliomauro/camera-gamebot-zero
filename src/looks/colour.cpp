// SPDX-License-Identifier: MIT

#include "looks/colour.h"

#include <cmath>

namespace kcam::looks {
namespace {

constexpr unsigned RED_MAX   = 31;  // 5 bits
constexpr unsigned GREEN_MAX = 63;  // 6 bits
constexpr unsigned BLUE_MAX  = 31;  // 5 bits

float expand(unsigned level, unsigned max) {
  return static_cast<float>(level) / static_cast<float>(max);
}

unsigned quantize(float value, unsigned max) {
  return static_cast<unsigned>(std::lround(clamp_unit(value) * static_cast<float>(max)));
}

}  // namespace

Rgb rgb565_to_rgb(std::uint16_t colour) {
  const unsigned bits = colour;  // explicit: uint16_t would be promoted to signed int
  return {
      expand((bits >> 11U) & RED_MAX, RED_MAX),
      expand((bits >> 5U) & GREEN_MAX, GREEN_MAX),
      expand(bits & BLUE_MAX, BLUE_MAX),
  };
}

std::uint16_t rgb_to_rgb565(Rgb colour) {
  return static_cast<std::uint16_t>((quantize(colour.r, RED_MAX) << 11U) |
                                    (quantize(colour.g, GREEN_MAX) << 5U) |
                                    quantize(colour.b, BLUE_MAX));
}

}  // namespace kcam::looks
