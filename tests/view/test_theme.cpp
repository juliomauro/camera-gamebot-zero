// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include "reactive/subjects.h"
#include "support/lvgl_test.h"
#include "view/object.h"
#include "view/theme.h"

using view::bind_theme;
using view::Role;
namespace color = view::color;

namespace {

std::uint32_t background(const lv_obj_t* obj) {
  return hex(lv_obj_get_style_bg_color(obj, LV_PART_MAIN));
}
std::uint32_t text_colour(const lv_obj_t* obj) {
  return hex(lv_obj_get_style_text_color(obj, LV_PART_MAIN));
}

}  // namespace

TEST_CASE("each role takes its colours, and follows dark mode") {
  ensure_lvgl();
  reactive::IntSubject dark(0);
  const view::Object screen(view::make_box(lv_screen_active(), 10, 10));
  lv_obj_t* surface = view::make_box(screen.get(), 5, 5);
  lv_obj_t* bar     = view::make_box(screen.get(), 5, 5);
  lv_obj_t* label   = lv_label_create(screen.get());
  lv_obj_t* mark    = view::make_box(screen.get(), 2, 2);
  bind_theme(screen.get(), dark.native(), Role::SCREEN);
  bind_theme(surface, dark.native(), Role::SURFACE);
  bind_theme(bar, dark.native(), Role::BAR);
  bind_theme(label, dark.native(), Role::TEXT);
  bind_theme(mark, dark.native(), Role::MARK);

  for (const bool is_dark : {false, true, false}) {
    dark.set(is_dark ? 1 : 0);
    const color::Scheme& scheme = color::scheme(is_dark);
    CAPTURE(is_dark);
    CHECK(background(screen.get()) == scheme.background);
    CHECK(background(surface) == scheme.surface);
    CHECK(background(bar) == scheme.bar);
    CHECK(background(mark) == scheme.text);
    for (lv_obj_t* obj : {screen.get(), surface, bar, label, mark}) {
      CHECK(text_colour(obj) == scheme.text);
    }
  }
  CHECK(lv_obj_get_style_border_width(bar, LV_PART_MAIN) == 1);
  CHECK(lv_obj_get_style_border_width(surface, LV_PART_MAIN) == 0);
  CHECK(lv_obj_get_style_bg_opa(label, LV_PART_MAIN) == LV_OPA_TRANSP);  // text only
}

TEST_CASE("rgb turns 0xRRGGBB into an LVGL colour") {
  CHECK(hex(view::rgb(0x123456)) == 0x123456U);
}

TEST_CASE("a box has no style and does not scroll") {
  ensure_lvgl();
  const view::Object box(view::make_box(lv_screen_active(), 30, 20));
  lv_obj_update_layout(box.get());
  CHECK(lv_obj_get_width(box.get()) == 30);
  CHECK(lv_obj_get_height(box.get()) == 20);
  CHECK_FALSE(lv_obj_has_flag(box.get(), LV_OBJ_FLAG_SCROLLABLE));
  CHECK(lv_obj_get_style_bg_opa(box.get(), LV_PART_MAIN) == LV_OPA_TRANSP);
}

TEST_CASE("an Object deletes its LVGL object, unless the parent already did") {
  ensure_lvgl();
  lv_obj_t* raw = nullptr;
  {
    const view::Object box(view::make_box(lv_screen_active(), 1, 1));
    raw = box.get();
    CHECK(lv_obj_is_valid(raw));
  }
  CHECK_FALSE(lv_obj_is_valid(raw));

  lv_obj_t* parent = view::make_box(lv_screen_active(), 1, 1);
  {
    const view::Object child(view::make_box(parent, 1, 1));
    lv_obj_delete(parent);  // takes the child with it; the Object must not delete it again
  }
}

TEST_CASE("LVGL's theme uses aka and ao") {
  ensure_lvgl();
  view::apply_lvgl_theme(lv_display_get_default(), false, LV_FONT_DEFAULT);
  CHECK(lv_display_get_theme(lv_display_get_default()) != nullptr);
}
