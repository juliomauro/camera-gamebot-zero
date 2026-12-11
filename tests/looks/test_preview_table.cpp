// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <cstddef>
#include <cstdint>
#include <variant>

#include "looks/apply_lut.h"
#include "looks/colour.h"
#include "looks/preview_table.h"

using kcam::looks::apply_lut;
using kcam::looks::build_preview_table;
using kcam::looks::CubeLut;
using kcam::looks::parse_cube;
using kcam::looks::PREVIEW_TABLE_SIZE;
using kcam::looks::rgb565_to_rgb;
using kcam::looks::rgb_to_rgb565;

namespace {

CubeLut parse(const char* text) {
  auto result = parse_cube(text);
  REQUIRE(std::holds_alternative<CubeLut>(result));
  return std::get<CubeLut>(std::move(result));
}

// A strong 3-point look: warm, lifted shadows, crushed blue. Values chosen by hand.
constexpr const char* WARM_LOOK =
    "LUT_3D_SIZE 3\n"
    "0.10 0.05 0.00\n0.60 0.20 0.00\n1.00 0.40 0.10\n"
    "0.05 0.45 0.00\n0.55 0.55 0.05\n0.95 0.70 0.10\n"
    "0.00 0.85 0.10\n0.50 0.90 0.15\n0.90 1.00 0.20\n"
    "0.10 0.05 0.30\n0.60 0.25 0.30\n1.00 0.45 0.35\n"
    "0.05 0.50 0.30\n0.55 0.60 0.35\n0.95 0.75 0.40\n"
    "0.00 0.85 0.40\n0.50 0.90 0.45\n0.90 1.00 0.50\n"
    "0.10 0.10 0.60\n0.60 0.30 0.60\n1.00 0.50 0.65\n"
    "0.05 0.55 0.60\n0.55 0.65 0.65\n0.95 0.80 0.70\n"
    "0.00 0.90 0.70\n0.50 0.95 0.75\n0.90 1.00 0.80\n";

}  // namespace

TEST_CASE("the preview table has one entry per RGB565 colour") {
  CHECK(build_preview_table(parse(WARM_LOOK)).size() == PREVIEW_TABLE_SIZE);
}

TEST_CASE("an identity look gives an identity preview table") {
  const CubeLut identity = parse(
      "LUT_3D_SIZE 2\n"
      "0 0 0\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n0 1 1\n1 1 1\n");
  const auto table = build_preview_table(identity);
  REQUIRE(table.size() == PREVIEW_TABLE_SIZE);
  for (std::size_t c = 0; c < PREVIEW_TABLE_SIZE; ++c) {
    if (table[c] != c) {
      FAIL("identity look changed colour " << c << " into " << table[c]);
    }
  }
}

TEST_CASE("every preview entry matches the full-quality path") {
  const CubeLut lut = parse(WARM_LOOK);
  const auto table  = build_preview_table(lut);
  REQUIRE(table.size() == PREVIEW_TABLE_SIZE);
  for (std::size_t c = 0; c < PREVIEW_TABLE_SIZE; ++c) {
    const auto colour         = static_cast<std::uint16_t>(c);
    const std::uint16_t exact = rgb_to_rgb565(apply_lut(lut, rgb565_to_rgb(colour)));
    if (table[c] != exact) {
      FAIL("entry " << c << " is " << table[c] << ", expected " << exact);
    }
  }
}

TEST_CASE("a real look changes the preview") {
  const auto table = build_preview_table(parse(WARM_LOOK));
  REQUIRE(table.size() == PREVIEW_TABLE_SIZE);
  CHECK(table[0x0000] != 0x0000);  // black is lifted
  CHECK(table[0x001F] != 0x001F);  // pure blue is crushed
}
