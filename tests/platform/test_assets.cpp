// SPDX-License-Identifier: MIT
//
// Finding the app's files in its asset folders, and fonts that are never missing.

#include <doctest/doctest.h>

#include <fstream>

#include "platform/assets.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "support/test_paths.h"

namespace fs = std::filesystem;
using platform::Assets;
using platform::Weight;

TEST_CASE("missing, empty and repeated folders are left out") {
  const TempDir dir;
  const Assets assets({"", dir / "missing", dir.path(), dir.path()});
  CHECK(assets.roots() == std::vector<fs::path>{dir.path()});
}

TEST_CASE("a file is found in the first folder that has it") {
  const TempDir dir;
  const fs::path first  = dir.subfolder("first");
  const fs::path second = dir.subfolder("second");
  fs::create_directories(second / "sounds");
  std::ofstream(second / "sounds" / "shutter.wav") << "b";
  std::ofstream(first / "both.txt") << "a";
  std::ofstream(second / "both.txt") << "b";

  const Assets assets({first, second});
  CHECK(assets.find("sounds/shutter.wav") == second / "sounds" / "shutter.wav");
  CHECK(assets.find("both.txt") == first / "both.txt");
  CHECK(assets.find("sounds") == second / "sounds");  // folders too, like "looks"
  CHECK(assets.find("missing.txt").empty());
}

TEST_CASE("the default folders start with the repository's assets") {
  const auto roots = Assets::default_roots();
  REQUIRE(roots.size() == 2);
  CHECK(roots[0] == fs::path(KCAM_SOURCE_DIR "/assets"));  // where this build came from
  CHECK(roots[1] == fs::path("/usr/share/keychain-camera"));
}

TEST_CASE("fonts are never null, even without any font file") {
  ensure_lvgl();
  const TempDir empty;
  Assets assets({empty.path()});
  for (const std::uint32_t size : {8U, 10U, 12U, 13U, 14U, 16U, 18U, 40U}) {
    CAPTURE(size);
    CHECK(assets.text_font(size) != nullptr);
    CHECK(assets.text_font(size, Weight::REGULAR) != nullptr);
    CHECK(assets.icon_font(size) != nullptr);
  }
  CHECK(assets.icon_font(22) == &lv_font_montserrat_18);  // the largest built-in stand-in
#if USE_DESKTOP
  CHECK(assets.text_font(10) == &lv_font_montserrat_10);  // the device has its system font
#endif
}

TEST_CASE("the icon font is loaded once per size from the assets") {
  ensure_lvgl();
  Assets assets({assets_dir()});
  const lv_font_t* icons = assets.icon_font(22);
  CHECK(icons != &lv_font_montserrat_18);  // the real Phosphor font
  CHECK(assets.icon_font(22) == icons);
  CHECK(assets.icon_font(16) != icons);
  CHECK(lv_font_get_line_height(icons) > 0);
}

TEST_CASE("a font file that is not a font gives the built-in stand-in") {
  ensure_lvgl();
  const TempDir dir;
  std::filesystem::create_directories(dir / "fonts");
  std::ofstream(dir / "fonts" / "Phosphor-Fill.ttf") << "not a font";
  Assets assets({dir.path()});
  CHECK(assets.icon_font(22) == &lv_font_montserrat_18);
}
