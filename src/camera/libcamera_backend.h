// SPDX-License-Identifier: MIT
//
// The CameraBackend on the CardputerZero, built on libcamera. Device builds only.

#pragma once

#include <memory>

#include "camera/camera_backend.h"

namespace kcam::camera {

// Uses the first camera libcamera reports. Nothing is opened until configure().
std::unique_ptr<CameraBackend> make_libcamera_backend();

}  // namespace kcam::camera
