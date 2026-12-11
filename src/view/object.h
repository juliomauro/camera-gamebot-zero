// SPDX-License-Identifier: MIT
//
// An LVGL object deleted with its owner, unless LVGL deleted it already (with its parent).

#pragma once

#include <memory>

#include "lvgl.h"

namespace view {

struct ObjectDeleter {
  void operator()(lv_obj_t* obj) const {
    if (lv_obj_is_valid(obj)) {
      lv_obj_delete(obj);
    }
  }
};

using Object = std::unique_ptr<lv_obj_t, ObjectDeleter>;

// A plain container: no style, no scrolling.
inline lv_obj_t* make_box(lv_obj_t* parent, int width, int height) {
  lv_obj_t* box = lv_obj_create(parent);
  lv_obj_remove_style_all(box);
  lv_obj_set_size(box, width, height);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  return box;
}

}  // namespace view
