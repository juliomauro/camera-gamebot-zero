// SPDX-License-Identifier: MIT

#include "app/startup.h"

#include <array>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <string>
#include <system_error>

namespace app {
namespace {

using viewmodel::Key;
constexpr std::array<Key, 5> NAV_KEYS = {Key::FOUR, Key::FIVE, Key::SIX, Key::SEVEN, Key::EIGHT};

std::string trimmed_lowercase(const std::string& text) {
  std::string out;
  for (const char c : text) {
    if (std::isspace(static_cast<unsigned char>(c)) == 0) {
      out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
    }
  }
  return out;
}

}  // namespace

std::filesystem::path home_folder() {
  const char* home = std::getenv("HOME");
  return home != nullptr && home[0] == '/' ? home : "/tmp";
}

std::filesystem::path photos_folder() { return home_folder() / "Pictures" / "GBCam"; }

std::filesystem::path screenshots_folder() { return home_folder() / "Pictures" / "Screenshots"; }

std::filesystem::path config_folder() {
  if (const char* xdg = std::getenv("XDG_CONFIG_HOME"); xdg != nullptr && xdg[0] == '/') {
    return std::filesystem::path(xdg) / "gbcam";
  }
  if (const char* home = std::getenv("HOME"); home != nullptr && home[0] == '/') {
    return std::filesystem::path(home) / ".config" / "gbcam";
  }
  return {};
}

std::filesystem::path settings_file(const std::filesystem::path& system_file) {
  const std::filesystem::path folder = config_folder();
  std::error_code error;
  if (!folder.empty() && std::filesystem::is_regular_file(folder / "gbcam.conf", error)) {
    return folder / "gbcam.conf";
  }
  return system_file;
}

std::optional<bool> read_dark_mode(const std::filesystem::path& file) {
  std::ifstream input(file);
  std::string line;
  std::string section;
  while (std::getline(input, line)) {
    const std::string text = trimmed_lowercase(line);
    if (text.empty() || text[0] == '#' || text[0] == ';') {
      continue;
    }
    if (text.front() == '[' && text.back() == ']') {
      section = text.substr(1, text.size() - 2);
      continue;
    }
    if (section != "application" || text.rfind("dark_mode=", 0) != 0) {
      continue;
    }
    const std::string value = text.substr(std::string("dark_mode=").size());
    if (value == "yes" || value == "true" || value == "1") {
      return true;
    }
    if (value == "no" || value == "false" || value == "0") {
      return false;
    }
    return std::nullopt;
  }
  return std::nullopt;
}

std::vector<viewmodel::Key> keys_from(const char* text) {
  std::vector<viewmodel::Key> keys;
  for (const char* c = text; c != nullptr && *c != '\0'; ++c) {
    if (*c >= '4' && *c <= '8') {
      keys.push_back(NAV_KEYS[static_cast<std::size_t>(*c - '4')]);
    }
  }
  return keys;
}

}  // namespace app
