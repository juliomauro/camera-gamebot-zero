// SPDX-License-Identifier: MIT

#include "viewmodel/app_viewmodel.h"

#include <cstring>
#include <utility>

namespace viewmodel {
namespace {

constexpr const char* EXIT_HINT       = "Hold ESC to exit";
constexpr const char* SCREENSHOT_DONE = "Screenshot saved";
constexpr const char* SCREENSHOT_FAIL = "No screenshot";

}  // namespace

AppViewModel::AppViewModel(std::uint32_t seed)
    : camera_(seed) {}

CameraViewModel& AppViewModel::camera() { return camera_; }
GalleryViewModel& AppViewModel::gallery() { return gallery_; }

void AppViewModel::set_photos_folder(std::filesystem::path folder) {
  photos_folder_ = std::move(folder);
}

void AppViewModel::set_dark_mode(bool dark) { dark_mode_.set(dark ? 1 : 0); }

void AppViewModel::set_screenshot_handler(ScreenshotHandler handler) {
  screenshot_handler_ = std::move(handler);
}

void AppViewModel::key(Key key, KeyAction action) {
  const bool press = action == KeyAction::PRESS;
  if (key == Key::SCREENSHOT) {
    if (press) {
      take_screenshot_();
    }
    return;
  }
  if (key == Key::HELP) {
    if (press) {
      help_.set(help_.value() != 0 ? 0 : 1);
      escape_down_ = false;  // an ESC already down no longer counts
      notify_(Notice::NONE, "");
    }
    return;
  }
  if (help_.value() != 0) {
    if (key == Key::ESCAPE && press) {
      help_.set(0);
    }
    return;
  }
  if (key == Key::ESCAPE) {
    escape_(action);
    return;
  }
  if (!press) {
    return;
  }
  if (key == Key::FOUR) {
    if (page() == Page::CAMERA) {
      gallery_.open(photos_folder_);
      show_(Page::GALLERY);
    } else {
      back_();
    }
  } else if (page() == Page::CAMERA) {
    camera_.press(key);
  } else {
    gallery_.press(key);
  }
}

// A tap steps back when it is released; a hold exits instead.
void AppViewModel::escape_(KeyAction action) {
  switch (action) {
    case KeyAction::PRESS:
      escape_down_ = true;
      escape_held_ = false;
      notify_(Notice::HINT, EXIT_HINT);
      break;
    case KeyAction::HOLD:
      if (escape_down_) {
        escape_held_ = true;
        quit_.set(1);
      }
      break;
    case KeyAction::RELEASE:
      if (std::exchange(escape_down_, false)) {
        notify_(Notice::NONE, "");
        if (!escape_held_) {
          back_();
        }
      }
      break;
  }
}

void AppViewModel::back_() {
  if (page() == Page::GALLERY && !gallery_.cancel()) {
    show_(Page::CAMERA);
  }
}

void AppViewModel::show_(Page page) { page_.set(static_cast<std::int32_t>(page)); }

// A notice is an event: the same text twice is shown twice (LVGL only tells observers of a
// string subject about changes).
void AppViewModel::notify_(Notice kind, const char* message) {
  notice_kind_.set(static_cast<std::int32_t>(kind));  // first: observers of the text read it
  if (std::strcmp(notice_.value(), message) == 0) {
    notice_.notify();
  } else {
    notice_.set(message);
  }
}

void AppViewModel::take_screenshot_() {
  const bool saved =
      screenshot_handler_ && std::holds_alternative<std::filesystem::path>(screenshot_handler_());
  notify_(saved ? Notice::DONE : Notice::ERROR, saved ? SCREENSHOT_DONE : SCREENSHOT_FAIL);
}

Page AppViewModel::page() const { return static_cast<Page>(page_.value()); }

lv_subject_t* AppViewModel::page_subject() { return page_.native(); }
lv_subject_t* AppViewModel::dark_mode_subject() { return dark_mode_.native(); }
lv_subject_t* AppViewModel::quit_subject() { return quit_.native(); }
lv_subject_t* AppViewModel::help_subject() { return help_.native(); }
lv_subject_t* AppViewModel::notice_subject() { return notice_.native(); }
lv_subject_t* AppViewModel::notice_kind_subject() { return notice_kind_.native(); }

}  // namespace viewmodel
