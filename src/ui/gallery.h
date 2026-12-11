// SPDX-License-Identifier: MIT
//
// Which photo the gallery shows, without any LVGL.

#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace kcam::ui {

class Gallery {
 public:
  // `photos` newest first. Shows the newest one.
  void set_photos(std::vector<std::filesystem::path> photos);

  bool empty() const;
  const std::filesystem::path& current() const;  // precondition: !empty()
  std::string position() const;                  // "2/12", or "" when empty

  // Move towards newer or older photos; nothing happens at either end.
  void newer();
  void older();

  // Forgets the current photo and shows the next older one (or the new oldest).
  void remove_current();

 private:
  std::vector<std::filesystem::path> photos_;
  std::size_t index_ = 0;
};

}  // namespace kcam::ui
