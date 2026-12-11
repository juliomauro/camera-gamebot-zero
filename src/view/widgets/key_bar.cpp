// SPDX-License-Identifier: MIT

#include "view/widgets/key_bar.h"

#include "platform/assets.h"
#include "view/icons.h"
#include "view/object.h"
#include "view/theme.h"

namespace view {
namespace {

// Nudges that put each icon right above its key on the CardputerZero's keyboard.
constexpr std::array<int, 5> OFFSETS = {30, 17, 2, -15, -30};

constexpr std::array<const char*, 5> CAMERA_ICONS = {
    icon::IMAGES,
    icon::CARET_LEFT,
    icon::CAMERA,
    icon::CARET_RIGHT,
    icon::SPARKLE,
};
constexpr std::array<const char*, 5> GALLERY_ICONS = {
    icon::CAMERA,
    icon::CARET_LEFT,
    icon::FULL_SCREEN,
    icon::CARET_RIGHT,
    icon::TRASH,
};

void page_changed(lv_observer_t* observer, lv_subject_t* subject) {
  auto* icons      = static_cast<std::array<lv_obj_t*, 5>*>(lv_observer_get_user_data(observer));
  const auto& page = key_icons(static_cast<viewmodel::Page>(lv_subject_get_int(subject)));
  for (std::size_t i = 0; i < icons->size(); ++i) {
    lv_label_set_text((*icons)[i], page[i]);
  }
}

}  // namespace

const std::array<const char*, 5>& key_icons(viewmodel::Page page) {
  return page == viewmodel::Page::GALLERY ? GALLERY_ICONS : CAMERA_ICONS;
}

KeyBar::KeyBar(lv_obj_t* parent, viewmodel::AppViewModel& app, platform::Assets& assets)
    : bar_(make_box(parent, LV_PCT(100), KEY_BAR_HEIGHT)) {
  lv_obj_align(bar_, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_flex_flow(bar_, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bar_,
                        LV_FLEX_ALIGN_SPACE_BETWEEN,
                        LV_FLEX_ALIGN_CENTER,
                        LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_hor(bar_, 8, 0);
  bind_theme(bar_, app.dark_mode_subject(), Role::BAR);

  const lv_font_t* font = assets.icon_font(22);
  for (std::size_t i = 0; i < icons_.size(); ++i) {
    lv_obj_t* key = make_box(bar_, 32, 24);
    lv_obj_set_style_translate_x(key, OFFSETS[i], 0);
    icons_[i] = lv_label_create(key);
    lv_obj_set_style_text_font(icons_[i], font, 0);
    lv_obj_align(icons_[i], LV_ALIGN_CENTER, 0, -3);
    bind_theme(icons_[i], app.dark_mode_subject(), Role::TEXT);

    // A small dot under the icon, like the marks above the keys.
    lv_obj_t* dot = make_box(key, 2, 6);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_align(dot, LV_ALIGN_BOTTOM_MID, 0, 0);
    bind_theme(dot, app.dark_mode_subject(), Role::MARK);
  }
  lv_subject_add_observer_obj(app.page_subject(), page_changed, bar_, &icons_);
}

const char* KeyBar::icon(std::size_t key) const { return lv_label_get_text(icons_.at(key)); }

}  // namespace view
