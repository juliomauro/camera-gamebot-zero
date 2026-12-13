// SPDX-License-Identifier: MIT

#include "viewmodel/gallery_viewmodel.h"

#include <system_error>
#include <utility>

#include "photo/album.h"

namespace viewmodel {
namespace {

constexpr const char* NO_PHOTOS      = "No photos";
constexpr const char* CONFIRM_DELETE = "Click again\nto delete";  // two lines fit beside the photo
constexpr const char* NOT_DELETED    = "Not deleted";

}  // namespace

GalleryViewModel::GalleryViewModel()
    : position_(NO_PHOTOS) {}

void GalleryViewModel::open(const std::filesystem::path& folder) {
  gallery_.set_photos(kcam::photo::list_photos(folder));
  cancel();
  publish_();
}

void GalleryViewModel::press(Key key) {
  const bool confirming = std::exchange(confirm_delete_, false);
  if (confirming && key == Key::EIGHT) {
    delete_photo_();
    return;
  }
  const bool browsing = key == Key::FIVE || key == Key::SEVEN;
  if (confirming || (fullscreen_() && !browsing)) {
    cancel();
    return;
  }
  switch (key) {
    case Key::FIVE:
      gallery_.newer();
      break;
    case Key::SIX:
      fullscreen_subject_.set(gallery_.empty() ? 0 : 1);
      break;
    case Key::SEVEN:
      gallery_.older();
      break;
    case Key::EIGHT:
      confirm_delete_ = !gallery_.empty();
      break;
    default:
      break;  // the app's keys
  }
  publish_();
}

bool GalleryViewModel::cancel() {
  const bool cancelled = std::exchange(confirm_delete_, false) || fullscreen_();
  fullscreen_subject_.set(0);
  publish_();
  return cancelled;
}

lv_subject_t* GalleryViewModel::position_subject() { return position_.native(); }
lv_subject_t* GalleryViewModel::fullscreen_subject() { return fullscreen_subject_.native(); }

const std::filesystem::path* GalleryViewModel::photo() const {
  return gallery_.empty() ? nullptr : &gallery_.current();
}

bool GalleryViewModel::fullscreen_() const { return fullscreen_subject_.value() != 0; }

// A photo already gone from the card counts as deleted. A video's poster takes its .mp4 too.
void GalleryViewModel::delete_photo_() {
  const std::filesystem::path photo = gallery_.current();
  std::error_code error;
  std::filesystem::remove(photo, error);
  if (error) {
    position_.set(NOT_DELETED);
    return;
  }
  std::error_code ignored;
  std::filesystem::remove(kcam::photo::video_for(photo), ignored);  // nothing there: no error
  gallery_.remove_current();
  publish_();
}

void GalleryViewModel::publish_() {
  if (confirm_delete_) {
    position_.set(CONFIRM_DELETE);
  } else {
    position_.set(gallery_.empty() ? NO_PHOTOS : gallery_.position().c_str());
  }
}

}  // namespace viewmodel
