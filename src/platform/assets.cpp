// SPDX-License-Identifier: MIT

#include "platform/assets.h"

#include <algorithm>
#include <system_error>

#include "logger/logger.h"

#if LV_USE_FREETYPE
#include "src/libs/freetype/lv_freetype.h"
#endif

#ifndef APP_NAME
#define APP_NAME "gbcam"
#endif
#ifndef APP_SOURCE_ASSETS_ROOT
#define APP_SOURCE_ASSETS_ROOT "assets"
#endif

namespace platform {
namespace {

// The CardputerZero's system font, with Chinese and Japanese.
constexpr const char* NOTO_REGULAR = "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc";
constexpr const char* NOTO_BOLD    = "/usr/share/fonts/opentype/noto/NotoSansCJK-Medium.ttc";
constexpr const char* ICON_FONT    = "fonts/Phosphor-Fill.ttf";

const lv_font_t* builtin_font(std::uint32_t size) {
  if (size <= 10) return &lv_font_montserrat_10;
  if (size <= 12) return &lv_font_montserrat_12;
  if (size <= 14) return &lv_font_montserrat_14;
  if (size <= 16) return &lv_font_montserrat_16;
  return &lv_font_montserrat_18;
}

}  // namespace

struct Assets::Font {
  std::filesystem::path file;
  std::uint32_t size;
  lv_font_t* font;
};

Assets::Assets(const std::vector<std::filesystem::path>& roots) {
  for (const auto& root : roots) {
    std::error_code error;
    if (!root.empty() && std::filesystem::is_directory(root, error) &&
        std::find(roots_.begin(), roots_.end(), root) == roots_.end()) {
      roots_.push_back(root);
    }
  }
}

Assets::~Assets() {
#if LV_USE_FREETYPE
  for (const auto& font : fonts_) {
    lv_freetype_font_delete(font->font);
  }
#endif
}

std::vector<std::filesystem::path> Assets::default_roots() {
  return {APP_SOURCE_ASSETS_ROOT, std::filesystem::path("/usr/share") / APP_NAME};
}

const std::vector<std::filesystem::path>& Assets::roots() const { return roots_; }

std::filesystem::path Assets::find(const std::filesystem::path& relative) const {
  for (const auto& root : roots_) {
    std::error_code error;
    if (std::filesystem::exists(root / relative, error)) {
      return root / relative;
    }
  }
  return {};
}

const lv_font_t* Assets::text_font(std::uint32_t size, Weight weight) {
#if USE_DESKTOP
  // The simulator uses LVGL's own font, so screenshots look the same on every PC.
  (void)weight;
  return builtin_font(size);
#else
  const lv_font_t* font = load_(weight == Weight::REGULAR ? NOTO_REGULAR : NOTO_BOLD, size);
  return font != nullptr ? font : builtin_font(size);
#endif
}

const lv_font_t* Assets::icon_font(std::uint32_t size) {
  const lv_font_t* font = load_(find(ICON_FONT), size);
  return font != nullptr ? font : builtin_font(size);
}

const lv_font_t* Assets::load_(const std::filesystem::path& file, std::uint32_t size) {
#if LV_USE_FREETYPE
  if (file.empty()) {
    logger::warn("font not found");
    return nullptr;
  }
  for (const auto& font : fonts_) {
    if (font->file == file && font->size == size) {
      return font->font;
    }
  }
  lv_font_t* font = lv_freetype_font_create(file.c_str(),
                                            LV_FREETYPE_FONT_RENDER_MODE_BITMAP,
                                            size,
                                            LV_FREETYPE_FONT_STYLE_NORMAL);
  if (font == nullptr) {
    logger::warn("cannot load font {}", file.string());
    return nullptr;
  }
  font->fallback = builtin_font(size);  // for characters the file lacks
  fonts_.push_back(std::make_unique<Font>(Font{file, size, font}));
  return font;
#else
  (void)file;
  (void)size;
  return nullptr;
#endif
}

}  // namespace platform
