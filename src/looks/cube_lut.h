// SPDX-License-Identifier: MIT
//
// Parser for 3D colour lookup tables in the Adobe/Resolve ".cube" text format.
//
// Supported subset (anything else is rejected with a line-numbered error):
//   - TITLE "..."            optional, at most once
//   - LUT_3D_SIZE N          required, once, 2 <= N <= 65
//   - DOMAIN_MIN 0 0 0       optional; only the default domain is accepted
//   - DOMAIN_MAX 1 1 1       optional; only the default domain is accepted
//   - N*N*N data rows "r g b" with finite values, red changing fastest
//   - '#' comments, blank lines, CRLF line endings
// Unknown keywords before the data are ignored. LUT_1D_SIZE is not supported.

#pragma once

#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace kcam::looks {

constexpr int MIN_CUBE_SIZE = 2;
constexpr int MAX_CUBE_SIZE = 65;

struct Rgb {
  float r;
  float g;
  float b;
};

struct CubeLut {
  std::string title;
  int size = 0;
  std::vector<Rgb> table;  // size^3 entries, index = r + g*size + b*size*size
};

struct CubeError {
  int line = 0;  // 1-based line of the problem, 0 when it concerns the whole file
  std::string message;
};

// Parses the full text of a .cube file. Never throws on malformed input.
std::variant<CubeLut, CubeError> parse_cube(std::string_view text);

}  // namespace kcam::looks
