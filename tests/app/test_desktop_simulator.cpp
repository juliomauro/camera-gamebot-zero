// SPDX-License-Identifier: MIT
//
// The desktop simulator with SDL's "dummy" video driver: no window, real events.

#include <SDL.h>
#include <doctest/doctest.h>

#include <utility>
#include <vector>

#include "app/desktop_simulator.h"
#include "platform/assets.h"
#include "support/lvgl_test.h"
#include "support/scoped_env.h"
#include "support/test_paths.h"

using app::code_for_sdl_key;
using app::DesktopSimulator;

namespace {

void push_key(SDL_Keycode key, bool down, bool repeat = false) {
  SDL_Event event{};
  event.type           = down ? SDL_KEYDOWN : SDL_KEYUP;
  event.key.keysym.sym = key;
  event.key.repeat     = repeat ? 1 : 0;
  SDL_PushEvent(&event);
}

}  // namespace

TEST_CASE("the PC keys 4 to 8, Esc, F1 and F12 stand for the CardputerZero's keys") {
  CHECK(code_for_sdl_key(SDLK_4) == '4');
  CHECK(code_for_sdl_key(SDLK_KP_4) == '4');
  CHECK(code_for_sdl_key(SDLK_5) == '5');
  CHECK(code_for_sdl_key(SDLK_KP_5) == '5');
  CHECK(code_for_sdl_key(SDLK_6) == '6');
  CHECK(code_for_sdl_key(SDLK_KP_6) == '6');
  CHECK(code_for_sdl_key(SDLK_7) == '7');
  CHECK(code_for_sdl_key(SDLK_KP_7) == '7');
  CHECK(code_for_sdl_key(SDLK_8) == '8');
  CHECK(code_for_sdl_key(SDLK_KP_8) == '8');
  CHECK(code_for_sdl_key(SDLK_r) == 'r');
  CHECK(code_for_sdl_key(SDLK_ESCAPE) == LV_KEY_ESC);
  CHECK(code_for_sdl_key(SDLK_F1) == platform::HELP_KEY);
  CHECK(code_for_sdl_key(SDLK_HELP) == platform::HELP_KEY);
  CHECK(code_for_sdl_key(SDLK_F12) == platform::SCREENSHOT_KEY);
  CHECK(code_for_sdl_key(SDLK_PRINTSCREEN) == platform::SCREENSHOT_KEY);
  CHECK_FALSE(code_for_sdl_key(SDLK_a).has_value());
  CHECK_FALSE(code_for_sdl_key(SDLK_9).has_value());
}

TEST_CASE("the simulator passes PC key presses and releases on, without repeats") {
  ensure_lvgl();
  const ScopedEnv driver("SDL_VIDEODRIVER", "dummy");
  const platform::Assets assets({assets_dir()});
  std::vector<std::pair<std::uint32_t, bool>> keys;
  {
    DesktopSimulator simulator(assets, [&keys](std::uint32_t code, bool pressed) {
      keys.emplace_back(code, pressed);
    });
    REQUIRE(simulator.display() != nullptr);
    simulator.set_dark_mode(true);

    push_key(SDLK_7, true);
    push_key(SDLK_7, true, true);  // auto-repeat
    push_key(SDLK_a, true);        // not one of the app's keys
    push_key(SDLK_7, false);
    CHECK(simulator.process_events());

    SDL_Event quit{};
    quit.type = SDL_QUIT;
    SDL_PushEvent(&quit);
    CHECK_FALSE(simulator.process_events());
  }
  use_test_clock();  // the simulator set LVGL's clock to SDL's
  CHECK(keys == std::vector<std::pair<std::uint32_t, bool>>{{'7', true}, {'7', false}});
}

TEST_CASE("the simulator works without the pictures of the case") {
  ensure_lvgl();
  const ScopedEnv driver("SDL_VIDEODRIVER", "dummy");
  const platform::Assets nothing({});
  {
    DesktopSimulator simulator(nothing, [](std::uint32_t, bool) {});
    CHECK(simulator.display() != nullptr);
    SDL_Event exposed{};
    exposed.type         = SDL_WINDOWEVENT;
    exposed.window.event = SDL_WINDOWEVENT_EXPOSED;
    SDL_PushEvent(&exposed);
    CHECK(simulator.process_events());
  }
  use_test_clock();
}
