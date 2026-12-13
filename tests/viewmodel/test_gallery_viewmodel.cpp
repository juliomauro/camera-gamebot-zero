// SPDX-License-Identifier: MIT
//
// The gallery page: browsing, full screen and deleting photos.

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "viewmodel/gallery_viewmodel.h"

namespace fs = std::filesystem;
using viewmodel::GalleryViewModel;
using viewmodel::Key;

namespace {

constexpr const char* CONFIRM_DELETE = "Click again\nto delete";

// A gallery opened on a folder of `count` photos; photo 1 is the oldest.
struct Gallery {
  explicit Gallery(int count) {
    ensure_lvgl();
    for (int i = 1; i <= count; ++i) {
      add(i);
    }
    vm.open(dir.path());
  }
  void add(int i) const { std::ofstream(dir / name(i)) << "x"; }
  static std::string name(int i) { return "KC_2026112" + std::to_string(i) + "_120000.jpg"; }
  std::string position() { return text(vm.position_subject()); }
  bool fullscreen() { return number(vm.fullscreen_subject()) != 0; }
  std::string photo() const {
    return vm.photo() != nullptr ? vm.photo()->filename().string() : std::string();
  }
  std::ptrdiff_t files() const {
    return std::distance(fs::directory_iterator(dir.path()), fs::directory_iterator{});
  }

  TempDir dir;
  GalleryViewModel vm;
};

}  // namespace

TEST_CASE("the gallery page opens on the newest photo") {
  Gallery gallery(3);
  CHECK(gallery.position() == "1/3");
  CHECK(gallery.photo() == Gallery::name(3));
  CHECK_FALSE(gallery.fullscreen());
}

TEST_CASE("an empty or missing folder says there are no photos") {
  Gallery gallery(0);
  CHECK(gallery.position() == "No photos");
  CHECK(gallery.vm.photo() == nullptr);

  gallery.vm.open(gallery.dir / "missing");
  CHECK(gallery.position() == "No photos");
}

TEST_CASE("5 and 7 move between photos and stop at both ends") {
  Gallery gallery(3);
  gallery.vm.press(Key::FIVE);  // already the newest
  CHECK(gallery.position() == "1/3");
  gallery.vm.press(Key::SEVEN);
  CHECK(gallery.position() == "2/3");
  gallery.vm.press(Key::SEVEN);
  gallery.vm.press(Key::SEVEN);  // stops at the oldest
  CHECK(gallery.position() == "3/3");
  CHECK(gallery.photo() == Gallery::name(1));
  gallery.vm.press(Key::FIVE);
  CHECK(gallery.position() == "2/3");
}

TEST_CASE("opening again shows new photos and starts over") {
  Gallery gallery(1);
  gallery.vm.press(Key::SIX);
  gallery.vm.press(Key::EIGHT);
  gallery.add(2);

  gallery.vm.open(gallery.dir.path());

  CHECK(gallery.position() == "1/2");
  CHECK(gallery.photo() == Gallery::name(2));
  CHECK_FALSE(gallery.fullscreen());
  gallery.vm.press(Key::EIGHT);  // a fresh question, not a confirmation
  CHECK(gallery.files() == 2);
}

TEST_CASE("6 shows the photo full screen, and 5 and 7 still browse") {
  Gallery gallery(3);
  gallery.vm.press(Key::SIX);
  CHECK(gallery.fullscreen());

  gallery.vm.press(Key::SEVEN);
  CHECK(gallery.fullscreen());
  CHECK(gallery.position() == "2/3");
  gallery.vm.press(Key::FIVE);
  CHECK(gallery.position() == "1/3");
}

TEST_CASE("in full screen any other key only leaves full screen") {
  Gallery gallery(2);
  for (const Key key : {Key::SIX, Key::EIGHT, Key::FOUR, Key::ESCAPE}) {
    gallery.vm.press(Key::SIX);
    REQUIRE(gallery.fullscreen());
    gallery.vm.press(key);
    CHECK_FALSE(gallery.fullscreen());
    CHECK(gallery.position() == "1/2");  // no delete was asked
  }
}

TEST_CASE("an empty gallery has nothing to show full screen or to delete") {
  Gallery gallery(0);
  gallery.vm.press(Key::SIX);
  CHECK_FALSE(gallery.fullscreen());
  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.position() == "No photos");
  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.position() == "No photos");
}

TEST_CASE("8 asks, and 8 again deletes the photo") {
  Gallery gallery(2);
  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.position() == CONFIRM_DELETE);
  CHECK(gallery.files() == 2);

  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.files() == 1);
  CHECK_FALSE(fs::exists(gallery.dir / Gallery::name(2)));
  CHECK(gallery.position() == "1/1");
  CHECK(gallery.photo() == Gallery::name(1));

  gallery.vm.press(Key::EIGHT);
  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.position() == "No photos");
  CHECK(gallery.files() == 0);
}

TEST_CASE("deleting a video's poster takes its .mp4 too") {
  Gallery gallery(2);
  const fs::path poster = gallery.dir / Gallery::name(2);  // the newest, shown first
  const fs::path video  = fs::path(poster).replace_extension(".mp4");
  std::ofstream(video) << "mp4";
  CHECK(gallery.files() == 3);  // two posters and one video

  gallery.vm.press(Key::EIGHT);
  gallery.vm.press(Key::EIGHT);
  CHECK_FALSE(fs::exists(poster));
  CHECK_FALSE(fs::exists(video));
  CHECK(gallery.files() == 1);  // only the other poster remains
}

TEST_CASE("deleting the oldest photo shows the one before it") {
  Gallery gallery(3);
  gallery.vm.press(Key::SEVEN);
  gallery.vm.press(Key::SEVEN);
  gallery.vm.press(Key::EIGHT);
  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.position() == "2/2");
  CHECK(gallery.photo() == Gallery::name(2));
}

TEST_CASE("any other key cancels a delete, and does nothing else") {
  Gallery gallery(2);
  for (const Key key : {Key::FIVE, Key::SIX, Key::SEVEN, Key::FOUR}) {
    gallery.vm.press(Key::EIGHT);
    gallery.vm.press(key);
    CHECK(gallery.position() == "1/2");
    CHECK_FALSE(gallery.fullscreen());
  }
  gallery.vm.press(Key::EIGHT);  // asking again starts over
  CHECK(gallery.position() == CONFIRM_DELETE);
  gallery.vm.press(Key::SEVEN);
  CHECK(gallery.files() == 2);
}

TEST_CASE("cancel ends full screen or a pending delete, and says if there was one") {
  Gallery gallery(2);
  CHECK_FALSE(gallery.vm.cancel());

  gallery.vm.press(Key::SIX);
  CHECK(gallery.vm.cancel());
  CHECK_FALSE(gallery.fullscreen());

  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.vm.cancel());
  CHECK(gallery.position() == "1/2");
  CHECK_FALSE(gallery.vm.cancel());
  CHECK(gallery.files() == 2);
}

TEST_CASE("a photo that cannot be deleted stays, and the gallery says so") {
  Gallery gallery(1);
  // Something that cannot be removed where the photo was, even by root: a folder with a file.
  fs::remove(gallery.dir / Gallery::name(1));
  fs::create_directories(gallery.dir / Gallery::name(1));
  std::ofstream(gallery.dir / Gallery::name(1) / "inside") << "x";

  gallery.vm.press(Key::EIGHT);
  gallery.vm.press(Key::EIGHT);

  CHECK(gallery.position() == "Not deleted");
  CHECK(gallery.photo() == Gallery::name(1));
  gallery.vm.press(Key::FIVE);
  CHECK(gallery.position() == "1/1");
}

TEST_CASE("a photo already gone from the card is simply dropped") {
  Gallery gallery(2);
  fs::remove(gallery.dir / Gallery::name(2));
  gallery.vm.press(Key::EIGHT);
  gallery.vm.press(Key::EIGHT);
  CHECK(gallery.position() == "1/1");
  CHECK(gallery.photo() == Gallery::name(1));
}

TEST_CASE("the app's own keys do nothing to the gallery page") {
  Gallery gallery(2);
  gallery.vm.press(Key::SEVEN);
  for (const Key key : {Key::FOUR, Key::ESCAPE, Key::HELP, Key::SCREENSHOT}) {
    gallery.vm.press(key);
  }
  CHECK(gallery.position() == "2/2");
  CHECK_FALSE(gallery.fullscreen());
}
