// SPDX-License-Identifier: MIT

#include "ui/test_scene.h"

#include <cmath>
#include <cstddef>

#include "looks/colour.h"

namespace kcam::ui {

std::vector<std::uint16_t> make_test_scene(int width, int height) {
  std::vector<std::uint16_t> pixels;
  if (width <= 0 || height <= 0) {
    return pixels;
  }
  pixels.reserve(static_cast<std::size_t>(width) * static_cast<std::size_t>(height));
  const float aspect = static_cast<float>(width) / static_cast<float>(height);
  for (int y = 0; y < height; ++y) {
    const float fy = static_cast<float>(y) / static_cast<float>(height);
    for (int x = 0; x < width; ++x) {
      const float fx = static_cast<float>(x) / static_cast<float>(width);
      looks::Rgb colour{0.35F + 0.4F * fy, 0.6F + 0.3F * fy, 0.95F};  // sky
      if (std::hypot((fx - 0.72F) * aspect, fy - 0.28F) < 0.12F) {
        colour = {1.0F, 0.85F, 0.35F};  // sun
      }
      if (fy > 0.62F - 0.12F * std::sin(fx * 5.0F)) {
        colour = {0.25F, 0.55F + 0.2F * fy, 0.3F};  // hills
      }
      if (fy > 0.82F) {
        colour = {0.75F, 0.5F, 0.3F};  // field
      }
      pixels.push_back(looks::rgb_to_rgb565(colour));
    }
  }
  return pixels;
}

}  // namespace kcam::ui
