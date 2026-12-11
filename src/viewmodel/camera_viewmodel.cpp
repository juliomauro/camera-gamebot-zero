// SPDX-License-Identifier: MIT

#include "viewmodel/camera_viewmodel.h"

#include <algorithm>
#include <chrono>
#include <utility>

#include "looks/last_look.h"

namespace viewmodel {
namespace {

// Kept short on purpose: the screen only speaks when there is something to say.
constexpr const char* READY     = "";
constexpr const char* SHOOTING  = "…";
constexpr const char* SAVED     = "Saved";
constexpr const char* NO_CAMERA = "No camera";
constexpr const char* NO_LOOKS  = "No looks";

}  // namespace

CameraViewModel::CameraViewModel(std::uint32_t seed)
    : rng_(seed),
      look_name_(kcam::ui::NATURAL_LOOK_NAME),
      look_position_("1/1"),
      caption_("NAME") {}

void CameraViewModel::set_last_look_file(std::filesystem::path file) {
  last_look_file_ = std::move(file);
}

void CameraViewModel::set_looks(std::vector<kcam::looks::Look> looks) {
  looks_ = std::move(looks);
  std::vector<std::string> names;
  names.reserve(looks_.size());
  for (const auto& look : looks_) {
    names.push_back(look.name);
  }
  camera_ = kcam::ui::CameraModel(std::move(names));

  // Back to the remembered look, which then counts as saved.
  saved_look_id_.clear();
  if (!last_look_file_.empty()) {
    const std::string id = kcam::looks::read_last_look(last_look_file_);
    const auto found     = std::find_if(looks_.begin(), looks_.end(), [&id](const auto& look) {
      return look.id == id;
    });
    if (found != looks_.end()) {
      camera_.select_look(static_cast<std::size_t>(found - looks_.begin()) + 1);
      saved_look_id_ = id;
    }
  }
  status_.set(READY);
  publish_look_();
}

void CameraViewModel::set_photo_handler(PhotoHandler handler) {
  photo_handler_ = std::move(handler);
}

void CameraViewModel::set_shutter_sound(std::function<void()> play) {
  shutter_sound_ = std::move(play);
}

void CameraViewModel::set_viewfinder(kcam::camera::LatestFrame* frames) { viewfinder_ = frames; }

void CameraViewModel::press(Key key) {
  switch (key) {
    case Key::FIVE:
      camera_.previous_look();
      change_look_(true);
      break;
    case Key::SIX:
      take_photo_();
      break;
    case Key::SEVEN:
      camera_.next_look();
      change_look_(true);
      break;
    case Key::EIGHT:
      caption_on_ = !caption_on_;
      caption_.set(caption_on_ ? "NAME" : "NO NAME");
      status_.set(caption_on_ ? "Name on" : "Name off");
      break;
    default:
      break;  // the app's keys
  }
}

// After a key that changes the look: nothing while shooting (the look is locked), otherwise
// show the new look, or say there is no other look to draw.
void CameraViewModel::change_look_(bool changed) {
  if (camera_.shutter() != kcam::ui::ShutterState::READY) {
    return;
  }
  status_.set(changed || camera_.look_count() > 1 ? READY : NO_LOOKS);
  publish_look_();
}

void CameraViewModel::take_photo_() {
  if (!camera_.begin_shot()) {
    return;  // already shooting
  }
  if (!photo_handler_) {
    camera_.finish_shot(std::string(NO_CAMERA));
    status_.set(NO_CAMERA);
    return;
  }
  status_.set(SHOOTING);
  if (shutter_sound_) {
    shutter_sound_();
  }
  pending_photo_ = photo_handler_(current_palette(), caption_on_);
}

void CameraViewModel::poll() {
  if (!pending_photo_.valid() ||
      pending_photo_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) {
    return;
  }
  std::optional<std::string> error = pending_photo_.get();
  status_.set(error ? error->c_str() : SAVED);
  camera_.finish_shot(std::move(error));
}

void CameraViewModel::wait_for_photo() {
  if (pending_photo_.valid()) {
    pending_photo_.wait();
    poll();
  }
}

bool CameraViewModel::photo_in_progress() const { return pending_photo_.valid(); }

lv_subject_t* CameraViewModel::look_name_subject() { return look_name_.native(); }
lv_subject_t* CameraViewModel::look_position_subject() { return look_position_.native(); }
lv_subject_t* CameraViewModel::look_index_subject() { return look_index_.native(); }
lv_subject_t* CameraViewModel::status_subject() { return status_.native(); }
lv_subject_t* CameraViewModel::caption_subject() { return caption_.native(); }

bool CameraViewModel::caption_on() const { return caption_on_; }

std::string CameraViewModel::current_palette() const {
  const std::size_t index = camera_.current_look();
  // Index 0 ("DMG") is the default green palette; the rest carry their palette id in Look::id.
  return index == 0 ? std::string("dmg") : looks_[index - 1].id;
}

kcam::camera::LatestFrame* CameraViewModel::viewfinder() const { return viewfinder_; }

void CameraViewModel::publish_look_() {
  look_name_.set(camera_.current_look_name().c_str());
  const std::string position =
      std::to_string(camera_.current_look() + 1) + "/" + std::to_string(camera_.look_count());
  look_position_.set(position.c_str());
  look_index_.set(static_cast<std::int32_t>(camera_.current_look()));
  remember_look_();
}

// Saves the look in use when it changes. A remembered look that is gone (Natural is shown
// instead) stays in the file until the user picks another look.
void CameraViewModel::remember_look_() {
  const std::size_t index = camera_.current_look();
  std::string id          = index == 0 ? std::string() : looks_[index - 1].id;
  if (last_look_file_.empty() || id == saved_look_id_) {
    return;
  }
  kcam::looks::write_last_look(last_look_file_, id);  // if it fails, only the memory is lost
  saved_look_id_ = std::move(id);
}

}  // namespace viewmodel
