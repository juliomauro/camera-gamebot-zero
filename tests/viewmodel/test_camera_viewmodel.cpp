// SPDX-License-Identifier: MIT
//
// The camera page: what the screen shows after each key, and how photos are taken.
// Uses LVGL subjects, but no display.

#include <doctest/doctest.h>

#include <chrono>
#include <future>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "camera/latest_frame.h"
#include "looks/last_look.h"
#include "looks/look_library.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "support/test_paths.h"
#include "viewmodel/camera_viewmodel.h"

using kcam::looks::CubeLut;
using kcam::looks::Look;
using kcam::looks::read_last_look;
using kcam::looks::write_last_look;
using viewmodel::CameraViewModel;
using viewmodel::Key;

namespace {

constexpr std::uint32_t SEED = 7;

std::vector<Look> builtin_looks() {
  auto library = kcam::looks::load_looks({builtin_looks_dir()});
  REQUIRE(library.problems.empty());
  return std::move(library.looks);  // cool, faded, mono, pop, warm
}

// A camera page with the built-in looks, ready to test.
struct Camera {
  Camera() {
    ensure_lvgl();
    vm.set_looks(builtin_looks());
  }
  std::string name() { return text(vm.look_name_subject()); }
  std::string position() { return text(vm.look_position_subject()); }
  std::string status() { return text(vm.status_subject()); }

  CameraViewModel vm{SEED};
};

using PhotoPromise = std::promise<std::optional<std::string>>;

// A photo handler that returns the outcome the test sets later, and counts its calls.
struct SlowCamera {
  CameraViewModel::PhotoHandler handler() {
    return [this](const CubeLut* look) {
      ++calls;
      look_given = look;
      return result.get_future();
    };
  }
  PhotoPromise result;
  int calls                 = 0;
  const CubeLut* look_given = nullptr;
};

CameraViewModel::PhotoHandler finished_with(const std::optional<std::string>& outcome) {
  return [outcome](const CubeLut*) {
    PhotoPromise done;
    done.set_value(outcome);
    return done.get_future();
  };
}

}  // namespace

TEST_CASE("the camera starts on Natural, ready") {
  Camera camera;
  CHECK(camera.name() == "Natural");
  CHECK(camera.position() == "1/6");
  CHECK(camera.status().empty());  // nothing to say
  CHECK(number(camera.vm.look_index_subject()) == 0);
  CHECK(camera.vm.current_lut() == nullptr);
}

TEST_CASE("7 and 5 move through the looks and wrap around") {
  Camera camera;
  camera.vm.press(Key::SEVEN);
  CHECK(camera.name() == "Cool Morning");
  CHECK(camera.position() == "2/6");
  CHECK(number(camera.vm.look_index_subject()) == 1);
  REQUIRE(camera.vm.current_lut() != nullptr);
  CHECK(camera.vm.current_lut()->title == "Cool Morning");

  camera.vm.press(Key::FIVE);
  camera.vm.press(Key::FIVE);
  CHECK(camera.name() == "Warm Afternoon");
  CHECK(camera.position() == "6/6");
}

TEST_CASE("8 switches to a real look, never the current one") {
  Camera camera;
  for (int i = 0; i < 20; ++i) {
    const auto before = number(camera.vm.look_index_subject());
    camera.vm.press(Key::EIGHT);
    CHECK(number(camera.vm.look_index_subject()) != 0);
    CHECK(number(camera.vm.look_index_subject()) != before);
    CHECK(camera.status().empty());  // the new name says it all
  }
}

TEST_CASE("the same seed draws the same surprises") {
  Camera first;
  Camera second;
  for (int i = 0; i < 5; ++i) {
    first.vm.press(Key::EIGHT);
    second.vm.press(Key::EIGHT);
    CHECK(first.name() == second.name());
  }
}

TEST_CASE("8 without looks says there is nothing to draw") {
  ensure_lvgl();
  CameraViewModel vm{SEED};
  vm.set_looks({});
  vm.press(Key::EIGHT);
  CHECK(text(vm.look_name_subject()) == "Natural");
  CHECK(text(vm.look_position_subject()) == "1/1");
  CHECK(text(vm.status_subject()) == "No looks");

  vm.press(Key::SEVEN);  // only Natural: stays there
  CHECK(text(vm.look_name_subject()) == "Natural");
}

TEST_CASE("without a camera the shutter says so instead of pretending, every time") {
  Camera camera;
  camera.vm.press(Key::SIX);
  CHECK(camera.status() == "No camera");
  CHECK_FALSE(camera.vm.photo_in_progress());
  camera.vm.press(Key::SEVEN);  // not stuck shooting
  CHECK(camera.name() == "Cool Morning");
  camera.vm.press(Key::SIX);
  CHECK(camera.status() == "No camera");
}

TEST_CASE("a photo is taken in the background with the look, and reported when done") {
  Camera camera;
  SlowCamera slow;
  camera.vm.press(Key::SEVEN);  // Cool Morning
  camera.vm.set_photo_handler(slow.handler());

  camera.vm.press(Key::SIX);
  CHECK(camera.status() == "…");
  REQUIRE(slow.look_given != nullptr);
  CHECK(slow.look_given->title == "Cool Morning");
  CHECK(camera.vm.photo_in_progress());

  camera.vm.press(Key::SIX);    // still busy: ignored
  camera.vm.press(Key::SEVEN);  // look locked while shooting
  camera.vm.press(Key::FIVE);
  camera.vm.poll();  // not finished yet
  CHECK(slow.calls == 1);
  CHECK(camera.name() == "Cool Morning");
  CHECK(camera.status() == "…");

  slow.result.set_value(std::nullopt);
  camera.vm.poll();
  CHECK(camera.status() == "Saved");
  CHECK_FALSE(camera.vm.photo_in_progress());
  camera.vm.press(Key::SEVEN);  // ready again
  CHECK(camera.name() == "Faded Print");
}

TEST_CASE("8 while a photo is being taken keeps the look and the status") {
  Camera camera;
  SlowCamera slow;
  camera.vm.set_photo_handler(slow.handler());
  camera.vm.press(Key::SIX);

  camera.vm.press(Key::EIGHT);

  CHECK(camera.name() == "Natural");
  CHECK(camera.status() == "…");  // not "No looks": there are looks, it is just busy
  slow.result.set_value(std::nullopt);
  camera.vm.wait_for_photo();
}

TEST_CASE("a new look clears what was said about the last photo") {
  Camera camera;
  camera.vm.set_photo_handler(finished_with(std::nullopt));
  for (const Key key : {Key::FIVE, Key::SEVEN, Key::EIGHT}) {
    camera.vm.press(Key::SIX);
    camera.vm.poll();
    REQUIRE(camera.status() == "Saved");
    camera.vm.press(key);
    CHECK(camera.status().empty());
  }
}

TEST_CASE("a failed photo shows its error") {
  Camera camera;
  camera.vm.set_photo_handler(finished_with(std::string("Card full")));
  camera.vm.press(Key::SIX);
  camera.vm.poll();
  CHECK(camera.status() == "Card full");
}

TEST_CASE("polling or waiting without a photo in progress changes nothing") {
  Camera camera;
  camera.vm.poll();
  camera.vm.wait_for_photo();
  CHECK(camera.status().empty());
  CHECK_FALSE(camera.vm.photo_in_progress());
}

TEST_CASE("waiting for a photo finishes it even if nobody polls") {
  Camera camera;
  camera.vm.set_photo_handler([](const CubeLut*) {
    return std::async(std::launch::async, [] {
      std::this_thread::sleep_for(std::chrono::milliseconds(30));
      return std::optional<std::string>();
    });
  });

  camera.vm.press(Key::SIX);
  CHECK(camera.vm.photo_in_progress());
  camera.vm.wait_for_photo();

  CHECK_FALSE(camera.vm.photo_in_progress());
  CHECK(camera.status() == "Saved");
}

TEST_CASE("keys that belong to the app do nothing on the camera page") {
  Camera camera;
  for (const Key key : {Key::FOUR, Key::ESCAPE, Key::HELP, Key::SCREENSHOT}) {
    camera.vm.press(key);
  }
  CHECK(camera.name() == "Natural");
  CHECK(camera.status().empty());
}

TEST_CASE("the viewfinder source is shared with the screen") {
  Camera camera;
  kcam::camera::LatestFrame frames;
  CHECK(camera.vm.viewfinder() == nullptr);
  camera.vm.set_viewfinder(&frames);
  CHECK(camera.vm.viewfinder() == &frames);
  camera.vm.set_viewfinder(nullptr);
  CHECK(camera.vm.viewfinder() == nullptr);
}

TEST_CASE("the shutter sound plays once for each photo actually taken") {
  Camera camera;
  int sounds = 0;
  camera.vm.set_shutter_sound([&sounds] { ++sounds; });

  camera.vm.press(Key::SIX);  // no camera: no photo, no sound
  CHECK(sounds == 0);

  SlowCamera slow;
  camera.vm.set_photo_handler(slow.handler());
  camera.vm.press(Key::SIX);
  camera.vm.press(Key::SIX);  // still shooting: ignored
  CHECK(sounds == 1);
  slow.result.set_value(std::nullopt);
  camera.vm.wait_for_photo();
}

TEST_CASE("the app opens on the look that was in use last time") {
  ensure_lvgl();
  const TempDir dir;
  REQUIRE(write_last_look(dir / "last_look", "pop"));
  CameraViewModel vm{SEED};
  vm.set_last_look_file(dir / "last_look");
  vm.set_looks(builtin_looks());

  CHECK(text(vm.look_name_subject()) == "Pop");
  CHECK(text(vm.look_position_subject()) == "5/6");
}

TEST_CASE("every change of look is remembered") {
  ensure_lvgl();
  const TempDir dir;
  CameraViewModel vm{SEED};
  vm.set_last_look_file(dir / "last_look");
  vm.set_looks(builtin_looks());

  vm.press(Key::SEVEN);
  CHECK(read_last_look(dir / "last_look") == "cool");
  vm.press(Key::SEVEN);
  CHECK(read_last_look(dir / "last_look") == "faded");
  vm.press(Key::FIVE);
  vm.press(Key::FIVE);
  CHECK(read_last_look(dir / "last_look").empty());  // Natural

  vm.press(Key::EIGHT);
  CHECK_FALSE(read_last_look(dir / "last_look").empty());
  CameraViewModel restarted{SEED};
  restarted.set_last_look_file(dir / "last_look");
  restarted.set_looks(builtin_looks());
  CHECK(text(restarted.look_name_subject()) == text(vm.look_name_subject()));
}

TEST_CASE("a remembered look that is gone starts on Natural and is kept until a change") {
  ensure_lvgl();
  const TempDir dir;
  REQUIRE(write_last_look(dir / "last_look", "deleted-look"));
  CameraViewModel vm{SEED};
  vm.set_last_look_file(dir / "last_look");
  vm.set_looks(builtin_looks());
  CHECK(text(vm.look_name_subject()) == "Natural");
  CHECK(read_last_look(dir / "last_look") == "deleted-look");

  vm.press(Key::SEVEN);
  CHECK(read_last_look(dir / "last_look") == "cool");
}

TEST_CASE("a remembered look is ignored when there are no looks at all") {
  ensure_lvgl();
  const TempDir dir;
  REQUIRE(write_last_look(dir / "last_look", "pop"));
  CameraViewModel vm{SEED};
  vm.set_last_look_file(dir / "last_look");
  vm.set_looks({});
  CHECK(text(vm.look_name_subject()) == "Natural");
}

TEST_CASE("without a file to remember in, looks still change") {
  Camera camera;  // no set_last_look_file
  camera.vm.press(Key::SEVEN);
  CHECK(camera.name() == "Cool Morning");
}
