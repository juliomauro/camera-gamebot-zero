// SPDX-License-Identifier: MIT

#include "video/recorder.h"

#include <chrono>
#include <string>
#include <utility>

#include "gb/gb_render.h"
#include "video/subprocess_sink.h"

namespace kcam::video {

namespace {

std::string size_arg(int width, int height) {
  return std::to_string(width) + "x" + std::to_string(height);
}

}  // namespace

std::vector<std::string> ffmpeg_command(const EncodeSpec& spec, const std::filesystem::path& path) {
  std::vector<std::string> argv{
      "ffmpeg",
      "-loglevel",
      "error",
      "-y",
      "-f",
      "rawvideo",
      "-pixel_format",
      "rgb565le",
      "-video_size",
      size_arg(spec.width, spec.height),
      "-framerate",
      std::to_string(spec.fps),
      "-i",
      "pipe:0",
      "-an",
  };
  if (spec.codec == Codec::HARDWARE) {
    argv.insert(argv.end(),
                {
                    "-c:v",
                    "h264_v4l2m2m",
                    "-pix_fmt",
                    "yuv420p",
                    "-b:v",
                    std::to_string(spec.bitrate_kbps) + "k",
                });
  } else {
    argv.insert(argv.end(),
                {"-c:v", "libx264", "-preset", "veryfast", "-pix_fmt", "yuv420p", "-crf", "23"});
  }
  argv.insert(argv.end(), {"-movflags", "+faststart", path.string()});
  return argv;
}

Recorder::Recorder(EncodeSpec spec, SinkFactory make_sink)
    : spec_(spec),
      make_sink_(std::move(make_sink)) {
  if (!make_sink_) {
    make_sink_ = [](const EncodeSpec& to_encode, const std::filesystem::path& file) {
      return std::unique_ptr<FrameSink>(
          std::make_unique<SubprocessSink>(ffmpeg_command(to_encode, file)));
    };
  }
}

Recorder::~Recorder() { stop(); }

void Recorder::set_first_frame_hook(FirstFrameHook hook) { first_frame_hook_ = std::move(hook); }

std::optional<std::string> Recorder::start(const std::filesystem::path& path, std::string palette) {
  if (recording_) {
    return std::string("Already recording");
  }
  palette_ = std::move(palette);
  sink_    = make_sink_(spec_, path);
  if (!sink_) {
    return std::string("No encoder");
  }
  frames_         = 0;
  stop_requested_ = false;
  recording_      = true;
  worker_         = std::thread(&Recorder::run_, this);
  return std::nullopt;
}

void Recorder::offer(const camera::Frame& preview) {
  if (recording_) {
    slot_.put(preview);
  }
}

std::optional<std::string> Recorder::stop() {
  if (!sink_ && !worker_.joinable()) {
    return std::nullopt;
  }
  stop_requested_ = true;
  if (worker_.joinable()) {
    worker_.join();
  }
  recording_ = false;
  std::optional<std::string> error;
  if (sink_) {
    error = sink_->finish();
    sink_.reset();
  }
  return error;
}

bool Recorder::recording() const { return recording_; }

int Recorder::frames_written() const { return frames_; }

void Recorder::run_() {
  using clock       = std::chrono::steady_clock;
  const auto period = std::chrono::nanoseconds(std::chrono::seconds(1)) / spec_.fps;
  const int max_frames =
      spec_.max_seconds > 0 ? spec_.fps * spec_.max_seconds : -1;  // -1: no limit

  std::vector<std::uint16_t> out(static_cast<std::size_t>(spec_.width) *
                                 static_cast<std::size_t>(spec_.height));
  camera::Frame frame;
  bool have     = false;
  auto deadline = clock::now();
  while (!stop_requested_ && (max_frames < 0 || frames_ < max_frames)) {
    if (slot_.take(frame) && !frame.bytes.empty()) {
      have = true;
    }
    if (have) {
      gb::render_preview(frame.bytes.data(),
                         frame.size.width,
                         frame.size.height,
                         spec_.width,
                         spec_.height,
                         palette_,
                         out.data());
      if (frames_ == 0 && first_frame_hook_) {
        first_frame_hook_(out.data(), spec_.width, spec_.height);
      }
      const auto* bytes = reinterpret_cast<const std::uint8_t*>(out.data());
      if (!sink_->write(bytes, out.size() * sizeof(std::uint16_t))) {
        break;  // the encoder stopped; stop() reports the error from finish()
      }
      ++frames_;
    }
    deadline += period;
    std::this_thread::sleep_until(deadline);
  }
  recording_ = false;
}

}  // namespace kcam::video
