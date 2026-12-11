// SPDX-License-Identifier: MIT
//
// Hands the newest viewfinder frame from the camera thread to the UI thread.
// Older unread frames are simply replaced: the screen only ever needs the latest one.

#pragma once

#include <mutex>

#include "camera/camera_backend.h"

namespace kcam::camera {

class LatestFrame {
 public:
  // Any thread. Replaces a frame that has not been taken yet.
  void put(const Frame& frame);

  // Returns true and moves the newest frame into `out` if one arrived since the last take.
  // `out`'s old buffer is kept for reuse, so steady streaming does not allocate.
  bool take(Frame& out);

 private:
  std::mutex mutex_;
  Frame frame_;
  bool fresh_ = false;
};

}  // namespace kcam::camera
