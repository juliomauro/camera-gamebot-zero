// SPDX-License-Identifier: MIT
//
// The camera page: the look in use, the shutter and the live viewfinder.
// Keys: 5 previous look, 6 take a photo, 7 next look, 8 surprise look.

#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <future>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "camera/latest_frame.h"
#include "looks/look_library.h"
#include "reactive/subjects.h"
#include "ui/camera_model.h"
#include "viewmodel/keys.h"

namespace viewmodel {

class CameraViewModel {
 public:
  // Starts taking a photo with the current palette; the future holds an error message, or
  // nothing once the photo is saved.
  using PhotoResult  = std::future<std::optional<std::string>>;
  using PhotoHandler = std::function<PhotoResult(const std::string& palette, bool caption)>;

  explicit CameraViewModel(std::uint32_t seed = std::random_device{}());

  // Where the look in use is remembered between runs. Set it before set_looks, which goes
  // back to the remembered look; every change of look is then saved there.
  void set_last_look_file(std::filesystem::path file);
  void set_looks(std::vector<kcam::looks::Look> looks);
  void set_photo_handler(PhotoHandler handler);  // none: "No camera"
  void set_shutter_sound(std::function<void()> play);
  void set_viewfinder(kcam::camera::LatestFrame* frames);  // nullptr: no live image

  void press(Key key);
  void poll();            // call often from the UI thread: finishes a photo
  void wait_for_photo();  // blocks until a photo in progress is finished
  bool photo_in_progress() const;

  lv_subject_t* look_name_subject();
  lv_subject_t* look_position_subject();            // "2/6"
  lv_subject_t* look_index_subject();               // 0 = Natural
  lv_subject_t* status_subject();                   // "" when there is nothing to say
  lv_subject_t* caption_subject();                  // "NAME" or "NO NAME": the frame caption
  std::string current_palette() const;  // the gb palette id of the selected look
  bool caption_on() const;              // whether the saved frame carries the M5STACK caption
  kcam::camera::LatestFrame* viewfinder() const;

 private:
  void change_look_(bool changed);
  void take_photo_();
  void publish_look_();
  void remember_look_();

  std::vector<kcam::looks::Look> looks_;
  kcam::ui::CameraModel camera_{{}};
  std::mt19937 rng_;
  PhotoHandler photo_handler_;
  PhotoResult pending_photo_;
  std::function<void()> shutter_sound_;
  kcam::camera::LatestFrame* viewfinder_ = nullptr;
  std::filesystem::path last_look_file_;
  std::string saved_look_id_;  // the look id in last_look_file_, as far as we know

  bool caption_on_ = true;  // M5STACK / Cardputer Zero text on the saved frame

  reactive::StringSubject<48> look_name_;
  reactive::StringSubject<16> look_position_;
  reactive::IntSubject look_index_;
  reactive::StringSubject<64> status_;
  reactive::StringSubject<12> caption_;
};

}  // namespace viewmodel
