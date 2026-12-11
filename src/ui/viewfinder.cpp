// SPDX-License-Identifier: MIT

#include "ui/viewfinder.h"

#include <cstddef>
#include <cstdint>

namespace kcam::ui {

bool fit_frame(const camera::Frame& frame, int width, int height, std::vector<std::uint16_t>& out) {
  const std::int64_t src_w = frame.size.width;
  const std::int64_t src_h = frame.size.height;
  if (src_w <= 0 || src_h <= 0 || width <= 0 || height <= 0 ||
      frame.bytes.size() != static_cast<std::size_t>(src_w * src_h * 2)) {
    return false;
  }

  // The largest centred region with the target's aspect ratio.
  std::int64_t crop_w = src_w;
  std::int64_t crop_h = src_w * height / width;
  if (src_w * height > src_h * width) {
    crop_w = src_h * width / height;
    crop_h = src_h;
  }
  const std::int64_t x0 = (src_w - crop_w) / 2;
  const std::int64_t y0 = (src_h - crop_h) / 2;

  out.resize(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
  std::size_t i = 0;
  for (std::int64_t y = 0; y < height; ++y) {
    const std::int64_t row = (y0 + y * crop_h / height) * src_w;
    for (std::int64_t x = 0; x < width; ++x) {
      const auto at       = static_cast<std::size_t>(row + x0 + x * crop_w / width) * 2;
      const unsigned low  = frame.bytes[at];  // native little-endian RGB565
      const unsigned high = frame.bytes[at + 1];
      out[i++]            = static_cast<std::uint16_t>(low | (high << 8U));
    }
  }
  return true;
}

}  // namespace kcam::ui
