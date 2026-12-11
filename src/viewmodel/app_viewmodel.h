// SPDX-License-Identifier: MIT
//
// The whole app: which page is on screen, and what every key does.
//
//   4        camera: open the gallery; gallery: same as a short ESC
//   5 to 8   the page on screen (see CameraViewModel and GalleryViewModel)
//   ESC      tap: step back (full screen or a pending delete, then the gallery);
//            hold: exit, from any page. While it is down, a hint says how to exit.
//   Fn+H     show or hide the key help; while it shows, only ESC (closes it) and Fn+J work
//   Fn+J     screenshot

#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <random>
#include <string>
#include <variant>

#include "reactive/subjects.h"
#include "viewmodel/camera_viewmodel.h"
#include "viewmodel/gallery_viewmodel.h"
#include "viewmodel/keys.h"

namespace viewmodel {

enum class Page { CAMERA, GALLERY };

// What a short message at the bottom of the screen means: HINT stays until it is cleared,
// DONE and ERROR go away by themselves.
enum class Notice { NONE, HINT, DONE, ERROR };

class AppViewModel {
 public:
  // A saved screenshot, or why it failed.
  using ScreenshotResult  = std::variant<std::filesystem::path, std::string>;
  using ScreenshotHandler = std::function<ScreenshotResult()>;

  static constexpr const char* TITLE = "GameBot Camera";

  explicit AppViewModel(std::uint32_t seed = std::random_device{}());

  CameraViewModel& camera();
  GalleryViewModel& gallery();
  void set_photos_folder(std::filesystem::path folder);
  void set_dark_mode(bool dark);
  void set_screenshot_handler(ScreenshotHandler handler);

  void key(Key key, KeyAction action);
  Page page() const;

  lv_subject_t* page_subject();
  lv_subject_t* dark_mode_subject();
  lv_subject_t* quit_subject();
  lv_subject_t* help_subject();         // 1 while the key help shows
  lv_subject_t* notice_subject();       // "" when there is none
  lv_subject_t* notice_kind_subject();  // a Notice

 private:
  void escape_(KeyAction action);
  void back_();
  void show_(Page page);
  void notify_(Notice kind, const char* message);
  void take_screenshot_();

  CameraViewModel camera_;
  GalleryViewModel gallery_;
  std::filesystem::path photos_folder_;
  ScreenshotHandler screenshot_handler_;
  bool escape_down_ = false;  // pressed outside the help, not yet released
  bool escape_held_ = false;

  reactive::IntSubject page_;
  reactive::IntSubject dark_mode_;
  reactive::IntSubject quit_;
  reactive::IntSubject help_;
  reactive::StringSubject<48> notice_;
  reactive::IntSubject notice_kind_;
};

}  // namespace viewmodel
