// SPDX-License-Identifier: MIT
//
// One line per message on stderr ("keychain-camera WARN: ..."), which the device's journal keeps.
// Messages use fmt's {} placeholders: logger::warn("cannot open {}", path).

#pragma once

#include <fmt/format.h>

#include <string>
#include <utility>

namespace logger {

enum class Level { INFO, WARN, ERROR };

std::string line(Level level, const std::string& message);  // the line written, without '\n'
void write(Level level, const std::string& message);

template <typename... Args>
void info(fmt::format_string<Args...> format, Args&&... args) {
  write(Level::INFO, fmt::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
void warn(fmt::format_string<Args...> format, Args&&... args) {
  write(Level::WARN, fmt::format(format, std::forward<Args>(args)...));
}

template <typename... Args>
void error(fmt::format_string<Args...> format, Args&&... args) {
  write(Level::ERROR, fmt::format(format, std::forward<Args>(args)...));
}

}  // namespace logger
