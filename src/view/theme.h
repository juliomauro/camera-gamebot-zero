// SPDX-License-Identifier: MIT
//
// Screen geometry, and colours that follow the dark mode setting.

#pragma once

#include "lvgl.h"
#include "view/colors.h"

namespace view {

constexpr int SCREEN_WIDTH     = 320;
constexpr int SCREEN_HEIGHT    = 170;
constexpr int TITLE_BAR_HEIGHT = 30;
constexpr int KEY_BAR_HEIGHT   = 30;

lv_color_t rgb(std::uint32_t hex);  // 0xRRGGBB

// What an object is, which decides its colours.
// MARK is a small shape in the text colour, like the dots under the key icons.
enum class Role { SCREEN, SURFACE, BAR, TEXT, MARK };

// Colours `obj` for its role now, and again whenever `dark_mode` (0 or 1) changes.
void bind_theme(lv_obj_t* obj, lv_subject_t* dark_mode, Role role);

// LVGL's own theme, for anything not coloured by bind_theme.
void apply_lvgl_theme(lv_display_t* display, bool dark, const lv_font_t* font);

}  // namespace view
