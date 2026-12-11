// SPDX-License-Identifier: MIT
//
// A full LVGL screen for one page: the title bar, the page's content, the key bar.

#pragma once

#include <memory>

#include "view/object.h"
#include "view/widgets/key_bar.h"
#include "view/widgets/title_bar.h"
#include "viewmodel/app_viewmodel.h"

namespace platform {
class Assets;
}

namespace view {

class PageScreen {
 public:
  PageScreen(viewmodel::AppViewModel& app, platform::Assets& assets);
  virtual ~PageScreen()                    = default;
  PageScreen(const PageScreen&)            = delete;
  PageScreen& operator=(const PageScreen&) = delete;

  lv_obj_t* root() const;     // the screen to load
  lv_obj_t* content() const;  // between the two bars (the whole screen when chromeless)

 protected:
  // Chromeless screens (the full-screen camera) skip the title and key bars and get a content
  // box that fills the whole screen; they draw their own overlays instead.
  enum class Chrome { BARS, NONE };
  PageScreen(viewmodel::AppViewModel& app, platform::Assets& assets, Chrome chrome);

 private:
  // Deleted first (declared last), so nothing below outlives the objects it watches.
  std::unique_ptr<TitleBar> title_bar_;
  std::unique_ptr<KeyBar> key_bar_;
  lv_obj_t* content_ = nullptr;
  Object root_;
};

}  // namespace view
