// SPDX-License-Identifier: MIT
//
// From raw key codes to the app's keys, with a hold after 700 ms of a fake clock.

#include <doctest/doctest.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "app/key_router.h"
#include "platform/key_input.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "viewmodel/app_viewmodel.h"

using app::key_for_code;
using app::KeyRouter;
using viewmodel::AppViewModel;
using viewmodel::Key;
using viewmodel::KeyAction;
using viewmodel::Page;

namespace {

// The router wired to the app, recording every event it sends.
struct Router : WithLvgl {
  bool quitting() { return number(app.quit_subject()) != 0; }
  std::string notice() { return text(app.notice_subject()); }
  int holds() const {
    return static_cast<int>(std::count(actions.begin(), actions.end(), KeyAction::HOLD));
  }

  AppViewModel app{7};
  std::vector<KeyAction> actions;
  KeyRouter router{[this](Key key, KeyAction action) {
    actions.push_back(action);
    app.key(key, action);
  }};
};

}  // namespace

TEST_CASE("the keys 4 to 8, ESC, Fn+H and Fn+J are the app's keys") {
  CHECK(key_for_code('4') == Key::FOUR);
  CHECK(key_for_code('5') == Key::FIVE);
  CHECK(key_for_code('6') == Key::SIX);
  CHECK(key_for_code('7') == Key::SEVEN);
  CHECK(key_for_code('8') == Key::EIGHT);
  CHECK(key_for_code('r') == Key::RECORD);
  CHECK(key_for_code(LV_KEY_ESC) == Key::ESCAPE);
  CHECK(key_for_code(platform::HELP_KEY) == Key::HELP);
  CHECK(key_for_code(platform::SCREENSHOT_KEY) == Key::SCREENSHOT);
}

TEST_CASE("other keys are not the app's") {
  for (const std::uint32_t code : {
           std::uint32_t{'3'},
           std::uint32_t{'9'},
           std::uint32_t{'a'},
           std::uint32_t{LV_KEY_ENTER},
           std::uint32_t{0},
       }) {
    CAPTURE(code);
    CHECK_FALSE(key_for_code(code).has_value());
  }
}

TEST_CASE("a press and a release reach the app; unknown keys are ignored") {
  Router r;
  r.router.key('4', true, 0);
  r.router.key('4', false, 50);
  CHECK(r.app.page() == Page::GALLERY);
  r.router.key('x', true, 60);
  r.router.key('x', false, 70);
  CHECK(r.app.page() == Page::GALLERY);
}

TEST_CASE("a key held for 700 ms is held once, not before") {
  Router r;
  r.router.key(LV_KEY_ESC, true, 1000);
  r.router.tick(1699);
  CHECK_FALSE(r.quitting());
  r.router.tick(1700);
  CHECK(r.quitting());
}

TEST_CASE("a released key is not held, and the hold is only sent once") {
  Router r;
  r.router.key(LV_KEY_ESC, true, 0);
  r.router.key(LV_KEY_ESC, false, 100);
  r.router.tick(5000);
  CHECK_FALSE(r.quitting());
  CHECK(r.notice().empty());

  r.router.key(platform::SCREENSHOT_KEY, true, 0);
  r.router.tick(800);
  r.router.tick(1600);
  r.router.tick(2400);
  CHECK(r.holds() == 1);
}

TEST_CASE("a second key takes over the hold from the first") {
  Router r;
  r.router.key(LV_KEY_ESC, true, 0);
  r.router.key('7', true, 600);  // ESC is still down, but 7 is the newest key
  r.router.tick(800);
  CHECK_FALSE(r.quitting());
  r.router.tick(1300);  // 700 ms after 7: 7 is held, which does nothing more
  CHECK_FALSE(r.quitting());
}

TEST_CASE("releasing an older key does not cancel the newer key's hold") {
  Router r;
  r.router.key('7', true, 0);
  r.router.key(LV_KEY_ESC, true, 100);
  r.router.key('7', false, 200);
  r.router.tick(800);
  CHECK(r.quitting());
}

TEST_CASE("the clock may wrap around without a false hold") {
  Router r;
  r.router.key(LV_KEY_ESC, true, 0xFFFFFF00U);
  r.router.tick(0xFFFFFFF0U);
  CHECK_FALSE(r.quitting());
  r.router.tick(0x00000200U);  // 0x300 ms later, past the wrap
  CHECK(r.quitting());
}
