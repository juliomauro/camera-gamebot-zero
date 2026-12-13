// SPDX-License-Identifier: MIT
//
// From camera frame to JPEG file: colour conversion, the look, encoding and naming.

#pragma once

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "camera/camera_backend.h"
#include "looks/cube_lut.h"

namespace kcam::photo {

constexpr int JPEG_QUALITY = 90;

struct Image {
  int width  = 0;
  int height = 0;
  std::vector<std::uint8_t> rgb;  // RGB888, rows packed
};

// Converts a packed I420 frame (full-range BT.601, as used by JPEG) to RGB888.
// Returns nullopt when the frame size does not match its dimensions.
std::optional<Image> i420_to_rgb(const camera::Frame& frame);

// Converts a YUYV 4:2:2 image (full-range BT.601, rows `stride` bytes apart) into a packed
// native RGB565 frame. This is the camera's viewfinder format.
void yuyv_to_rgb565(const std::uint8_t* yuyv,
                    std::size_t stride,
                    int width,
                    int height,
                    camera::Frame& out);

// One RGB888 pixel as an RGB565 value (store it as native little-endian bytes).
constexpr std::uint16_t pack_rgb565(unsigned red, unsigned green, unsigned blue) {
  return static_cast<std::uint16_t>(((red >> 3U) << 11U) | ((green >> 2U) << 5U) | (blue >> 3U));
}

// Appends one RGB565 pixel as two bytes, low byte first (the CardputerZero's native order).
inline void append_rgb565(std::vector<std::uint8_t>& bytes, std::uint16_t pixel) {
  bytes.push_back(static_cast<std::uint8_t>(pixel & 0xFFU));
  bytes.push_back(static_cast<std::uint8_t>(pixel >> 8U));
}

// Applies a look to every pixel.
void apply_look(Image& image, const looks::CubeLut& lut);

// Writes `image` as a JPEG file. Returns an error message on failure.
std::optional<std::string> write_jpeg(const std::filesystem::path& path,
                                      const Image& image,
                                      int quality);

// Writes a packed little-endian RGB565 image as a JPEG (the poster frame for a video).
// Returns an error message on failure.
std::optional<std::string> write_rgb565_jpeg(const std::filesystem::path& path,
                                             const std::uint16_t* rgb565,
                                             int width,
                                             int height,
                                             int quality);

// <prefix>YYYYMMDD_HHMMSS<extension> inside `folder`, with _2, _3... added if the name is
// taken.
std::filesystem::path next_free_path(const std::filesystem::path& folder,
                                     const char* prefix,
                                     const std::tm& when,
                                     const char* extension);

// KC_YYYYMMDD_HHMMSS.jpg inside `folder`, never an existing file.
std::filesystem::path next_photo_path(const std::filesystem::path& folder, const std::tm& when);

// Converts `frame`, renders the Game Boy look for `palette` (a gb palette id), adds the print
// frame (with the M5STACK / Cardputer Zero caption when `caption` is true, a plain border
// otherwise) and saves it in `folder` (created if needed). Returns the new photo path or an error.
std::variant<std::filesystem::path, std::string> save_photo(const camera::Frame& frame,
                                                            const std::string& palette,
                                                            bool caption,
                                                            const std::filesystem::path& folder,
                                                            const std::tm& when);

}  // namespace kcam::photo
