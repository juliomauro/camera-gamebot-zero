// SPDX-License-Identifier: MIT
//
// The shutter sound must never stop a photo: without its file (or audio) it is silent.
// Whether it is heard is checked by ear on the device.

#include <doctest/doctest.h>

#include <fstream>

#include "app/shutter_sound.h"
#include "support/temp_dir.h"

TEST_CASE("a missing sound file leaves the shutter silent, and playing is harmless") {
  const TempDir dir;
  app::ShutterSound sound(dir / "missing.wav");
  sound.play();
  sound.play();
}

TEST_CASE("a file that is not a sound is treated like a missing one") {
  const TempDir dir;
  std::ofstream(dir / "noise.wav") << "not a wav";
  app::ShutterSound sound(dir / "noise.wav");
  sound.play();
}
