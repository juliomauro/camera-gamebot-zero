// SPDX-License-Identifier: MIT
//
// Records the Game Boy look as an H.264 MP4. Viewfinder frames are offered from the camera
// thread; a worker thread renders each one through the gb pipeline at a fixed rate and pipes
// packed RGB565 to a sink (an ffmpeg subprocess) that encodes and muxes the file.

#pragma once

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

#include "camera/camera_backend.h"
#include "camera/latest_frame.h"

namespace kcam::video {

// Which ffmpeg H.264 encoder to drive: the Raspberry Pi hardware block, or software for the
// desktop simulator.
enum class Codec { HARDWARE, SOFTWARE };  // h264_v4l2m2m / libx264

struct EncodeSpec {
  int width;
  int height;
  int fps;
  Codec codec;
  int max_seconds  = 30;    // a recording stops itself after this many seconds
  int bitrate_kbps = 4000;  // used by the hardware encoder
};

// The ffmpeg argv that encodes packed little-endian RGB565 frames read from stdin into an
// H.264 MP4 at `path`. Pure: it builds the command and runs nothing. Exposed for testing.
std::vector<std::string> ffmpeg_command(const EncodeSpec& spec, const std::filesystem::path& path);

// Where rendered frames go. Each frame is width*height packed little-endian RGB565 bytes.
class FrameSink {
 public:
  virtual ~FrameSink()                                            = default;
  virtual bool write(const std::uint8_t* bytes, std::size_t size) = 0;  // false once broken
  virtual std::optional<std::string> finish()                     = 0;  // error message, or none
};

class Recorder {
 public:
  // Makes a sink that encodes `spec` to `path`. Defaults to an ffmpeg subprocess sink.
  using SinkFactory =
      std::function<std::unique_ptr<FrameSink>(const EncodeSpec&, const std::filesystem::path&)>;

  // Called once per recording with the first rendered frame (packed RGB565), on the worker
  // thread, before it is encoded. Used to save a poster image for the gallery.
  using FirstFrameHook = std::function<void(const std::uint16_t* rgb565, int width, int height)>;

  explicit Recorder(EncodeSpec spec, SinkFactory make_sink = {});
  ~Recorder();
  Recorder(const Recorder&)            = delete;
  Recorder& operator=(const Recorder&) = delete;

  // Set before start(). The hook sees the first frame of the next recording.
  void set_first_frame_hook(FirstFrameHook hook);

  // Begins recording the gb `palette` to `path`. Returns an error message, or nothing on
  // success. Refused (with a message) while another recording is in progress.
  std::optional<std::string> start(const std::filesystem::path& path, std::string palette);

  // Offers the newest viewfinder frame (packed native RGB565). Any thread; never blocks. A
  // frame that arrives faster than the encode rate simply replaces the one not taken yet.
  void offer(const camera::Frame& preview);

  // Finishes the file and releases the worker. Returns an error message, or nothing. Safe to
  // call when not recording (does nothing).
  std::optional<std::string> stop();

  bool recording() const;      // true between a good start() and stop() or the auto-stop
  int frames_written() const;  // frames encoded so far

 private:
  void run_();  // worker thread: pull the latest frame at the frame rate, render, write

  EncodeSpec spec_;
  SinkFactory make_sink_;
  FirstFrameHook first_frame_hook_;
  std::unique_ptr<FrameSink> sink_;
  camera::LatestFrame slot_;
  std::thread worker_;
  std::string palette_;
  std::atomic<bool> recording_{false};
  std::atomic<bool> stop_requested_{false};
  std::atomic<int> frames_{0};
};

}  // namespace kcam::video
