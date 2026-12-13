// SPDX-License-Identifier: MIT

#include "view/screens/gallery_screen.h"

#include <algorithm>
#include <variant>

#include "photo/album.h"
#include "photo/photo.h"
#include "platform/assets.h"
#include "ui/viewfinder.h"
#include "view/icons.h"
#include "view/theme.h"

namespace view {
namespace {

// Classic DMG palette, so the gallery matches the capture screen.
constexpr std::uint32_t DMG_DARK  = 0x0F380F;
constexpr std::uint32_t DMG_MID   = 0x306230;
constexpr std::uint32_t DMG_LIGHT = 0x9BBC0F;
constexpr int BAR_H               = 18;

lv_obj_t* make_bar(lv_obj_t* parent, int y) {
  lv_obj_t* bar = make_box(parent, SCREEN_WIDTH, BAR_H);
  lv_obj_set_pos(bar, 0, y);
  lv_obj_set_style_bg_color(bar, rgb(DMG_DARK), 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_70, 0);
  return bar;
}

lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, std::uint32_t color) {
  lv_obj_t* label = lv_label_create(parent);
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_style_text_color(label, rgb(color), 0);
  return label;
}

lv_obj_t* make_icon(lv_obj_t* parent, const lv_font_t* font, const char* glyph, int cx) {
  lv_obj_t* icon = make_label(parent, font, DMG_LIGHT);
  lv_label_set_text(icon, glyph);
  lv_obj_align(icon, LV_ALIGN_TOP_MID, cx - SCREEN_WIDTH / 2, 1);
  return icon;
}

// A small "VIDEO" tag shown over a video's poster, hidden until refresh() finds one.
lv_obj_t* make_video_badge(lv_obj_t* parent, const lv_font_t* font) {
  lv_obj_t* badge = make_box(parent, 44, 16);
  lv_obj_set_style_bg_color(badge, rgb(DMG_DARK), 0);
  lv_obj_set_style_bg_opa(badge, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(badge, 3, 0);
  lv_obj_t* label = make_label(badge, font, DMG_LIGHT);
  lv_label_set_text(label, "VIDEO");
  lv_obj_center(label);
  lv_obj_add_flag(badge, LV_OBJ_FLAG_HIDDEN);
  return badge;
}

// Shows `photo` (or DMG-dark for none), decoded at the smallest JPEG scale that covers `image`.
void draw(Rgb565Image& image, const std::filesystem::path* photo) {
  std::vector<std::uint16_t>& pixels = image.pixels();
  std::fill(pixels.begin(), pixels.end(), kcam::photo::pack_rgb565(0x0F, 0x38, 0x0F));
  if (photo != nullptr) {
    const auto preview = kcam::photo::read_preview(*photo, image.width(), image.height());
    if (const auto* frame = std::get_if<kcam::camera::Frame>(&preview)) {
      kcam::ui::fit_frame(*frame, image.width(), image.height(), pixels);
    }
  }
  image.refresh();
}

void changed(lv_observer_t* observer, lv_subject_t*) {
  static_cast<GalleryScreen*>(lv_observer_get_user_data(observer))->refresh();
}

void badge_shown(lv_obj_t* badge, bool shown) {
  if (shown) {
    lv_obj_remove_flag(badge, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(badge, LV_OBJ_FLAG_HIDDEN);
  }
}

}  // namespace

GalleryScreen::GalleryScreen(viewmodel::AppViewModel& app, platform::Assets& assets)
    : PageScreen(app, assets, Chrome::NONE),
      gallery_(app.gallery()),
      photo_(content(), PHOTO_WIDTH, PHOTO_HEIGHT),
      full_screen_(make_box(root(), SCREEN_WIDTH, SCREEN_HEIGHT)),  // child of root: above the HUD
      full_photo_(full_screen_, FULL_WIDTH, FULL_HEIGHT) {
  lv_obj_set_style_bg_color(content(), rgb(DMG_DARK), 0);
  lv_obj_set_style_bg_opa(content(), LV_OPA_COVER, 0);
  lv_obj_center(photo_.obj());

  const lv_font_t* small     = assets.text_font(11, platform::Weight::BOLD);
  const lv_font_t* icon_font = assets.icon_font(18);

  // Top HUD: "GALLERY" and the photo position.
  lv_obj_t* top   = make_bar(content(), 0);
  lv_obj_t* title = make_label(top, small, DMG_LIGHT);
  lv_label_set_text(title, "GALLERY");
  lv_obj_set_pos(title, 6, 3);
  lv_obj_t* position = make_label(top, small, DMG_MID);
  lv_obj_set_width(position, 120);
  lv_obj_set_style_text_align(position, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_set_pos(position, SCREEN_WIDTH - 126, 3);
  lv_label_bind_text(position, gallery_.position_subject(), nullptr);

  // Bottom HUD: keys 4..8 as Phosphor icons.
  lv_obj_t* bottom = make_bar(content(), SCREEN_HEIGHT - BAR_H);
  make_icon(bottom, icon_font, icon::CAMERA, 30);        // 4 back to camera
  make_icon(bottom, icon_font, icon::CARET_LEFT, 96);    // 5 newer
  make_icon(bottom, icon_font, icon::FULL_SCREEN, 160);  // 6 full screen
  make_icon(bottom, icon_font, icon::CARET_RIGHT, 224);  // 7 older
  make_icon(bottom, icon_font, icon::TRASH, 290);        // 8 delete

  // Full-screen overlay: the whole photo on a DMG-dark field.
  lv_obj_set_pos(full_screen_, 0, 0);
  lv_obj_set_style_bg_color(full_screen_, rgb(DMG_DARK), 0);
  lv_obj_set_style_bg_opa(full_screen_, LV_OPA_COVER, 0);
  lv_obj_center(full_photo_.obj());

  // "VIDEO" tags, one over each photo view, shown by refresh() for a video's poster.
  video_badge_ = make_video_badge(content(), small);
  lv_obj_align_to(video_badge_, photo_.obj(), LV_ALIGN_TOP_LEFT, 4, 4);
  full_video_badge_ = make_video_badge(full_screen_, small);
  lv_obj_align_to(full_video_badge_, full_photo_.obj(), LV_ALIGN_TOP_LEFT, 4, 4);

  lv_subject_add_observer_obj(gallery_.position_subject(), changed, full_screen_, this);
  lv_subject_add_observer_obj(gallery_.fullscreen_subject(), changed, full_screen_, this);
}

const Rgb565Image& GalleryScreen::photo() const { return photo_; }
const Rgb565Image& GalleryScreen::full_photo() const { return full_photo_; }
bool GalleryScreen::full_screen() const {
  return !lv_obj_has_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
}

// Only the picture on screen is decoded.
void GalleryScreen::refresh() {
  const std::filesystem::path* photo = gallery_.photo();
  const bool video                   = photo != nullptr && kcam::photo::has_video(*photo);
  const bool full                    = lv_subject_get_int(gallery_.fullscreen_subject()) != 0;
  if (full) {
    lv_obj_remove_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
    draw(full_photo_, photo);
  } else {
    lv_obj_add_flag(full_screen_, LV_OBJ_FLAG_HIDDEN);
    draw(photo_, photo);
  }
  badge_shown(video_badge_, video && !full);
  badge_shown(full_video_badge_, video && full);
}

}  // namespace view
