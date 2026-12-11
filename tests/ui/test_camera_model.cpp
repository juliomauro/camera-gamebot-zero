// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <random>
#include <set>
#include <string>
#include <vector>

#include "ui/camera_model.h"

using kcam::ui::CameraModel;
using kcam::ui::NATURAL_LOOK_NAME;
using kcam::ui::ShutterState;

namespace {

constexpr std::mt19937::result_type SEED = 7;

CameraModel three_looks() { return CameraModel({"Arcade", "Mono", "Sunset"}); }

}  // namespace

TEST_CASE("the camera starts on Natural, ready to shoot") {
  const CameraModel model = three_looks();
  CHECK(model.look_count() == 4);
  CHECK(model.current_look() == 0);
  CHECK(model.current_look_name() == NATURAL_LOOK_NAME);
  CHECK(model.shutter() == ShutterState::READY);
  CHECK(model.last_error().empty());
}

TEST_CASE("next and previous move through the looks and wrap around") {
  CameraModel model = three_looks();

  model.next_look();
  CHECK(model.current_look_name() == "Arcade");
  model.next_look();
  model.next_look();
  CHECK(model.current_look_name() == "Sunset");
  model.next_look();
  CHECK(model.current_look_name() == NATURAL_LOOK_NAME);
  model.previous_look();
  CHECK(model.current_look_name() == "Sunset");
}

TEST_CASE("without looks only Natural exists") {
  CameraModel model({});
  CHECK(model.look_count() == 1);
  model.next_look();
  model.previous_look();
  CHECK(model.current_look_name() == NATURAL_LOOK_NAME);
}

TEST_CASE("surprise picks a real look, never Natural and never the current one") {
  CameraModel model = three_looks();
  std::mt19937 rng(SEED);
  std::set<std::string> seen;

  for (int i = 0; i < 300; ++i) {
    const std::string before = model.current_look_name();
    REQUIRE(model.surprise(rng));
    CHECK(model.current_look_name() != before);
    CHECK(model.current_look() != 0);
    seen.insert(model.current_look_name());
  }
  CHECK(seen == std::set<std::string>{"Arcade", "Mono", "Sunset"});
}

TEST_CASE("surprise from Natural can reach every look") {
  std::set<std::string> seen;
  std::mt19937 rng(SEED);
  for (int i = 0; i < 300; ++i) {
    CameraModel model = three_looks();
    REQUIRE(model.surprise(rng));
    seen.insert(model.current_look_name());
  }
  CHECK(seen == std::set<std::string>{"Arcade", "Mono", "Sunset"});
}

TEST_CASE("surprise reports when there is nothing else to draw") {
  std::mt19937 rng(SEED);

  CameraModel none({});
  CHECK_FALSE(none.surprise(rng));
  CHECK(none.current_look_name() == NATURAL_LOOK_NAME);

  CameraModel single({"Mono"});
  REQUIRE(single.surprise(rng));  // from Natural, the only look
  CHECK(single.current_look_name() == "Mono");
  CHECK_FALSE(single.surprise(rng));
  CHECK(single.current_look_name() == "Mono");
}

TEST_CASE("a second press while shooting is ignored") {
  CameraModel model = three_looks();
  CHECK(model.begin_shot());
  CHECK(model.shutter() == ShutterState::SHOOTING);
  CHECK_FALSE(model.begin_shot());
}

TEST_CASE("looks cannot change while a photo is being taken") {
  CameraModel model = three_looks();
  std::mt19937 rng(SEED);
  model.next_look();
  REQUIRE(model.begin_shot());

  model.next_look();
  model.previous_look();
  CHECK_FALSE(model.surprise(rng));
  CHECK(model.current_look_name() == "Arcade");
}

TEST_CASE("finishing a shot makes the camera ready again and records the outcome") {
  CameraModel model = three_looks();

  REQUIRE(model.begin_shot());
  model.finish_shot(std::string("the camera did not answer"));
  CHECK(model.shutter() == ShutterState::READY);
  CHECK(model.last_error() == "the camera did not answer");

  REQUIRE(model.begin_shot());
  model.finish_shot(std::nullopt);
  CHECK(model.shutter() == ShutterState::READY);
  CHECK(model.last_error().empty());
}

TEST_CASE("finishing when no shot is in progress changes nothing") {
  CameraModel model = three_looks();
  model.finish_shot(std::string("stray error"));
  CHECK(model.shutter() == ShutterState::READY);
  CHECK(model.last_error().empty());
}

TEST_CASE("a look can be chosen by index, but not past the end") {
  CameraModel model = three_looks();
  model.select_look(2);
  CHECK(model.current_look_name() == "Mono");
  model.select_look(4);
  CHECK(model.current_look_name() == "Mono");
  model.select_look(0);
  CHECK(model.current_look_name() == NATURAL_LOOK_NAME);
}
