// SPDX-License-Identifier: MIT

#include "view/widgets/help_card.h"

#include "platform/assets.h"
#include "view/theme.h"

namespace view {

const std::array<HelpRow, 6> HELP_ROWS = {
    HelpRow{"4", "Gallery / camera"},
    HelpRow{"5 / 7", "Look or photo"},
    HelpRow{"6", "Shoot / full screen"},
    HelpRow{"8", "Surprise / delete"},
    HelpRow{"R", "Record video"},
    HelpRow{"HOLD ESC", "Exit"},
};

namespace {

constexpr const char* TITLE  = "Keys";
constexpr const char* FOOTER = "Fn+H / ESC  Close    Fn+J  Screenshot";

void help_changed(lv_observer_t* observer, lv_subject_t* subject) {
  lv_obj_t* backdrop = lv_observer_get_target_obj(observer);
  if (lv_subject_get_int(subject) != 0) {
    lv_obj_remove_flag(backdrop, LV_OBJ_FLAG_HIDDEN);
    lv_obj_move_foreground(backdrop);
  } else {
    lv_obj_add_flag(backdrop, LV_OBJ_FLAG_HIDDEN);
  }
}

lv_obj_t* make_label(lv_obj_t* parent, const char* text, const lv_font_t* font) {
  lv_obj_t* label = lv_label_create(parent);
  lv_label_set_text(label, text);
  lv_obj_set_style_text_font(label, font, 0);
  return label;
}

}  // namespace

HelpCard::HelpCard(lv_obj_t* parent, viewmodel::AppViewModel& app, platform::Assets& assets)
    : backdrop_(make_box(parent, LV_PCT(100), LV_PCT(100))) {
  lv_obj_t* backdrop = backdrop_.get();
  lv_obj_set_style_bg_color(backdrop, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(backdrop, LV_OPA_50, 0);

  card_ = make_box(backdrop, 292, 163);
  lv_obj_center(card_);
  lv_obj_set_style_radius(card_, 6, 0);
  lv_obj_set_style_bg_opa(card_, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(card_, 1, 0);
  lv_obj_align(make_label(card_, TITLE, assets.text_font(15)), LV_ALIGN_TOP_LEFT, 12, 9);

  const lv_font_t* key_font    = assets.text_font(11);
  const lv_font_t* action_font = assets.text_font(12, platform::Weight::REGULAR);
  for (std::size_t i = 0; i < HELP_ROWS.size(); ++i) {
    const int y = 35 + static_cast<int>(i) * 17;
    keys_[i]    = make_label(card_, HELP_ROWS[i].keys, key_font);
    lv_obj_set_pos(keys_[i], 12, y);
    lv_obj_set_pos(make_label(card_, HELP_ROWS[i].action, action_font), 104, y);
  }
  footer_ = make_label(card_, FOOTER, assets.text_font(10));
  lv_obj_align(footer_, LV_ALIGN_BOTTOM_LEFT, 12, -7);

  lv_subject_add_observer_obj(
      app.dark_mode_subject(),
      [](lv_observer_t* observer, lv_subject_t* subject) {
        static_cast<HelpCard*>(lv_observer_get_user_data(observer))
            ->restyle_(lv_subject_get_int(subject) != 0);
      },
      backdrop,
      this);
  lv_subject_add_observer_obj(app.help_subject(), help_changed, backdrop, nullptr);
}

lv_obj_t* HelpCard::obj() const { return backdrop_.get(); }

// The card's own colours: a key column in aka and a dim footer.
void HelpCard::restyle_(bool dark) {
  const color::Scheme& scheme = color::scheme(dark);
  lv_obj_set_style_bg_color(card_, rgb(scheme.surface), 0);
  lv_obj_set_style_border_color(card_, rgb(scheme.border), 0);
  lv_obj_set_style_text_color(card_, rgb(scheme.text), 0);
  lv_obj_set_style_text_color(footer_, rgb(scheme.text_dim), 0);
  for (lv_obj_t* key : keys_) {
    lv_obj_set_style_text_color(key, rgb(scheme.accent_text), 0);
  }
}

}  // namespace view
