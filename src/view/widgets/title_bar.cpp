// SPDX-License-Identifier: MIT

#include "view/widgets/title_bar.h"

#include <algorithm>
#include <array>
#include <ctime>
#include <string>

#include "platform/assets.h"
#include "view/icons.h"
#include "view/object.h"
#include "view/theme.h"

namespace view {
namespace {

constexpr std::uint32_t STATUS_EVERY_SECONDS = 5;

lv_obj_t* make_status_label(lv_obj_t* parent,
                            const lv_font_t* font,
                            int width,
                            lv_subject_t* dark_mode) {
  lv_obj_t* label = lv_label_create(parent);
  lv_obj_set_width(label, width);
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  bind_theme(label, dark_mode, Role::TEXT);
  return label;
}

void show(lv_obj_t* obj, bool visible) {
  if (visible) {
    lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  }
}

}  // namespace

const char* wifi_icon(std::int32_t strength_percent) {
  if (strength_percent < 0) return icon::WIFI_NONE;
  if (strength_percent < 35) return icon::WIFI_LOW;
  if (strength_percent < 70) return icon::WIFI_MEDIUM;
  return icon::WIFI_HIGH;
}

const char* battery_icon(std::int32_t percent, bool charging) {
  if (charging) return icon::BAT_CHARGING;
  if (percent >= 95) return icon::BAT_FULL;
  if (percent >= 70) return icon::BAT_HIGH;
  if (percent >= 35) return icon::BAT_MEDIUM;
  if (percent >= 10) return icon::BAT_LOW;
  return icon::BAT_EMPTY;
}

TitleBar::TitleBar(lv_obj_t* parent,
                   const char* title,
                   lv_subject_t* dark_mode,
                   platform::Assets& assets,
                   StatusReader read_status,
                   platform::Clock now)
    : read_status_(std::move(read_status)),
      now_(std::move(now)),
      bar_(make_box(parent, LV_PCT(100), TITLE_BAR_HEIGHT)) {
  lv_obj_align(bar_, LV_ALIGN_TOP_MID, 0, 0);
  bind_theme(bar_, dark_mode, Role::BAR);

  // The rainbow ribbon: five 1 px stripes along the bottom of the bar.
  for (std::size_t i = 0; i < color::RIBBON.size(); ++i) {
    lv_obj_t* stripe = make_box(bar_, LV_PCT(100), 1);
    lv_obj_align(stripe, LV_ALIGN_BOTTOM_MID, 0, static_cast<int>(i) - 4);
    lv_obj_set_style_bg_color(stripe, rgb(color::RIBBON[i]), 0);
    lv_obj_set_style_bg_opa(stripe, LV_OPA_COVER, 0);
  }

  lv_obj_t* name = lv_label_create(bar_);
  lv_label_set_text(name, title);
  lv_obj_set_style_text_font(name, assets.text_font(14), 0);
  lv_obj_align(name, LV_ALIGN_LEFT_MID, 8, 0);
  bind_theme(name, dark_mode, Role::TEXT);

  lv_obj_t* status = make_box(bar_, 160, LV_PCT(100));
  lv_obj_align(status, LV_ALIGN_RIGHT_MID, -5, 0);
  lv_obj_set_flex_flow(status, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(status, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(status, 3, 0);

  const lv_font_t* icons = assets.icon_font(16);
  const lv_font_t* text  = assets.text_font(14, platform::Weight::REGULAR);
  wifi_                  = make_status_label(status, icons, 18, dark_mode);
  ethernet_              = make_status_label(status, icons, 18, dark_mode);
  battery_icon_          = make_status_label(status, icons, 18, dark_mode);
  battery_percent_       = make_status_label(status, text, 40, dark_mode);
  time_                  = make_status_label(status, text, 42, dark_mode);
  lv_label_set_text(ethernet_, icon::ETHERNET);

  refresh();
  timer_ = lv_timer_create(
      [](lv_timer_t* timer) {
        auto* self = static_cast<TitleBar*>(lv_timer_get_user_data(timer));
        self->refresh_time_();
        if (++self->seconds_ % STATUS_EVERY_SECONDS == 0) {
          self->refresh_status_();
        }
      },
      1000,
      this);
}

TitleBar::~TitleBar() { lv_timer_delete(timer_); }

lv_obj_t* TitleBar::obj() const { return bar_; }

void TitleBar::refresh() {
  refresh_time_();
  refresh_status_();
}

void TitleBar::refresh_time_() {
  const std::tm local = now_();
  std::array<char, 6> text{};
  std::strftime(text.data(), text.size(), "%H:%M", &local);
  lv_label_set_text(time_, text.data());
}

void TitleBar::refresh_status_() {
  const platform::DeviceStatus status = read_status_();
  lv_label_set_text(wifi_, wifi_icon(status.wifi_strength_percent));
  show(wifi_, status.wifi_connected);
  show(ethernet_, status.ethernet_connected);
  lv_label_set_text(battery_icon_, battery_icon(status.battery_percent, status.battery_charging));
  show(battery_icon_, status.battery_present);
  show(battery_percent_, status.battery_present);
  const std::string percent = std::to_string(std::clamp(status.battery_percent, 0, 100)) + "%";
  lv_label_set_text(battery_percent_, percent.c_str());
}

}  // namespace view
