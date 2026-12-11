// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <cstddef>
#include <functional>
#include <limits>

#include "looks/apply_lut.h"

using kcam::looks::apply_lut;
using kcam::looks::CubeLut;
using kcam::looks::Rgb;

namespace {

constexpr double TOLERANCE = 1e-5;

// Builds a LUT whose grid point (r, g, b) holds fn(r, g, b), coordinates in [0, 1].
CubeLut make_lut(int size, const std::function<Rgb(float, float, float)>& fn) {
  CubeLut lut;
  lut.size        = size;
  const float max = static_cast<float>(size - 1);
  for (int b = 0; b < size; ++b) {
    for (int g = 0; g < size; ++g) {
      for (int r = 0; r < size; ++r) {
        lut.table.push_back(fn(static_cast<float>(r) / max,
                               static_cast<float>(g) / max,
                               static_cast<float>(b) / max));
      }
    }
  }
  return lut;
}

Rgb identity(float r, float g, float b) { return {r, g, b}; }

void check_rgb(const Rgb& actual, const Rgb& expected) {
  CHECK(actual.r == doctest::Approx(expected.r).epsilon(TOLERANCE));
  CHECK(actual.g == doctest::Approx(expected.g).epsilon(TOLERANCE));
  CHECK(actual.b == doctest::Approx(expected.b).epsilon(TOLERANCE));
}

}  // namespace

TEST_CASE("an identity LUT leaves colours unchanged") {
  for (const int size : {2, 17, 33}) {
    CAPTURE(size);
    const CubeLut lut = make_lut(size, identity);
    for (const Rgb colour : {
             Rgb{0.0F, 0.0F, 0.0F},
             Rgb{1.0F, 1.0F, 1.0F},
             Rgb{0.25F, 0.5F, 0.75F},
             Rgb{0.123F, 0.987F, 0.5F},
             Rgb{1.0F, 0.0F, 0.3F},
         }) {
      check_rgb(apply_lut(lut, colour), colour);
    }
  }
}

TEST_CASE("channels are read in .cube order: red fastest, blue slowest") {
  // A LUT that swaps red and blue.
  const CubeLut lut = make_lut(2, [](float r, float g, float b) { return Rgb{b, g, r}; });
  check_rgb(apply_lut(lut, {1.0F, 0.0F, 0.0F}), {0.0F, 0.0F, 1.0F});
  check_rgb(apply_lut(lut, {0.0F, 0.0F, 1.0F}), {1.0F, 0.0F, 0.0F});
  check_rgb(apply_lut(lut, {0.2F, 0.4F, 0.9F}), {0.9F, 0.4F, 0.2F});
}

TEST_CASE("grid points are reproduced exactly") {
  // A non-linear LUT: values that interpolation could not invent.
  const CubeLut lut = make_lut(5, [](float r, float g, float b) {
    return Rgb{r * r, 1.0F - g * b, (r + g + b) / 3.0F};
  });
  for (std::size_t i = 0; i < lut.table.size(); ++i) {
    CAPTURE(i);
    // Integer grid coordinates of table entry i (red fastest).
    const std::size_t r = i % 5;
    const std::size_t g = (i / 5) % 5;
    const std::size_t b = i / 25;
    const Rgb grid_point{
        static_cast<float>(r) / 4.0F,
        static_cast<float>(g) / 4.0F,
        static_cast<float>(b) / 4.0F,
    };
    check_rgb(apply_lut(lut, grid_point), lut.table[i]);
  }
}

TEST_CASE("an affine colour transform is reproduced between grid points") {
  // Trilinear interpolation is exact for affine maps, at any point.
  const auto affine = [](float r, float g, float b) {
    return Rgb{0.1F + 0.5F * r + 0.2F * g, 0.8F * g + 0.1F * b, 0.05F + 0.3F * r + 0.6F * b};
  };
  const CubeLut lut = make_lut(3, affine);
  for (const Rgb colour :
       {Rgb{0.1F, 0.2F, 0.3F}, Rgb{0.66F, 0.01F, 0.99F}, Rgb{0.5F, 0.5F, 0.5F}}) {
    check_rgb(apply_lut(lut, colour), affine(colour.r, colour.g, colour.b));
  }
}

TEST_CASE("between grid points the interpolation is trilinear") {
  // Only the white corner is 1: at the centre of the cube trilinear weights give 1/8.
  const CubeLut lut = make_lut(2, [](float r, float g, float b) {
    const float v = (r == 1.0F && g == 1.0F && b == 1.0F) ? 1.0F : 0.0F;
    return Rgb{v, v, v};
  });
  check_rgb(apply_lut(lut, {0.5F, 0.5F, 0.5F}), {0.125F, 0.125F, 0.125F});
}

TEST_CASE("inputs outside [0, 1] are clamped") {
  const CubeLut lut = make_lut(3, [](float r, float g, float b) {
    return Rgb{0.2F + 0.6F * r, 0.9F - 0.5F * g, b * b};
  });
  // Clamped to (0, 1, 0) and (1, 0, 1): the values of those grid points.
  check_rgb(apply_lut(lut, {-0.5F, 1.5F, -2.0F}), {0.2F, 0.4F, 0.0F});
  check_rgb(apply_lut(lut, {7.0F, -0.1F, 1.0001F}), {0.8F, 0.9F, 1.0F});
}

TEST_CASE("NaN inputs count as 0 and give a finite colour") {
  const CubeLut lut = make_lut(2, identity);
  const float nan   = std::numeric_limits<float>::quiet_NaN();
  check_rgb(apply_lut(lut, {nan, 0.5F, nan}), {0.0F, 0.5F, 0.0F});
}

TEST_CASE("outputs are clamped to [0, 1]") {
  // Some LUTs overshoot; an 8-bit photo cannot.
  const CubeLut lut =
      make_lut(2, [](float r, float g, float b) { return Rgb{r * 1.5F, g - 0.25F, b}; });
  check_rgb(apply_lut(lut, {1.0F, 0.0F, 0.5F}), {1.0F, 0.0F, 0.5F});
}
