// SPDX-License-Identifier: MIT
//
// Sets (or, with nullptr, unsets) an environment variable for one test, then restores it.

#pragma once

#include <cstdlib>
#include <optional>
#include <string>

class ScopedEnv {
 public:
  ScopedEnv(const char* name, const char* value)
      : name_(name) {
    if (const char* old = std::getenv(name)) {
      old_ = old;
    }
    set_(value);
  }
  ~ScopedEnv() { set_(old_ ? old_->c_str() : nullptr); }
  ScopedEnv(const ScopedEnv&)            = delete;
  ScopedEnv& operator=(const ScopedEnv&) = delete;

 private:
  void set_(const char* value) const {
    if (value != nullptr) {
      setenv(name_.c_str(), value, 1);
    } else {
      unsetenv(name_.c_str());
    }
  }

  std::string name_;
  std::optional<std::string> old_;
};
