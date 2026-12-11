// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <string>

#include "reactive/subjects.h"
#include "support/lvgl_test.h"

TEST_CASE("an int subject holds its value and tells its observers") {
  ensure_lvgl();
  reactive::IntSubject subject(3);
  CHECK(subject.value() == 3);
  int calls = 0;
  lv_subject_add_observer(
      subject.native(),
      [](lv_observer_t* o, lv_subject_t*) { ++*static_cast<int*>(lv_observer_get_user_data(o)); },
      &calls);
  CHECK(calls == 1);  // observers hear the value when they start watching
  subject.set(4);
  CHECK(subject.value() == 4);
  CHECK(calls == 2);
}

TEST_CASE("a string subject copies its text, cuts what does not fit, and takes null as empty") {
  ensure_lvgl();
  reactive::StringSubject<6> subject("hi");
  CHECK(std::string(subject.value()) == "hi");
  subject.set("hello world");
  CHECK(std::string(subject.value()) == "hello");  // 5 characters and the terminator
  subject.set(nullptr);
  CHECK(std::string(subject.value()).empty());
}

TEST_CASE("observers are removed with the subject") {
  ensure_lvgl();
  lv_obj_t* label = nullptr;
  {
    reactive::StringSubject<8> subject("x");
    label = lv_label_create(lv_screen_active());
    lv_label_bind_text(label, subject.native(), nullptr);
    CHECK(std::string(lv_label_get_text(label)) == "x");
  }
  lv_obj_delete(label);  // would touch the dead subject if the observer were still there
}
