// SPDX-License-Identifier: MIT
//
// A FrameSink that pipes raw frame bytes to a child process's standard input (the ffmpeg
// encoder on the device). POSIX only; used on both the CardputerZero and the desktop
// simulator. The command is given as an argv so tests can drive a plain pipe (Ex: "cat").

#pragma once

#include <sys/types.h>

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "video/recorder.h"

namespace kcam::video {

class SubprocessSink : public FrameSink {
 public:
  // Spawns `argv` with a pipe to its stdin. argv[0] is resolved on PATH.
  explicit SubprocessSink(const std::vector<std::string>& argv);
  ~SubprocessSink() override;
  SubprocessSink(const SubprocessSink&)            = delete;
  SubprocessSink& operator=(const SubprocessSink&) = delete;

  bool write(const std::uint8_t* bytes, std::size_t size) override;
  std::optional<std::string> finish() override;

  bool started() const { return pid_ > 0; }  // the child was spawned

 private:
  void spawn_(const std::vector<std::string>& argv);
  std::optional<std::string> close_pipe_and_wait_();

  int stdin_fd_  = -1;
  ::pid_t pid_   = -1;
  bool finished_ = false;
  bool broken_   = false;
};

}  // namespace kcam::video
