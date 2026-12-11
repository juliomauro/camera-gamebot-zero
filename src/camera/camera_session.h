// SPDX-License-Identifier: MIT
//
// Owns a camera backend and enforces Keychain Camera's camera rules:
// configure once, report every failure, never wait without a deadline, release once.

#pragma once

#include <chrono>
#include <memory>
#include <optional>
#include <string>

#include "camera/camera_backend.h"

namespace kcam::camera {

enum class SessionState {
  IDLE,     // created, not started yet
  RUNNING,  // configured and streaming
  FAILED,   // a fatal error happened; see failure()
  STOPPED,  // stopped on request
};

// Not thread-safe: call it from one thread. Backend callbacks may arrive on any thread.
class CameraSession {
 public:
  CameraSession(std::unique_ptr<CameraBackend> backend, CameraConfig config);
  ~CameraSession();  // stops the camera

  CameraSession(const CameraSession&)            = delete;
  CameraSession& operator=(const CameraSession&) = delete;
  CameraSession(CameraSession&&)                 = delete;
  CameraSession& operator=(CameraSession&&)      = delete;

  // Configures and starts the camera; viewfinder frames go to `on_preview` (may be empty) on
  // the camera's thread until the camera is released. Only possible once, from IDLE. On
  // failure the camera is released, the session is FAILED and the error is returned.
  std::optional<std::string> start(CameraBackend::PreviewCallback on_preview = {});

  // Takes one still, waiting at most `timeout`. Only possible while RUNNING. If the camera
  // does not answer in time it is released and the session becomes FAILED. A capture error
  // reported by the camera is returned and the session keeps running.
  StillResult capture_still(std::chrono::milliseconds timeout);

  // Releases the camera. Safe to call any number of times; a FAILED session stays FAILED.
  void stop() noexcept;

  SessionState state() const;
  const std::string& failure() const;  // empty unless FAILED

 private:
  std::string fail_(std::string message);  // enters FAILED, releases, returns the message
  void release_() noexcept;                // stops the backend exactly once

  std::unique_ptr<CameraBackend> backend_;
  CameraConfig config_;
  SessionState state_ = SessionState::IDLE;
  std::string failure_;
  bool released_ = false;
};

}  // namespace kcam::camera
