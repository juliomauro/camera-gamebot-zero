// SPDX-License-Identifier: MIT
//
// The app: which page is shown, and what every key does on it, including ESC held or
// tapped, Fn+H (help) and Fn+J (screenshot).

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <variant>

#include "looks/look_library.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "support/test_paths.h"
#include "viewmodel/app_viewmodel.h"

namespace fs = std::filesystem;
using viewmodel::AppViewModel;
using viewmodel::Key;
using viewmodel::KeyAction;
using viewmodel::Notice;
using viewmodel::Page;

namespace {

// The app with the built-in looks and a folder holding two photos.
struct App {
  App() {
    ensure_lvgl();
    vm.camera().set_looks(kcam::looks::load_looks({builtin_looks_dir()}).looks);
    for (const char* name : {"KC_20261121_120000.jpg", "KC_20261122_120000.jpg"}) {
      std::ofstream(photos / name) << "x";
    }
    vm.set_photos_folder(photos.path());
  }
  void tap(Key key) {
    vm.key(key, KeyAction::PRESS);
    vm.key(key, KeyAction::RELEASE);
  }
  void hold(Key key) {
    vm.key(key, KeyAction::PRESS);
    vm.key(key, KeyAction::HOLD);
    vm.key(key, KeyAction::RELEASE);
  }
  Page page() { return static_cast<Page>(number(vm.page_subject())); }
  bool quitting() { return number(vm.quit_subject()) != 0; }
  bool help() { return number(vm.help_subject()) != 0; }
  std::string notice() { return text(vm.notice_subject()); }
  Notice notice_kind() { return static_cast<Notice>(number(vm.notice_kind_subject())); }
  std::string look() { return text(vm.camera().look_name_subject()); }
  std::string photo() { return text(vm.gallery().position_subject()); }
  bool fullscreen() { return number(vm.gallery().fullscreen_subject()) != 0; }

  TempDir photos;
  AppViewModel vm{7};
};

}  // namespace

TEST_CASE("the app starts on the camera, quiet") {
  App app;
  CHECK(app.page() == Page::CAMERA);
  CHECK(app.vm.page() == Page::CAMERA);
  CHECK_FALSE(app.quitting());
  CHECK_FALSE(app.help());
  CHECK(app.notice().empty());
  CHECK(number(app.vm.dark_mode_subject()) == 0);
}

TEST_CASE("dark mode is set at start") {
  App app;
  app.vm.set_dark_mode(true);
  CHECK(number(app.vm.dark_mode_subject()) == 1);
}

TEST_CASE("4 opens the gallery on the newest photo, and 4 goes back") {
  App app;
  app.tap(Key::FOUR);
  CHECK(app.page() == Page::GALLERY);
  CHECK(app.photo() == "1/2");
  app.tap(Key::FOUR);
  CHECK(app.page() == Page::CAMERA);
}

TEST_CASE("the gallery is read again each time it opens") {
  App app;
  app.tap(Key::FOUR);
  app.tap(Key::FOUR);
  std::ofstream(app.photos / "KC_20261123_120000.jpg") << "x";
  app.tap(Key::FOUR);
  CHECK(app.photo() == "1/3");
}

TEST_CASE("5 to 8 go to the page on screen") {
  App app;
  app.tap(Key::SEVEN);
  CHECK(app.look() == "Cool Morning");

  app.tap(Key::FOUR);
  app.tap(Key::SEVEN);
  CHECK(app.photo() == "2/2");
  CHECK(app.look() == "Cool Morning");  // the camera did not move
}

TEST_CASE("only a press counts for 4 to 8: holding or releasing does nothing more") {
  App app;
  app.vm.key(Key::SEVEN, KeyAction::PRESS);
  app.vm.key(Key::SEVEN, KeyAction::HOLD);
  app.vm.key(Key::SEVEN, KeyAction::RELEASE);
  CHECK(app.look() == "Cool Morning");
  app.vm.key(Key::FOUR, KeyAction::HOLD);
  app.vm.key(Key::FOUR, KeyAction::RELEASE);
  CHECK(app.page() == Page::CAMERA);
}

TEST_CASE("pressing ESC shows how to exit, on every page, until it is released") {
  App app;
  for (const Page page : {Page::CAMERA, Page::GALLERY}) {
    if (page == Page::GALLERY) {
      app.tap(Key::FOUR);
    }
    app.vm.key(Key::ESCAPE, KeyAction::PRESS);
    CHECK(app.notice() == "Hold ESC to exit");
    CHECK(app.notice_kind() == Notice::HINT);
    app.vm.key(Key::ESCAPE, KeyAction::RELEASE);
    CHECK(app.notice().empty());
    CHECK(app.notice_kind() == Notice::NONE);
  }
}

TEST_CASE("holding ESC exits from the camera and from the gallery") {
  for (const bool in_gallery : {false, true}) {
    App app;
    if (in_gallery) {
      app.tap(Key::FOUR);
      app.tap(Key::SIX);  // even in full screen
    }
    app.hold(Key::ESCAPE);
    CHECK(app.quitting());
    CHECK(app.page() == (in_gallery ? Page::GALLERY : Page::CAMERA));  // no step back first
    CHECK(app.fullscreen() == in_gallery);
  }
}

TEST_CASE("a short ESC steps back: full screen, then the gallery, then nothing") {
  App app;
  app.tap(Key::ESCAPE);
  CHECK(app.page() == Page::CAMERA);
  CHECK_FALSE(app.quitting());

  app.tap(Key::FOUR);
  app.tap(Key::SIX);
  app.tap(Key::ESCAPE);
  CHECK_FALSE(app.fullscreen());
  CHECK(app.page() == Page::GALLERY);
  app.tap(Key::ESCAPE);
  CHECK(app.page() == Page::CAMERA);
}

TEST_CASE("4 in the gallery also cancels first, like ESC") {
  App app;
  app.tap(Key::FOUR);
  app.tap(Key::EIGHT);
  app.tap(Key::FOUR);
  CHECK(app.page() == Page::GALLERY);
  CHECK(app.photo() == "1/2");
  app.tap(Key::FOUR);
  CHECK(app.page() == Page::CAMERA);
}

TEST_CASE("a hold or release of ESC without its press does nothing") {
  App app;
  app.tap(Key::FOUR);
  app.vm.key(Key::ESCAPE, KeyAction::HOLD);
  app.vm.key(Key::ESCAPE, KeyAction::RELEASE);
  CHECK_FALSE(app.quitting());
  CHECK(app.page() == Page::GALLERY);
}

TEST_CASE("Fn+H opens and closes the help, which keeps other keys away") {
  App app;
  app.tap(Key::HELP);
  CHECK(app.help());

  app.tap(Key::SEVEN);
  app.tap(Key::FOUR);
  CHECK(app.look() == "Natural");
  CHECK(app.page() == Page::CAMERA);

  app.tap(Key::HELP);
  CHECK_FALSE(app.help());
}

TEST_CASE("ESC closes the help, and holding it then does not exit") {
  App app;
  app.tap(Key::HELP);
  app.hold(Key::ESCAPE);
  CHECK_FALSE(app.help());
  CHECK_FALSE(app.quitting());
  CHECK(app.notice().empty());
}

TEST_CASE("opening the help hides the exit hint") {
  App app;
  app.vm.key(Key::ESCAPE, KeyAction::PRESS);
  app.tap(Key::HELP);
  CHECK(app.notice().empty());
  app.vm.key(Key::ESCAPE, KeyAction::HOLD);  // the ESC press went to the help, not the exit
  app.vm.key(Key::ESCAPE, KeyAction::RELEASE);
  CHECK_FALSE(app.quitting());
  CHECK(app.help());
}

TEST_CASE("Fn+J takes a screenshot and says how it went") {
  App app;
  app.tap(Key::SCREENSHOT);
  CHECK(app.notice() == "No screenshot");
  CHECK(app.notice_kind() == Notice::ERROR);

  int shots = 0;
  app.vm.set_screenshot_handler([&shots]() -> AppViewModel::ScreenshotResult {
    ++shots;
    return fs::path("/tmp/shot.png");
  });
  app.tap(Key::SCREENSHOT);
  CHECK(shots == 1);
  CHECK(app.notice() == "Screenshot saved");
  CHECK(app.notice_kind() == Notice::DONE);

  app.vm.set_screenshot_handler(
      []() -> AppViewModel::ScreenshotResult { return std::string("disk full"); });
  app.tap(Key::SCREENSHOT);
  CHECK(app.notice() == "No screenshot");
  CHECK(app.notice_kind() == Notice::ERROR);
}

TEST_CASE("Fn+J works with the help open, and a hold takes no second screenshot") {
  App app;
  int shots = 0;
  app.vm.set_screenshot_handler([&shots]() -> AppViewModel::ScreenshotResult {
    ++shots;
    return fs::path("/tmp/shot.png");
  });
  app.tap(Key::HELP);
  app.hold(Key::SCREENSHOT);
  CHECK(shots == 1);
  CHECK(app.help());
}

TEST_CASE("the same notice twice is announced twice: notices are events") {
  App app;
  int announced = 0;
  lv_subject_add_observer(
      app.vm.notice_subject(),
      [](lv_observer_t* observer, lv_subject_t*) {
        ++*static_cast<int*>(lv_observer_get_user_data(observer));
      },
      &announced);
  announced = 0;  // adding an observer announces the current value
  app.tap(Key::SCREENSHOT);
  app.tap(Key::SCREENSHOT);
  CHECK(announced == 2);
}

TEST_CASE("an ESC already down when the help opens no longer exits, even after it closes") {
  App app;
  app.vm.key(Key::ESCAPE, KeyAction::PRESS);
  app.tap(Key::HELP);
  app.tap(Key::HELP);
  app.vm.key(Key::ESCAPE, KeyAction::HOLD);
  app.vm.key(Key::ESCAPE, KeyAction::RELEASE);
  CHECK_FALSE(app.quitting());
  CHECK(app.page() == Page::CAMERA);
}
