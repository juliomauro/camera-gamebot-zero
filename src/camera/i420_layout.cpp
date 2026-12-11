// SPDX-License-Identifier: MIT

#include "camera/i420_layout.h"

namespace kcam::camera {

std::optional<std::array<PlaneRegion, 3>> i420_regions(std::size_t planes,
                                                       std::size_t width,
                                                       std::size_t height,
                                                       std::size_t stride) {
  if (planes != 1 && planes != 3) {
    return std::nullopt;
  }
  const bool split                         = planes == 3;
  const std::size_t chroma                 = stride / 2;  // U and V rows are half as long
  const std::size_t u_start                = split ? 0 : stride * height;
  const std::size_t v_start                = split ? 0 : u_start + chroma * (height / 2);
  const std::array<PlaneRegion, 3> regions = {
      PlaneRegion{0, 0, stride, width, height},
      PlaneRegion{split ? 1U : 0U, u_start, chroma, width / 2, height / 2},
      PlaneRegion{split ? 2U : 0U, v_start, chroma, width / 2, height / 2},
  };
  return regions;
}

void append_rows(const std::uint8_t* plane,
                 const PlaneRegion& region,
                 std::vector<std::uint8_t>& out) {
  for (std::size_t row = 0; row < region.height; ++row) {
    const std::uint8_t* line = plane + region.offset + row * region.stride;
    out.insert(out.end(), line, line + region.width);
  }
}

}  // namespace kcam::camera
