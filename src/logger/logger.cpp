// SPDX-License-Identifier: MIT

#include "logger/logger.h"

#include <iostream>

namespace logger {

std::string line(Level level, const std::string& message) {
  const char* name = level == Level::INFO ? "INFO" : level == Level::WARN ? "WARN" : "ERROR";
  return std::string("gamebot-camera ") + name + ": " + message;
}

void write(Level level, const std::string& message) { std::clog << line(level, message) << '\n'; }

}  // namespace logger
