// SPDX-License-Identifier: MIT
//
// The key help (Fn+H): a card over the whole screen, shown while the app says so.

#pragma once

#include <array>

#include "view/object.h"
#include "viewmodel/app_viewmodel.h"

namespace platform {
class Assets;
}

namespace view {

struct HelpRow {
  const char* keys;
  const char* action;
};

// What the card lists, top to bottom.
extern const std::array<HelpRow, 5> HELP_ROWS;

class HelpCard {
 public:
  HelpCard(lv_obj_t* parent, viewmodel::AppViewModel& app, platform::Assets& assets);
  HelpCard(const HelpCard&)            = delete;
  HelpCard& operator=(const HelpCard&) = delete;

  lv_obj_t* obj() const;

 private:
  void restyle_(bool dark);

  lv_obj_t* card_   = nullptr;
  lv_obj_t* footer_ = nullptr;
  std::array<lv_obj_t*, 5> keys_{};
  Object backdrop_;  // last, so it goes first, taking its observers of this card with it
};

}  // namespace view
