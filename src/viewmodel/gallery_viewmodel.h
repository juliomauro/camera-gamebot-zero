// SPDX-License-Identifier: MIT
//
// The gallery page: the photos taken so far, newest first.
// Keys: 5 newer photo, 6 full screen, 7 older photo, 8 delete (8 again to confirm).
// In full screen or while a delete waits, any other key only cancels them.

#pragma once

#include <filesystem>

#include "reactive/subjects.h"
#include "ui/gallery.h"
#include "viewmodel/keys.h"

namespace viewmodel {

class GalleryViewModel {
 public:
  GalleryViewModel();

  void open(const std::filesystem::path& folder);  // lists the photos and shows the newest
  void press(Key key);
  bool cancel();  // ends full screen or a pending delete; false if neither was on

  lv_subject_t* position_subject();            // "2/12", or what the gallery has to say
  lv_subject_t* fullscreen_subject();          // 1 while the photo fills the screen
  const std::filesystem::path* photo() const;  // nullptr when there is none

 private:
  bool fullscreen_() const;
  void delete_photo_();
  void publish_();

  kcam::ui::Gallery gallery_;
  bool confirm_delete_ = false;  // the next 8 deletes the photo
  reactive::StringSubject<32> position_;
  reactive::IntSubject fullscreen_subject_;
};

}  // namespace viewmodel
