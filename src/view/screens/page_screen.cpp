// SPDX-License-Identifier: MIT

#include "view/screens/page_screen.h"

#include "view/theme.h"

namespace view {

PageScreen::PageScreen(viewmodel::AppViewModel& app, platform::Assets& assets)
    : PageScreen(app, assets, Chrome::BARS) {}

PageScreen::PageScreen(viewmodel::AppViewModel& app, platform::Assets& assets, Chrome chrome)
    : root_(make_box(nullptr, SCREEN_WIDTH, SCREEN_HEIGHT)) {
  bind_theme(root_.get(), app.dark_mode_subject(), Role::SCREEN);
  if (chrome == Chrome::NONE) {
    // Full-screen page: no bars; content fills the whole screen and draws its own overlays.
    content_ = make_box(root_.get(), SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_obj_set_pos(content_, 0, 0);
    return;
  }
  title_bar_ = std::make_unique<TitleBar>(root_.get(),
                                          viewmodel::AppViewModel::TITLE,
                                          app.dark_mode_subject(),
                                          assets);
  key_bar_   = std::make_unique<KeyBar>(root_.get(), app, assets);
  content_ = make_box(root_.get(), SCREEN_WIDTH, SCREEN_HEIGHT - TITLE_BAR_HEIGHT - KEY_BAR_HEIGHT);
  lv_obj_set_pos(content_, 0, TITLE_BAR_HEIGHT);
  bind_theme(content_, app.dark_mode_subject(), Role::SURFACE);
}

lv_obj_t* PageScreen::root() const { return root_.get(); }
lv_obj_t* PageScreen::content() const { return content_; }

}  // namespace view
