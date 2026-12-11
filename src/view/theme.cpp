// SPDX-License-Identifier: MIT

#include "view/theme.h"

#include <array>
#include <cstdint>

namespace view {
namespace {

void colour(lv_obj_t* obj, Role role, const color::Scheme& scheme) {
  lv_obj_set_style_text_color(obj, rgb(scheme.text), 0);
  if (role == Role::TEXT) {
    return;
  }
  if (role == Role::MARK) {
    lv_obj_set_style_bg_opa(obj, LV_OPA_70, 0);
    lv_obj_set_style_bg_color(obj, rgb(scheme.text), 0);
    return;
  }
  const std::uint32_t background = role == Role::SCREEN    ? scheme.background
                                   : role == Role::SURFACE ? scheme.surface
                                                           : scheme.bar;
  lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(obj, rgb(background), 0);
  lv_obj_set_style_border_width(obj, role == Role::BAR ? 1 : 0, 0);
  lv_obj_set_style_border_color(obj, rgb(scheme.border), 0);
}

// Observers carry a pointer to their role in this table, so nothing has to be allocated.
constexpr std::array<Role, 5> ROLES = {
    Role::SCREEN,
    Role::SURFACE,
    Role::BAR,
    Role::TEXT,
    Role::MARK,
};

void dark_mode_changed(lv_observer_t* observer, lv_subject_t* subject) {
  const Role role = *static_cast<const Role*>(lv_observer_get_user_data(observer));
  colour(lv_observer_get_target_obj(observer),
         role,
         color::scheme(lv_subject_get_int(subject) != 0));
}

}  // namespace

lv_color_t rgb(std::uint32_t hex) { return lv_color_hex(hex); }

void bind_theme(lv_obj_t* obj, lv_subject_t* dark_mode, Role role) {
  const Role* entry = &ROLES[static_cast<std::size_t>(role)];
  lv_subject_add_observer_obj(dark_mode, dark_mode_changed, obj, const_cast<Role*>(entry));
}

void apply_lvgl_theme(lv_display_t* display, bool dark, const lv_font_t* font) {
  const color::Scheme& scheme = color::scheme(dark);
  lv_display_set_theme(
      display,
      lv_theme_default_init(display, rgb(scheme.accent), rgb(scheme.info), dark, font));
}

}  // namespace view
