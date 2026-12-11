// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <chrono>
#include <memory>
#include <string>
#include <variant>

#include "camera/camera_session.h"
#include "camera/fake_camera_backend.h"

using kcam::camera::CameraConfig;
using kcam::camera::CameraSession;
using kcam::camera::DEFAULT_CONFIG;
using kcam::camera::Frame;
using kcam::camera::SessionState;
using kcam::camera::StillResult;
using kcam::camera::testing::FakeCameraBackend;
using kcam::camera::testing::FakeCameraScript;
using kcam::camera::testing::StillMode;
using std::chrono::milliseconds;

namespace {

struct Rig {
  std::shared_ptr<FakeCameraScript> script = std::make_shared<FakeCameraScript>();
  std::unique_ptr<CameraSession> session;

  void create() {
    session = std::make_unique<CameraSession>(std::make_unique<FakeCameraBackend>(script),
                                              DEFAULT_CONFIG);
  }
};

bool is_error(const StillResult& result) { return std::holds_alternative<std::string>(result); }

}  // namespace

TEST_CASE("starting configures the camera once and starts it") {
  Rig rig;
  rig.create();

  CHECK_FALSE(rig.session->start().has_value());

  CHECK(rig.session->state() == SessionState::RUNNING);
  CHECK(rig.script->configure_calls == 1);
  CHECK(rig.script->start_calls == 1);
  REQUIRE(rig.script->configured_with.has_value());
  const CameraConfig configured = rig.script->configured_with.value_or(CameraConfig{});
  CHECK(configured.still.width == 1640);
  CHECK(configured.still.height == 1232);
}

TEST_CASE("a session can only be started once: the camera is never reconfigured") {
  Rig rig;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  CHECK(rig.session->start().has_value());
  CHECK(rig.script->configure_calls == 1);
  CHECK(rig.session->state() == SessionState::RUNNING);
}

TEST_CASE("a configure failure is reported and releases the camera") {
  Rig rig;
  rig.script->configure_error = "not enough camera memory";
  rig.create();

  const auto error = rig.session->start();

  REQUIRE(error.has_value());
  CHECK(error.value_or("").find("not enough camera memory") != std::string::npos);
  CHECK(rig.session->state() == SessionState::FAILED);
  CHECK(rig.session->failure().find("not enough camera memory") != std::string::npos);
  CHECK(rig.script->start_calls == 0);
  CHECK(rig.script->stop_calls == 1);
}

TEST_CASE("a start failure is reported and releases the camera") {
  Rig rig;
  rig.script->start_error = "camera busy";
  rig.create();

  const auto error = rig.session->start();

  REQUIRE(error.has_value());
  CHECK(rig.session->state() == SessionState::FAILED);
  CHECK(rig.script->stop_calls == 1);
}

TEST_CASE("capturing before starting is refused without touching the camera") {
  Rig rig;
  rig.create();

  CHECK(is_error(rig.session->capture_still(milliseconds(100))));
  CHECK(rig.script->request_calls == 0);
}

TEST_CASE("a delivered still is returned") {
  Rig rig;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  const StillResult result = rig.session->capture_still(milliseconds(1000));

  REQUIRE(std::holds_alternative<Frame>(result));
  CHECK(std::get<Frame>(result).size.width == 4);
  CHECK(std::get<Frame>(result).bytes.size() == 12);
}

TEST_CASE("a still delivered from another thread before the deadline is returned") {
  Rig rig;
  rig.script->still_mode = StillMode::DELAYED;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  CHECK(std::holds_alternative<Frame>(rig.session->capture_still(milliseconds(5000))));
  CHECK(rig.session->state() == SessionState::RUNNING);
}

TEST_CASE("a camera that never answers times out, fails the session and is released") {
  Rig rig;
  rig.script->still_mode = StillMode::NEVER;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  const auto begin         = std::chrono::steady_clock::now();
  const StillResult result = rig.session->capture_still(milliseconds(50));
  const auto elapsed       = std::chrono::steady_clock::now() - begin;

  CHECK(is_error(result));
  CHECK(elapsed >= milliseconds(50));
  CHECK(elapsed < milliseconds(2000));
  CHECK(rig.session->state() == SessionState::FAILED);
  CHECK_FALSE(rig.session->failure().empty());
  CHECK(rig.script->stop_calls == 1);
  CHECK(is_error(rig.session->capture_still(milliseconds(50))));
  CHECK(rig.script->request_calls == 1);
}

TEST_CASE("a still that arrives after the timeout is ignored safely") {
  Rig rig;
  rig.script->still_mode = StillMode::NEVER;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());
  REQUIRE(is_error(rig.session->capture_still(milliseconds(20))));
  REQUIRE(rig.script->kept_callback);

  rig.script->kept_callback(Frame{{1, 1}, {1, 2, 3}});  // late: must not crash or revive

  CHECK(rig.session->state() == SessionState::FAILED);
  rig.session.reset();
  rig.script->kept_callback(Frame{{1, 1}, {1, 2, 3}});  // even after the session is gone
}

TEST_CASE("a capture error is returned and the session keeps running") {
  Rig rig;
  rig.script->still_mode = StillMode::ERROR;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  const StillResult result = rig.session->capture_still(milliseconds(1000));

  REQUIRE(is_error(result));
  CHECK(std::get<std::string>(result).find("sensor error") != std::string::npos);
  CHECK(rig.session->state() == SessionState::RUNNING);
}

TEST_CASE("a refused request is returned and the session keeps running") {
  Rig rig;
  rig.script->request_error = "busy";
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  CHECK(is_error(rig.session->capture_still(milliseconds(1000))));
  CHECK(rig.session->state() == SessionState::RUNNING);
}

TEST_CASE("stopping releases the camera exactly once, however often it is called") {
  Rig rig;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  rig.session->stop();
  rig.session->stop();
  CHECK(rig.session->state() == SessionState::STOPPED);
  CHECK(is_error(rig.session->capture_still(milliseconds(50))));
  rig.session.reset();

  CHECK(rig.script->stop_calls == 1);
}

TEST_CASE("destroying a running session releases the camera") {
  Rig rig;
  rig.create();
  REQUIRE_FALSE(rig.session->start().has_value());

  rig.session.reset();

  CHECK(rig.script->stop_calls == 1);
}

TEST_CASE("stopping a failed session keeps the failure") {
  Rig rig;
  rig.script->configure_error = "no camera";
  rig.create();
  REQUIRE(rig.session->start().has_value());

  rig.session->stop();

  CHECK(rig.session->state() == SessionState::FAILED);
  CHECK(rig.session->failure().find("no camera") != std::string::npos);
  rig.session.reset();
  CHECK(rig.script->stop_calls == 1);
}

TEST_CASE("viewfinder frames reach the preview callback") {
  Rig rig;
  rig.create();
  int frames = 0;
  REQUIRE_FALSE(rig.session->start([&frames](const Frame&) { ++frames; }).has_value());

  rig.script->send_preview(Frame{{2, 1}, {0, 0, 0, 0}});
  rig.script->send_preview(Frame{{2, 1}, {0, 0, 0, 0}});

  CHECK(frames == 2);
}
