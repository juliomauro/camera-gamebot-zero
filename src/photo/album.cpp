// SPDX-License-Identifier: MIT

#include "photo/album.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>

#include "photo/jpeg.h"
#include "photo/photo.h"

namespace kcam::photo {
namespace {

namespace fs = std::filesystem;

bool is_jpeg(const fs::path& path) {
  std::string extension = path.extension().string();
  std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c) {
    return static_cast<char>(std::tolower(c));
  });
  return extension == ".jpg" || extension == ".jpeg";
}

// Only trivially destructible state lives in this frame, so a libjpeg error skips nothing.
bool decode(FILE* file, int min_width, int min_height, Image& out, JpegError& error) {
  jpeg_decompress_struct info{};
  info.err              = jpeg_std_error(&error.base);
  error.base.error_exit = on_jpeg_error;
  // NOLINTNEXTLINE(cert-err52-cpp,modernize-avoid-setjmp-longjmp): see photo/jpeg.h
  if (setjmp(error.jump) != 0) {
    jpeg_destroy_decompress(&info);
    return false;
  }
  jpeg_create_decompress(&info);
  jpeg_stdio_src(&info, file);
  jpeg_read_header(&info, TRUE);
  info.out_color_space = JCS_RGB;
  info.scale_num       = 1;
  info.scale_denom     = 1;
  for (const unsigned denom : {8U, 4U, 2U}) {
    if ((info.image_width + denom - 1) / denom >= static_cast<JDIMENSION>(min_width) &&
        (info.image_height + denom - 1) / denom >= static_cast<JDIMENSION>(min_height)) {
      info.scale_denom = denom;
      break;
    }
  }
  jpeg_start_decompress(&info);
  out.width         = static_cast<int>(info.output_width);
  out.height        = static_cast<int>(info.output_height);
  const auto stride = static_cast<std::size_t>(info.output_width) * 3;
  out.rgb.resize(stride * info.output_height);
  while (info.output_scanline < info.output_height) {
    JSAMPROW row = out.rgb.data() + info.output_scanline * stride;
    jpeg_read_scanlines(&info, &row, 1);
  }
  jpeg_finish_decompress(&info);
  jpeg_destroy_decompress(&info);
  return true;
}

}  // namespace

std::vector<fs::path> list_photos(const fs::path& folder) {
  std::vector<fs::path> photos;
  std::error_code error;
  for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
    if (is_jpeg(it->path()) && it->is_regular_file(error)) {
      photos.push_back(it->path());
    }
  }
  std::sort(photos.begin(), photos.end(), [](const fs::path& a, const fs::path& b) {
    return a.filename().string() > b.filename().string();
  });
  return photos;
}

std::variant<camera::Frame, std::string> read_preview(const fs::path& path,
                                                      int min_width,
                                                      int min_height) {
  FILE* file = std::fopen(path.c_str(), "rb");
  if (file == nullptr) {
    return "cannot open " + path.string();
  }
  Image image;
  JpegError error{};
  const bool decoded = decode(file, min_width, min_height, image, error);
  std::fclose(file);
  if (!decoded) {
    return std::string("cannot read the photo: ") + error.message.data();
  }
  camera::Frame frame{{image.width, image.height}, {}};
  frame.bytes.reserve(image.rgb.size() / 3 * 2);
  for (std::size_t i = 0; i + 2 < image.rgb.size(); i += 3) {
    append_rgb565(frame.bytes, pack_rgb565(image.rgb[i], image.rgb[i + 1], image.rgb[i + 2]));
  }
  return frame;
}

fs::path video_for(const fs::path& photo) { return fs::path(photo).replace_extension(".mp4"); }

bool has_video(const fs::path& photo) {
  std::error_code error;
  return fs::is_regular_file(video_for(photo), error);
}

}  // namespace kcam::photo
