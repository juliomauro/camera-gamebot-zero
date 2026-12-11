// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <cstdint>
#include <limits>

#include "looks/colour.h"

using kcam::looks::Rgb;
using kcam::looks::rgb565_to_rgb;
using kcam::looks::rgb_to_rgb565;

namespace {

constexpr std::uint16_t RED   = 0xF800;
constexpr std::uint16_t GREEN = 0x07E0;
constexpr std::uint16_t BLUE  = 0x001F;
constexpr std::uint16_t WHITE = 0xFFFF;

}  // namespace

TEST_CASE("RGB565 primaries expand to full-intensity channels") {
  const Rgb red   = rgb565_to_rgb(RED);
  const Rgb green = rgb565_to_rgb(GREEN);
  const Rgb blue  = rgb565_to_rgb(BLUE);
  const Rgb black = rgb565_to_rgb(0x0000);
  const Rgb white = rgb565_to_rgb(WHITE);

  CHECK((red.r == 1.0F && red.g == 0.0F && red.b == 0.0F));
  CHECK((green.r == 0.0F && green.g == 1.0F && green.b == 0.0F));
  CHECK((blue.r == 0.0F && blue.g == 0.0F && blue.b == 1.0F));
  CHECK((black.r == 0.0F && black.g == 0.0F && black.b == 0.0F));
  CHECK((white.r == 1.0F && white.g == 1.0F && white.b == 1.0F));
}

TEST_CASE("RGB565 channels expand to evenly spaced levels") {
  // Red level 10 of 31, green level 21 of 63, blue level 31 of 31.
  const Rgb colour = rgb565_to_rgb(static_cast<std::uint16_t>((10U << 11U) | (21U << 5U) | 31U));
  CHECK(colour.r == doctest::Approx(10.0 / 31.0));
  CHECK(colour.g == doctest::Approx(21.0 / 63.0));
  CHECK(colour.b == doctest::Approx(1.0));
}

TEST_CASE("every RGB565 colour survives a round trip unchanged") {
  for (std::uint32_t c = 0; c <= 0xFFFFU; ++c) {
    const auto colour = static_cast<std::uint16_t>(c);
    if (rgb_to_rgb565(rgb565_to_rgb(colour)) != colour) {
      FAIL("round trip changed colour " << c);
    }
  }
}

TEST_CASE("conversion to RGB565 rounds to the nearest level") {
  CHECK(rgb_to_rgb565({15.4F / 31.0F, 0.0F, 0.0F}) == (15U << 11U));
  CHECK(rgb_to_rgb565({15.6F / 31.0F, 0.0F, 0.0F}) == (16U << 11U));
  CHECK(rgb_to_rgb565({0.0F, 40.4F / 63.0F, 0.0F}) == (40U << 5U));
  CHECK(rgb_to_rgb565({0.0F, 40.6F / 63.0F, 0.0F}) == (41U << 5U));
  CHECK(rgb_to_rgb565({0.0F, 0.0F, 0.4F / 31.0F}) == 0U);
  CHECK(rgb_to_rgb565({0.0F, 0.0F, 30.6F / 31.0F}) == 31U);
}

TEST_CASE("conversion to RGB565 clamps out-of-range and NaN channels") {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  CHECK(rgb_to_rgb565({1.7F, -0.2F, 1.0F}) == (RED | BLUE));
  CHECK(rgb_to_rgb565({nan, 1.0F, nan}) == GREEN);
}
