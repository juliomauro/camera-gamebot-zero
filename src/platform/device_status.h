// SPDX-License-Identifier: MIT
//
// Network and battery, as Linux reports them under /sys and /proc.

#pragma once

#include <cstdint>
#include <filesystem>

namespace platform {

struct DeviceStatus {
  bool wifi_connected                = false;
  std::int32_t wifi_strength_percent = -1;  // -1: unknown
  bool ethernet_connected            = false;
  bool battery_present               = false;
  bool battery_charging              = false;
  std::int32_t battery_percent       = -1;
};

// `root` replaces "/" for tests: <root>/sys/class/net, <root>/sys/class/power_supply and
// <root>/proc/net/wireless.
DeviceStatus read_device_status(const std::filesystem::path& root = "/");

}  // namespace platform
