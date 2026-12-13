// SPDX-License-Identifier: MIT

#include "app/key_router.h"

#include <utility>

#include "platform/key_input.h"

namespace app {

using viewmodel::Key;
using viewmodel::KeyAction;

std::optional<Key> key_for_code(std::uint32_t code) {
  switch (code) {
    case '4':
      return Key::FOUR;
    case '5':
      return Key::FIVE;
    case '6':
      return Key::SIX;
    case '7':
      return Key::SEVEN;
    case '8':
      return Key::EIGHT;
    case 'r':
      return Key::RECORD;
    case LV_KEY_ESC:
      return Key::ESCAPE;
    case platform::HELP_KEY:
      return Key::HELP;
    case platform::SCREENSHOT_KEY:
      return Key::SCREENSHOT;
    default:
      return std::nullopt;
  }
}

KeyRouter::KeyRouter(Send send)
    : send_(std::move(send)) {}

void KeyRouter::key(std::uint32_t code, bool pressed, std::uint32_t now_ms) {
  const std::optional<Key> key = key_for_code(code);
  if (!key) {
    return;
  }
  if (pressed) {
    down_       = key;
    down_since_ = now_ms;
    held_       = false;
    send_(*key, KeyAction::PRESS);
    return;
  }
  if (down_ == key) {
    down_.reset();
  }
  send_(*key, KeyAction::RELEASE);
}

void KeyRouter::tick(std::uint32_t now_ms) {
  if (down_ && !held_ && now_ms - down_since_ >= HOLD_MS) {
    held_ = true;
    send_(*down_, KeyAction::HOLD);
  }
}

}  // namespace app
