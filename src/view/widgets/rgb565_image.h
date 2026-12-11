// SPDX-License-Identifier: MIT
//
// An image drawn from a pixel buffer in RGB565: the viewfinder and the gallery photos.

#pragma once

#include <cstdint>
#include <vector>

#include "lvgl.h"

namespace view {

class Rgb565Image {
 public:
  Rgb565Image(lv_obj_t* parent, int width, int height);
  Rgb565Image(const Rgb565Image&)            = delete;
  Rgb565Image& operator=(const Rgb565Image&) = delete;

  std::vector<std::uint16_t>& pixels();  // width * height, row by row; call refresh() after
  const std::vector<std::uint16_t>& pixels() const;
  void refresh();  // draws the pixels again
  lv_obj_t* obj() const;
  int width() const;
  int height() const;

 private:
  std::vector<std::uint16_t> pixels_;
  lv_image_dsc_t dsc_{};
  lv_obj_t* obj_;
};

}  // namespace view
