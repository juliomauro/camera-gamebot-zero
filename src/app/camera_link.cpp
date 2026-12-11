// SPDX-License-Identifier: MIT

#include "app/camera_link.h"

#include <future>
#include <utility>
#include <variant>

#include "logger/logger.h"
#include "photo/photo.h"

namespace app {

using kcam::camera::Frame;

CameraLink::CameraLink(viewmodel::CameraViewModel& camera,
                       std::unique_ptr<kcam::camera::CameraBackend> backend,
                       std::filesystem::path photos_folder,
                       platform::Clock now)
    : camera_(camera),
      photos_folder_(std::move(photos_folder)),
      now_(std::move(now)) {
  if (!backend) {
    return;
  }
  session_ = std::make_unique<kcam::camera::CameraSession>(std::move(backend),
                                                           kcam::camera::DEFAULT_CONFIG);
  if (auto error = session_->start([this](const Frame& frame) { frames_.put(frame); })) {
    logger::warn("camera unavailable: {}", *error);
    session_.reset();
    return;
  }
  camera_.set_viewfinder(&frames_);
  camera_.set_photo_handler([this](const std::string& palette, bool caption) {
    return std::async(std::launch::async,
                      [this, palette, caption] { return take_photo_(palette, caption); });
  });
}

CameraLink::~CameraLink() {
  camera_.wait_for_photo();
  camera_.set_photo_handler({});
  camera_.set_viewfinder(nullptr);
  session_.reset();  // stops the camera: no frame arrives after this
}

bool CameraLink::running() const { return session_ != nullptr; }

// Runs on its own thread. Messages are short: they are shown under the look's name.
std::optional<std::string> CameraLink::take_photo_(const std::string& palette, bool caption) {
  const kcam::camera::StillResult still = session_->capture_still(STILL_TIMEOUT);
  if (const auto* error = std::get_if<std::string>(&still)) {
    logger::warn("photo failed: {}", *error);
    return std::string("Camera error");
  }
  const auto saved =
      kcam::photo::save_photo(std::get<Frame>(still), palette, caption, photos_folder_, now_());
  if (const auto* error = std::get_if<std::string>(&saved)) {
    logger::warn("photo not saved: {}", *error);
    return std::string("Not saved");
  }
  logger::info("photo saved: {}", std::get<std::filesystem::path>(saved).string());
  return std::nullopt;
}

}  // namespace app
