// SPDX-License-Identifier: MIT

#include "looks/apply_lut.h"

#include <algorithm>
#include <cassert>
#include <cstddef>

#include "looks/colour.h"

namespace kcam::looks {
namespace {

float lerp(float a, float b, float t) { return a + (b - a) * t; }

Rgb lerp(const Rgb& a, const Rgb& b, float t) {
  return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t)};
}

// Where one input channel falls on a grid axis: the lower grid index and the
// fraction of the way to the next one. The last cell is closed, so 1.0 maps to
// index size-2 with fraction 1.
struct AxisPosition {
  std::size_t index;
  float fraction;
};

AxisPosition locate(float value, std::size_t size) {
  const float scaled      = clamp_unit(value) * static_cast<float>(size - 1);
  const std::size_t index = std::min(static_cast<std::size_t>(scaled), size - 2);
  return {index, scaled - static_cast<float>(index)};
}

}  // namespace

Rgb apply_lut(const CubeLut& lut, Rgb input) {
  const auto size = static_cast<std::size_t>(lut.size);
  assert(lut.size >= MIN_CUBE_SIZE && lut.table.size() == size * size * size);

  const AxisPosition r = locate(input.r, size);
  const AxisPosition g = locate(input.g, size);
  const AxisPosition b = locate(input.b, size);

  // Grid value at offset (dr, dg, db), each 0 or 1, from the lower corner of the cell.
  const auto corner = [&](std::size_t dr, std::size_t dg, std::size_t db) -> const Rgb& {
    return lut.table[(r.index + dr) + size * ((g.index + dg) + size * (b.index + db))];
  };

  // Interpolate along red, then green, then blue.
  const Rgb g0  = lerp(lerp(corner(0, 0, 0), corner(1, 0, 0), r.fraction),
                       lerp(corner(0, 1, 0), corner(1, 1, 0), r.fraction),
                       g.fraction);
  const Rgb g1  = lerp(lerp(corner(0, 0, 1), corner(1, 0, 1), r.fraction),
                       lerp(corner(0, 1, 1), corner(1, 1, 1), r.fraction),
                       g.fraction);
  const Rgb out = lerp(g0, g1, b.fraction);

  return {clamp_unit(out.r), clamp_unit(out.g), clamp_unit(out.b)};
}

}  // namespace kcam::looks
