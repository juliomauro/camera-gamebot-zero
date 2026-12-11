// SPDX-License-Identifier: MIT

#include "camera/latest_frame.h"

#include <utility>

namespace kcam::camera {

void LatestFrame::put(const Frame& frame) {
  const std::scoped_lock lock(mutex_);
  frame_.size = frame.size;
  frame_.bytes.assign(frame.bytes.begin(), frame.bytes.end());  // reuses the buffer
  fresh_ = true;
}

bool LatestFrame::take(Frame& out) {
  const std::scoped_lock lock(mutex_);
  if (!fresh_) {
    return false;
  }
  std::swap(out, frame_);  // hand over the frame, keep out's old buffer for the next put
  fresh_ = false;
  return true;
}

}  // namespace kcam::camera
