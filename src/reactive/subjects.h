// SPDX-License-Identifier: MIT
//
// LVGL subjects owned by C++ objects: views observe them, view models set them.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "lvgl.h"

namespace reactive {

class Subject {
 public:
  Subject() = default;
  virtual ~Subject();  // removes every observer still attached
  Subject(const Subject&)            = delete;
  Subject& operator=(const Subject&) = delete;

  lv_subject_t* native() { return &subject_; }
  void notify() { lv_subject_notify(&subject_); }  // even if the value did not change

 protected:
  lv_subject_t* mutable_native_() const { return const_cast<lv_subject_t*>(&subject_); }

  lv_subject_t subject_{};
};

class IntSubject final : public Subject {
 public:
  explicit IntSubject(std::int32_t value = 0);
  std::int32_t value() const;
  void set(std::int32_t value);
};

// A string of at most Size - 1 bytes; longer text is cut.
template <std::size_t Size>
class StringSubject final : public Subject {
  static_assert(Size > 1, "room for at least one character and the terminator");

 public:
  explicit StringSubject(const char* value = "") {
    lv_subject_init_string(&subject_, buffer_.data(), previous_.data(), Size, value);
  }
  const char* value() const { return lv_subject_get_string(mutable_native_()); }
  void set(const char* value) { lv_subject_copy_string(&subject_, value != nullptr ? value : ""); }

 private:
  std::array<char, Size> buffer_{};
  std::array<char, Size> previous_{};
};

}  // namespace reactive
