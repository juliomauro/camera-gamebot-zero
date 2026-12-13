// SPDX-License-Identifier: MIT
//
// The gallery page in the Game Boy style: the framed photo centred on a DMG-green screen with a
// thin HUD (position + icon keys), or the whole photo over the full screen. Chromeless.

#pragma once

#include "view/object.h"
#include "view/screens/page_screen.h"
#include "view/widgets/rgb565_image.h"

namespace view {

class GalleryScreen : public PageScreen {
 public:
  // The framed photo is ~square (150:154); these keep that aspect.
  static constexpr int PHOTO_WIDTH  = 130;  // centred between the HUD bars
  static constexpr int PHOTO_HEIGHT = 134;
  static constexpr int FULL_WIDTH   = 165;  // as tall as the screen in full screen
  static constexpr int FULL_HEIGHT  = 170;

  GalleryScreen(viewmodel::AppViewModel& app, platform::Assets& assets);

  const Rgb565Image& photo() const;
  const Rgb565Image& full_photo() const;
  bool full_screen() const;
  void refresh();  // draws the photo the gallery shows, small or full screen
 private:
  viewmodel::GalleryViewModel& gallery_;
  Rgb565Image photo_;
  lv_obj_t* video_badge_;  // "VIDEO" tag over the framed photo, for a video's poster
  lv_obj_t* full_screen_;  // DMG-dark, over everything, holding full_photo_
  Rgb565Image full_photo_;
  lv_obj_t* full_video_badge_;  // the same tag over the full-screen photo
};

}  // namespace view
