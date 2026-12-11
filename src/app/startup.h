// SPDX-License-Identifier: MIT
//
// What the app reads when it starts: where its settings live, the dark mode setting, and
// the keys given to the screenshot aid.

#pragma once

#include <filesystem>
#include <optional>
#include <vector>

#include "viewmodel/keys.h"

namespace app {

// $HOME, or /tmp when HOME is unset or not an absolute path.
std::filesystem::path home_folder();

// Where photos and screenshots go: <home>/Pictures/GBCam and <home>/Pictures/Screenshots.
std::filesystem::path photos_folder();
std::filesystem::path screenshots_folder();

// $XDG_CONFIG_HOME/gbcam, else ~/.config/gbcam; "" without an absolute home, so
// settings are never read from or written to /tmp.
// The user's looks go in its "looks" folder, the remembered look in "last_look".
std::filesystem::path config_folder();

// The settings file: the user's gbcam.conf if there is one, else `system_file`.
std::filesystem::path settings_file(const std::filesystem::path& system_file);

// dark_mode in the [application] section of a settings file: yes/no, true/false or 1/0.
// Nothing for a missing file, setting or value.
std::optional<bool> read_dark_mode(const std::filesystem::path& file);

// The keys 4 to 8 in `text`, in order; other characters are left out ("4-7" is 4 then 7).
std::vector<viewmodel::Key> keys_from(const char* text);

}  // namespace app
