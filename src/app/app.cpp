// SPDX-License-Identifier: MIT
//
// Puts Keychain Camera together: the view models, the screen, the keys, the camera and the
// sound, then runs LVGL until the user exits.

#include "app/app.h"

#include <cstdlib>

#include "app/camera_link.h"
#include "app/key_router.h"
#include "app/screen_manager.h"
#include "app/shutter_sound.h"
#include "app/startup.h"
#include "logger/logger.h"
#include "looks/look_library.h"
#include "platform/assets.h"
#include "platform/clock.h"
#include "platform/screenshot.h"
#include "view/theme.h"
#include "view/widgets/help_card.h"
#include "view/widgets/notice_bar.h"
#include "viewmodel/app_viewmodel.h"

#if USE_DESKTOP
#include "app/desktop_simulator.h"
#else
#include "camera/libcamera_backend.h"
#include "platform/key_input.h"
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif

#ifndef APP_CONFIG_FILE
#define APP_CONFIG_FILE "/etc/gbcam.conf"
#endif
#ifndef APP_FRAMEBUFFER_DEVICE
#define APP_FRAMEBUFFER_DEVICE "/dev/fb0"
#endif

namespace app {
namespace {

constexpr std::uint32_t LOOP_MS = 5;

// The Game Boy palettes shown after the default "DMG" (index 0). Each Look carries its gb
// palette id in Look::id; the colour map lives in gb::render, so the CubeLut field is unused.
std::vector<kcam::looks::Look> gb_palettes() {
  struct Entry {
    const char* id;
    const char* name;
  };
  static constexpr Entry ENTRIES[] = {
      {"bgb", "Green"},
      {"pocket", "Pocket"},
      {"gray", "Gray"},
      {"amber", "Amber"},
      {"ice", "Ice"},
      {"color", "Color"},
  };
  std::vector<kcam::looks::Look> looks;
  looks.reserve(std::size(ENTRIES));
  for (const Entry& entry : ENTRIES) {
    looks.push_back(kcam::looks::Look{entry.id, entry.name, {}});
  }
  logger::info("{} gb palettes", looks.size() + 1);
  return looks;
}

void set_up(viewmodel::AppViewModel& app) {
  if (const std::filesystem::path config = config_folder(); !config.empty()) {
    app.camera().set_last_look_file(config / "last_look");
  }
  app.camera().set_looks(gb_palettes());
  app.set_photos_folder(photos_folder());
  app.set_dark_mode(read_dark_mode(settings_file(APP_CONFIG_FILE)).value_or(false));
  app.set_screenshot_handler([]() -> viewmodel::AppViewModel::ScreenshotResult {
    auto saved = platform::save_screenshot(lv_screen_active(),
                                           screenshots_folder(),
                                           platform::local_time_now());
    if (const auto* error = std::get_if<std::string>(&saved)) {
      logger::warn("screenshot failed: {}", *error);
    }
    return saved;
  });
}

#if !USE_DESKTOP
lv_display_t* device_display() {
  lv_display_t* display = lv_linux_fbdev_create();
  if (display != nullptr &&
      lv_linux_fbdev_set_file(display, APP_FRAMEBUFFER_DEVICE) != LV_RESULT_OK) {
    lv_display_delete(display);
    return nullptr;
  }
  return display;
}
#endif

// Development aid, for screenshots without a keyboard: KCAM_SCREENSHOT_AND_QUIT=1
// saves one screenshot once the screen has settled (and a photo is saved), then exits.
// KCAM_SCREENSHOT_KEYS presses keys 4 to 8 first, for example "47".
class ScreenshotAid {
 public:
  explicit ScreenshotAid(viewmodel::AppViewModel& app)
      : on_(std::getenv("KCAM_SCREENSHOT_AND_QUIT") != nullptr) {
    if (!on_) {
      return;
    }
    for (const viewmodel::Key key : keys_from(std::getenv("KCAM_SCREENSHOT_KEYS"))) {
      app.key(key, viewmodel::KeyAction::PRESS);
      app.key(key, viewmodel::KeyAction::RELEASE);
    }
  }
  // True once the screenshot is taken and the app should stop.
  bool done(viewmodel::AppViewModel& app) {
    if (!on_ || --loops_ > 0 || app.camera().photo_in_progress()) {
      return false;
    }
    app.key(viewmodel::Key::SCREENSHOT, viewmodel::KeyAction::PRESS);
    return true;
  }

 private:
  bool on_;
  int loops_ = 200;  // about a second
};

}  // namespace

int run() {
  lv_init();

  platform::Assets assets(platform::Assets::default_roots());
  ShutterSound shutter_sound(assets.find("sounds/shutter.wav"));  // outlives the view model
  viewmodel::AppViewModel app;
  app.camera().set_shutter_sound([&shutter_sound] { shutter_sound.play(); });
  set_up(app);

  KeyRouter router(
      [&app](viewmodel::Key key, viewmodel::KeyAction action) { app.key(key, action); });
  auto on_key = [&router](std::uint32_t code, bool pressed) {
    router.key(code, pressed, lv_tick_get());
  };
#if USE_DESKTOP
  DesktopSimulator simulator(assets, on_key);
  simulator.set_dark_mode(lv_subject_get_int(app.dark_mode_subject()) != 0);
  lv_display_t* display = simulator.display();
  auto backend          = std::unique_ptr<kcam::camera::CameraBackend>();
#else
  lv_display_t* display = device_display();
  platform::KeyInput keys(on_key);
  auto backend = kcam::camera::make_libcamera_backend();
#endif
  if (display == nullptr) {
    logger::error("no display");
    return 1;
  }
  view::apply_lvgl_theme(display,
                         lv_subject_get_int(app.dark_mode_subject()) != 0,
                         assets.text_font(14));

  ScreenManager screens(app, assets);
  view::HelpCard help(lv_layer_top(), app, assets);
  view::NoticeBar notice(lv_layer_top(), app, assets);
  CameraLink camera(app.camera(), std::move(backend), photos_folder());
  ScreenshotAid aid(app);

  logger::info("GB Camera started");
  while (lv_subject_get_int(app.quit_subject()) == 0 && !aid.done(app)
#if USE_DESKTOP
         && simulator.process_events()
#endif
  ) {
    lv_timer_handler();
    router.tick(lv_tick_get());
    lv_delay_ms(LOOP_MS);
  }
  return 0;
}

}  // namespace app
