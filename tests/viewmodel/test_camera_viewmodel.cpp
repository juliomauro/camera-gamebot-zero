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

// A photo handler that returns the outcome the test sets later, and records its call.
struct SlowCamera {
  CameraViewModel::PhotoHandler handler() {
    return [this](const std::string& palette, bool caption) {
      ++calls;
      palette_given = palette;
      caption_given = caption;
      return result.get_future();
    };
  }
  PhotoPromise result;
  int calls = 0;
  std::string palette_given;
  bool caption_given = false;
};

CameraViewModel::PhotoHandler finished_with(const std::optional<std::string>& outcome) {
  return [outcome](const std::string&, bool) {
    PhotoPromise done;
    done.set_value(outcome);
    return done.get_future();
  };
}

}  // namespace

TEST_CASE("the camera starts on the first palette, ready") {
  Camera camera;
  CHECK(camera.name() == "DMG");
  CHECK(camera.position() == "1/6");
  CHECK(camera.status().empty());  // nothing to say
  CHECK(number(camera.vm.look_index_subject()) == 0);
  CHECK(camera.vm.current_palette() == "dmg");  // the first slot is the DMG palette
}

TEST_CASE("7 and 5 move through the palettes and wrap around") {
  Camera camera;
  camera.vm.press(Key::SEVEN);
  CHECK(camera.name() == "Cool Morning");
  CHECK(camera.position() == "2/6");
  CHECK(number(camera.vm.look_index_subject()) == 1);
  CHECK(camera.vm.current_palette() == "cool");

  camera.vm.press(Key::FIVE);
  camera.vm.press(Key::FIVE);
  CHECK(camera.name() == "Warm Afternoon");
  CHECK(camera.position() == "6/6");
}

TEST_CASE("8 turns the frame caption off and on") {
  Camera camera;
  CHECK(camera.vm.caption_on());
  CHECK(text(camera.vm.caption_subject()) == "NAME");

  camera.vm.press(Key::EIGHT);
  CHECK_FALSE(camera.vm.caption_on());
  CHECK(text(camera.vm.caption_subject()) == "NO NAME");
  CHECK(camera.status() == "Name off");

  camera.vm.press(Key::EIGHT);
  CHECK(camera.vm.caption_on());
  CHECK(text(camera.vm.caption_subject()) == "NAME");
  CHECK(camera.status() == "Name on");
}

TEST_CASE("8 toggles the caption without moving the palette") {
  Camera camera;
  const auto before = number(camera.vm.look_index_subject());
  camera.vm.press(Key::EIGHT);
  CHECK(number(camera.vm.look_index_subject()) == before);
  CHECK(camera.name() == "DMG");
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

TEST_CASE("a photo is taken in the background with the palette, and reported when done") {
  Camera camera;
  SlowCamera slow;
  camera.vm.press(Key::SEVEN);  // Cool Morning -> palette "cool"
  camera.vm.set_photo_handler(slow.handler());

  camera.vm.press(Key::SIX);
  CHECK(camera.status() == "…");
  CHECK(slow.palette_given == "cool");
  CHECK(slow.caption_given);  // the caption is on by default
  CHECK(camera.vm.photo_in_progress());

  camera.vm.press(Key::SIX);    // still busy: ignored
  camera.vm.press(Key::SEVEN);  // palette locked while shooting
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

TEST_CASE("the caption state is passed to the photo handler") {
  Camera camera;
  SlowCamera slow;
  camera.vm.set_photo_handler(slow.handler());
  camera.vm.press(Key::EIGHT);  // caption off
  camera.vm.press(Key::SIX);
  CHECK_FALSE(slow.caption_given);
  slow.result.set_value(std::nullopt);
  camera.vm.wait_for_photo();
}

TEST_CASE("a new palette clears what was said about the last photo") {
  Camera camera;
  camera.vm.set_photo_handler(finished_with(std::nullopt));
  for (const Key key : {Key::FIVE, Key::SEVEN}) {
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
  camera.vm.set_photo_handler([](const std::string&, bool) {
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
  for (const Key key : {Key::ESCAPE, Key::HELP, Key::SCREENSHOT}) {
    camera.vm.press(key);
  }
  CHECK(camera.name() == "DMG");
  CHECK(camera.status().empty());
}

TEST_CASE("key 4 says there is no camera when recording is not wired") {
  Camera camera;
  camera.vm.press(Key::RECORD);
  CHECK_FALSE(camera.vm.recording());
  CHECK(camera.status() == "No camera");
}

TEST_CASE("key 4 starts and stops a recording") {
  Camera camera;
  std::string started_palette;
  int stops = 0;
  camera.vm.set_recording_handlers(
      [&](const std::string& palette) {
        started_palette = palette;
        return std::optional<std::string>();
      },
      [&] {
        ++stops;
        return std::optional<std::string>();
      },
      [] { return true; });  // the encoder keeps running

  camera.vm.press(Key::RECORD);
  CHECK(camera.vm.recording());
  CHECK(started_palette == "dmg");  // the default look's palette
  CHECK(camera.status().rfind("REC", 0) == 0);

  camera.vm.press(Key::RECORD);
  CHECK_FALSE(camera.vm.recording());
  CHECK(stops == 1);
  CHECK(camera.status() == "Saved");
}

TEST_CASE("the look and the shutter are locked while recording") {
  Camera camera;
  camera.vm.set_recording_handlers([](const std::string&) { return std::optional<std::string>(); },
                                   [] { return std::optional<std::string>(); },
                                   [] { return true; });
  const std::string before = camera.name();
  camera.vm.press(Key::RECORD);
  camera.vm.press(Key::SEVEN);  // next look: ignored while recording
  camera.vm.press(Key::SIX);    // take a photo: ignored while recording
  CHECK(camera.name() == before);
  CHECK_FALSE(camera.vm.photo_in_progress());
  CHECK(camera.vm.recording());
}

TEST_CASE("a recording that reaches its limit is finished by poll") {
  Camera camera;
  bool active = true;
  camera.vm.set_recording_handlers([](const std::string&) { return std::optional<std::string>(); },
                                   [] { return std::optional<std::string>(); },
                                   [&active] { return active; });
  camera.vm.press(Key::RECORD);
  CHECK(camera.vm.recording());
  active = false;  // the encoder stopped on its own (the time limit)
  camera.vm.poll();
  CHECK_FALSE(camera.vm.recording());
  CHECK(camera.status() == "Saved");
}

TEST_CASE("a recording that will not start shows the error") {
  Camera camera;
  camera.vm.set_recording_handlers(
      [](const std::string&) { return std::optional<std::string>("No space"); },
      [] { return std::optional<std::string>(); },
      [] { return true; });
  camera.vm.press(Key::RECORD);
  CHECK_FALSE(camera.vm.recording());
  CHECK(camera.status() == "No space");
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

TEST_CASE("the app opens on the palette that was in use last time") {
  ensure_lvgl();
  const TempDir dir;
  REQUIRE(write_last_look(dir / "last_look", "pop"));
  CameraViewModel vm{SEED};
  vm.set_last_look_file(dir / "last_look");
  vm.set_looks(builtin_looks());

  CHECK(text(vm.look_name_subject()) == "Pop");
  CHECK(text(vm.look_position_subject()) == "5/6");
}

TEST_CASE("every change of palette is remembered") {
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
  CHECK(read_last_look(dir / "last_look").empty());  // the first slot

  CameraViewModel restarted{SEED};
  restarted.set_last_look_file(dir / "last_look");
  restarted.set_looks(builtin_looks());
  CHECK(text(restarted.look_name_subject()) == text(vm.look_name_subject()));
}

TEST_CASE("a remembered palette that is gone starts on the first slot and is kept until a change") {
  ensure_lvgl();
  const TempDir dir;
  REQUIRE(write_last_look(dir / "last_look", "deleted-look"));
  CameraViewModel vm{SEED};
  vm.set_last_look_file(dir / "last_look");
  vm.set_looks(builtin_looks());
  CHECK(text(vm.look_name_subject()) == "DMG");
  CHECK(read_last_look(dir / "last_look") == "deleted-look");

  vm.press(Key::SEVEN);
  CHECK(read_last_look(dir / "last_look") == "cool");
}

TEST_CASE("a remembered palette is ignored when there are no palettes at all") {
  ensure_lvgl();
  const TempDir dir;
  REQUIRE(write_last_look(dir / "last_look", "pop"));
  CameraViewModel vm{SEED};
  vm.set_last_look_file(dir / "last_look");
  vm.set_looks({});
  CHECK(text(vm.look_name_subject()) == "DMG");
}

TEST_CASE("without a file to remember in, palettes still change") {
  Camera camera;  // no set_last_look_file
  camera.vm.press(Key::SEVEN);
  CHECK(camera.name() == "Cool Morning");
}
