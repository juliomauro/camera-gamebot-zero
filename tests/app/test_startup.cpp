// SPDX-License-Identifier: MIT
//
// Where settings live, the dark mode setting, and the screenshot aid's keys.

#include <doctest/doctest.h>

#include <fstream>
#include <vector>

#include "app/startup.h"
#include "support/scoped_env.h"
#include "support/temp_dir.h"

namespace fs = std::filesystem;
using app::config_folder;
using app::keys_from;
using app::read_dark_mode;
using app::settings_file;
using viewmodel::Key;

namespace {

fs::path settings(const TempDir& dir, const char* text) {
  const fs::path file = dir / "keychain-camera.conf";
  std::ofstream(file) << text;
  return file;
}

}  // namespace

TEST_CASE("photos and screenshots go under Pictures in the home folder, else in /tmp") {
  {
    const ScopedEnv home("HOME", "/home/someone");
    CHECK(app::home_folder() == fs::path("/home/someone"));
    CHECK(app::photos_folder() == fs::path("/home/someone/Pictures/KeychainCamera"));
    CHECK(app::screenshots_folder() == fs::path("/home/someone/Pictures/Screenshots"));
  }
  for (const char* unusable : {static_cast<const char*>(nullptr), "", "relative/home"}) {
    const ScopedEnv home("HOME", unusable);
    CHECK(app::photos_folder() == fs::path("/tmp/Pictures/KeychainCamera"));
    CHECK(app::screenshots_folder() == fs::path("/tmp/Pictures/Screenshots"));
  }
}

TEST_CASE("settings live in XDG_CONFIG_HOME, else in ~/.config") {
  const ScopedEnv home("HOME", "/home/someone");
  {
    const ScopedEnv xdg("XDG_CONFIG_HOME", "/config");
    CHECK(config_folder() == fs::path("/config/keychain-camera"));
  }
  for (const char* unusable : {"", "relative"}) {
    const ScopedEnv xdg("XDG_CONFIG_HOME", unusable);
    CHECK(config_folder() == fs::path("/home/someone/.config/keychain-camera"));
  }
  const ScopedEnv no_xdg("XDG_CONFIG_HOME", nullptr);
  CHECK(config_folder() == fs::path("/home/someone/.config/keychain-camera"));
}

TEST_CASE("without an absolute home there is no settings folder") {
  const ScopedEnv xdg("XDG_CONFIG_HOME", nullptr);
  for (const char* unusable : {static_cast<const char*>(nullptr), "", "relative"}) {
    const ScopedEnv home("HOME", unusable);
    CHECK(config_folder().empty());
  }
}

TEST_CASE("the user's settings file wins over the system one") {
  const TempDir dir;
  const ScopedEnv xdg("XDG_CONFIG_HOME", dir.path().c_str());
  CHECK(settings_file("/etc/keychain-camera.conf") == fs::path("/etc/keychain-camera.conf"));

  fs::create_directories(dir / "keychain-camera");
  std::ofstream(dir / "keychain-camera" / "keychain-camera.conf") << "[application]\n";
  CHECK(settings_file("/etc/keychain-camera.conf") ==
        dir / "keychain-camera" / "keychain-camera.conf");
}

TEST_CASE("without a home the system settings file is used") {
  const ScopedEnv xdg("XDG_CONFIG_HOME", nullptr);
  const ScopedEnv home("HOME", nullptr);
  CHECK(settings_file("/etc/keychain-camera.conf") == fs::path("/etc/keychain-camera.conf"));
}

TEST_CASE("dark mode accepts yes/no, true/false and 1/0, in any case and spacing") {
  const TempDir dir;
  for (const char* on : {"yes", "true", "1", "YES", " True "}) {
    CAPTURE(on);
    CHECK(read_dark_mode(
              settings(dir, (std::string("[application]\ndark_mode = ") + on).c_str())) == true);
  }
  for (const char* off : {"no", "false", "0", "No"}) {
    CAPTURE(off);
    CHECK(read_dark_mode(settings(dir, (std::string("[application]\ndark_mode=") + off).c_str())) ==
          false);
  }
}

TEST_CASE("dark mode is read only from the application section, past comments") {
  const TempDir dir;
  CHECK(read_dark_mode(
            settings(dir, "# dark_mode=yes\n; note\n\n[Application]\ndark_mode=yes\n")) == true);
  CHECK_FALSE(read_dark_mode(settings(dir, "[other]\ndark_mode=yes\n")).has_value());
  CHECK_FALSE(read_dark_mode(settings(dir, "dark_mode=yes\n")).has_value());  // no section
  CHECK(read_dark_mode(settings(dir, "[other]\ndark_mode=yes\n[application]\ndark_mode=no\n")) ==
        false);
}

TEST_CASE("a missing file, setting or value gives no dark mode setting") {
  const TempDir dir;
  CHECK_FALSE(read_dark_mode(dir / "missing.conf").has_value());
  CHECK_FALSE(read_dark_mode(settings(dir, "[application]\ntheme=dark\n")).has_value());
  CHECK_FALSE(read_dark_mode(settings(dir, "[application]\ndark_mode=maybe\n")).has_value());
  CHECK_FALSE(read_dark_mode(settings(dir, "[application]\ndark_mode=\n")).has_value());
  CHECK_FALSE(read_dark_mode(settings(dir, "")).has_value());
}

TEST_CASE("the screenshot aid reads the keys 4 to 8 and skips the rest") {
  CHECK(keys_from("47") == std::vector<Key>{Key::FOUR, Key::SEVEN});
  CHECK(keys_from("4-5 6x8") == std::vector<Key>{Key::FOUR, Key::FIVE, Key::SIX, Key::EIGHT});
  CHECK(keys_from("0123 9").empty());
  CHECK(keys_from("").empty());
  CHECK(keys_from(nullptr).empty());
}
