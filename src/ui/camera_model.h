// SPDX-License-Identifier: MIT
//
// The state behind the camera screen, without any LVGL: which look is selected and
// whether a photo is being taken.

#pragma once

#include <cstddef>
#include <optional>
#include <random>
#include <string>
#include <vector>

namespace kcam::ui {

// Shown as the first choice: the photo without any look.
constexpr const char* NATURAL_LOOK_NAME = "DMG";

enum class ShutterState {
  READY,     // a photo can be taken
  SHOOTING,  // a photo is being taken; looks cannot change
};

class CameraModel {
 public:
  // `look_names` are the loaded looks, in library order. Index 0 is always Natural.
  explicit CameraModel(std::vector<std::string> look_names);

  std::size_t look_count() const;    // including Natural
  std::size_t current_look() const;  // 0 = Natural, i = look_names[i - 1]
  const std::string& current_look_name() const;

  // Move through the looks, wrapping around. Ignored while shooting.
  void next_look();
  void previous_look();
  // Jumps to a look by index (0 = Natural); an index out of range changes nothing.
  void select_look(std::size_t index);

  // Picks a different real look at random (never Natural). Returns false, changing nothing,
  // when there is no other look or a photo is being taken.
  bool surprise(std::mt19937& rng);

  // Returns false if a photo is already being taken.
  bool begin_shot();
  // Ends the current shot; `error` explains a failure. Ignored when not shooting.
  void finish_shot(std::optional<std::string> error);

  ShutterState shutter() const;
  const std::string& last_error() const;  // empty after a successful shot

 private:
  std::vector<std::string> names_;  // names_[0] is Natural
  std::size_t current_  = 0;
  ShutterState shutter_ = ShutterState::READY;
  std::string last_error_;
};

}  // namespace kcam::ui
