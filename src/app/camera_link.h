// SPDX-License-Identifier: MIT
//
// Connects a camera to the camera page: the live viewfinder, and photos saved (with the
// look) to a folder. Without a camera it does nothing, and the page says "No camera".

#pragma once

#include <chrono>
#include <ctime>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>

#include "camera/camera_backend.h"
#include "camera/camera_session.h"
#include "camera/latest_frame.h"
#include "platform/clock.h"
#include "video/recorder.h"
#include "viewmodel/camera_viewmodel.h"

namespace app {

class CameraLink {
 public:
  static constexpr std::chrono::seconds STILL_TIMEOUT{5};

  CameraLink(viewmodel::CameraViewModel& camera,
             std::unique_ptr<kcam::camera::CameraBackend> backend,  // nullptr: no camera
             std::filesystem::path photos_folder,
             platform::Clock now = platform::local_time_now);
  ~CameraLink();  // finishes a photo in progress, then stops the camera
  CameraLink(const CameraLink&)            = delete;
  CameraLink& operator=(const CameraLink&) = delete;

  bool running() const;

 private:
  std::optional<std::string> take_photo_(const std::string& palette, bool caption);
  std::optional<std::string> start_recording_(const std::string& palette);

  viewmodel::CameraViewModel& camera_;
  std::filesystem::path photos_folder_;
  platform::Clock now_;
  kcam::camera::LatestFrame frames_;
  kcam::video::Recorder recorder_;
  std::unique_ptr<kcam::camera::CameraSession> session_;
};

}  // namespace app
