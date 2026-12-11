// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <chrono>
#include <cstdint>
#include <optional>
#include <thread>

#include "camera/latest_frame.h"

using kcam::camera::Frame;
using kcam::camera::LatestFrame;

namespace {

constexpr unsigned FRAMES = 2000;

// A frame numbered 0..65535 in its two bytes, so numbers never wrap around within a test.
Frame frame_with(unsigned number) {
  Frame frame{{1, 1}, {}};
  frame.bytes.push_back(static_cast<std::uint8_t>(number & 0xFFU));
  frame.bytes.push_back(static_cast<std::uint8_t>(number >> 8U));
  return frame;
}

unsigned number_of(const Frame& frame) {
  return static_cast<unsigned>(frame.bytes[0]) | (static_cast<unsigned>(frame.bytes[1]) << 8U);
}

}  // namespace

TEST_CASE("there is nothing to take before the first frame") {
  LatestFrame latest;
  Frame out;
  CHECK_FALSE(latest.take(out));
}

TEST_CASE("a frame is taken once") {
  LatestFrame latest;
  latest.put(frame_with(7));
  Frame out;

  REQUIRE(latest.take(out));
  CHECK(out.bytes[0] == 7);
  CHECK(out.size.width == 1);
  CHECK_FALSE(latest.take(out));
}

TEST_CASE("only the newest frame is kept") {
  LatestFrame latest;
  latest.put(frame_with(1));
  latest.put(frame_with(2));
  Frame out;

  REQUIRE(latest.take(out));
  CHECK(out.bytes[0] == 2);
  CHECK_FALSE(latest.take(out));
}

TEST_CASE("frames from another thread arrive in order and the last one is not lost") {
  LatestFrame latest;
  std::thread camera([&latest] {
    for (unsigned i = 0; i < FRAMES; ++i) {
      latest.put(frame_with(i));
    }
  });

  Frame out;
  unsigned taken = 0;
  std::optional<unsigned> previous;
  bool ordered        = true;
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (taken < FRAMES && std::chrono::steady_clock::now() < deadline) {
    if (latest.take(out)) {
      // Frames may be skipped (only the newest is kept) but never go back in time.
      const unsigned number = number_of(out);
      ordered               = ordered && (!previous || number > *previous);
      previous              = number;
      ++taken;
    }
    if (out.bytes.size() == 2 && number_of(out) == FRAMES - 1) {
      break;
    }
    std::this_thread::yield();
  }
  camera.join();

  CHECK(ordered);
  REQUIRE(out.bytes.size() == 2);
  CHECK(number_of(out) == FRAMES - 1);
}
