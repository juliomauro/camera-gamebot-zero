// SPDX-License-Identifier: MIT

#include "view/screens/camera_screen.h"

#include "gb/gb_render.h"
#include "platform/assets.h"
#include "view/icons.h"
#include "view/object.h"
#include "view/theme.h"

namespace view {
namespace {

// Classic DMG palette, used for the HUD chrome whatever palette the preview shows.
constexpr std::uint32_t DMG_DARK  = 0x0F380F;
constexpr std::uint32_t DMG_MID   = 0x306230;
constexpr std::uint32_t DMG_LIGHT = 0x9BBC0F;

constexpr int BAR_H   = 18;
constexpr int GUIDE_W = 194;  // the 8:7 region (170 * 8 / 7) that becomes the photo
constexpr int GUIDE_X = (SCREEN_WIDTH - GUIDE_W) / 2;
constexpr int GUIDE_R = GUIDE_X + GUIDE_W;

lv_obj_t* make_bar(lv_obj_t* parent, int y, int height) {
  lv_obj_t* bar = make_box(parent, SCREEN_WIDTH, height);
  lv_obj_set_pos(bar, 0, y);
  lv_obj_set_style_bg_color(bar, rgb(DMG_DARK), 0);
  lv_obj_set_style_bg_opa(bar, LV_OPA_70, 0);
  return bar;
}

// A filled rectangle in `color` at `opa` (the crop shades, guide lines and corner ticks).
lv_obj_t*
make_rect(lv_obj_t* parent, int x, int y, int w, int h, std::uint32_t color, lv_opa_t opa) {
  lv_obj_t* r = make_box(parent, w, h);
  lv_obj_set_pos(r, x, y);
  lv_obj_set_style_bg_color(r, rgb(color), 0);
  lv_obj_set_style_bg_opa(r, opa, 0);
  lv_obj_set_style_radius(r, 0, 0);
  return r;
}

lv_obj_t* make_label(lv_obj_t* parent, const lv_font_t* font, std::uint32_t color) {
  lv_obj_t* label = lv_label_create(parent);
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_style_text_color(label, rgb(color), 0);
  return label;
}

// One bottom-bar key icon (Phosphor glyph) centred on `cx`.
lv_obj_t* make_icon(lv_obj_t* parent, const lv_font_t* font, const char* glyph, int cx, int cy) {
  lv_obj_t* icon = make_label(parent, font, DMG_LIGHT);
  lv_label_set_text(icon, glyph);
  lv_obj_align(icon, LV_ALIGN_TOP_MID, cx - SCREEN_WIDTH / 2, cy);
  return icon;
}

}  // namespace

CameraScreen::CameraScreen(viewmodel::AppViewModel& app, platform::Assets& assets)
    : PageScreen(app, assets, Chrome::NONE),
      camera_(app.camera()),
      preview_(content(), SCREEN_WIDTH, SCREEN_HEIGHT) {
  lv_obj_set_pos(preview_.obj(), 0, 0);

  const lv_font_t* small      = assets.text_font(11, platform::Weight::BOLD);
  const lv_font_t* icon_font  = assets.icon_font(18);
  const lv_font_t* shoot_font = assets.icon_font(24);

  // Crop guide: darken the two columns outside the 8:7 capture area, then bracket it brightly.
  make_rect(content(), 0, 0, GUIDE_X, SCREEN_HEIGHT, DMG_DARK, LV_OPA_60);
  make_rect(content(), GUIDE_R, 0, SCREEN_WIDTH - GUIDE_R, SCREEN_HEIGHT, DMG_DARK, LV_OPA_60);
  make_rect(content(), GUIDE_X - 2, BAR_H, 2, SCREEN_HEIGHT - 2 * BAR_H, DMG_LIGHT, LV_OPA_COVER);
  make_rect(content(), GUIDE_R, BAR_H, 2, SCREEN_HEIGHT - 2 * BAR_H, DMG_LIGHT, LV_OPA_COVER);
  for (int side = 0; side < 2; ++side) {
    const int x = side == 0 ? GUIDE_X - 2 : GUIDE_R - 12;
    make_rect(content(), x, BAR_H, 14, 3, DMG_LIGHT, LV_OPA_COVER);                      // top tick
    make_rect(content(), x, SCREEN_HEIGHT - BAR_H - 3, 14, 3, DMG_LIGHT, LV_OPA_COVER);  // bottom
  }

  // Top HUD: palette name (left), the frame-caption state (centre), look position (right).
  lv_obj_t* top  = make_bar(content(), 0, BAR_H);
  lv_obj_t* name = make_label(top, small, DMG_LIGHT);
  lv_obj_set_pos(name, 6, 3);
  lv_label_bind_text(name, camera_.look_name_subject(), nullptr);
  lv_obj_t* caption = make_label(top, small, DMG_MID);
  lv_obj_align(caption, LV_ALIGN_TOP_MID, 0, 3);
  lv_label_bind_text(caption, camera_.caption_subject(), nullptr);
  lv_obj_t* pos = make_label(top, small, DMG_MID);
  lv_obj_set_width(pos, 60);
  lv_obj_set_style_text_align(pos, LV_TEXT_ALIGN_RIGHT, 0);
  lv_obj_set_pos(pos, SCREEN_WIDTH - 66, 3);
  lv_label_bind_text(pos, camera_.look_position_subject(), nullptr);

  // Bottom HUD: the five keys 4..8 as Phosphor icons, left to right, shoot emphasised.
  lv_obj_t* bottom = make_bar(content(), SCREEN_HEIGHT - BAR_H, BAR_H);
  make_icon(bottom, icon_font, icon::IMAGES, 30, 1);        // 4 gallery
  make_icon(bottom, icon_font, icon::CARET_LEFT, 96, 1);    // 5 previous palette
  make_icon(bottom, shoot_font, icon::CAMERA, 160, -3);     // 6 shoot
  make_icon(bottom, icon_font, icon::CARET_RIGHT, 224, 1);  // 7 next palette
  make_icon(bottom, icon_font, icon::SPARKLE, 290, 1);      // 8 toggle caption

  // Status line (saved / errors / "Name on/off"), driven by the view model; empty when quiet.
  lv_obj_t* status = make_label(content(), small, DMG_LIGHT);
  lv_obj_set_width(status, SCREEN_WIDTH);
  lv_obj_set_style_text_align(status, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_bg_color(status, rgb(DMG_DARK), 0);
  lv_obj_set_style_bg_opa(status, LV_OPA_70, 0);
  lv_obj_set_style_pad_ver(status, 2, 0);
  lv_obj_set_pos(status, 0, SCREEN_HEIGHT - BAR_H - 20);
  lv_label_bind_text(status, camera_.status_subject(), nullptr);

  // Recording badge: a red dot in the capture area's top-left, shown only while recording.
  rec_badge_ = make_box(content(), 10, 10);
  lv_obj_set_pos(rec_badge_, GUIDE_X + 6, BAR_H + 6);
  lv_obj_set_style_bg_color(rec_badge_, rgb(0xE00000), 0);
  lv_obj_set_style_bg_opa(rec_badge_, LV_OPA_COVER, 0);
  lv_obj_set_style_radius(rec_badge_, LV_RADIUS_CIRCLE, 0);
  lv_obj_add_flag(rec_badge_, LV_OBJ_FLAG_HIDDEN);

  // "NO SIGNAL" cover, created last so it sits on top, until the first camera frame arrives.
  no_signal_ = make_box(content(), SCREEN_WIDTH, SCREEN_HEIGHT);
  lv_obj_set_pos(no_signal_, 0, 0);
  lv_obj_set_style_bg_color(no_signal_, rgb(DMG_DARK), 0);
  lv_obj_set_style_bg_opa(no_signal_, LV_OPA_COVER, 0);
  lv_obj_t* no_label =
      make_label(no_signal_, assets.text_font(18, platform::Weight::BOLD), DMG_LIGHT);
  lv_label_set_text(no_label, "GAMEBOT CAMERA\nno signal");
  lv_obj_set_style_text_align(no_label, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(no_label);

  timer_ = lv_timer_create(
      [](lv_timer_t* timer) { static_cast<CameraScreen*>(lv_timer_get_user_data(timer))->tick(); },
      TICK_MS,
      this);
}

CameraScreen::~CameraScreen() { lv_timer_delete(timer_); }

void CameraScreen::tick() {
  camera_.poll();
  if (camera_.recording()) {
    lv_obj_remove_flag(rec_badge_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(rec_badge_, LV_OBJ_FLAG_HIDDEN);
  }
  kcam::camera::LatestFrame* frames = camera_.viewfinder();
  if (frames == nullptr || !frames->take(frame_) || frame_.bytes.empty()) {
    return;
  }
  gb::render_preview(frame_.bytes.data(),
                     frame_.size.width,
                     frame_.size.height,
                     preview_.width(),
                     preview_.height(),
                     camera_.current_palette(),
                     preview_.pixels().data());
  preview_.refresh();
  if (!had_frame_) {
    lv_obj_add_flag(no_signal_, LV_OBJ_FLAG_HIDDEN);
    had_frame_ = true;
  }
}

}  // namespace view
