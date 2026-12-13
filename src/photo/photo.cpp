// SPDX-License-Identifier: MIT

#include "photo/photo.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "gb/gb_render.h"
#include "looks/apply_lut.h"
#include "photo/jpeg.h"

namespace kcam::photo {
namespace {

namespace fs = std::filesystem;

std::uint8_t to_byte(float value) {
  if (!(value > 0.0F)) {
    return 0;
  }
  return value >= 255.0F ? 255 : static_cast<std::uint8_t>(std::lround(value));
}

// Largest centred crop of `src` with aw:ah aspect (RGB888). WYSIWYG: the preview fills the
// 320x170 screen with this same band, so cropping the still to it before the Game Boy render
// makes the saved photo match what the on-screen crop guide showed.
Image center_crop_aspect(const Image& src, int aw, int ah) {
  std::int64_t cw = src.width;
  std::int64_t ch = static_cast<std::int64_t>(src.width) * ah / aw;
  if (static_cast<std::int64_t>(src.width) * ah > static_cast<std::int64_t>(src.height) * aw) {
    cw = static_cast<std::int64_t>(src.height) * aw / ah;
    ch = src.height;
  }
  cw                    = std::clamp<std::int64_t>(cw, 1, src.width);
  ch                    = std::clamp<std::int64_t>(ch, 1, src.height);
  const std::int64_t x0 = (src.width - cw) / 2;
  const std::int64_t y0 = (src.height - ch) / 2;
  Image out{
      static_cast<int>(cw),
      static_cast<int>(ch),
      std::vector<std::uint8_t>(static_cast<std::size_t>(cw) * static_cast<std::size_t>(ch) * 3U),
  };
  for (std::int64_t y = 0; y < ch; ++y) {
    const std::uint8_t* s =
        src.rgb.data() + (static_cast<std::size_t>(y0 + y) * static_cast<std::size_t>(src.width) +
                          static_cast<std::size_t>(x0)) *
                             3U;
    std::uint8_t* d =
        out.rgb.data() + static_cast<std::size_t>(y) * static_cast<std::size_t>(cw) * 3U;
    std::memcpy(d, s, static_cast<std::size_t>(cw) * 3U);
  }
  return out;
}

// Only trivially destructible state lives in this frame, so longjmp skips nothing.
bool encode(FILE* file, const Image& image, int quality, JpegError& error) {
  jpeg_compress_struct info{};
  info.err              = jpeg_std_error(&error.base);
  error.base.error_exit = on_jpeg_error;
  // NOLINTNEXTLINE(cert-err52-cpp,modernize-avoid-setjmp-longjmp): see on_jpeg_error
  if (setjmp(error.jump) != 0) {
    jpeg_destroy_compress(&info);
    return false;
  }
  jpeg_create_compress(&info);
  jpeg_stdio_dest(&info, file);
  info.image_width      = static_cast<JDIMENSION>(image.width);
  info.image_height     = static_cast<JDIMENSION>(image.height);
  info.input_components = 3;
  info.in_color_space   = JCS_RGB;
  jpeg_set_defaults(&info);
  jpeg_set_quality(&info, quality, TRUE);
  jpeg_start_compress(&info, TRUE);
  const auto stride = static_cast<std::size_t>(image.width) * 3;
  while (info.next_scanline < info.image_height) {
    // libjpeg's API takes a non-const row pointer but only reads it.
    auto* row = const_cast<JSAMPLE*>(image.rgb.data() + info.next_scanline * stride);
    jpeg_write_scanlines(&info, &row, 1);
  }
  jpeg_finish_compress(&info);
  jpeg_destroy_compress(&info);
  return true;
}

// Full-range BT.601 (JPEG) YCbCr to RGB, with one lookup table per chroma term.
class Bt601 {
 public:
  Bt601() {
    for (int c = 0; c < 256; ++c) {
      const auto d = static_cast<float>(c - 128);
      const auto i = static_cast<std::size_t>(c);
      red_v_[i]    = 1.402F * d;
      green_u_[i]  = -0.344136F * d;
      green_v_[i]  = -0.714136F * d;
      blue_u_[i]   = 1.772F * d;
    }
  }

  void to_rgb(std::uint8_t y, std::uint8_t u, std::uint8_t v, std::uint8_t* rgb) const {
    const float luma = y;
    rgb[0]           = to_byte(luma + red_v_[v]);
    rgb[1]           = to_byte(luma + green_u_[u] + green_v_[v]);
    rgb[2]           = to_byte(luma + blue_u_[u]);
  }

 private:
  std::array<float, 256> red_v_{}, green_u_{}, green_v_{}, blue_u_{};
};

const Bt601& bt601() {
  static const Bt601 TABLES;
  return TABLES;
}

}  // namespace

std::optional<Image> i420_to_rgb(const camera::Frame& frame) {
  const int width  = frame.size.width;
  const int height = frame.size.height;
  const auto w     = static_cast<std::size_t>(width);
  const auto h     = static_cast<std::size_t>(height);
  if (width <= 0 || height <= 0 || width % 2 != 0 || height % 2 != 0 ||
      frame.bytes.size() != w * h * 3 / 2) {
    return std::nullopt;
  }

  const Bt601& tables      = bt601();
  const std::uint8_t* luma = frame.bytes.data();
  const std::uint8_t* u    = luma + w * h;
  const std::uint8_t* v    = u + (w / 2) * (h / 2);
  Image image{width, height, std::vector<std::uint8_t>(w * h * 3)};
  std::uint8_t* out = image.rgb.data();
  for (std::size_t y = 0; y < h; ++y) {
    for (std::size_t x = 0; x < w; ++x) {
      const std::size_t chroma = (y / 2) * (w / 2) + x / 2;
      tables.to_rgb(luma[y * w + x], u[chroma], v[chroma], out);
      out += 3;
    }
  }
  return image;
}

void yuyv_to_rgb565(const std::uint8_t* yuyv,
                    std::size_t stride,
                    int width,
                    int height,
                    camera::Frame& out) {
  const Bt601& tables = bt601();
  const auto w        = static_cast<std::size_t>(width);
  const auto h        = static_cast<std::size_t>(height);
  out.size            = {width, height};
  out.bytes.clear();  // keeps its memory: the viewfinder reuses one frame
  out.bytes.reserve(w * h * 2);
  for (std::size_t y = 0; y < h; ++y) {
    const std::uint8_t* src = yuyv + y * stride;
    for (std::size_t x = 0; x < w; ++x) {
      const std::uint8_t* pair = src + (x / 2) * 4;  // Y0 U Y1 V
      std::array<std::uint8_t, 3> rgb{};
      tables.to_rgb(pair[(x % 2) * 2], pair[1], pair[3], rgb.data());
      append_rgb565(out.bytes, pack_rgb565(rgb[0], rgb[1], rgb[2]));
    }
  }
}

void apply_look(Image& image, const looks::CubeLut& lut) {
  std::array<float, 256> unit{};
  for (std::size_t i = 0; i < unit.size(); ++i) {
    unit[i] = static_cast<float>(i) / 255.0F;
  }
  for (std::size_t i = 0; i + 2 < image.rgb.size(); i += 3) {
    const looks::Rgb out =
        looks::apply_lut(lut, {unit[image.rgb[i]], unit[image.rgb[i + 1]], unit[image.rgb[i + 2]]});
    image.rgb[i]     = to_byte(out.r * 255.0F);
    image.rgb[i + 1] = to_byte(out.g * 255.0F);
    image.rgb[i + 2] = to_byte(out.b * 255.0F);
  }
}

std::optional<std::string> write_jpeg(const fs::path& path, const Image& image, int quality) {
  FILE* file = std::fopen(path.c_str(), "wb");
  if (file == nullptr) {
    return "cannot create " + path.string() + ": " + std::strerror(errno);
  }
  JpegError error{};
  const bool encoded = encode(file, image, quality, error);
  const bool closed  = std::fclose(file) == 0;
  if (encoded && closed) {
    return std::nullopt;
  }
  std::error_code ignored;
  if (fs::is_regular_file(path, ignored)) {  // never a device such as /dev/full
    fs::remove(path, ignored);
  }
  return encoded ? "cannot finish writing " + path.string()
                 : std::string("cannot encode the photo: ") + error.message.data();
}

std::optional<std::string> write_rgb565_jpeg(const fs::path& path,
                                             const std::uint16_t* rgb565,
                                             int width,
                                             int height,
                                             int quality) {
  const auto pixels = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  Image image{width, height, std::vector<std::uint8_t>(pixels * 3)};
  for (std::size_t i = 0; i < pixels; ++i) {
    const unsigned px    = rgb565[i];
    const unsigned r5    = (px >> 11U) & 0x1FU;
    const unsigned g6    = (px >> 5U) & 0x3FU;
    const unsigned b5    = px & 0x1FU;
    image.rgb[i * 3]     = static_cast<std::uint8_t>((r5 << 3U) | (r5 >> 2U));
    image.rgb[i * 3 + 1] = static_cast<std::uint8_t>((g6 << 2U) | (g6 >> 4U));
    image.rgb[i * 3 + 2] = static_cast<std::uint8_t>((b5 << 3U) | (b5 >> 2U));
  }
  return write_jpeg(path, image, quality);
}

fs::path next_free_path(const fs::path& folder,
                        const char* prefix,
                        const std::tm& when,
                        const char* extension) {
  std::array<char, 20> stamp{};
  std::strftime(stamp.data(), stamp.size(), "%Y%m%d_%H%M%S", &when);
  const std::string stem = prefix + std::string(stamp.data());
  fs::path path          = folder / (stem + extension);
  for (int n = 2; fs::exists(path); ++n) {
    path = folder / (stem + "_" + std::to_string(n) + extension);
  }
  return path;
}

fs::path next_photo_path(const fs::path& folder, const std::tm& when) {
  return next_free_path(folder, "GB_", when, ".jpg");
}

std::variant<fs::path, std::string> save_photo(const camera::Frame& frame,
                                               const std::string& palette,
                                               bool caption,
                                               const fs::path& folder,
                                               const std::tm& when) {
  constexpr int print_scale  = 5;  // 150x154 frame -> 750x770 JPEG
  std::optional<Image> image = i420_to_rgb(frame);
  if (!image.has_value()) {
    return std::string("the camera frame has the wrong size");
  }
  // Game Boy look + the classic print frame. Crop to the 320:170 screen band first so the photo
  // matches the on-screen crop guide (WYSIWYG). `caption` adds the M5STACK / Cardputer Zero text.
  const std::string pal = gb::is_palette(palette) ? palette : std::string("dmg");
  const Image band      = center_crop_aspect(*image, 320, 170);
  const gb::Image shot  = gb::render(band.rgb.data(), band.width, band.height, pal);
  const char* top       = caption ? "M5STACK" : "";
  const char* bottom    = caption ? "Cardputer Zero" : "";
  gb::Image print       = gb::frame(shot, pal, top, bottom, print_scale);
  Image out{print.width, print.height, std::move(print.rgb)};

  std::error_code error;
  fs::create_directories(folder, error);
  if (error) {
    return "cannot create " + folder.string() + ": " + error.message();
  }
  fs::path path = next_photo_path(folder, when);
  if (auto failure = write_jpeg(path, out, JPEG_QUALITY)) {
    return *failure;
  }
  return path;
}

}  // namespace kcam::photo
