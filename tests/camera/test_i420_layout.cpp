// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <array>
#include <numeric>
#include <vector>

#include "camera/i420_layout.h"

using kcam::camera::append_rows;
using kcam::camera::i420_regions;
using kcam::camera::PlaneRegion;

namespace {

bool same(const PlaneRegion& a, const PlaneRegion& b) {
  return a.plane == b.plane && a.offset == b.offset && a.stride == b.stride && a.width == b.width &&
         a.height == b.height;
}

}  // namespace

TEST_CASE("three planes hold Y, U and V, each from its start") {
  const auto regions = i420_regions(3, 1640, 1232, 1664);
  REQUIRE(regions.has_value());
  const auto region = regions.value_or(std::array<PlaneRegion, 3>{});
  CHECK(same(region[0], {0, 0, 1664, 1640, 1232}));
  CHECK(same(region[1], {1, 0, 832, 820, 616}));
  CHECK(same(region[2], {2, 0, 832, 820, 616}));
}

TEST_CASE("one plane holds Y, then U, then V") {
  const auto regions = i420_regions(1, 1640, 1232, 1664);
  REQUIRE(regions.has_value());
  const auto region = regions.value_or(std::array<PlaneRegion, 3>{});
  CHECK(same(region[0], {0, 0, 1664, 1640, 1232}));
  CHECK(same(region[1], {0, 1664U * 1232U, 832, 820, 616}));
  CHECK(same(region[2], {0, 1664U * 1232U + 832U * 616U, 832, 820, 616}));
}

TEST_CASE("any other number of planes is not a layout we know") {
  for (const std::size_t planes : {0U, 2U, 4U}) {
    CAPTURE(planes);
    CHECK_FALSE(i420_regions(planes, 4, 2, 4).has_value());
  }
}

TEST_CASE("rows are copied without their padding, appended after what is there") {
  std::vector<std::uint8_t> plane(16);
  std::iota(plane.begin(), plane.end(), std::uint8_t{0});  // 0 1 2 ... 15
  std::vector<std::uint8_t> out = {99};
  append_rows(plane.data(), {0, 2, 6, 3, 2}, out);  // two rows of 3 bytes, 6 apart, from byte 2
  CHECK(out == std::vector<std::uint8_t>{99, 2, 3, 4, 8, 9, 10});
}

TEST_CASE("a camera-sized photo packs into exactly an I420 frame") {
  const auto regions = i420_regions(1, 8, 4, 10);
  REQUIRE(regions.has_value());
  const auto region = regions.value_or(std::array<PlaneRegion, 3>{});
  std::vector<std::uint8_t> buffer(10U * 4U + 5U * 2U * 2U, 7);
  std::vector<std::uint8_t> out;
  for (const PlaneRegion& part : region) {
    append_rows(buffer.data(), part, out);
  }
  CHECK(out.size() == 8U * 4U * 3U / 2U);
}
