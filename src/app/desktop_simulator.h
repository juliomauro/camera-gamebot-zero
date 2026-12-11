// SPDX-License-Identifier: MIT
//
// The desktop simulator: the 320x170 screen in a picture of the CardputerZero, driven by the
// PC keyboard. 4 to 8 and Esc are the same keys; F1 is Fn+H (help) and F12 is Fn+J
// (screenshot).

#pragma once

#if USE_DESKTOP

#include <cstdint>
#include <optional>
#include <vector>

#include "lvgl.h"
#include "platform/key_input.h"

struct SDL_Renderer;
struct SDL_Texture;
struct SDL_Window;

namespace platform {
class Assets;
}

namespace app {

// The key code for a PC key (an SDL_Keycode), if the app uses it.
std::optional<std::uint32_t> code_for_sdl_key(std::int32_t sdl_key);

class DesktopSimulator {
 public:
  DesktopSimulator(const platform::Assets& assets, platform::KeyListener on_key);
  ~DesktopSimulator();
  DesktopSimulator(const DesktopSimulator&)            = delete;
  DesktopSimulator& operator=(const DesktopSimulator&) = delete;

  lv_display_t* display() const;  // nullptr if the window could not be made
  bool process_events();          // false once the window is closed
  void set_dark_mode(bool dark);  // the colour of the case

 private:
  static void flush(lv_display_t* display, const lv_area_t* area, std::uint8_t* pixels);
  SDL_Texture* load_png_(const char* path);
  void render_();

  platform::KeyListener on_key_;
  SDL_Window* window_     = nullptr;
  SDL_Renderer* renderer_ = nullptr;
  SDL_Texture* cases_[2]  = {nullptr, nullptr};  // light, dark
  SDL_Texture* screen_    = nullptr;
  lv_display_t* display_  = nullptr;
  std::vector<std::uint32_t> framebuffer_;
  bool dark_ = false;
};

}  // namespace app

#endif
