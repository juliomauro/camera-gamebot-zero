// SPDX-License-Identifier: MIT
//
// Contract tests for the real camera. They run on a CardputerZero, with the camera free.

#include <doctest/doctest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <thread>
#include <variant>

#include "camera/camera_session.h"
#include "camera/latest_frame.h"
#include "camera/libcamera_backend.h"

using kcam::camera::CameraSession;
using kcam::camera::DEFAULT_CONFIG;
using kcam::camera::Frame;
using kcam::camera::LatestFrame;
using kcam::camera::make_libcamera_backend;
using kcam::camera::SessionState;
using kcam::camera::StillResult;
using std::chrono::milliseconds;

namespace {

constexpr milliseconds STILL_TIMEOUT{5000};
constexpr std::size_t STILL_WIDTH  = 1640;
constexpr std::size_t STILL_HEIGHT = 1232;
constexpr std::size_t I420_BYTES   = STILL_WIDTH * STILL_HEIGHT * 3 / 2;

std::string error_of(const StillResult& result) {
  const auto* error = std::get_if<std::string>(&result);
  return error != nullptr ? *error : std::string();
}

}  // namespace

TEST_CASE("the camera accepts Keychain Camera's configuration") {
  const auto backend = make_libcamera_backend();
  const auto error   = backend->configure(DEFAULT_CONFIG);
  CHECK_MESSAGE(!error.has_value(), error.value_or(""));
  backend->stop();
}

TEST_CASE("a still arrives at 2 MP as packed I420 and shows a real image") {
  CameraSession session(make_libcamera_backend(), DEFAULT_CONFIG);
  const auto start_error = session.start();
  REQUIRE_MESSAGE(!start_error.has_value(), start_error.value_or(""));

  const StillResult result = session.capture_still(STILL_TIMEOUT);
  REQUIRE_MESSAGE(std::holds_alternative<Frame>(result), error_of(result));
  const Frame& frame = std::get<Frame>(result);

  CHECK(frame.size.width == static_cast<int>(STILL_WIDTH));
  CHECK(frame.size.height == static_cast<int>(STILL_HEIGHT));
  REQUIRE(frame.bytes.size() == I420_BYTES);
  // A real scene is never a flat grey: the luma plane must have some contrast.
  const auto luma_end =
      frame.bytes.begin() + static_cast<std::ptrdiff_t>(STILL_WIDTH * STILL_HEIGHT);
  const auto [lowest, highest] = std::minmax_element(frame.bytes.begin(), luma_end);
  CHECK(*highest - *lowest > 10);

  // For a visual check: KCAM_SAVE_STILL=/path/photo.yuv saves the raw I420 frame.
  if (const char* path = std::getenv("KCAM_SAVE_STILL")) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(frame.bytes.data()),
              static_cast<std::streamsize>(frame.bytes.size()));
    CHECK(out.good());
  }
}

TEST_CASE("several stills in a row work without reconfiguring") {
  CameraSession session(make_libcamera_backend(), DEFAULT_CONFIG);
  REQUIRE_FALSE(session.start().has_value());
  for (int i = 0; i < 3; ++i) {
    CAPTURE(i);
    const StillResult result = session.capture_still(STILL_TIMEOUT);
    CHECK_MESSAGE(std::holds_alternative<Frame>(result), error_of(result));
  }
  CHECK(session.state() == SessionState::RUNNING);
}

TEST_CASE("the camera can be opened again after a session ends") {
  for (int round = 0; round < 2; ++round) {
    CAPTURE(round);
    CameraSession session(make_libcamera_backend(), DEFAULT_CONFIG);
    REQUIRE_FALSE(session.start().has_value());
    CHECK(std::holds_alternative<Frame>(session.capture_still(STILL_TIMEOUT)));
  }
}

TEST_CASE("stop is safe in every state and can be repeated") {
  make_libcamera_backend()->stop();  // never configured

  const auto configured = make_libcamera_backend();
  REQUIRE_FALSE(configured->configure(DEFAULT_CONFIG).has_value());
  configured->stop();
  configured->stop();

  const auto running = make_libcamera_backend();
  REQUIRE_FALSE(running->configure(DEFAULT_CONFIG).has_value());
  REQUIRE_FALSE(running->start({}).has_value());
  running->stop();
  running->stop();
}

TEST_CASE("requests are refused before start and after stop") {
  const auto backend = make_libcamera_backend();
  CHECK(backend->request_still([](const StillResult&) {}).has_value());
  REQUIRE_FALSE(backend->configure(DEFAULT_CONFIG).has_value());
  CHECK(backend->request_still([](const StillResult&) {}).has_value());
  REQUIRE_FALSE(backend->start({}).has_value());
  backend->stop();
  CHECK(backend->request_still([](const StillResult&) {}).has_value());
}

TEST_CASE("no callback runs once stop has returned") {
  const auto backend = make_libcamera_backend();
  REQUIRE_FALSE(backend->configure(DEFAULT_CONFIG).has_value());
  REQUIRE_FALSE(backend->start({}).has_value());
  auto calls = std::make_shared<std::atomic<int>>(0);
  REQUIRE_FALSE(backend->request_still([calls](const StillResult&) { ++*calls; }).has_value());

  backend->stop();  // stops while the still is in flight
  const int after_stop = calls->load();
  std::this_thread::sleep_for(milliseconds(500));

  CHECK(calls->load() == after_stop);
}

namespace {

constexpr std::size_t PREVIEW_BYTES = 144 * 108 * 2;

// Waits until `count` reaches `wanted` or two seconds pass.
bool wait_for(const std::atomic<int>& count, int wanted) {
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
  while (count.load() < wanted && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(milliseconds(10));
  }
  return count.load() >= wanted;
}

}  // namespace

TEST_CASE("viewfinder frames stream at the configured size as packed RGB565") {
  auto frames = std::make_shared<std::atomic<int>>(0);
  auto latest = std::make_shared<LatestFrame>();
  CameraSession session(make_libcamera_backend(), DEFAULT_CONFIG);
  REQUIRE_FALSE(session
                    .start([frames, latest](const Frame& frame) {
                      latest->put(frame);
                      ++*frames;
                    })
                    .has_value());

  REQUIRE(wait_for(*frames, 10));
  Frame frame;
  REQUIRE(latest->take(frame));
  CHECK(frame.size.width == 144);
  CHECK(frame.size.height == 108);
  CHECK(frame.bytes.size() == PREVIEW_BYTES);

  // For a visual check: KCAM_SAVE_PREVIEW=/path/frame.rgb565 saves the raw frame.
  if (const char* path = std::getenv("KCAM_SAVE_PREVIEW")) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(frame.bytes.data()),
              static_cast<std::streamsize>(frame.bytes.size()));
    CHECK(out.good());
  }
}

TEST_CASE("stills work while the viewfinder streams, and it keeps streaming") {
  auto frames = std::make_shared<std::atomic<int>>(0);
  CameraSession session(make_libcamera_backend(), DEFAULT_CONFIG);
  REQUIRE_FALSE(session.start([frames](const Frame&) { ++*frames; }).has_value());
  REQUIRE(wait_for(*frames, 5));

  const StillResult result = session.capture_still(STILL_TIMEOUT);
  CHECK_MESSAGE(std::holds_alternative<Frame>(result), error_of(result));

  const int after_still = frames->load();
  CHECK(wait_for(*frames, after_still + 5));
}

TEST_CASE("no viewfinder frame arrives once stop has returned") {
  auto frames        = std::make_shared<std::atomic<int>>(0);
  const auto backend = make_libcamera_backend();
  REQUIRE_FALSE(backend->configure(DEFAULT_CONFIG).has_value());
  REQUIRE_FALSE(backend->start([frames](const Frame&) { ++*frames; }).has_value());
  REQUIRE(wait_for(*frames, 3));

  backend->stop();
  const int after_stop = frames->load();
  std::this_thread::sleep_for(milliseconds(300));

  CHECK(frames->load() == after_stop);
}
