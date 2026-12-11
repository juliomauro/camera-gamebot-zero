// SPDX-License-Identifier: MIT
//
// Shows the screen for the app's page, and swaps it when the page changes.

#pragma once

#include <memory>

#include "view/screens/page_screen.h"
#include "viewmodel/app_viewmodel.h"

namespace platform {
class Assets;
}

namespace app {

class ScreenManager {
 public:
  ScreenManager(viewmodel::AppViewModel& app, platform::Assets& assets);  // shows the page now
  ~ScreenManager();  // puts back the screen that was there before
  ScreenManager(const ScreenManager&)            = delete;
  ScreenManager& operator=(const ScreenManager&) = delete;

  view::PageScreen& screen() const;
  viewmodel::Page page() const;  // the page on screen

 private:
  void show_page_();
  static void show_page_later(void* manager);  // for lv_async_call

  viewmodel::AppViewModel& app_;
  platform::Assets& assets_;
  viewmodel::Page page_;
  lv_obj_t* previous_;  // LVGL must always have a screen to draw
  std::unique_ptr<view::PageScreen> screen_;
  lv_observer_t* observer_;
};

}  // namespace app
