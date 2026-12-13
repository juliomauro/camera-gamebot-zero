// SPDX-License-Identifier: MIT
//
// The capture screen: a full-screen LIVE Game Boy viewfinder (the camera already dithered into
// the current palette), a crop guide marking the 8:7 region that becomes the photo, and a thin
// DMG-green HUD with the palette name and the key hints. Chromeless: no title/key bars.

#pragma once

#include <cstdint>

#include "camera/camera_backend.h"
#include "lvgl.h"
#include "view/screens/page_screen.h"
#include "view/widgets/rgb565_image.h"

namespace platform {
class Assets;
}

namespace view {

class CameraScreen : public PageScreen {
 public:
  static constexpr std::uint32_t TICK_MS = 50;  // ~20 fps (a gb render runs per frame)

  CameraScreen(viewmodel::AppViewModel& app, platform::Assets& assets);
  ~CameraScreen() override;

  void tick();  // renders the live Game Boy preview and finishes a photo; runs every TICK_MS

  const Rgb565Image& preview() const { return preview_; }  // the full-screen Game Boy viewfinder
  bool has_frame() const { return had_frame_; }            // a camera frame has arrived

 private:
  viewmodel::CameraViewModel& camera_;
  Rgb565Image preview_;  // full-screen live Game Boy viewfinder
  kcam::camera::Frame frame_;
  lv_obj_t* no_signal_;  // shown until the first camera frame arrives
  lv_obj_t* rec_badge_;  // a red dot, shown only while a video is recording
  lv_timer_t* timer_;
  bool had_frame_ = false;
};

}  // namespace view
