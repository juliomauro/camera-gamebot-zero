// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <cstdint>
#include <vector>

#include "ui/viewfinder.h"

using kcam::camera::Frame;
using kcam::ui::fit_frame;

namespace {

// A frame whose pixel at (x, y) has the value y * width + x, as native RGB565 bytes.
Frame numbered_frame(int width, int height) {
  Frame frame{{width, height}, {}};
  for (int i = 0; i < width * height; ++i) {
    const auto value = static_cast<std::uint16_t>(i);
    frame.bytes.push_back(static_cast<std::uint8_t>(value & 0xFFU));
    frame.bytes.push_back(static_cast<std::uint8_t>(value >> 8U));
  }
  return frame;
}

}  // namespace

TEST_CASE("a frame of the right size is copied unchanged") {
  std::vector<std::uint16_t> out;
  REQUIRE(fit_frame(numbered_frame(3, 2), 3, 2, out));
  CHECK(out == std::vector<std::uint16_t>{0, 1, 2, 3, 4, 5});
}

TEST_CASE("a larger frame of the same shape is scaled down") {
  std::vector<std::uint16_t> out;
  REQUIRE(fit_frame(numbered_frame(4, 2), 2, 1, out));
  CHECK(out == std::vector<std::uint16_t>{0, 2});  // columns 0 and 2 of row 0
}

TEST_CASE("a smaller frame is scaled up") {
  std::vector<std::uint16_t> out;
  REQUIRE(fit_frame(numbered_frame(2, 1), 4, 2, out));
  CHECK(out == std::vector<std::uint16_t>{0, 0, 1, 1, 0, 0, 1, 1});
}

TEST_CASE("a wider frame is cropped around its centre") {
  std::vector<std::uint16_t> out;
  REQUIRE(fit_frame(numbered_frame(6, 2), 2, 2, out));  // keeps columns 2 and 3
  CHECK(out == std::vector<std::uint16_t>{2, 3, 8, 9});
}

TEST_CASE("a taller frame is cropped around its centre") {
  std::vector<std::uint16_t> out;
  REQUIRE(fit_frame(numbered_frame(2, 6), 2, 2, out));  // keeps rows 2 and 3
  CHECK(out == std::vector<std::uint16_t>{4, 5, 6, 7});
}

TEST_CASE("a broken frame is refused and leaves the output alone") {
  std::vector<std::uint16_t> out{42};
  Frame broken = numbered_frame(2, 2);
  broken.bytes.pop_back();
  CHECK_FALSE(fit_frame(broken, 2, 2, out));
  CHECK_FALSE(fit_frame(Frame{{0, 0}, {}}, 2, 2, out));
  CHECK(out == std::vector<std::uint16_t>{42});
}
