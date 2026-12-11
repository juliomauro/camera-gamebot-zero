// SPDX-License-Identifier: MIT
//
// Where the Y, U and V planes of a YUV420 photo are in libcamera's buffer, and how to copy
// them into one packed I420 frame without the padding at the end of each row.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace kcam::camera {

struct PlaneRegion {
  std::size_t plane;   // which buffer plane holds it
  std::size_t offset;  // where it starts in that plane
  std::size_t stride;  // bytes from one row to the next
  std::size_t width;   // bytes of picture in a row
  std::size_t height;  // rows
};

// Y, U and V for a width x height photo whose Y rows are `stride` bytes apart, in a buffer of
// `planes` planes: three (one each) or one (all three in a row). Nothing for any other layout.
std::optional<std::array<PlaneRegion, 3>> i420_regions(std::size_t planes,
                                                       std::size_t width,
                                                       std::size_t height,
                                                       std::size_t stride);

// Appends the region's rows from `plane` to `out`, leaving out the padding.
void append_rows(const std::uint8_t* plane,
                 const PlaneRegion& region,
                 std::vector<std::uint8_t>& out);

}  // namespace kcam::camera
