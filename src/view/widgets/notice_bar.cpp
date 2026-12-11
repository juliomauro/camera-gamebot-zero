// SPDX-License-Identifier: MIT

#include "view/widgets/notice_bar.h"

#include "platform/assets.h"
#include "view/theme.h"

namespace view {
namespace {

using viewmodel::Notice;

constexpr int MAX_WIDTH = 292;

}  // namespace

NoticeBar::NoticeBar(lv_obj_t* parent, viewmodel::AppViewModel& app, platform::Assets& assets)
    : app_(app),
      box_(make_box(parent, LV_SIZE_CONTENT, LV_SIZE_CONTENT)),
      label_(lv_label_create(box_.get())) {
  lv_obj_t* box = box_.get();
  lv_obj_align(box, LV_ALIGN_BOTTOM_MID, 0, -38);
  lv_obj_set_style_max_width(box, MAX_WIDTH, 0);
  lv_obj_set_style_radius(box, 10, 0);
  lv_obj_set_style_bg_opa(box, LV_OPA_90, 0);
  lv_obj_set_style_border_width(box, 2, 0);
  lv_obj_set_style_pad_hor(box, 14, 0);
  lv_obj_set_style_pad_ver(box, 8, 0);
  lv_obj_set_style_text_font(label_, assets.text_font(12), 0);
  lv_obj_add_flag(box, LV_OBJ_FLAG_HIDDEN);

  hide_timer_ = lv_timer_create(
      [](lv_timer_t* timer) {
        auto* self = static_cast<NoticeBar*>(lv_timer_get_user_data(timer));
        lv_obj_add_flag(self->box_.get(), LV_OBJ_FLAG_HIDDEN);
        lv_timer_pause(timer);
      },
      SHOWN_MS,
      this);
  lv_timer_pause(hide_timer_);

  lv_subject_add_observer_obj(
      app.notice_subject(),
      [](lv_observer_t* observer, lv_subject_t* subject) {
        static_cast<NoticeBar*>(lv_observer_get_user_data(observer))
            ->show_(lv_subject_get_string(subject));
      },
      box,
      this);
  lv_subject_add_observer_obj(
      app.dark_mode_subject(),
      [](lv_observer_t* observer, lv_subject_t*) {
        static_cast<NoticeBar*>(lv_observer_get_user_data(observer))->restyle_();
      },
      box,
      this);
}

NoticeBar::~NoticeBar() { lv_timer_delete(hide_timer_); }

lv_obj_t* NoticeBar::obj() const { return box_.get(); }

bool NoticeBar::visible() const { return !lv_obj_has_flag(box_.get(), LV_OBJ_FLAG_HIDDEN); }

void NoticeBar::show_(const char* text) {
  lv_timer_pause(hide_timer_);
  if (text[0] == '\0') {
    lv_obj_add_flag(box_.get(), LV_OBJ_FLAG_HIDDEN);
    return;
  }
  lv_label_set_text(label_, text);
  restyle_();
  lv_obj_remove_flag(box_.get(), LV_OBJ_FLAG_HIDDEN);
  lv_obj_move_foreground(box_.get());
  if (static_cast<Notice>(lv_subject_get_int(app_.notice_kind_subject())) != Notice::HINT) {
    lv_timer_reset(hide_timer_);
    lv_timer_resume(hide_timer_);
  }
}

void NoticeBar::restyle_() {
  const color::Scheme& scheme = color::scheme(lv_subject_get_int(app_.dark_mode_subject()) != 0);
  const auto kind             = static_cast<Notice>(lv_subject_get_int(app_.notice_kind_subject()));
  const std::uint32_t edge    = kind == Notice::DONE    ? scheme.done
                                : kind == Notice::ERROR ? scheme.error
                                                        : scheme.warning;
  lv_obj_set_style_bg_color(box_.get(), rgb(scheme.surface), 0);
  lv_obj_set_style_border_color(box_.get(), rgb(edge), 0);
  lv_obj_set_style_text_color(label_, rgb(scheme.text), 0);
}

}  // namespace view
