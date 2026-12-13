// SPDX-License-Identifier: MIT
//
// The widgets on a headless display, driven by the app's view model.

#include <doctest/doctest.h>

#include <ctime>
#include <filesystem>
#include <string>

#include "platform/assets.h"
#include "support/lvgl_test.h"
#include "support/test_paths.h"
#include "view/colors.h"
#include "view/icons.h"
#include "view/object.h"
#include "view/widgets/help_card.h"
#include "view/widgets/key_bar.h"
#include "view/widgets/notice_bar.h"
#include "view/widgets/rgb565_image.h"
#include "view/widgets/title_bar.h"
#include "viewmodel/app_viewmodel.h"

using viewmodel::AppViewModel;
using viewmodel::Key;
using viewmodel::KeyAction;
using viewmodel::Page;

namespace {

platform::Assets& assets() {
  static platform::Assets shared({assets_dir()});
  return shared;
}

struct Widgets : WithLvgl {
  void tap(Key key) {
    app.key(key, KeyAction::PRESS);
    app.key(key, KeyAction::RELEASE);
  }
  AppViewModel app{7};
  view::Object parent{view::make_box(lv_screen_active(), 320, 170)};
};

// The text of the n-th label child of `obj`, in creation order.
std::string nth_label(lv_obj_t* obj, std::uint32_t n) {
  std::uint32_t seen = 0;
  for (std::uint32_t i = 0; i < lv_obj_get_child_count(obj); ++i) {
    lv_obj_t* child = lv_obj_get_child(obj, static_cast<std::int32_t>(i));
    if (lv_obj_check_type(child, &lv_label_class) && seen++ == n) {
      return lv_label_get_text(child);
    }
  }
  return {};
}

}  // namespace

TEST_CASE("an RGB565 image has a pixel per point and redraws on request") {
  ensure_lvgl();
  const view::Object parent(view::make_box(lv_screen_active(), 50, 50));
  view::Rgb565Image image(parent.get(), 12, 9);
  CHECK(image.width() == 12);
  CHECK(image.height() == 9);
  CHECK(image.pixels().size() == 108U);
  CHECK(lv_obj_check_type(image.obj(), &lv_image_class));
  image.pixels().assign(108, 0xF800);
  image.refresh();
  advance(1);
  lv_obj_update_layout(image.obj());
  CHECK(lv_obj_get_width(image.obj()) == 12);
}

TEST_CASE("Wi-Fi strength and battery charge pick their icons") {
  CHECK(view::wifi_icon(-1) == view::icon::WIFI_NONE);
  CHECK(view::wifi_icon(0) == view::icon::WIFI_LOW);
  CHECK(view::wifi_icon(34) == view::icon::WIFI_LOW);
  CHECK(view::wifi_icon(35) == view::icon::WIFI_MEDIUM);
  CHECK(view::wifi_icon(69) == view::icon::WIFI_MEDIUM);
  CHECK(view::wifi_icon(70) == view::icon::WIFI_HIGH);
  CHECK(view::battery_icon(5, true) == view::icon::BAT_CHARGING);
  CHECK(view::battery_icon(100, false) == view::icon::BAT_FULL);
  CHECK(view::battery_icon(95, false) == view::icon::BAT_FULL);
  CHECK(view::battery_icon(94, false) == view::icon::BAT_HIGH);
  CHECK(view::battery_icon(70, false) == view::icon::BAT_HIGH);
  CHECK(view::battery_icon(69, false) == view::icon::BAT_MEDIUM);
  CHECK(view::battery_icon(35, false) == view::icon::BAT_MEDIUM);
  CHECK(view::battery_icon(34, false) == view::icon::BAT_LOW);
  CHECK(view::battery_icon(10, false) == view::icon::BAT_LOW);
  CHECK(view::battery_icon(9, false) == view::icon::BAT_EMPTY);
}

TEST_CASE("the title bar shows the name, the time and only what the device has") {
  Widgets w;
  platform::DeviceStatus status;  // nothing connected, no battery
  int reads = 0;
  const view::TitleBar bar(
      w.parent.get(),
      "Keychain Camera",
      w.app.dark_mode_subject(),
      assets(),
      [&] {
        ++reads;
        return status;
      },
      [] {
        std::tm when{};
        when.tm_hour = 9;
        when.tm_min  = 5;
        return when;
      });
  CHECK(reads == 1);
  CHECK(nth_label(bar.obj(), 0) == "Keychain Camera");

  lv_obj_t* row     = lv_obj_get_child(bar.obj(), -1);  // wifi, ethernet, battery, %, time
  lv_obj_t* wifi    = lv_obj_get_child(row, 0);
  lv_obj_t* wired   = lv_obj_get_child(row, 1);
  lv_obj_t* battery = lv_obj_get_child(row, 2);
  lv_obj_t* percent = lv_obj_get_child(row, 3);
  CHECK(label_text(lv_obj_get_child(row, 4)) == "09:05");
  CHECK(hidden(wifi));
  CHECK(hidden(wired));
  CHECK(hidden(battery));
  CHECK(hidden(percent));

  status = {true, 80, true, true, false, 150};
  const_cast<view::TitleBar&>(bar).refresh();
  CHECK_FALSE(hidden(wifi));
  CHECK(label_text(wifi) == view::icon::WIFI_HIGH);
  CHECK_FALSE(hidden(wired));
  CHECK(label_text(battery) == view::icon::BAT_FULL);
  CHECK(label_text(percent) == "100%");  // clamped
}

TEST_CASE("the title bar reads the device every five seconds") {
  Widgets w;
  int reads = 0;
  const view::TitleBar bar(w.parent.get(), "x", w.app.dark_mode_subject(), assets(), [&] {
    ++reads;
    return platform::DeviceStatus{};
  });
  for (int second = 0; second < 10; ++second) {
    advance(1000);
  }
  CHECK(reads == 3);  // at start, then after 5 s and 10 s
}

TEST_CASE("the key bar shows the icons of the page on screen") {
  Widgets w;
  const view::KeyBar bar(w.parent.get(), w.app, assets());
  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(std::string(bar.icon(i)) == view::key_icons(Page::CAMERA)[i]);
  }
  w.tap(Key::FOUR);
  for (std::size_t i = 0; i < 5; ++i) {
    CHECK(std::string(bar.icon(i)) == view::key_icons(Page::GALLERY)[i]);
  }
}

TEST_CASE("each page has an icon for every key") {
  CHECK(view::key_icons(Page::CAMERA)[2] == view::icon::CAMERA);
  CHECK(view::key_icons(Page::GALLERY)[0] == view::icon::CAMERA);
  CHECK(view::key_icons(Page::GALLERY)[4] == view::icon::TRASH);
  for (const Page page : {Page::CAMERA, Page::GALLERY}) {
    for (const char* icon : view::key_icons(page)) {
      CHECK(std::string(icon).size() == 3);  // one Phosphor character in UTF-8
    }
  }
}

TEST_CASE("the help card shows while the app says so, with a row per key") {
  Widgets w;
  const view::HelpCard card(w.parent.get(), w.app, assets());
  CHECK(hidden(card.obj()));
  w.tap(Key::HELP);
  CHECK_FALSE(hidden(card.obj()));
  w.tap(Key::ESCAPE);
  CHECK(hidden(card.obj()));
  CHECK(view::HELP_ROWS.size() == 6);
  CHECK(std::string(view::HELP_ROWS[4].keys) == "R");
  CHECK(std::string(view::HELP_ROWS[4].action) == "Record video");
  CHECK(std::string(view::HELP_ROWS[5].keys) == "HOLD ESC");
}

TEST_CASE("the help card follows dark mode") {
  Widgets w;
  const view::HelpCard card(w.parent.get(), w.app, assets());
  lv_obj_t* inner = lv_obj_get_child(card.obj(), 0);
  CHECK(hex(lv_obj_get_style_bg_color(inner, LV_PART_MAIN)) == view::color::LIGHT.surface);
  w.app.set_dark_mode(true);
  CHECK(hex(lv_obj_get_style_bg_color(inner, LV_PART_MAIN)) == view::color::DARK.surface);
}

TEST_CASE("a hint stays while ESC is down") {
  Widgets w;
  const view::NoticeBar notice(w.parent.get(), w.app, assets());
  CHECK_FALSE(notice.visible());
  w.app.key(Key::ESCAPE, KeyAction::PRESS);
  CHECK(notice.visible());
  CHECK(nth_label(notice.obj(), 0) == "Hold ESC to exit");
  advance(view::NoticeBar::SHOWN_MS * 2);
  CHECK(notice.visible());
  w.app.key(Key::ESCAPE, KeyAction::RELEASE);
  CHECK_FALSE(notice.visible());
}

TEST_CASE("other notices go away by themselves, with an edge in their colour") {
  Widgets w;
  const view::NoticeBar notice(w.parent.get(), w.app, assets());
  w.tap(Key::SCREENSHOT);  // no handler: an error
  CHECK(notice.visible());
  CHECK(nth_label(notice.obj(), 0) == "No screenshot");
  CHECK(hex(lv_obj_get_style_border_color(notice.obj(), LV_PART_MAIN)) == view::color::LIGHT.error);
  advance(view::NoticeBar::SHOWN_MS - 100);
  CHECK(notice.visible());
  advance(200);
  CHECK_FALSE(notice.visible());

  w.app.set_dark_mode(true);
  w.app.set_screenshot_handler(
      []() -> AppViewModel::ScreenshotResult { return std::filesystem::path("x.png"); });
  w.tap(Key::SCREENSHOT);
  CHECK(hex(lv_obj_get_style_border_color(notice.obj(), LV_PART_MAIN)) == view::color::DARK.done);
}

TEST_CASE("a new notice restarts the time it stays") {
  Widgets w;
  const view::NoticeBar notice(w.parent.get(), w.app, assets());
  w.tap(Key::SCREENSHOT);
  advance(view::NoticeBar::SHOWN_MS - 100);
  w.tap(Key::SCREENSHOT);
  advance(view::NoticeBar::SHOWN_MS - 100);
  CHECK(notice.visible());
}
