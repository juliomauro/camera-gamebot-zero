// SPDX-License-Identifier: MIT

#include "platform/screenshot.h"

#include <png.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "photo/photo.h"

namespace platform {
namespace {

// libpng reports errors with longjmp, so only plain data lives in this frame.
bool encode(FILE* file, const lv_draw_buf_t& snapshot) {
  png_structp png = png_create_write_struct(PNG_LIBPNG_VER_STRING, nullptr, nullptr, nullptr);
  png_infop info  = png != nullptr ? png_create_info_struct(png) : nullptr;
  if (info == nullptr) {
    png_destroy_write_struct(&png, nullptr);
    return false;
  }
  // NOLINTNEXTLINE(cert-err52-cpp,modernize-avoid-setjmp-longjmp): libpng's error path
  if (setjmp(png_jmpbuf(png)) != 0) {
    png_destroy_write_struct(&png, &info);
    return false;
  }
  const std::uint32_t width  = snapshot.header.w;
  const std::uint32_t height = snapshot.header.h;
  png_init_io(png, file);
  png_set_IHDR(png,
               info,
               width,
               height,
               8,
               PNG_COLOR_TYPE_RGBA,
               PNG_INTERLACE_NONE,
               PNG_COMPRESSION_TYPE_DEFAULT,
               PNG_FILTER_TYPE_DEFAULT);
  png_write_info(png, info);
  std::vector<std::uint8_t> row(static_cast<std::size_t>(width) * 4);
  for (std::uint32_t y = 0; y < height; ++y) {
    const std::uint8_t* bgra = snapshot.data + static_cast<std::size_t>(y) * snapshot.header.stride;
    for (std::size_t x = 0; x < width; ++x) {  // LVGL's ARGB8888 is B, G, R, A in memory
      row[x * 4]     = bgra[x * 4 + 2];
      row[x * 4 + 1] = bgra[x * 4 + 1];
      row[x * 4 + 2] = bgra[x * 4];
      row[x * 4 + 3] = bgra[x * 4 + 3];
    }
    png_write_row(png, row.data());
  }
  png_write_end(png, nullptr);
  png_destroy_write_struct(&png, &info);
  return true;
}

}  // namespace

std::variant<std::filesystem::path, std::string>
save_screenshot(lv_obj_t* screen, const std::filesystem::path& folder, const std::tm& when) {
  std::error_code error;
  std::filesystem::create_directories(folder, error);
  if (error) {
    return "cannot create " + folder.string() + ": " + error.message();
  }
  lv_draw_buf_t* snapshot = lv_snapshot_take(screen, LV_COLOR_FORMAT_ARGB8888);
  if (snapshot == nullptr) {
    return std::string("cannot take a snapshot of the screen");
  }
  std::filesystem::path path        = kcam::photo::next_free_path(folder, "kcam_", when, ".png");
  std::optional<std::string> failed = write_png(path, *snapshot);
  lv_draw_buf_destroy(snapshot);
  if (failed) {
    return *failed;
  }
  return path;
}

std::optional<std::string> write_png(const std::filesystem::path& path,
                                     const lv_draw_buf_t& snapshot) {
  FILE* file = std::fopen(path.c_str(), "wb");
  if (file == nullptr) {
    return "cannot create " + path.string();
  }
  const bool encoded = encode(file, snapshot);
  const bool closed  = std::fclose(file) == 0;  // a full disk shows up here
  if (encoded && closed) {
    return std::nullopt;
  }
  std::error_code ignored;
  if (std::filesystem::is_regular_file(path, ignored)) {  // never a device such as /dev/full
    std::filesystem::remove(path, ignored);
  }
  return "cannot write " + path.string();
}

}  // namespace platform
