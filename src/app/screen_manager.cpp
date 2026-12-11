// SPDX-License-Identifier: MIT

#include "app/screen_manager.h"

#include "view/screens/camera_screen.h"
#include "view/screens/gallery_screen.h"

namespace app {

ScreenManager::ScreenManager(viewmodel::AppViewModel& app, platform::Assets& assets)
    : app_(app),
      assets_(assets),
      page_(app.page()),
      previous_(lv_screen_active()) {
  show_page_();
  // Later, not inside the notification: the old screen's widgets observe the page too.
  observer_ = lv_subject_add_observer(
      app.page_subject(),
      [](lv_observer_t* observer, lv_subject_t*) {
        lv_async_call(show_page_later, lv_observer_get_user_data(observer));
      },
      this);
}

ScreenManager::~ScreenManager() {
  lv_observer_remove(observer_);
  lv_async_call_cancel(show_page_later, this);
  if (lv_obj_is_valid(previous_)) {
    lv_screen_load(previous_);
  }
}

void ScreenManager::show_page_later(void* manager) {
  static_cast<ScreenManager*>(manager)->show_page_();
}

view::PageScreen& ScreenManager::screen() const { return *screen_; }

viewmodel::Page ScreenManager::page() const { return page_; }

void ScreenManager::show_page_() {
  if (screen_ && page_ == app_.page()) {
    return;
  }
  page_ = app_.page();
  std::unique_ptr<view::PageScreen> next;
  if (page_ == viewmodel::Page::GALLERY) {
    next = std::make_unique<view::GalleryScreen>(app_, assets_);
  } else {
    next = std::make_unique<view::CameraScreen>(app_, assets_);
  }
  lv_screen_load(next->root());
  screen_ = std::move(next);  // the old screen goes once the new one is shown
}

}  // namespace app
