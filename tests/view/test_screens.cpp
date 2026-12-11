// SPDX-License-Identifier: MIT
//
// The camera and gallery pages on a headless display.

#include <doctest/doctest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <future>
#include <optional>
#include <string>

#include "app/screen_manager.h"
#include "camera/latest_frame.h"
#include "looks/look_library.h"
#include "photo/photo.h"
#include "platform/assets.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "support/test_paths.h"
#include "ui/test_scene.h"
#include "view/screens/camera_screen.h"
#include "view/screens/gallery_screen.h"
#include "view/theme.h"

namespace fs = std::filesystem;
using view::CameraScreen;
using view::GalleryScreen;
using viewmodel::AppViewModel;
using viewmodel::Key;
using viewmodel::KeyAction;

namespace {

platform::Assets& assets() {
  static platform::Assets shared({assets_dir()});
  return shared;
}

// The app with the built-in looks and a folder for photos.
struct Screens : WithLvgl {
  Screens() {
    app.camera().set_looks(kcam::looks::load_looks({builtin_looks_dir()}).looks);
    app.set_photos_folder(photos.path());
  }
  void tap(Key key) {
    app.key(key, KeyAction::PRESS);
    app.key(key, KeyAction::RELEASE);
  }
  // A flat 1640x1232 photo of `rgb`, like the camera's, named so it sorts as photo `n`.
  void add_photo(int n, std::uint8_t r, std::uint8_t g, std::uint8_t b) const {
    kcam::photo::Image image{1640, 1232, {}};
    image.rgb.reserve(1640U * 1232U * 3U);
    for (int i = 0; i < 1640 * 1232; ++i) {
      image.rgb.insert(image.rgb.end(), {r, g, b});
    }
    const fs::path path = photos / ("KC_2026112" + std::to_string(n) + "_120000.jpg");
    REQUIRE_FALSE(kcam::photo::write_jpeg(path, image, 90).has_value());
  }

  TempDir photos;
  AppViewModel app{7};
};

std::uint16_t middle(const view::Rgb565Image& image) {
  const auto row    = static_cast<std::size_t>(image.height() / 2);
  const auto column = static_cast<std::size_t>(image.width() / 2);
  return image.pixels()[row * static_cast<std::size_t>(image.width()) + column];
}

bool mostly_red(std::uint16_t pixel) {
  const unsigned value = pixel;
  return (value >> 11U) > 25U && ((value >> 5U) & 63U) < 12U && (value & 31U) < 6U;
}

}  // namespace

TEST_CASE("a page has the title bar on top, the content, and the key bar below") {
  Screens s;
  const CameraScreen screen(s.app, assets());
  lv_obj_update_layout(screen.root());
  CHECK(lv_obj_get_width(screen.root()) == view::SCREEN_WIDTH);
  CHECK(lv_obj_get_height(screen.root()) == view::SCREEN_HEIGHT);
  CHECK(lv_obj_get_y(screen.content()) == view::TITLE_BAR_HEIGHT);
  CHECK(lv_obj_get_height(screen.content()) ==
        view::SCREEN_HEIGHT - view::TITLE_BAR_HEIGHT - view::KEY_BAR_HEIGHT);
}

TEST_CASE("without a camera the viewfinder shows the test scene, marked SIMULATION") {
  Screens s;
  CameraScreen screen(s.app, assets());
  CHECK(screen.simulated());
  CHECK(screen.viewfinder().pixels() == kcam::ui::make_test_scene(144, 108));
  screen.tick();
  CHECK(screen.simulated());
}

TEST_CASE("the viewfinder shows the look in use, and Natural again unchanged") {
  Screens s;
  const CameraScreen screen(s.app, assets());
  const auto natural = screen.viewfinder().pixels();
  s.tap(Key::SEVEN);  // Cool Morning
  CHECK(screen.viewfinder().pixels() != natural);
  s.tap(Key::FIVE);
  CHECK(screen.viewfinder().pixels() == natural);
}

TEST_CASE("camera frames replace the test scene, with the look applied") {
  Screens s;
  kcam::camera::LatestFrame frames;
  s.app.camera().set_viewfinder(&frames);
  CameraScreen screen(s.app, assets());

  kcam::camera::Frame red{{144, 108}, {}};
  for (int i = 0; i < 144 * 108; ++i) {
    red.bytes.insert(red.bytes.end(), {0x00, 0xF8});  // RGB565 red, little-endian
  }
  frames.put(red);
  advance(CameraScreen::TICK_MS);  // the screen's own timer takes the frame
  CHECK_FALSE(screen.simulated());
  CHECK(middle(screen.viewfinder()) == 0xF800);

  s.tap(Key::SEVEN);  // a look changes even a plain red
  CHECK(middle(screen.viewfinder()) != 0xF800);
  screen.tick();  // no new frame: nothing changes
  CHECK_FALSE(screen.simulated());
  s.app.camera().set_viewfinder(nullptr);
}

TEST_CASE("the camera screen finishes a photo while it runs") {
  Screens s;
  CameraScreen screen(s.app, assets());
  s.app.camera().set_photo_handler([](const kcam::looks::CubeLut*) {
    std::promise<std::optional<std::string>> done;
    done.set_value(std::nullopt);
    return done.get_future();
  });
  s.tap(Key::SIX);
  CHECK(text(s.app.camera().status_subject()) == "…");
  advance(CameraScreen::TICK_MS);
  CHECK(text(s.app.camera().status_subject()) == "Saved");
}

TEST_CASE("the gallery shows the newest photo where the viewfinder is") {
  Screens s;
  s.add_photo(1, 0, 0, 255);
  s.add_photo(2, 255, 0, 0);
  s.tap(Key::FOUR);
  const GalleryScreen screen(s.app, assets());
  CHECK_FALSE(screen.full_screen());
  CHECK(mostly_red(middle(screen.photo())));

  s.tap(Key::SEVEN);  // the older, blue one
  CHECK((static_cast<unsigned>(middle(screen.photo())) & 31U) > 25U);
}

TEST_CASE("6 shows the whole photo over the full screen, and ESC brings the gallery back") {
  Screens s;
  s.add_photo(1, 255, 0, 0);
  s.tap(Key::FOUR);
  const GalleryScreen screen(s.app, assets());
  s.tap(Key::SIX);
  CHECK(screen.full_screen());
  CHECK(screen.full_photo().width() == 226);
  CHECK(screen.full_photo().height() == 170);
  CHECK(mostly_red(middle(screen.full_photo())));
  CHECK(mostly_red(screen.full_photo().pixels()[0]));  // 4:3 in 4:3: nothing cut, no bars
  s.tap(Key::ESCAPE);
  CHECK_FALSE(screen.full_screen());
}

TEST_CASE("an empty gallery shows black, and a damaged photo too") {
  Screens s;
  s.tap(Key::FOUR);
  const GalleryScreen empty(s.app, assets());
  const auto& pixels = empty.photo().pixels();
  CHECK(std::all_of(pixels.begin(), pixels.end(), [](std::uint16_t p) { return p == 0; }));
  s.tap(Key::FOUR);

  std::ofstream(s.photos / "KC_20261121_120000.jpg") << "not a jpeg";
  s.tap(Key::FOUR);
  const GalleryScreen damaged(s.app, assets());
  CHECK(middle(damaged.photo()) == 0);
  CHECK(text(s.app.gallery().position_subject()) == "1/1");
}

TEST_CASE("the screen manager shows the page the app is on") {
  Screens s;
  app::ScreenManager screens(s.app, assets());
  CHECK(screens.page() == viewmodel::Page::CAMERA);
  CHECK(dynamic_cast<CameraScreen*>(&screens.screen()) != nullptr);
  CHECK(lv_screen_active() == screens.screen().root());

  s.tap(Key::FOUR);
  CHECK(screens.page() == viewmodel::Page::CAMERA);  // switched later, outside the key handler
  advance(1);
  CHECK(screens.page() == viewmodel::Page::GALLERY);
  CHECK(dynamic_cast<GalleryScreen*>(&screens.screen()) != nullptr);
  CHECK(lv_screen_active() == screens.screen().root());

  s.tap(Key::FOUR);
  advance(1);
  CHECK(dynamic_cast<CameraScreen*>(&screens.screen()) != nullptr);
}

TEST_CASE("pages switched quickly end on the last one, once") {
  Screens s;
  app::ScreenManager screens(s.app, assets());
  const lv_obj_t* first = screens.screen().root();
  s.tap(Key::FOUR);
  s.tap(Key::FOUR);  // back to the camera before the switch happened
  advance(1);
  CHECK(screens.page() == viewmodel::Page::CAMERA);
  CHECK(screens.screen().root() == first);  // the camera screen was kept
}

TEST_CASE("a screen manager gone before its switch leaves nothing behind") {
  Screens s;
  {
    const app::ScreenManager screens(s.app, assets());
    s.tap(Key::FOUR);
  }
  advance(1);  // the cancelled switch must not run
}
