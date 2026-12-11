// SPDX-License-Identifier: MIT

#pragma once

#include <ctime>
#include <functional>

namespace platform {

// The local date and time now.
std::tm local_time_now();

// Code that needs the time takes a Clock, so tests can give it a fixed one.
using Clock = std::function<std::tm()>;

}  // namespace platform
