// SPDX-License-Identifier: MIT
//
// Turns raw key events into the app's keys: which key, and whether it was pressed, held
// (once, after HOLD_MS) or released.

#pragma once

#include <cstdint>
#include <functional>
#include <optional>

#include "viewmodel/keys.h"

namespace app {

std::optional<viewmodel::Key> key_for_code(std::uint32_t code);

class KeyRouter {
 public:
  static constexpr std::uint32_t HOLD_MS = 700;

  using Send = std::function<void(viewmodel::Key, viewmodel::KeyAction)>;

  explicit KeyRouter(Send send);  // usually AppViewModel::key

  void key(std::uint32_t code, bool pressed, std::uint32_t now_ms);
  void tick(std::uint32_t now_ms);  // call often: sends HOLD for a key down long enough

 private:
  Send send_;
  std::optional<viewmodel::Key> down_;  // the key down now; a second key takes its place
  std::uint32_t down_since_ = 0;
  bool held_                = false;
};

}  // namespace app
