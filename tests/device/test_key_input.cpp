// SPDX-License-Identifier: MIT
//
// On the CardputerZero: the built-in keyboard is found and can be read.

#include <doctest/doctest.h>

#include "platform/key_input.h"
#include "support/lvgl_test.h"

TEST_CASE("the CardputerZero's keyboard is found") {
  ensure_lvgl();
  int events = 0;
  const platform::KeyInput input([&events](std::uint32_t, bool) { ++events; });
  CHECK(input.keyboards() >= 1);
  advance(20);  // reading with no key pressed returns nothing and does not block
  CHECK(events == 0);
}
