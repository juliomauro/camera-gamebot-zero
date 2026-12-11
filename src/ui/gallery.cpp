// SPDX-License-Identifier: MIT

#include "ui/gallery.h"

#include <utility>

namespace kcam::ui {

void Gallery::set_photos(std::vector<std::filesystem::path> photos) {
  photos_ = std::move(photos);
  index_  = 0;
}

bool Gallery::empty() const { return photos_.empty(); }

const std::filesystem::path& Gallery::current() const { return photos_[index_]; }

std::string Gallery::position() const {
  if (photos_.empty()) {
    return {};
  }
  return std::to_string(index_ + 1) + "/" + std::to_string(photos_.size());
}

void Gallery::newer() {
  if (index_ > 0) {
    --index_;
  }
}

void Gallery::remove_current() {
  if (photos_.empty()) {
    return;
  }
  photos_.erase(photos_.begin() + static_cast<std::ptrdiff_t>(index_));
  if (index_ >= photos_.size() && index_ > 0) {
    --index_;
  }
}

void Gallery::older() {
  if (index_ + 1 < photos_.size()) {
    ++index_;
  }
}

}  // namespace kcam::ui
