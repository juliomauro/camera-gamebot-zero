// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <filesystem>
#include <vector>

#include "ui/gallery.h"

using kcam::ui::Gallery;

namespace {

Gallery three_photos() {
  Gallery gallery;
  gallery.set_photos({"c.jpg", "b.jpg", "a.jpg"});  // newest first
  return gallery;
}

}  // namespace

TEST_CASE("an empty gallery says nothing") {
  Gallery gallery;
  CHECK(gallery.empty());
  CHECK(gallery.position().empty());
  gallery.older();
  gallery.newer();
  CHECK(gallery.empty());
}

TEST_CASE("the gallery opens on the newest photo") {
  const Gallery gallery = three_photos();
  REQUIRE_FALSE(gallery.empty());
  CHECK(gallery.current() == "c.jpg");
  CHECK(gallery.position() == "1/3");
}

TEST_CASE("older and newer move through the photos and stop at the ends") {
  Gallery gallery = three_photos();
  REQUIRE_FALSE(gallery.empty());

  gallery.newer();  // already the newest
  CHECK(gallery.current() == "c.jpg");
  gallery.older();
  gallery.older();
  CHECK(gallery.current() == "a.jpg");
  CHECK(gallery.position() == "3/3");
  gallery.older();  // already the oldest
  CHECK(gallery.current() == "a.jpg");
  gallery.newer();
  CHECK(gallery.position() == "2/3");
}

TEST_CASE("new photos reset the gallery to the newest one") {
  Gallery gallery = three_photos();
  gallery.older();
  gallery.set_photos({"d.jpg", "c.jpg"});
  REQUIRE_FALSE(gallery.empty());
  CHECK(gallery.current() == "d.jpg");
  CHECK(gallery.position() == "1/2");
}

TEST_CASE("removing a photo shows the next older one, or the new oldest") {
  Gallery gallery = three_photos();
  gallery.older();
  gallery.remove_current();  // b.jpg
  REQUIRE_FALSE(gallery.empty());
  CHECK(gallery.current() == "a.jpg");
  CHECK(gallery.position() == "2/2");

  gallery.remove_current();  // a.jpg, the oldest
  REQUIRE_FALSE(gallery.empty());
  CHECK(gallery.current() == "c.jpg");
  CHECK(gallery.position() == "1/1");

  gallery.remove_current();
  CHECK(gallery.empty());
  gallery.remove_current();  // nothing left: nothing happens
  CHECK(gallery.empty());
}
