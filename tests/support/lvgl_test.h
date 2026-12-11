// SPDX-License-Identifier: MIT
//
// LVGL for tests: one headless 320x170 display, and a clock the test moves by hand.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "lvgl.h"

namespace lvgl_test {

inline std::uint32_t& clock_ms() {
  static std::uint32_t now = 0;
  return now;
}

}  // namespace lvgl_test

// Gives LVGL back the test clock, after code that sets its own (the desktop simulator).
inline void use_test_clock() {
  lv_tick_set_cb([] { return lvgl_test::clock_ms(); });
}

// LVGL with a display that draws into memory and a clock that only moves in advance().
inline void ensure_lvgl() {
  if (lv_is_initialized()) {
    return;
  }
  lv_init();
  use_test_clock();
  static std::vector<std::uint32_t> pixels(320U * 170U);
  lv_display_t* display = lv_display_create(320, 170);
  lv_display_set_color_format(display, LV_COLOR_FORMAT_XRGB8888);
  lv_display_set_buffers(display,
                         pixels.data(),
                         nullptr,
                         static_cast<std::uint32_t>(pixels.size() * sizeof(std::uint32_t)),
                         LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(display, [](lv_display_t* d, const lv_area_t*, std::uint8_t*) {
    lv_display_flush_ready(d);
  });
}

// A base for test fixtures whose members need LVGL: bases are built before members.
struct WithLvgl {
  WithLvgl() { ensure_lvgl(); }
};

// Moves LVGL's clock forward and runs whatever became due (timers, async calls, drawing).
inline void advance(std::uint32_t ms) {
  lvgl_test::clock_ms() += ms;
  lv_timer_handler();
}

inline std::string text(lv_subject_t* subject) { return lv_subject_get_string(subject); }
inline std::int32_t number(lv_subject_t* subject) { return lv_subject_get_int(subject); }
inline bool hidden(const lv_obj_t* obj) { return lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN); }
inline std::uint32_t hex(lv_color_t colour) { return lv_color_to_u32(colour) & 0xFFFFFFU; }
inline std::string label_text(const lv_obj_t* label) { return lv_label_get_text(label); }
