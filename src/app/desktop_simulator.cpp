// SPDX-License-Identifier: MIT

#include "app/desktop_simulator.h"

#if USE_DESKTOP

#include <SDL.h>
#include <png.h>

#include "logger/logger.h"
#include "platform/assets.h"
#include "view/theme.h"

namespace app {
namespace {

// The picture of the CardputerZero, and where its screen is in it.
constexpr int CASE_WIDTH  = 630;
constexpr int CASE_HEIGHT = 405;
constexpr SDL_Rect SCREEN = {155, 21, view::SCREEN_WIDTH, view::SCREEN_HEIGHT};

}  // namespace

std::optional<std::uint32_t> code_for_sdl_key(std::int32_t sdl_key) {
  switch (sdl_key) {
    case SDLK_4:
    case SDLK_KP_4:
      return '4';
    case SDLK_5:
    case SDLK_KP_5:
      return '5';
    case SDLK_6:
    case SDLK_KP_6:
      return '6';
    case SDLK_7:
    case SDLK_KP_7:
      return '7';
    case SDLK_8:
    case SDLK_KP_8:
      return '8';
    case SDLK_r:
      return 'r';
    case SDLK_ESCAPE:
      return LV_KEY_ESC;
    case SDLK_F1:
    case SDLK_HELP:
      return platform::HELP_KEY;
    case SDLK_F12:
    case SDLK_PRINTSCREEN:
      return platform::SCREENSHOT_KEY;
    default:
      return std::nullopt;
  }
}

DesktopSimulator::DesktopSimulator(const platform::Assets& assets, platform::KeyListener on_key)
    : on_key_(std::move(on_key)) {
  if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
    logger::error("SDL_Init failed: {}", SDL_GetError());
    return;
  }
  window_ = SDL_CreateWindow("GameBot Camera",
                             SDL_WINDOWPOS_CENTERED,
                             SDL_WINDOWPOS_CENTERED,
                             CASE_WIDTH,
                             CASE_HEIGHT,
                             SDL_WINDOW_ALLOW_HIGHDPI);
  // SDL_RENDER_VSYNC=0 in the environment keeps automated captures from waiting on the PC screen.
  renderer_ =
      window_ != nullptr ? SDL_CreateRenderer(window_, -1, SDL_RENDERER_PRESENTVSYNC) : nullptr;
  if (renderer_ == nullptr) {
    logger::error("no SDL window: {}", SDL_GetError());
    return;
  }
  SDL_RenderSetLogicalSize(renderer_, CASE_WIDTH, CASE_HEIGHT);
  cases_[0] = load_png_(assets.find("images/cp0-light.png").c_str());
  cases_[1] = load_png_(assets.find("images/cp0-dark.png").c_str());
  screen_   = SDL_CreateTexture(renderer_,
                                SDL_PIXELFORMAT_ARGB8888,
                                SDL_TEXTUREACCESS_STREAMING,
                                view::SCREEN_WIDTH,
                                view::SCREEN_HEIGHT);
  lv_tick_set_cb(SDL_GetTicks);
  lv_delay_set_cb(SDL_Delay);

  framebuffer_.resize(static_cast<std::size_t>(view::SCREEN_WIDTH) * view::SCREEN_HEIGHT);
  display_ = lv_display_create(view::SCREEN_WIDTH, view::SCREEN_HEIGHT);
  lv_display_set_driver_data(display_, this);
  lv_display_set_color_format(display_, LV_COLOR_FORMAT_XRGB8888);
  lv_display_set_buffers(display_,
                         framebuffer_.data(),
                         nullptr,
                         static_cast<std::uint32_t>(framebuffer_.size() * sizeof(std::uint32_t)),
                         LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(display_, flush);
  render_();
}

DesktopSimulator::~DesktopSimulator() {
  if (display_ != nullptr) {
    lv_display_delete(display_);
  }
  for (SDL_Texture* texture : {cases_[0], cases_[1], screen_}) {
    if (texture != nullptr) {
      SDL_DestroyTexture(texture);
    }
  }
  if (renderer_ != nullptr) {
    SDL_DestroyRenderer(renderer_);
  }
  if (window_ != nullptr) {
    SDL_DestroyWindow(window_);
  }
  SDL_Quit();
}

lv_display_t* DesktopSimulator::display() const { return display_; }

bool DesktopSimulator::process_events() {
  SDL_Event event{};
  while (SDL_PollEvent(&event) != 0) {
    if (event.type == SDL_QUIT) {
      return false;
    }
    if (event.type == SDL_WINDOWEVENT && event.window.event == SDL_WINDOWEVENT_EXPOSED) {
      render_();
    }
    const bool key = event.type == SDL_KEYDOWN || event.type == SDL_KEYUP;
    if (key && event.key.repeat == 0) {
      if (const auto code = code_for_sdl_key(event.key.keysym.sym)) {
        on_key_(*code, event.type == SDL_KEYDOWN);
      }
    }
  }
  return true;
}

void DesktopSimulator::set_dark_mode(bool dark) {
  dark_ = dark;
  render_();
}

void DesktopSimulator::flush(lv_display_t* display, const lv_area_t*, std::uint8_t*) {
  auto* self = static_cast<DesktopSimulator*>(lv_display_get_driver_data(display));
  if (lv_display_flush_is_last(display)) {
    SDL_UpdateTexture(self->screen_,
                      nullptr,
                      self->framebuffer_.data(),
                      view::SCREEN_WIDTH * static_cast<int>(sizeof(std::uint32_t)));
    self->render_();
  }
  lv_display_flush_ready(display);
}

SDL_Texture* DesktopSimulator::load_png_(const char* path) {
  png_image image{};
  image.version = PNG_IMAGE_VERSION;
  if (png_image_begin_read_from_file(&image, path) == 0) {
    logger::warn("cannot read {}", path);
    return nullptr;
  }
  image.format = PNG_FORMAT_RGBA;
  std::vector<std::uint8_t> pixels(PNG_IMAGE_SIZE(image));
  SDL_Texture* texture = nullptr;
  if (png_image_finish_read(&image, nullptr, pixels.data(), 0, nullptr) != 0) {
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormatFrom(pixels.data(),
                                                              static_cast<int>(image.width),
                                                              static_cast<int>(image.height),
                                                              32,
                                                              static_cast<int>(image.width * 4),
                                                              SDL_PIXELFORMAT_RGBA32);
    texture              = SDL_CreateTextureFromSurface(renderer_, surface);
    SDL_FreeSurface(surface);
  }
  png_image_free(&image);
  return texture;
}

void DesktopSimulator::render_() {
  SDL_SetRenderDrawColor(renderer_, 0x20, 0x21, 0x24, 0xff);
  SDL_RenderClear(renderer_);
  SDL_RenderCopy(renderer_, cases_[dark_ ? 1 : 0], nullptr, nullptr);
  SDL_RenderCopy(renderer_, screen_, nullptr, &SCREEN);
  SDL_RenderPresent(renderer_);
}

}  // namespace app

#endif
