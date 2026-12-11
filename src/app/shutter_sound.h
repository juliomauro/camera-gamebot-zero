/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <filesystem>
#include <memory>

namespace app {

// Plays the shutter sound. Without an audio device or the sound file it stays silent
// (and logs why) instead of failing.
class ShutterSound {
 public:
  explicit ShutterSound(const std::filesystem::path& wav);
  ~ShutterSound();

  ShutterSound(const ShutterSound&)            = delete;
  ShutterSound& operator=(const ShutterSound&) = delete;

  void play();  // from the start, even if it is still playing

 private:
  struct Audio;
  std::unique_ptr<Audio> audio_;
};

}  // namespace app
