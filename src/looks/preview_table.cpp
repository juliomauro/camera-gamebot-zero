// SPDX-License-Identifier: MIT

#include "looks/preview_table.h"

#include "looks/apply_lut.h"
#include "looks/colour.h"

namespace kcam::looks {

std::vector<std::uint16_t> build_preview_table(const CubeLut& lut) {
  std::vector<std::uint16_t> table(PREVIEW_TABLE_SIZE);
  for (std::size_t c = 0; c < PREVIEW_TABLE_SIZE; ++c) {
    table[c] = rgb_to_rgb565(apply_lut(lut, rgb565_to_rgb(static_cast<std::uint16_t>(c))));
  }
  return table;
}

}  // namespace kcam::looks
