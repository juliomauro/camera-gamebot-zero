// SPDX-License-Identifier: MIT
//
// The bar at the bottom: one icon above each of the keys 4 to 8, for the page on screen.

#pragma once

#include <array>

#include "lvgl.h"
#include "viewmodel/app_viewmodel.h"

namespace platform {
class Assets;
}

namespace view {

// What the keys 4 to 8 do on `page`, as icons; "" for a key that does nothing there.
const std::array<const char*, 5>& key_icons(viewmodel::Page page);

class KeyBar {
 public:
  KeyBar(lv_obj_t* parent, viewmodel::AppViewModel& app, platform::Assets& assets);
  KeyBar(const KeyBar&)            = delete;
  KeyBar& operator=(const KeyBar&) = delete;

  const char* icon(std::size_t key) const;  // key 0 is the key 4

 private:
  lv_obj_t* bar_;
  std::array<lv_obj_t*, 5> icons_{};
};

}  // namespace view
