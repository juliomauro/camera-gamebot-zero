// SPDX-License-Identifier: MIT

#include "platform/device_status.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>
#include <system_error>

namespace platform {
namespace {

namespace fs = std::filesystem;

std::string read_word(const fs::path& path) {
  std::ifstream file(path);
  std::string word;
  file >> word;
  return word;
}

std::int32_t read_number(const fs::path& path, std::int32_t fallback) {
  std::ifstream file(path);
  std::int32_t value = fallback;
  return file >> value ? value : fallback;
}

// /proc/net/wireless gives the link quality out of 70 after "<interface>: <status>".
std::int32_t wifi_strength(const fs::path& wireless, const std::string& interface) {
  std::ifstream file(wireless);
  std::string line;
  while (std::getline(file, line)) {
    const auto colon = line.find(':');
    std::istringstream name(line.substr(0, colon));
    std::string word;
    if (colon == std::string::npos || !(name >> word) || word != interface) {
      continue;
    }
    std::istringstream values(line.substr(colon + 1));
    std::string status;
    double quality = 0.0;
    if (values >> status >> quality) {
      return std::clamp(static_cast<std::int32_t>(quality * 100.0 / 70.0), 0, 100);
    }
  }
  return -1;
}

void read_network(const fs::path& root, DeviceStatus& status) {
  std::error_code error;
  for (fs::directory_iterator it(root / "sys/class/net", error), end; !error && it != end;
       it.increment(error)) {
    const fs::path& device = it->path();
    const bool connected   = read_number(device / "carrier", 0) == 1;
    if (fs::exists(device / "wireless", error)) {
      if (connected && !status.wifi_connected) {
        status.wifi_connected = true;
        status.wifi_strength_percent =
            wifi_strength(root / "proc/net/wireless", device.filename().string());
      }
    } else if (read_number(device / "type", 0) == 1) {  // ARPHRD_ETHER; the loopback is 772
      status.ethernet_connected = status.ethernet_connected || connected;
    }
  }
}

void read_battery(const fs::path& root, DeviceStatus& status) {
  std::error_code error;
  for (fs::directory_iterator it(root / "sys/class/power_supply", error), end; !error && it != end;
       it.increment(error)) {
    if (read_word(it->path() / "type") == "Battery") {
      status.battery_percent  = read_number(it->path() / "capacity", -1);
      status.battery_present  = status.battery_percent >= 0;
      status.battery_charging = read_word(it->path() / "status") == "Charging";
      return;
    }
  }
}

}  // namespace

DeviceStatus read_device_status(const fs::path& root) {
  DeviceStatus status;
  read_network(root, status);
  read_battery(root, status);
  return status;
}

}  // namespace platform
