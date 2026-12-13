// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <variant>
#include <vector>

#include "photo/album.h"
#include "photo/photo.h"
#include "support/temp_dir.h"

namespace fs = std::filesystem;
using kcam::camera::Frame;
using kcam::photo::Image;

namespace {

void touch(const fs::path& path) { std::ofstream(path) << "x"; }

// Writes a flat orange JPEG of the given size.
fs::path orange_jpeg(const fs::path& folder, int width, int height) {
  Image image{width, height, {}};
  for (int i = 0; i < width * height; ++i) {
    image.rgb.insert(image.rgb.end(), {240, 140, 30});
  }
  const fs::path path = folder / "orange.jpg";
  REQUIRE_FALSE(kcam::photo::write_jpeg(path, image, 90).has_value());
  return path;
}

unsigned pixel565(const Frame& frame, std::size_t index) {
  const unsigned low  = frame.bytes[index * 2];
  const unsigned high = frame.bytes[index * 2 + 1];
  return low | (high << 8U);
}

}  // namespace

TEST_CASE("photos are listed newest first, JPEG files only") {
  const TempDir dir;
  touch(dir.path() / "KC_20261128_090000.jpg");
  touch(dir.path() / "KC_20261128_100000.jpg");
  touch(dir.path() / "KC_20261128_100000_2.jpg");
  touch(dir.path() / "holiday.JPEG");
  touch(dir.path() / "notes.txt");
  fs::create_directories(dir.path() / "folder.jpg");

  const auto photos = kcam::photo::list_photos(dir.path());

  REQUIRE(photos.size() == 4);
  CHECK(photos[0].filename() == "holiday.JPEG");  // names sort by time; others by name
  CHECK(photos[1].filename() == "KC_20261128_100000_2.jpg");
  CHECK(photos[2].filename() == "KC_20261128_100000.jpg");
  CHECK(photos[3].filename() == "KC_20261128_090000.jpg");
}

TEST_CASE("a missing folder has no photos") {
  const TempDir dir;
  CHECK(kcam::photo::list_photos(dir.path() / "missing").empty());
}

TEST_CASE("a poster with an .mp4 beside it is a video") {
  const TempDir dir;
  const fs::path poster = dir.path() / "GB_20261212_120000.jpg";
  touch(poster);
  CHECK(kcam::photo::video_for(poster) == dir.path() / "GB_20261212_120000.mp4");
  CHECK_FALSE(kcam::photo::has_video(poster));  // no video yet
  touch(dir.path() / "GB_20261212_120000.mp4");
  CHECK(kcam::photo::has_video(poster));
  // A plain photo (no sibling .mp4) is not a video.
  const fs::path plain = dir.path() / "GB_20261212_130000.jpg";
  touch(plain);
  CHECK_FALSE(kcam::photo::has_video(plain));
}

TEST_CASE("a 2 MP photo is decoded at 1/8 for a 144x108 preview") {
  const TempDir dir;
  const fs::path path = orange_jpeg(dir.path(), 1640, 1232);

  const auto preview = kcam::photo::read_preview(path, 144, 108);

  REQUIRE(std::holds_alternative<Frame>(preview));
  const Frame& frame = std::get<Frame>(preview);
  CHECK(frame.size.width == 205);  // ceil(1640 / 8)
  CHECK(frame.size.height == 154);
  REQUIRE(frame.bytes.size() == 205U * 154U * 2U);
  const unsigned pixel = pixel565(frame, 205U * 77U + 100U);
  CHECK((pixel >> 11U) >= 28);         // red 240
  CHECK(((pixel >> 5U) & 63U) >= 32);  // green 140
  CHECK((pixel & 31U) <= 6);           // blue 30
}

TEST_CASE("a small photo is not scaled below the requested size") {
  const TempDir dir;
  const auto preview = kcam::photo::read_preview(orange_jpeg(dir.path(), 160, 120), 144, 108);
  REQUIRE(std::holds_alternative<Frame>(preview));
  CHECK(std::get<Frame>(preview).size.width == 160);
}

TEST_CASE("a damaged or missing photo gives an error") {
  const TempDir dir;
  const fs::path broken = dir.path() / "broken.jpg";
  std::ofstream(broken) << "not a jpeg";
  CHECK(std::holds_alternative<std::string>(kcam::photo::read_preview(broken, 144, 108)));
  CHECK(std::holds_alternative<std::string>(
      kcam::photo::read_preview(dir.path() / "missing.jpg", 144, 108)));
}
