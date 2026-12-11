// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>
#include <png.h>
#include <unistd.h>

#include <ctime>
#include <fstream>
#include <string>
#include <variant>

#include "platform/screenshot.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"

namespace fs = std::filesystem;
using platform::save_screenshot;

namespace {

std::tm fixed_time() {
  std::tm when{};
  when.tm_year = 2026 - 1900;
  when.tm_mon  = 10;
  when.tm_mday = 29;
  when.tm_hour = 9;
  when.tm_min  = 5;
  when.tm_sec  = 7;
  return when;
}

// A red screen of the display's size.
lv_obj_t* red_screen() {
  lv_obj_t* screen = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(screen, lv_color_hex(0xFF0000), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  return screen;
}

}  // namespace

TEST_CASE("a screenshot is a PNG of the screen, named from the time, never overwritten") {
  ensure_lvgl();
  const TempDir dir;
  lv_obj_t* screen = red_screen();

  const auto first = save_screenshot(screen, dir / "new", fixed_time());
  REQUIRE(std::holds_alternative<fs::path>(first));
  CHECK(std::get<fs::path>(first) == dir / "new" / "kcam_20261129_090507.png");

  png_image image{};
  image.version = PNG_IMAGE_VERSION;
  REQUIRE(png_image_begin_read_from_file(&image, std::get<fs::path>(first).c_str()) != 0);
  image.format = PNG_FORMAT_RGBA;
  std::vector<std::uint8_t> pixels(PNG_IMAGE_SIZE(image));
  REQUIRE(png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr) != 0);
  CHECK(image.width == 320);
  CHECK(image.height == 170);
  CHECK(pixels[0] == 0xFF);  // red, in R G B A order
  CHECK(pixels[1] == 0x00);
  CHECK(pixels[2] == 0x00);
  CHECK(pixels[3] == 0xFF);

  const auto second = save_screenshot(screen, dir / "new", fixed_time());
  REQUIRE(std::holds_alternative<fs::path>(second));
  CHECK(std::get<fs::path>(second).filename() == "kcam_20261129_090507_2.png");
  lv_obj_delete(screen);
}

TEST_CASE("a folder that cannot be made gives an error and no file") {
  ensure_lvgl();
  const TempDir dir;
  std::ofstream(dir / "file") << "x";
  lv_obj_t* screen  = red_screen();
  const auto result = save_screenshot(screen, dir / "file" / "shots", fixed_time());
  REQUIRE(std::holds_alternative<std::string>(result));
  CHECK(std::get<std::string>(result).find("cannot create") == 0);
  lv_obj_delete(screen);
}

TEST_CASE("a PNG that cannot be written gives an error") {
  ensure_lvgl();
  lv_obj_t* screen        = red_screen();
  lv_draw_buf_t* snapshot = lv_snapshot_take(screen, LV_COLOR_FORMAT_ARGB8888);
  REQUIRE(snapshot != nullptr);
  CHECK(platform::write_png("/nonexistent-folder/x.png", *snapshot) ==
        std::string("cannot create /nonexistent-folder/x.png"));
  const TempDir dir;
  fs::create_symlink("/dev/full", dir / "full.png");  // a disk that is always full
  CHECK(platform::write_png(dir / "full.png", *snapshot) ==
        "cannot write " + (dir / "full.png").string());
  CHECK(fs::is_symlink(dir / "full.png"));  // not removed, as /dev/full itself must not be
  lv_draw_buf_destroy(snapshot);
  lv_obj_delete(screen);
}

TEST_CASE("a screenshot into a folder that cannot be written to gives an error") {
  if (geteuid() == 0) {
    MESSAGE("skipped: root writes to read-only folders");
    return;
  }
  ensure_lvgl();
  const TempDir dir;
  const fs::path folder = dir.subfolder("read-only");
  fs::permissions(folder, fs::perms::owner_read | fs::perms::owner_exec);
  lv_obj_t* screen  = red_screen();
  const auto result = save_screenshot(screen, folder, fixed_time());
  fs::permissions(folder, fs::perms::owner_all);
  REQUIRE(std::holds_alternative<std::string>(result));
  CHECK(std::get<std::string>(result).find("cannot create") == 0);
  lv_obj_delete(screen);
}
