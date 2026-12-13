// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "camera/camera_backend.h"
#include "support/temp_dir.h"
#include "video/recorder.h"
#include "video/subprocess_sink.h"

using kcam::camera::Frame;
using kcam::video::Codec;
using kcam::video::EncodeSpec;
using kcam::video::ffmpeg_command;
using kcam::video::FrameSink;
using kcam::video::Recorder;
using kcam::video::SubprocessSink;

namespace {

bool has_arg(const std::vector<std::string>& argv, const std::string& value) {
  return std::find(argv.begin(), argv.end(), value) != argv.end();
}

Frame preview_frame(int width, int height) {
  Frame frame{{width, height}, {}};
  frame.bytes.assign(static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 2U, 0x42);
  return frame;
}

// Counters the fake sink writes into, so they outlive the sink (the recorder owns the sink and
// destroys it on stop()).
struct SinkProbe {
  std::atomic<int> writes{0};
  std::atomic<int> finishes{0};
  std::atomic<bool> sizes_ok{true};
};

// A FrameSink that records what it was asked to do, and can fail after a set number of frames.
class FakeSink : public FrameSink {
 public:
  FakeSink(SinkProbe* probe, std::size_t expected, int break_after)
      : probe_(probe),
        expected_(expected),
        break_after_(break_after) {}

  bool write(const std::uint8_t* /*bytes*/, std::size_t size) override {
    if (size != expected_) {
      probe_->sizes_ok = false;
    }
    const int n = ++probe_->writes;
    return break_after_ < 0 || n <= break_after_;
  }
  std::optional<std::string> finish() override {
    ++probe_->finishes;
    return std::nullopt;
  }

 private:
  SinkProbe* probe_;
  std::size_t expected_;
  int break_after_;
};

constexpr int OUT_W    = 8;
constexpr int OUT_H    = 8;
constexpr int FAST_FPS = 500;
constexpr auto TIMEOUT = std::chrono::seconds(3);

bool wait_until_stopped(const Recorder& recorder) {
  const auto deadline = std::chrono::steady_clock::now() + TIMEOUT;
  while (recorder.recording() && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return !recorder.recording();
}

}  // namespace

TEST_CASE("the hardware command drives the Raspberry Pi H.264 encoder") {
  const auto argv = ffmpeg_command({1280, 720, 12, Codec::HARDWARE, 30, 4000}, "/tmp/clip.mp4");
  CHECK(argv.front() == "ffmpeg");
  CHECK(has_arg(argv, "rgb565le"));
  CHECK(has_arg(argv, "1280x720"));
  CHECK(has_arg(argv, "h264_v4l2m2m"));
  CHECK(has_arg(argv, "4000k"));
  CHECK(has_arg(argv, "+faststart"));
  CHECK(argv.back() == "/tmp/clip.mp4");
}

TEST_CASE("the software command uses libx264 for the desktop simulator") {
  const auto argv = ffmpeg_command({256, 224, 15, Codec::SOFTWARE, 30, 4000}, "/tmp/clip.mp4");
  CHECK(has_arg(argv, "libx264"));
  CHECK(has_arg(argv, "-crf"));
  CHECK_FALSE(has_arg(argv, "h264_v4l2m2m"));
}

TEST_CASE("the subprocess sink pipes every byte to the child's stdin") {
  TempDir dir;
  const auto out = dir / "piped.bin";
  const std::vector<std::uint8_t> data{1, 2, 3, 4, 5, 250, 0, 128};
  {
    SubprocessSink sink({"sh", "-c", "cat > '" + out.string() + "'"});
    REQUIRE(sink.started());
    CHECK(sink.write(data.data(), data.size()));
    CHECK_FALSE(sink.finish().has_value());  // cat exits 0
  }
  std::ifstream in(out, std::ios::binary);
  const std::vector<std::uint8_t> got((std::istreambuf_iterator<char>(in)),
                                      std::istreambuf_iterator<char>());
  CHECK(got == data);
}

TEST_CASE("an empty command cannot start and reports it") {
  SubprocessSink sink({});
  CHECK_FALSE(sink.started());
  const std::vector<std::uint8_t> data{1, 2, 3};
  CHECK_FALSE(sink.write(data.data(), data.size()));
  CHECK(sink.finish().has_value());
}

TEST_CASE("a command that cannot run reports a failure") {
  SubprocessSink sink({"kcam-no-such-encoder-xyz"});
  const std::vector<std::uint8_t> data{1, 2, 3};
  sink.write(data.data(), data.size());  // may be buffered or refused
  CHECK(sink.finish().has_value());      // the child exits non-zero
}

TEST_CASE("the recorder renders frames to the sink while recording") {
  SinkProbe probe;
  const EncodeSpec spec{OUT_W, OUT_H, FAST_FPS, Codec::SOFTWARE, 30, 4000};
  Recorder recorder(spec, [&](const EncodeSpec&, const std::filesystem::path&) {
    return std::unique_ptr<FrameSink>(
        std::make_unique<FakeSink>(&probe, static_cast<std::size_t>(OUT_W) * OUT_H * 2, -1));
  });

  REQUIRE_FALSE(recorder.start("/tmp/ignored.mp4", "dmg").has_value());
  CHECK(recorder.recording());
  CHECK(recorder.start("/tmp/ignored.mp4", "dmg").has_value());  // already recording

  recorder.offer(preview_frame(16, 16));
  const auto deadline = std::chrono::steady_clock::now() + TIMEOUT;
  while (recorder.frames_written() < 2 && std::chrono::steady_clock::now() < deadline) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  CHECK(recorder.frames_written() >= 2);
  CHECK(probe.sizes_ok);

  CHECK_FALSE(recorder.stop().has_value());
  CHECK_FALSE(recorder.recording());
  CHECK(probe.finishes == 1);
}

TEST_CASE("the recorder stops itself when the sink breaks") {
  SinkProbe probe;
  const EncodeSpec spec{OUT_W, OUT_H, FAST_FPS, Codec::SOFTWARE, 30, 4000};
  Recorder recorder(spec, [&](const EncodeSpec&, const std::filesystem::path&) {
    return std::unique_ptr<FrameSink>(
        std::make_unique<FakeSink>(&probe, static_cast<std::size_t>(OUT_W) * OUT_H * 2, 3));
  });

  REQUIRE_FALSE(recorder.start("/tmp/ignored.mp4", "dmg").has_value());
  recorder.offer(preview_frame(16, 16));
  CHECK(wait_until_stopped(recorder));
  CHECK(recorder.frames_written() == 3);  // only successful writes count
  recorder.stop();
}

TEST_CASE("offering a frame before recording does nothing, and stopping is safe") {
  const EncodeSpec spec{OUT_W, OUT_H, FAST_FPS, Codec::SOFTWARE, 30, 4000};
  SinkProbe probe;
  Recorder recorder(spec, [&](const EncodeSpec&, const std::filesystem::path&) {
    return std::unique_ptr<FrameSink>(
        std::make_unique<FakeSink>(&probe, static_cast<std::size_t>(OUT_W) * OUT_H * 2, -1));
  });
  recorder.offer(preview_frame(16, 16));
  CHECK_FALSE(recorder.recording());
  CHECK_FALSE(recorder.stop().has_value());
  CHECK(probe.writes == 0);
}

TEST_CASE("the default sink encodes through ffmpeg when one is present") {
  TempDir dir;
  const EncodeSpec spec{OUT_W, OUT_H, FAST_FPS, Codec::SOFTWARE, 30, 4000};
  Recorder recorder(spec);  // default factory: a real ffmpeg subprocess sink
  recorder.start((dir / "clip.mp4").string(), "dmg");
  recorder.offer(preview_frame(16, 16));
  std::this_thread::sleep_for(std::chrono::milliseconds(40));
  recorder.stop();  // works whether or not ffmpeg is installed here
  CHECK_FALSE(recorder.recording());
}
