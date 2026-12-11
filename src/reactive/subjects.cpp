// SPDX-License-Identifier: MIT

#include "reactive/subjects.h"

namespace reactive {

Subject::~Subject() { lv_subject_deinit(&subject_); }

IntSubject::IntSubject(std::int32_t value) { lv_subject_init_int(&subject_, value); }

std::int32_t IntSubject::value() const { return lv_subject_get_int(mutable_native_()); }

void IntSubject::set(std::int32_t value) { lv_subject_set_int(&subject_, value); }

}  // namespace reactive
