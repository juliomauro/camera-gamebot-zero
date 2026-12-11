// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <ctime>

#include "platform/clock.h"

TEST_CASE("the local time is now") {
  const std::time_t before = std::time(nullptr);
  std::tm local            = platform::local_time_now();
  const std::time_t after  = std::time(nullptr);
  const std::time_t back   = std::mktime(&local);
  CHECK(back >= before - 1);
  CHECK(back <= after + 1);
}
