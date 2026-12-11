// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>
#include <unistd.h>

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <string>
#include <variant>
#include <vector>

#include "photo/jpeg.h"
#include "photo/photo.h"
#include "support/temp_dir.h"

namespace fs = std::filesystem;
using kcam::camera::Frame;
using kcam::looks::CubeLut;
using kcam::photo::Image;

namespace {

// An I420 frame of one colour.
Frame flat_frame(int width, int height, std::uint8_t y, std::uint8_t u, std::uint8_t v) {
  const auto luma   = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
  const auto chroma = luma / 4;
  Frame frame{{width, height}, std::vector<std::uint8_t>(luma, y)};
  frame.bytes.insert(frame.bytes.end(), chroma, u);
  frame.bytes.insert(frame.bytes.end(), chroma, v);
  return frame;
}

// Converts and fails the test if the frame is rejected.
Image convert(const Frame& frame) {
  const std::optional<Image> image = kcam::photo::i420_to_rgb(frame);
  REQUIRE(image.has_value());
  return image.value_or(Image{});
}

std::tm fixed_time() {
  std::tm when{};
  when.tm_year = 2026 - 1900;
  when.tm_mon  = 10;  // November
  when.tm_mday = 28;
  when.tm_hour = 9;
  when.tm_min  = 5;
  when.tm_sec  = 7;
  return when;
}

void touch(const fs::path& path) {
  FILE* file = std::fopen(path.c_str(), "w");
  REQUIRE(file != nullptr);
  std::fclose(file);
}

// Decodes a JPEG file back to RGB, to check what was written.
Image read_jpeg(const fs::path& path) {
  Image image;
  FILE* file = std::fopen(path.c_str(), "rb");
  REQUIRE(file != nullptr);
  jpeg_decompress_struct info{};
  jpeg_error_mgr error{};
  info.err = jpeg_std_error(&error);
  jpeg_create_decompress(&info);
  jpeg_stdio_src(&info, file);
  jpeg_read_header(&info, TRUE);
  jpeg_start_decompress(&info);
  image.width  = static_cast<int>(info.output_width);
  image.height = static_cast<int>(info.output_height);
  image.rgb.resize(static_cast<std::size_t>(image.width) * static_cast<std::size_t>(image.height) *
                   3);
  while (info.output_scanline < info.output_height) {
    JSAMPROW row = image.rgb.data() + static_cast<std::size_t>(info.output_scanline) *
                                          static_cast<std::size_t>(image.width) * 3U;
    jpeg_read_scanlines(&info, &row, 1);
  }
  jpeg_finish_decompress(&info);
  jpeg_destroy_decompress(&info);
  std::fclose(file);
  return image;
}

}  // namespace

TEST_CASE("white and black convert exactly") {
  const Image white = convert(flat_frame(4, 2, 255, 128, 128));
  CHECK(white.width == 4);
  CHECK(white.height == 2);
  CHECK(white.rgb == std::vector<std::uint8_t>(24, 255));

  const Image black = convert(flat_frame(2, 2, 0, 128, 128));
  CHECK(black.rgb == std::vector<std::uint8_t>(12, 0));
}

TEST_CASE("colours follow full-range BT.601") {
  // Y=81, U=90, V=240 is a saturated red: R 238, G 14, B 14.
  const Image red = convert(flat_frame(2, 2, 81, 90, 240));
  CHECK(red.rgb[0] == doctest::Approx(238).epsilon(0.01));
  CHECK(static_cast<int>(red.rgb[1]) == doctest::Approx(14).epsilon(0.1));
  CHECK(static_cast<int>(red.rgb[2]) == doctest::Approx(14).epsilon(0.1));
}

TEST_CASE("each 2x2 block shares one chroma sample") {
  // 4x2 frame: left block neutral, right block red.
  Frame frame{{4, 2}, std::vector<std::uint8_t>(8, 128)};
  frame.bytes.insert(frame.bytes.end(), {128, 90});   // U for left, right block
  frame.bytes.insert(frame.bytes.end(), {128, 240});  // V for left, right block
  const Image image = convert(frame);
  const auto pixel  = [&](int x, int y) {
    return &image.rgb[(static_cast<std::size_t>(y) * 4 + static_cast<std::size_t>(x)) * 3];
  };
  CHECK(pixel(1, 1)[0] == pixel(1, 1)[2]);  // grey
  CHECK(pixel(2, 0)[0] > pixel(2, 0)[2]);   // red
  CHECK(pixel(3, 1)[0] > pixel(3, 1)[2]);
}

TEST_CASE("a frame whose size does not match is rejected") {
  Frame frame = flat_frame(4, 2, 0, 128, 128);
  frame.bytes.pop_back();
  CHECK_FALSE(kcam::photo::i420_to_rgb(frame).has_value());
}

TEST_CASE("a look is applied to every pixel") {
  // Swap red and blue.
  CubeLut swap;
  swap.size = 2;
  for (int b = 0; b < 2; ++b) {
    for (int g = 0; g < 2; ++g) {
      for (int r = 0; r < 2; ++r) {
        swap.table.push_back({static_cast<float>(b), static_cast<float>(g), static_cast<float>(r)});
      }
    }
  }
  Image image{2, 1, {200, 100, 10, 0, 50, 255}};
  kcam::photo::apply_look(image, swap);
  CHECK(image.rgb == std::vector<std::uint8_t>{10, 100, 200, 255, 50, 0});
}

TEST_CASE("a JPEG is written and reads back with the same size and colour") {
  const TempDir dir;
  const Image image{16, 8, std::vector<std::uint8_t>(16 * 8 * 3, 0)};
  Image orange = image;
  for (std::size_t i = 0; i < orange.rgb.size(); i += 3) {
    orange.rgb[i]     = 240;
    orange.rgb[i + 1] = 140;
    orange.rgb[i + 2] = 30;
  }
  const fs::path path = dir.path() / "orange.jpg";

  REQUIRE_FALSE(kcam::photo::write_jpeg(path, orange, 90).has_value());

  const Image back = read_jpeg(path);
  CHECK(back.width == 16);
  CHECK(back.height == 8);
  CHECK(static_cast<int>(back.rgb[0]) == doctest::Approx(240).epsilon(0.03));
  CHECK(static_cast<int>(back.rgb[1]) == doctest::Approx(140).epsilon(0.05));
}

TEST_CASE("writing to an impossible path reports an error") {
  const Image image{2, 2, std::vector<std::uint8_t>(12, 0)};
  CHECK(kcam::photo::write_jpeg("/nonexistent-folder/x.jpg", image, 90).has_value());
}

TEST_CASE("a full card reports an error, and only files are cleaned up") {
  const Image image{64, 64, std::vector<std::uint8_t>(64U * 64U * 3U, 128)};
  const TempDir dir;
  // A link to /dev/full, a disk that is always full: the link must survive, as /dev/full
  // itself would when running as root.
  fs::create_symlink("/dev/full", dir / "full.jpg");
  const auto error = kcam::photo::write_jpeg(dir / "full.jpg", image, 90);
  REQUIRE(error.has_value());
  CHECK(error.value_or("").find("cannot") == 0);  // libjpeg or the final close notices it
  CHECK(fs::is_symlink(dir / "full.jpg"));
}

TEST_CASE("photo names come from the time and never overwrite") {
  const TempDir dir;
  const fs::path first = kcam::photo::next_photo_path(dir.path(), fixed_time());
  CHECK(first == dir.path() / "GB_20261128_090507.jpg");

  touch(first);
  const fs::path second = kcam::photo::next_photo_path(dir.path(), fixed_time());
  CHECK(second == dir.path() / "GB_20261128_090507_2.jpg");

  touch(second);
  CHECK(kcam::photo::next_photo_path(dir.path(), fixed_time()) ==
        dir.path() / "GB_20261128_090507_3.jpg");
}

TEST_CASE("any file can get a name from the time that never overwrites") {
  const TempDir dir;
  const fs::path first = kcam::photo::next_free_path(dir.path(), "shot_", fixed_time(), ".png");
  CHECK(first == dir.path() / "shot_20261128_090507.png");
  touch(first);
  CHECK(kcam::photo::next_free_path(dir.path(), "shot_", fixed_time(), ".png") ==
        dir.path() / "shot_20261128_090507_2.png");
  CHECK(kcam::photo::next_free_path(dir.path(), "other_", fixed_time(), ".png") ==
        dir.path() / "other_20261128_090507.png");
}

TEST_CASE("saving a photo creates the folder and a readable JPEG with the Game Boy frame") {
  const TempDir dir;
  const fs::path folder = dir.path() / "Pictures" / "GBCam";

  const auto saved =
      kcam::photo::save_photo(flat_frame(16, 8, 255, 128, 128), "dmg", true, folder, fixed_time());

  REQUIRE(std::holds_alternative<fs::path>(saved));
  const fs::path& path = std::get<fs::path>(saved);
  CHECK(path.parent_path() == folder);
  const Image back = read_jpeg(path);
  CHECK(back.width == 750);   // the 150-wide print frame upscaled 5x
  CHECK(back.height == 770);  // the 154-tall print frame upscaled 5x
}

TEST_CASE("an unknown palette falls back to DMG instead of failing") {
  const TempDir dir;
  const auto saved = kcam::photo::save_photo(flat_frame(16, 8, 128, 128, 128),
                                             "not-a-palette",
                                             false,
                                             dir.path(),
                                             fixed_time());
  CHECK(std::holds_alternative<fs::path>(saved));
}

TEST_CASE("saving reports a bad frame instead of writing a file") {
  const TempDir dir;
  Frame broken = flat_frame(4, 2, 0, 128, 128);
  broken.bytes.resize(3);
  const auto saved = kcam::photo::save_photo(broken, "dmg", true, dir.path(), fixed_time());
  CHECK(std::holds_alternative<std::string>(saved));
  CHECK(fs::is_empty(dir.path()));
}

namespace {

std::uint16_t pixel565(const Frame& frame, std::size_t index) {
  const unsigned low  = frame.bytes[index * 2];
  const unsigned high = frame.bytes[index * 2 + 1];
  return static_cast<std::uint16_t>(low | (high << 8U));
}

}  // namespace

TEST_CASE("YUYV white, black and red convert to RGB565") {
  // One row of four pixels: white, white, then the saturated red pair, YUYV order.
  const std::vector<std::uint8_t> row{255, 128, 255, 128, 81, 90, 81, 240};
  Frame out;
  kcam::photo::yuyv_to_rgb565(row.data(), row.size(), 4, 1, out);

  REQUIRE(out.bytes.size() == 8);
  CHECK(out.size.width == 4);
  CHECK(out.size.height == 1);
  CHECK(pixel565(out, 0) == 0xFFFF);
  CHECK(pixel565(out, 1) == 0xFFFF);
  const unsigned red_pixel = pixel565(out, 2);
  CHECK((red_pixel >> 11U) == 29);        // R 238 -> 29 of 31
  CHECK(((red_pixel >> 5U) & 63U) <= 4);  // G 14
  CHECK((pixel565(out, 3) & 31U) <= 2U);  // B 14
}

TEST_CASE("YUYV rows are read with their stride and the padding is dropped") {
  // Two rows of two black pixels, each row followed by 4 padding bytes of white.
  const std::vector<std::uint8_t>
      rows{0, 128, 0, 128, 255, 255, 255, 255, 0, 128, 0, 128, 255, 255, 255, 255};
  Frame out;
  kcam::photo::yuyv_to_rgb565(rows.data(), 8, 2, 2, out);

  REQUIRE(out.bytes.size() == 8);
  CHECK(out.bytes == std::vector<std::uint8_t>(8, 0));
}

TEST_CASE("a folder that cannot be written to gives an error and no photo") {
  if (geteuid() == 0) {
    MESSAGE("skipped: root writes to read-only folders");
    return;
  }
  const TempDir dir;
  const fs::path folder = dir.subfolder("read-only");
  fs::permissions(folder, fs::perms::owner_read | fs::perms::owner_exec);
  const auto result =
      kcam::photo::save_photo(flat_frame(4, 2, 128, 128, 128), "dmg", true, folder, fixed_time());
  fs::permissions(folder, fs::perms::owner_all);
  REQUIRE(std::holds_alternative<std::string>(result));
  CHECK(std::get<std::string>(result).find("cannot create") == 0);
  CHECK(fs::is_empty(folder));
}
