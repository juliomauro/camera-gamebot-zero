// SPDX-License-Identifier: MIT

#include "camera/camera_session.h"

#include <cassert>
#include <condition_variable>
#include <mutex>
#include <utility>

namespace kcam::camera {
namespace {

// The result slot of one capture. The backend callback holds it by shared_ptr, so a
// callback that arrives late writes into a slot nobody reads instead of freed memory.
struct PendingStill {
  std::mutex mutex;
  std::condition_variable ready;
  std::optional<StillResult> result;
};

}  // namespace

CameraSession::CameraSession(std::unique_ptr<CameraBackend> backend, CameraConfig config)
    : backend_(std::move(backend)),
      config_(config) {
  assert(backend_ != nullptr);
}

CameraSession::~CameraSession() { stop(); }

std::optional<std::string> CameraSession::start(CameraBackend::PreviewCallback on_preview) {
  if (state_ != SessionState::IDLE) {
    return std::string("the camera can only be started once");
  }
  if (auto error = backend_->configure(config_)) {
    return fail_("camera configuration failed: " + *error);
  }
  if (auto error = backend_->start(std::move(on_preview))) {
    return fail_("camera start failed: " + *error);
  }
  state_ = SessionState::RUNNING;
  return std::nullopt;
}

StillResult CameraSession::capture_still(std::chrono::milliseconds timeout) {
  if (state_ != SessionState::RUNNING) {
    return std::string("the camera is not running");
  }

  auto pending = std::make_shared<PendingStill>();
  auto refused = backend_->request_still([pending](StillResult result) {
    {
      const std::scoped_lock lock(pending->mutex);
      if (pending->result.has_value()) {
        return;  // the contract says once; ignore anything more
      }
      pending->result = std::move(result);
    }
    pending->ready.notify_one();
  });
  if (refused) {
    return "the camera refused the photo: " + *refused;
  }

  std::unique_lock<std::mutex> lock(pending->mutex);
  pending->ready.wait_for(lock, timeout, [&pending] { return pending->result.has_value(); });
  if (!pending->result.has_value()) {
    lock.unlock();
    return fail_("the camera did not deliver a photo within " + std::to_string(timeout.count()) +
                 " ms");
  }
  return std::move(*pending->result);
}

void CameraSession::stop() noexcept {
  release_();
  if (state_ != SessionState::FAILED) {
    state_ = SessionState::STOPPED;
  }
}

SessionState CameraSession::state() const { return state_; }

const std::string& CameraSession::failure() const { return failure_; }

std::string CameraSession::fail_(std::string message) {
  state_   = SessionState::FAILED;
  failure_ = message;
  release_();
  return message;
}

void CameraSession::release_() noexcept {
  if (!released_) {
    released_ = true;
    backend_->stop();
  }
}

}  // namespace kcam::camera
