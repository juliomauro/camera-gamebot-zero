// SPDX-License-Identifier: MIT

#include "app/camera_link.h"

#include <cstdint>
#include <future>
#include <system_error>
#include <utility>
#include <variant>

#include "logger/logger.h"
#include "photo/photo.h"

namespace app {

using kcam::camera::Frame;

namespace {

#ifdef KCAM_VIDEO_HARDWARE
constexpr kcam::video::Codec VIDEO_CODEC = kcam::video::Codec::HARDWARE;  // Raspberry Pi
#else
constexpr kcam::video::Codec VIDEO_CODEC = kcam::video::Codec::SOFTWARE;  // desktop simulator
#endif

// The Game Boy look upscaled x2 (256x224 is mod-16, which the H.264 encoder likes), ~12 fps,
// stopped after 30 seconds.
constexpr kcam::video::EncodeSpec VIDEO_SPEC{256, 224, 12, VIDEO_CODEC, 30, 4000};

}  // namespace

CameraLink::CameraLink(viewmodel::CameraViewModel& camera,
                       std::unique_ptr<kcam::camera::CameraBackend> backend,
                       std::filesystem::path photos_folder,
                       platform::Clock now)
    : camera_(camera),
      photos_folder_(std::move(photos_folder)),
      now_(std::move(now)),
      recorder_(VIDEO_SPEC) {
  if (!backend) {
    return;
  }
  session_ = std::make_unique<kcam::camera::CameraSession>(std::move(backend),
                                                           kcam::camera::DEFAULT_CONFIG);
  if (auto error = session_->start([this](const Frame& frame) {
        frames_.put(frame);
        recorder_.offer(frame);
      })) {
    logger::warn("camera unavailable: {}", *error);
    session_.reset();
    return;
  }
  camera_.set_viewfinder(&frames_);
  camera_.set_photo_handler([this](const std::string& palette, bool caption) {
    return std::async(std::launch::async,
                      [this, palette, caption] { return take_photo_(palette, caption); });
  });
  camera_.set_recording_handlers(
      [this](const std::string& palette) { return start_recording_(palette); },
      [this] { return recorder_.stop(); },
      [this] { return recorder_.recording(); });
}

CameraLink::~CameraLink() {
  camera_.wait_for_photo();
  camera_.set_photo_handler({});
  camera_.set_recording_handlers({}, {}, {});
  camera_.set_viewfinder(nullptr);
  session_.reset();  // stops the camera: no frame arrives after this
  recorder_.stop();  // finishes any recording still in progress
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

// Runs on the UI thread. The poster (the first frame) is written by the recorder's worker.
std::optional<std::string> CameraLink::start_recording_(const std::string& palette) {
  std::error_code ignored;
  std::filesystem::create_directories(photos_folder_, ignored);
  const std::filesystem::path video =
      kcam::photo::next_free_path(photos_folder_, "GB_", now_(), ".mp4");
  const std::filesystem::path poster = std::filesystem::path(video).replace_extension(".jpg");
  recorder_.set_first_frame_hook([poster](const std::uint16_t* rgb565, int width, int height) {
    kcam::photo::write_rgb565_jpeg(poster, rgb565, width, height, kcam::photo::JPEG_QUALITY);
  });
  if (auto error = recorder_.start(video, palette)) {
    logger::warn("recording not started: {}", *error);
    return std::string("No camera");
  }
  logger::info("recording: {}", video.string());
  return std::nullopt;
}

}  // namespace app
