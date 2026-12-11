// SPDX-License-Identifier: MIT

#include "view/widgets/rgb565_image.h"

#include "src/misc/cache/instance/lv_image_cache.h"

namespace view {

Rgb565Image::Rgb565Image(lv_obj_t* parent, int width, int height)
    : pixels_(static_cast<std::size_t>(width) * static_cast<std::size_t>(height)),
      obj_(lv_image_create(parent)) {
  dsc_.header.magic  = LV_IMAGE_HEADER_MAGIC;
  dsc_.header.cf     = LV_COLOR_FORMAT_RGB565;
  dsc_.header.w      = static_cast<std::uint16_t>(width);  // LVGL images are at most 65535 wide
  dsc_.header.h      = static_cast<std::uint16_t>(height);
  dsc_.header.stride = static_cast<std::uint16_t>(width * 2);
  dsc_.data_size     = static_cast<std::uint32_t>(pixels_.size() * sizeof(std::uint16_t));
  dsc_.data          = reinterpret_cast<const std::uint8_t*>(pixels_.data());
  lv_image_set_src(obj_, &dsc_);
}

std::vector<std::uint16_t>& Rgb565Image::pixels() { return pixels_; }
const std::vector<std::uint16_t>& Rgb565Image::pixels() const { return pixels_; }

void Rgb565Image::refresh() {
  lv_image_cache_drop(&dsc_);  // the buffer changed, not its address
  lv_obj_invalidate(obj_);
}

lv_obj_t* Rgb565Image::obj() const { return obj_; }
int Rgb565Image::width() const { return static_cast<int>(dsc_.header.w); }
int Rgb565Image::height() const { return static_cast<int>(dsc_.header.h); }

}  // namespace view
