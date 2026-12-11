// SPDX-License-Identifier: MIT
//
// A short message above the key bar: the exit hint, or how a screenshot went. Shows the
// app's notice; DONE and ERROR notices hide themselves after a moment.

#pragma once

#include <cstdint>

#include "view/object.h"
#include "viewmodel/app_viewmodel.h"

namespace platform {
class Assets;
}

namespace view {

class NoticeBar {
 public:
  static constexpr std::uint32_t SHOWN_MS = 2600;

  NoticeBar(lv_obj_t* parent, viewmodel::AppViewModel& app, platform::Assets& assets);
  ~NoticeBar();
  NoticeBar(const NoticeBar&)            = delete;
  NoticeBar& operator=(const NoticeBar&) = delete;

  lv_obj_t* obj() const;
  bool visible() const;

 private:
  void show_(const char* text);
  void restyle_();

  viewmodel::AppViewModel& app_;
  Object box_;
  lv_obj_t* label_;
  lv_timer_t* hide_timer_;
};

}  // namespace view
