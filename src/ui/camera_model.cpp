// SPDX-License-Identifier: MIT

#include "ui/camera_model.h"

#include <utility>

#include "looks/surprise.h"

namespace kcam::ui {

CameraModel::CameraModel(std::vector<std::string> look_names) {
  names_.reserve(look_names.size() + 1);
  names_.emplace_back(NATURAL_LOOK_NAME);
  for (std::string& name : look_names) {
    names_.push_back(std::move(name));
  }
}

std::size_t CameraModel::look_count() const { return names_.size(); }

std::size_t CameraModel::current_look() const { return current_; }

const std::string& CameraModel::current_look_name() const { return names_[current_]; }

void CameraModel::next_look() {
  if (shutter_ == ShutterState::READY) {
    current_ = (current_ + 1) % names_.size();
  }
}

void CameraModel::previous_look() {
  if (shutter_ == ShutterState::READY) {
    current_ = (current_ + names_.size() - 1) % names_.size();
  }
}

void CameraModel::select_look(std::size_t index) {
  if (index < names_.size()) {
    current_ = index;
  }
}

bool CameraModel::surprise(std::mt19937& rng) {
  if (shutter_ != ShutterState::READY) {
    return false;
  }
  // Draw among the real looks only (indexes 1..n), excluding the current one.
  const std::size_t real_looks = names_.size() - 1;
  const std::optional<std::size_t> current =
      current_ == 0 ? std::nullopt : std::optional<std::size_t>(current_ - 1);
  const std::optional<std::size_t> drawn = looks::draw_surprise(real_looks, current, rng);
  if (!drawn.has_value()) {
    return false;
  }
  current_ = *drawn + 1;
  return true;
}

bool CameraModel::begin_shot() {
  if (shutter_ != ShutterState::READY) {
    return false;
  }
  shutter_ = ShutterState::SHOOTING;
  return true;
}

void CameraModel::finish_shot(std::optional<std::string> error) {
  if (shutter_ != ShutterState::SHOOTING) {
    return;
  }
  shutter_    = ShutterState::READY;
  last_error_ = std::move(error).value_or("");
}

ShutterState CameraModel::shutter() const { return shutter_; }

const std::string& CameraModel::last_error() const { return last_error_; }

}  // namespace kcam::ui
