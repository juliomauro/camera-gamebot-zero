// SPDX-License-Identifier: MIT

#include "looks/cube_lut.h"

#include <charconv>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>

namespace kcam::looks {
namespace {

constexpr std::string_view BLANKS = " \t\r";

std::string_view trim(std::string_view text) {
  const std::size_t first = text.find_first_not_of(BLANKS);
  if (first == std::string_view::npos) {
    return {};
  }
  const std::size_t last = text.find_last_not_of(BLANKS);
  return text.substr(first, last - first + 1);
}

std::vector<std::string_view> split_fields(std::string_view text) {
  std::vector<std::string_view> fields;
  while (!text.empty()) {
    const std::size_t start = text.find_first_not_of(BLANKS);
    if (start == std::string_view::npos) {
      break;
    }
    text.remove_prefix(start);
    const std::size_t end = text.find_first_of(BLANKS);
    fields.push_back(text.substr(0, end));
    text.remove_prefix(end == std::string_view::npos ? text.size() : end);
  }
  return fields;
}

// A keyword is an upper-case identifier such as LUT_3D_SIZE; anything else is data.
bool is_keyword(std::string_view token) {
  if (token.empty() || token.front() < 'A' || token.front() > 'Z') {
    return false;
  }
  for (const char c : token) {
    const bool valid = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    if (!valid) {
      return false;
    }
  }
  return true;
}

// Locale-independent; the whole token must be the number, and floats must be finite.
template <typename Number>
bool parse_number(std::string_view token, Number& value) {
  const char* first       = token.data();  // NOLINT(bugprone-suspicious-stringview-data-usage)
  const char* last        = first + token.size();  // from_chars takes [first, last): no NUL needed
  const auto [end, error] = std::from_chars(first, last, value);
  if (error != std::errc() || end != last) {
    return false;
  }
  if constexpr (std::is_floating_point_v<Number>) {
    return std::isfinite(value);
  }
  return true;
}

// Parses fields[first..first+2] into rgb; returns false on any malformed field.
bool parse_triplet(const std::vector<std::string_view>& fields, std::size_t first, Rgb& rgb) {
  return fields.size() == first + 3 && parse_number(fields[first], rgb.r) &&
         parse_number(fields[first + 1], rgb.g) && parse_number(fields[first + 2], rgb.b);
}

// Reads a .cube file line by line. Each step returns an error message, or nothing.
class CubeParser {
 public:
  std::optional<std::string> line(std::string_view text) {
    if (text.empty() || text.front() == '#') {
      return std::nullopt;
    }
    const std::vector<std::string_view> fields = split_fields(text);
    if (is_keyword(fields.front())) {
      if (in_data_) {
        return "keyword " + std::string(fields.front()) + " after the data rows";
      }
      return keyword_(text, fields);
    }
    return data_row_(fields);
  }

  std::variant<CubeLut, CubeError> finish() {
    if (lut_.size == 0) {
      return CubeError{0, "missing LUT_3D_SIZE"};
    }
    if (lut_.table.size() != expected_rows_) {
      std::string message = "expected " + std::to_string(expected_rows_) +
                            " data rows for LUT_3D_SIZE " + std::to_string(lut_.size) + ", found " +
                            std::to_string(lut_.table.size());
      return CubeError{0, std::move(message)};
    }
    return std::move(lut_);
  }

 private:
  std::optional<std::string> keyword_(std::string_view text,
                                      const std::vector<std::string_view>& fields) {
    const std::string_view head = fields.front();
    if (head == "TITLE") {
      return title_(trim(text.substr(head.size())));
    }
    if (head == "LUT_3D_SIZE") {
      return size_(fields);
    }
    if (head == "LUT_1D_SIZE") {
      return std::string("1D LUTs are not supported, only LUT_3D_SIZE");
    }
    if (head == "DOMAIN_MIN" || head == "DOMAIN_MAX") {
      const float expected = head == "DOMAIN_MIN" ? 0.0F : 1.0F;
      Rgb domain{};
      if (!parse_triplet(fields, 1, domain) || domain.r != expected || domain.g != expected ||
          domain.b != expected) {
        return std::string("only the default domain 0 0 0 .. 1 1 1 is supported");
      }
    }
    return std::nullopt;  // other keywords (e.g. LUT_IN_VIDEO_RANGE) mean nothing for a look
  }

  std::optional<std::string> title_(std::string_view value) {
    if (has_title_) {
      return std::string("TITLE appears more than once");
    }
    if (value.size() < 2 || value.front() != '"' || value.back() != '"') {
      return std::string("TITLE must be a quoted string");
    }
    lut_.title = std::string(value.substr(1, value.size() - 2));
    has_title_ = true;
    return std::nullopt;
  }

  std::optional<std::string> size_(const std::vector<std::string_view>& fields) {
    if (lut_.size != 0) {
      return std::string("LUT_3D_SIZE appears more than once");
    }
    int size = 0;
    if (fields.size() != 2 || !parse_number(fields[1], size) || size < MIN_CUBE_SIZE ||
        size > MAX_CUBE_SIZE) {
      return "LUT_3D_SIZE must be a single integer from " + std::to_string(MIN_CUBE_SIZE) + " to " +
             std::to_string(MAX_CUBE_SIZE);
    }
    lut_.size         = size;
    const auto points = static_cast<std::size_t>(size);
    expected_rows_    = points * points * points;
    lut_.table.reserve(expected_rows_);
    return std::nullopt;
  }

  std::optional<std::string> data_row_(const std::vector<std::string_view>& fields) {
    if (lut_.size == 0) {
      return std::string("data row before LUT_3D_SIZE");
    }
    in_data_ = true;
    if (lut_.table.size() == expected_rows_) {
      return "more than " + std::to_string(expected_rows_) + " data rows";
    }
    Rgb rgb{};
    if (!parse_triplet(fields, 0, rgb)) {
      return std::string("a data row must be three finite numbers");
    }
    lut_.table.push_back(rgb);
    return std::nullopt;
  }

  CubeLut lut_;
  bool has_title_            = false;
  bool in_data_              = false;
  std::size_t expected_rows_ = 0;
};

}  // namespace

std::variant<CubeLut, CubeError> parse_cube(std::string_view text) {
  CubeParser parser;
  for (int line_number = 1; !text.empty(); ++line_number) {
    const std::size_t newline   = text.find('\n');
    const std::string_view line = trim(text.substr(0, newline));
    text.remove_prefix(newline == std::string_view::npos ? text.size() : newline + 1);
    if (std::optional<std::string> error = parser.line(line)) {
      return CubeError{line_number, std::move(*error)};
    }
  }
  return parser.finish();
}

}  // namespace kcam::looks
