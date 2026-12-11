// SPDX-License-Identifier: MIT
//
// Keychain Camera's files (fonts, looks, sounds) and the fonts made from them.

#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <vector>

#include "lvgl.h"

namespace platform {

enum class Weight { REGULAR, BOLD };

class Assets {
 public:
  // Looks in each folder of `roots` in turn; folders that do not exist are left out.
  explicit Assets(const std::vector<std::filesystem::path>& roots);
  ~Assets();  // frees the fonts
  Assets(const Assets&)            = delete;
  Assets& operator=(const Assets&) = delete;

  // The folders used by the app: the build's assets folder, then the installed one.
  static std::vector<std::filesystem::path> default_roots();

  const std::vector<std::filesystem::path>& roots() const;
  std::filesystem::path find(const std::filesystem::path& relative) const;  // "" if missing

  // Never null: a built-in font stands in for a file that cannot be loaded.
  const lv_font_t* text_font(std::uint32_t size, Weight weight = Weight::BOLD);
  const lv_font_t* icon_font(std::uint32_t size);

 private:
  struct Font;
  const lv_font_t* load_(const std::filesystem::path& file, std::uint32_t size);

  std::vector<std::filesystem::path> roots_;
  std::vector<std::unique_ptr<Font>> fonts_;
};

}  // namespace platform
