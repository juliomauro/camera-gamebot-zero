// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <set>

#include "looks/colour.h"
#include "ui/test_scene.h"

using kcam::ui::make_test_scene;

TEST_CASE("the test scene fills the requested size, row by row") {
  CHECK(make_test_scene(144, 108).size() == 144U * 108U);
  CHECK(make_test_scene(1, 1).size() == 1U);
  CHECK(make_test_scene(0, 10).empty());
  CHECK(make_test_scene(10, -1).empty());
}

TEST_CASE("the test scene has sky above, a field below and enough colours for a look") {
  const auto scene = make_test_scene(144, 108);
  const auto sky   = kcam::looks::rgb565_to_rgb(scene[10]);               // top left
  const auto field = kcam::looks::rgb565_to_rgb(scene[107U * 144U + 5]);  // bottom left
  CHECK(sky.b > sky.r);
  CHECK(field.r > field.b);
  CHECK(std::set<std::uint16_t>(scene.begin(), scene.end()).size() > 20);  // 29 today
}

TEST_CASE("the test scene is the same every time") {
  CHECK(make_test_scene(32, 24) == make_test_scene(32, 24));
}
