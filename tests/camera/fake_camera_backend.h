// SPDX-License-Identifier: MIT
//
// A scriptable camera backend for tests. It honours the CameraBackend contract,
// including "no callback runs after stop() returns".

#pragma once

#include <chrono>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <utility>

#include "camera/camera_backend.h"

namespace kcam::camera::testing {

enum class StillMode {
  IMMEDIATE,  // deliver the frame inside request_still()
  DELAYED,    // deliver the frame from another thread after `delay`
  NEVER,      // keep the callback and never call it (a hung camera)
  ERROR,      // deliver an error message
};

// Shared between the test and the backend, which the session owns.
struct FakeCameraScript {
  std::optional<std::string> configure_error;
  std::optional<std::string> start_error;
  std::optional<std::string> request_error;
  StillMode still_mode = StillMode::IMMEDIATE;
  std::chrono::milliseconds delay{20};
  Frame frame{{4, 2}, std::vector<std::uint8_t>(12, 7)};

  int configure_calls = 0;
  int start_calls     = 0;
  int request_calls   = 0;
  int stop_calls      = 0;
  std::optional<CameraConfig> configured_with;
  CameraBackend::StillCallback kept_callback;  // set in NEVER mode
  CameraBackend::PreviewCallback preview;      // set by start()
  bool stopped = false;

  // Simulates a viewfinder frame; like a real camera, nothing arrives after stop().
  void send_preview(const Frame& viewfinder_frame) const {
    if (preview && !stopped) {
      preview(viewfinder_frame);
    }
  }
};

class FakeCameraBackend : public CameraBackend {
 public:
  explicit FakeCameraBackend(std::shared_ptr<FakeCameraScript> script)
      : script_(std::move(script)) {}
  ~FakeCameraBackend() override { join_(); }
  FakeCameraBackend(const FakeCameraBackend&)            = delete;
  FakeCameraBackend& operator=(const FakeCameraBackend&) = delete;
  FakeCameraBackend(FakeCameraBackend&&)                 = delete;
  FakeCameraBackend& operator=(FakeCameraBackend&&)      = delete;

  std::optional<std::string> configure(const CameraConfig& config) override {
    ++script_->configure_calls;
    script_->configured_with = config;
    return script_->configure_error;
  }

  std::optional<std::string> start(PreviewCallback on_preview) override {
    ++script_->start_calls;
    script_->preview = std::move(on_preview);
    return script_->start_error;
  }

  std::optional<std::string> request_still(StillCallback done) override {
    ++script_->request_calls;
    if (script_->request_error) {
      return script_->request_error;
    }
    switch (script_->still_mode) {
      case StillMode::IMMEDIATE:
        done(script_->frame);
        break;
      case StillMode::DELAYED:
        join_();
        worker_ =
            std::thread([done = std::move(done), frame = script_->frame, delay = script_->delay] {
              std::this_thread::sleep_for(delay);
              done(frame);
            });
        break;
      case StillMode::NEVER:
        script_->kept_callback = std::move(done);
        break;
      case StillMode::ERROR:
        done(std::string("sensor error"));
        break;
    }
    return std::nullopt;
  }

  void stop() noexcept override {
    ++script_->stop_calls;
    script_->stopped = true;
    join_();
  }

 private:
  void join_() {
    if (worker_.joinable()) {
      worker_.join();
    }
  }

  std::shared_ptr<FakeCameraScript> script_;
  std::thread worker_;
};

}  // namespace kcam::camera::testing
