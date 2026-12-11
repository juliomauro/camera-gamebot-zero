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
#include <vector>

#include "app/screen_manager.h"
#include "camera/latest_frame.h"
#include "looks/look_library.h"
#include "photo/photo.h"
#include "platform/assets.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "support/test_paths.h"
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

constexpr std::uint16_t DMG_DARK = kcam::photo::pack_rgb565(0x0F, 0x38, 0x0F);

platform::Assets& assets() {
  static platform::Assets shared({assets_dir()});
  return shared;
}

// The Game Boy palettes the real app uses (index 0 is the default DMG).
std::vector<kcam::looks::Look> gb_palettes() {
  return {
      {"bgb", "Green", {}},
      {"pocket", "Pocket", {}},
      {"gray", "Gray", {}},
      {"amber", "Amber", {}},
      {"ice", "Ice", {}},
      {"color", "Color", {}},
  };
}

// The app with the Game Boy palettes and a folder for photos.
struct Screens : WithLvgl {
  Screens() {
    app.camera().set_looks(gb_palettes());
    app.set_photos_folder(photos.path());
  }
  void tap(Key key) {
    app.key(key, KeyAction::PRESS);
    app.key(key, KeyAction::RELEASE);
  }
  // A flat 1640x1232 photo of `rgb`, like a saved one, named so it sorts as photo `n`.
  void add_photo(int n, std::uint8_t r, std::uint8_t g, std::uint8_t b) const {
    kcam::photo::Image image{1640, 1232, {}};
    image.rgb.reserve(1640U * 1232U * 3U);
    for (int i = 0; i < 1640 * 1232; ++i) {
      image.rgb.insert(image.rgb.end(), {r, g, b});
    }
    const fs::path path = photos / ("GB_2026112" + std::to_string(n) + "_120000.jpg");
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

TEST_CASE("the camera screen fills the whole screen with no chrome") {
  Screens s;
  const CameraScreen screen(s.app, assets());
  lv_obj_update_layout(screen.root());
  CHECK(lv_obj_get_width(screen.root()) == view::SCREEN_WIDTH);
  CHECK(lv_obj_get_height(screen.root()) == view::SCREEN_HEIGHT);
  CHECK(lv_obj_get_y(screen.content()) == 0);
  CHECK(lv_obj_get_height(screen.content()) == view::SCREEN_HEIGHT);
}

TEST_CASE("the camera screen has no frame until the camera delivers one") {
  Screens s;
  CameraScreen screen(s.app, assets());
  CHECK_FALSE(screen.has_frame());
  screen.tick();  // no viewfinder set: still nothing
  CHECK_FALSE(screen.has_frame());
}

TEST_CASE("camera frames fill the Game Boy preview, and a palette change re-renders it") {
  Screens s;
  kcam::camera::LatestFrame frames;
  s.app.camera().set_viewfinder(&frames);
  CameraScreen screen(s.app, assets());
  const auto blank = screen.preview().pixels();

  kcam::camera::Frame red{{144, 108}, {}};
  for (int i = 0; i < 144 * 108; ++i) {
    red.bytes.insert(red.bytes.end(), {0x00, 0xF8});  // RGB565 red, little-endian
  }
  frames.put(red);
  advance(CameraScreen::TICK_MS);  // the screen's own timer takes the frame
  CHECK(screen.has_frame());
  CHECK(screen.preview().pixels() != blank);  // the viewfinder is no longer empty

  const auto dmg = screen.preview().pixels();
  s.tap(Key::SEVEN);  // the Green palette dithers the same red into other tones
  frames.put(red);
  advance(CameraScreen::TICK_MS);
  CHECK(screen.preview().pixels() != dmg);
  s.app.camera().set_viewfinder(nullptr);
}

TEST_CASE("the camera screen finishes a photo while it runs") {
  Screens s;
  CameraScreen screen(s.app, assets());
  s.app.camera().set_photo_handler([](const std::string&, bool) {
    std::promise<std::optional<std::string>> done;
    done.set_value(std::nullopt);
    return done.get_future();
  });
  s.tap(Key::SIX);
  CHECK(text(s.app.camera().status_subject()) == "…");
  advance(CameraScreen::TICK_MS);
  CHECK(text(s.app.camera().status_subject()) == "Saved");
}

TEST_CASE("the gallery shows the newest photo centred on the screen") {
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
  CHECK(screen.full_photo().width() == 165);
  CHECK(screen.full_photo().height() == 170);
  CHECK(mostly_red(middle(screen.full_photo())));
  CHECK(mostly_red(screen.full_photo().pixels()[0]));  // the whole photo is red
  s.tap(Key::ESCAPE);
  CHECK_FALSE(screen.full_screen());
}

TEST_CASE("an empty gallery shows the DMG background, and a damaged photo too") {
  Screens s;
  s.tap(Key::FOUR);
  const GalleryScreen empty(s.app, assets());
  const auto& pixels = empty.photo().pixels();
  CHECK(std::all_of(pixels.begin(), pixels.end(), [](std::uint16_t p) { return p == DMG_DARK; }));
  s.tap(Key::FOUR);

  std::ofstream(s.photos / "GB_20261121_120000.jpg") << "not a jpeg";
  s.tap(Key::FOUR);
  const GalleryScreen damaged(s.app, assets());
  CHECK(middle(damaged.photo()) == DMG_DARK);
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
