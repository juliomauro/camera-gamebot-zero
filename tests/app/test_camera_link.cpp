// SPDX-License-Identifier: MIT
//
// The camera link with the fake camera: viewfinder, photos saved with the look, failures.

#include <doctest/doctest.h>

#include <ctime>
#include <fstream>
#include <memory>

#include "app/camera_link.h"
#include "camera/fake_camera_backend.h"
#include "looks/look_library.h"
#include "support/lvgl_test.h"
#include "support/temp_dir.h"
#include "support/test_paths.h"
#include "viewmodel/camera_viewmodel.h"

namespace fs = std::filesystem;
using app::CameraLink;
using kcam::camera::Frame;
using kcam::camera::testing::FakeCameraBackend;
using kcam::camera::testing::FakeCameraScript;
using kcam::camera::testing::StillMode;
using viewmodel::CameraViewModel;
using viewmodel::Key;

namespace {

std::tm fixed_time() {
  std::tm when{};
  when.tm_year = 2026 - 1900;
  when.tm_mon  = 10;
  when.tm_mday = 29;
  when.tm_hour = 12;
  return when;
}

struct Link : WithLvgl {
  Link() { camera.set_looks(kcam::looks::load_looks({builtin_looks_dir()}).looks); }
  std::unique_ptr<FakeCameraBackend> backend() const {
    return std::make_unique<FakeCameraBackend>(script);
  }
  std::string status() { return text(camera.status_subject()); }
  void shoot() {
    camera.press(Key::SIX);
    camera.wait_for_photo();
  }

  std::shared_ptr<FakeCameraScript> script = std::make_shared<FakeCameraScript>();
  CameraViewModel camera{7};
  TempDir photos;
};

}  // namespace

TEST_CASE("without a camera nothing is connected and the shutter says so") {
  Link l;
  const CameraLink link(l.camera, nullptr, l.photos.path(), fixed_time);
  CHECK_FALSE(link.running());
  CHECK(l.camera.viewfinder() == nullptr);
  l.camera.press(Key::SIX);
  CHECK(l.status() == "No camera");
}

TEST_CASE("a camera that will not start is like no camera") {
  Link l;
  l.script->start_error = "busy";
  const CameraLink link(l.camera, l.backend(), l.photos.path(), fixed_time);
  CHECK_FALSE(link.running());
  CHECK(l.camera.viewfinder() == nullptr);
  l.camera.press(Key::SIX);
  CHECK(l.status() == "No camera");
}

TEST_CASE("a running camera feeds the viewfinder") {
  Link l;
  const CameraLink link(l.camera, l.backend(), l.photos.path(), fixed_time);
  REQUIRE(link.running());
  REQUIRE(l.camera.viewfinder() != nullptr);
  l.script->send_preview(Frame{{2, 1}, {1, 2, 3, 4}});
  Frame out;
  REQUIRE(l.camera.viewfinder()->take(out));
  CHECK(out.bytes == std::vector<std::uint8_t>{1, 2, 3, 4});
}

TEST_CASE("a photo is saved in the folder, named from the clock") {
  Link l;
  const CameraLink link(l.camera, l.backend(), l.photos / "new", fixed_time);
  l.shoot();
  CHECK(l.status() == "Saved");
  CHECK(fs::exists(l.photos / "new" / "KC_20261129_120000.jpg"));
  l.shoot();
  CHECK(fs::exists(l.photos / "new" / "KC_20261129_120000_2.jpg"));
}

TEST_CASE("a camera error and a save error say so, briefly") {
  Link l;
  l.script->still_mode = StillMode::ERROR;
  {
    const CameraLink link(l.camera, l.backend(), l.photos.path(), fixed_time);
    l.shoot();
    CHECK(l.status() == "Camera error");
  }
  Link m;
  std::ofstream(m.photos / "file") << "x";
  const CameraLink link(m.camera, m.backend(), m.photos / "file" / "photos", fixed_time);
  m.shoot();
  CHECK(m.status() == "Not saved");
}

TEST_CASE("closing the link finishes the photo, then disconnects the camera page") {
  Link l;
  l.script->still_mode = StillMode::DELAYED;
  {
    const CameraLink link(l.camera, l.backend(), l.photos.path(), fixed_time);
    l.camera.press(Key::SIX);
    CHECK(l.camera.photo_in_progress());
  }
  CHECK_FALSE(l.camera.photo_in_progress());
  CHECK(l.status() == "Saved");
  CHECK(l.camera.viewfinder() == nullptr);
  CHECK(l.script->stopped);
  l.camera.press(Key::SIX);
  CHECK(l.status() == "No camera");
}
