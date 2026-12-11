// SPDX-License-Identifier: MIT
//
// The bar at the top: the app's name over a rainbow ribbon, then Wi-Fi, Ethernet, battery
// and the time, refreshed every second (the device status every five).

#pragma once

#include <cstdint>
#include <functional>

#include "lvgl.h"
#include "platform/clock.h"
#include "platform/device_status.h"

namespace platform {
class Assets;
}

namespace view {

const char* wifi_icon(std::int32_t strength_percent);  // strength < 0: unknown
const char* battery_icon(std::int32_t percent, bool charging);

class TitleBar {
 public:
  using StatusReader = std::function<platform::DeviceStatus()>;

  TitleBar(
      lv_obj_t* parent,
      const char* title,
      lv_subject_t* dark_mode,
      platform::Assets& assets,
      StatusReader read_status = [] { return platform::read_device_status(); },
      platform::Clock now      = platform::local_time_now);
  ~TitleBar();
  TitleBar(const TitleBar&)            = delete;
  TitleBar& operator=(const TitleBar&) = delete;

  lv_obj_t* obj() const;
  void refresh();  // the time and the device status, now

 private:
  void refresh_time_();
  void refresh_status_();

  StatusReader read_status_;
  platform::Clock now_;
  lv_obj_t* bar_;
  lv_obj_t* wifi_;
  lv_obj_t* ethernet_;
  lv_obj_t* battery_icon_;
  lv_obj_t* battery_percent_;
  lv_obj_t* time_;
  lv_timer_t* timer_;
  std::uint32_t seconds_ = 0;
};

}  // namespace view
