// SPDX-License-Identifier: MIT

#include "video/subprocess_sink.h"

#include <sys/wait.h>
#include <unistd.h>

#include <array>
#include <cerrno>
#include <csignal>
#include <vector>

namespace kcam::video {

SubprocessSink::SubprocessSink(const std::vector<std::string>& argv) {
  // A broken pipe (the encoder exited) must fail write(), not kill the process.
  std::signal(SIGPIPE, SIG_IGN);
  spawn_(argv);
}

SubprocessSink::~SubprocessSink() { close_pipe_and_wait_(); }

void SubprocessSink::spawn_(const std::vector<std::string>& argv) {
  std::array<int, 2> fds{-1, -1};
  if (argv.empty() || ::pipe(fds.data()) != 0) {
    broken_ = true;
    return;
  }
  const ::pid_t pid = ::fork();
  if (pid < 0) {
    ::close(fds[0]);
    ::close(fds[1]);
    broken_ = true;
    return;
  }
  if (pid == 0) {
    // Child: read end becomes stdin; the write end is the parent's.
    ::dup2(fds[0], STDIN_FILENO);
    ::close(fds[0]);
    ::close(fds[1]);
    std::vector<char*> raw;
    raw.reserve(argv.size() + 1);
    for (const auto& arg : argv) {
      raw.push_back(const_cast<char*>(arg.c_str()));  // execvp does not modify argv
    }
    raw.push_back(nullptr);
    ::execvp(raw[0], raw.data());
    ::_exit(127);  // exec failed
  }
  ::close(fds[0]);
  stdin_fd_ = fds[1];
  pid_      = pid;
}

bool SubprocessSink::write(const std::uint8_t* bytes, std::size_t size) {
  if (broken_ || stdin_fd_ < 0) {
    return false;
  }
  std::size_t sent = 0;
  while (sent < size) {
    const ::ssize_t n = ::write(stdin_fd_, bytes + sent, size - sent);
    if (n < 0) {
      if (errno == EINTR) {
        continue;
      }
      broken_ = true;
      return false;
    }
    sent += static_cast<std::size_t>(n);
  }
  return true;
}

std::optional<std::string> SubprocessSink::finish() {
  if (finished_) {
    return std::nullopt;
  }
  finished_ = true;
  return close_pipe_and_wait_();
}

std::optional<std::string> SubprocessSink::close_pipe_and_wait_() {
  if (stdin_fd_ >= 0) {
    ::close(stdin_fd_);  // EOF: the encoder flushes and exits
    stdin_fd_ = -1;
  }
  if (pid_ <= 0) {
    return std::string("Could not start encoder");
  }
  int status = 0;
  while (::waitpid(pid_, &status, 0) < 0 && errno == EINTR) {
  }
  pid_ = -1;
  if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
    return std::nullopt;
  }
  return std::string("Encoder failed");
}

}  // namespace kcam::video
