// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <string>
#include <variant>

#include "looks/cube_lut.h"

using kcam::looks::CubeError;
using kcam::looks::CubeLut;
using kcam::looks::parse_cube;

namespace {

// 2x2x2 identity LUT: row order is red fastest, then green, then blue.
constexpr const char* IDENTITY_2 =
    "LUT_3D_SIZE 2\n"
    "0 0 0\n"
    "1 0 0\n"
    "0 1 0\n"
    "1 1 0\n"
    "0 0 1\n"
    "1 0 1\n"
    "0 1 1\n"
    "1 1 1\n";

CubeLut expect_lut(std::string_view text) {
  auto result = parse_cube(text);
  if (const auto* error = std::get_if<CubeError>(&result)) {
    FAIL("unexpected error at line " << error->line << ": " << error->message);
  }
  return std::get<CubeLut>(std::move(result));
}

CubeError expect_error(std::string_view text) {
  auto result = parse_cube(text);
  REQUIRE_MESSAGE(std::holds_alternative<CubeError>(result), "expected a parse error");
  return std::get<CubeError>(std::move(result));
}

// Text of an identity LUT with `size` points per axis.
std::string identity_cube(int size) {
  std::string text = "LUT_3D_SIZE " + std::to_string(size) + "\n";
  const float step = 1.0F / static_cast<float>(size - 1);
  for (int b = 0; b < size; ++b) {
    for (int g = 0; g < size; ++g) {
      for (int r = 0; r < size; ++r) {
        text += std::to_string(static_cast<float>(r) * step) + ' ' +
                std::to_string(static_cast<float>(g) * step) + ' ' +
                std::to_string(static_cast<float>(b) * step) + '\n';
      }
    }
  }
  return text;
}

}  // namespace

TEST_CASE("parses a minimal identity LUT in red-fastest order") {
  const CubeLut lut = expect_lut(IDENTITY_2);

  CHECK(lut.size == 2);
  REQUIRE(lut.table.size() == 8);
  CHECK(lut.table[1].r == 1.0F);  // index 1 = (r=1, g=0, b=0)
  CHECK(lut.table[1].g == 0.0F);
  CHECK(lut.table[2].g == 1.0F);  // index 2 = (r=0, g=1, b=0)
  CHECK(lut.table[4].b == 1.0F);  // index 4 = (r=0, g=0, b=1)
  CHECK(lut.title.empty());
}

TEST_CASE("reads the optional title") {
  const CubeLut lut = expect_lut(std::string("TITLE \"Sunny Afternoon\"\n") + IDENTITY_2);
  CHECK(lut.title == "Sunny Afternoon");
}

TEST_CASE("ignores comments, blank lines, indentation and CRLF") {
  const CubeLut lut = expect_lut(
      "# made by hand\r\n"
      "\r\n"
      "  LUT_3D_SIZE 2  \r\n"
      "0 0 0\r\n1 0 0\r\n0 1 0\r\n1 1 0\r\n"
      "   # a comment between rows\r\n"
      "0 0 1\r\n1 0 1\r\n0 1 1\r\n\t1 1 1\t\r\n");
  CHECK(lut.table.size() == 8);
}

TEST_CASE("parses decimals and scientific notation") {
  const CubeLut lut = expect_lut(
      "LUT_3D_SIZE 2\n"
      "0.5 0.25 1e-1\n"
      "1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n0 1 1\n1 1 1\n");
  CHECK(lut.table[0].r == doctest::Approx(0.5));
  CHECK(lut.table[0].g == doctest::Approx(0.25));
  CHECK(lut.table[0].b == doctest::Approx(0.1));
}

TEST_CASE("accepts the default domain and ignores unknown keywords") {
  const CubeLut lut = expect_lut(std::string("DOMAIN_MIN 0 0 0\nDOMAIN_MAX 1 1 1\n") +
                                 "LUT_IN_VIDEO_RANGE\n" + IDENTITY_2);
  CHECK(lut.size == 2);
}

TEST_CASE("rejects a file without LUT_3D_SIZE") {
  const CubeError error = expect_error("0 0 0\n");
  CHECK(error.line == 1);
  CHECK(error.message.find("LUT_3D_SIZE") != std::string::npos);
}

TEST_CASE("rejects an empty file") {
  const CubeError error = expect_error("");
  CHECK(error.line == 0);
}

TEST_CASE("rejects 1D LUTs") {
  const CubeError error = expect_error("LUT_1D_SIZE 4\n");
  CHECK(error.line == 1);
}

TEST_CASE("rejects sizes outside the supported range") {
  CHECK(expect_error("LUT_3D_SIZE 1\n0 0 0\n").line == 1);
  CHECK(expect_error("LUT_3D_SIZE 66\n").line == 1);
  CHECK(expect_error("LUT_3D_SIZE two\n").line == 1);
  CHECK(expect_error("LUT_3D_SIZE 2 2\n").line == 1);
}

TEST_CASE("rejects a duplicated size or title") {
  CHECK(expect_error("LUT_3D_SIZE 2\nLUT_3D_SIZE 2\n").line == 2);
  CHECK(expect_error("TITLE \"a\"\nTITLE \"b\"\n").line == 2);
}

TEST_CASE("rejects a malformed title") {
  CHECK(expect_error("TITLE no quotes\n").line == 1);
  CHECK(expect_error("TITLE \"unterminated\n").line == 1);
}

TEST_CASE("rejects a non-default domain") {
  CHECK(expect_error("DOMAIN_MIN 0 0 0\nDOMAIN_MAX 2 2 2\n").line == 2);
}

TEST_CASE("rejects too few rows, reporting the whole file") {
  const CubeError error = expect_error("LUT_3D_SIZE 2\n0 0 0\n1 0 0\n");
  CHECK(error.line == 0);
  CHECK(error.message.find('8') != std::string::npos);
  CHECK(error.message.find('2') != std::string::npos);
}

TEST_CASE("rejects too many rows at the first extra row") {
  const CubeError error = expect_error(std::string(IDENTITY_2) + "0 0 0\n");
  CHECK(error.line == 10);
}

TEST_CASE("blanks at the end of a line are not a field") {
  const CubeLut lut = expect_lut("LUT_3D_SIZE 2 \t \n" + identity_cube(2).substr(14));
  CHECK(lut.size == 2);
}

TEST_CASE("a word in capitals with other characters is data, not a keyword") {
  CHECK(expect_error("LUT-3D-SIZE 2\n").line == 1);
  CHECK(expect_error("LUT_3D_SIZE 2\nTITLE \"x\"\nLUT_3D_SIZE! 2\n").line == 3);
}

TEST_CASE("rejects malformed data rows with their line number") {
  CHECK(expect_error("LUT_3D_SIZE 2\n0 0\n").line == 2);
  CHECK(expect_error("LUT_3D_SIZE 2\n0 0 0 0\n").line == 2);
  CHECK(expect_error("LUT_3D_SIZE 2\n0 zero 0\n").line == 2);
  CHECK(expect_error("LUT_3D_SIZE 2\n0 0 0.5x\n").line == 2);
}

TEST_CASE("rejects non-finite values") {
  CHECK(expect_error("LUT_3D_SIZE 2\nnan 0 0\n").line == 2);
  CHECK(expect_error("LUT_3D_SIZE 2\n0 inf 0\n").line == 2);
}

TEST_CASE("rejects keywords after the data has started") {
  CHECK(expect_error("LUT_3D_SIZE 2\n0 0 0\nTITLE \"late\"\n").line == 3);
}

TEST_CASE("parses a full-size 33-point LUT, the most common size") {
  const CubeLut lut = expect_lut(identity_cube(33));
  CHECK(lut.size == 33);
  CHECK(lut.table.size() == 33U * 33U * 33U);
  CHECK(lut.table.back().r == doctest::Approx(1.0));
  CHECK(lut.table[1].r == doctest::Approx(1.0 / 32.0));
}

// Keep in sync with the example in docs/looks.md.
TEST_CASE("the example in the documentation is valid") {
  const CubeLut lut = expect_lut(
      "# My first look\n"
      "TITLE \"Sunny Afternoon\"\n"
      "LUT_3D_SIZE 2\n"
      "\n"
      "0.00 0.00 0.00\n"
      "1.00 0.05 0.00\n"
      "0.00 0.95 0.00\n"
      "1.00 1.00 0.10\n"
      "0.00 0.00 0.90\n"
      "1.00 0.00 0.95\n"
      "0.00 0.90 1.00\n"
      "1.00 1.00 1.00\n");
  CHECK(lut.title == "Sunny Afternoon");
  CHECK(lut.table.size() == 8);
}
