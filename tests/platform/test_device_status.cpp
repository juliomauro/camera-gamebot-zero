// SPDX-License-Identifier: MIT
//
// Network and battery from a made-up /sys and /proc in a temporary folder.

#include <doctest/doctest.h>

#include <fstream>
#include <string>

#include "platform/device_status.h"
#include "support/temp_dir.h"

namespace fs = std::filesystem;
using platform::read_device_status;

namespace {

void write(const fs::path& file, const std::string& text) {
  fs::create_directories(file.parent_path());
  std::ofstream(file) << text;
}

void network_device(const TempDir& root,
                    const std::string& name,
                    int type,
                    bool carrier,
                    bool wireless) {
  const fs::path device = root / "sys/class/net" / name;
  write(device / "type", std::to_string(type) + "\n");
  write(device / "carrier", carrier ? "1\n" : "0\n");
  if (wireless) {
    fs::create_directories(device / "wireless");
  }
}

void battery(const TempDir& root, const std::string& capacity, const std::string& status) {
  const fs::path supply = root / "sys/class/power_supply/BAT0";
  write(supply / "type", "Battery\n");
  write(supply / "capacity", capacity);
  write(supply / "status", status);
}

void wireless_quality(const TempDir& root, const std::string& line) {
  write(root / "proc/net/wireless",
        "Inter-| sta-|   Quality        |   Discarded packets\n"
        " face | tus | link level noise |  nwid  crypt\n" +
            line + "\n");
}

}  // namespace

TEST_CASE("an empty system has no network and no battery") {
  const TempDir root;
  const auto status = read_device_status(root.path());
  CHECK_FALSE(status.wifi_connected);
  CHECK(status.wifi_strength_percent == -1);
  CHECK_FALSE(status.ethernet_connected);
  CHECK_FALSE(status.battery_present);
  CHECK(status.battery_percent == -1);
}

TEST_CASE("a connected Wi-Fi reports its strength out of 70") {
  const TempDir root;
  network_device(root, "wlan0", 1, true, true);
  wireless_quality(root, "wlan0: 0000   35.  -60.  -256        0      0");
  const auto status = read_device_status(root.path());
  CHECK(status.wifi_connected);
  CHECK(status.wifi_strength_percent == 50);
  CHECK_FALSE(status.ethernet_connected);  // Wi-Fi is not Ethernet even with type 1
}

TEST_CASE("Wi-Fi strength is clamped, and unknown without a line for the device") {
  const TempDir root;
  network_device(root, "wlan0", 1, true, true);
  wireless_quality(root, "wlan0: 0000   90.  -40.  -256        0      0");
  CHECK(read_device_status(root.path()).wifi_strength_percent == 100);
  wireless_quality(root, "wlan1: 0000   35.  -60.  -256        0      0");
  CHECK(read_device_status(root.path()).wifi_strength_percent == -1);
  wireless_quality(root, "wlan0: broken");
  CHECK(read_device_status(root.path()).wifi_strength_percent == -1);
}

TEST_CASE("a Wi-Fi without carrier is not connected") {
  const TempDir root;
  network_device(root, "wlan0", 1, false, true);
  CHECK_FALSE(read_device_status(root.path()).wifi_connected);
}

TEST_CASE("Ethernet is connected when a wired device has carrier; loopback is not Ethernet") {
  const TempDir root;
  network_device(root, "lo", 772, true, false);
  CHECK_FALSE(read_device_status(root.path()).ethernet_connected);
  network_device(root, "eth0", 1, false, false);
  CHECK_FALSE(read_device_status(root.path()).ethernet_connected);
  network_device(root, "usb0", 1, true, false);
  CHECK(read_device_status(root.path()).ethernet_connected);
}

TEST_CASE("the battery reports its charge and whether it is charging") {
  const TempDir root;
  write(root / "sys/class/power_supply/AC/type", "Mains\n");
  battery(root, "76\n", "Discharging\n");
  auto status = read_device_status(root.path());
  CHECK(status.battery_present);
  CHECK(status.battery_percent == 76);
  CHECK_FALSE(status.battery_charging);

  battery(root, "80\n", "Charging\n");
  status = read_device_status(root.path());
  CHECK(status.battery_charging);
  CHECK(status.battery_percent == 80);
}

TEST_CASE("a battery without a readable charge is not shown") {
  const TempDir root;
  battery(root, "unknown\n", "Full\n");
  const auto status = read_device_status(root.path());
  CHECK_FALSE(status.battery_present);
  CHECK(status.battery_percent == -1);
}
