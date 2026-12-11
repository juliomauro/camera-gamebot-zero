// SPDX-License-Identifier: MIT
//
// libjpeg with error handling that does not end the process. Include this instead of
// <jpeglib.h>: jpeglib.h uses FILE and size_t without including their headers.

#pragma once

// clang-format off
#include <cstddef>
#include <cstdio>
#include <jpeglib.h>
// clang-format on

#include <array>
#include <csetjmp>

namespace kcam::photo {

// libjpeg reports errors through error_exit; jump back to the caller instead of exiting.
// Functions using it must keep only trivially destructible state in the frame that calls
// setjmp, so the jump skips no destructor.
struct JpegError {
  jpeg_error_mgr base;
  std::jmp_buf jump;
  std::array<char, JMSG_LENGTH_MAX> message;
};

[[noreturn]] inline void on_jpeg_error(j_common_ptr info) {
  auto* error = reinterpret_cast<JpegError*>(info->err);
  (*info->err->format_message)(info, error->message.data());
  // libjpeg's documented error path; see the rule above.
  // NOLINTNEXTLINE(cert-err52-cpp,modernize-avoid-setjmp-longjmp)
  std::longjmp(error->jump, 1);
}

}  // namespace kcam::photo
