// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <iostream>
#include <sstream>

#include "logger/logger.h"

TEST_CASE("log lines name the app and the level") {
  CHECK(logger::line(logger::Level::INFO, "ready") == "gamebot-camera INFO: ready");
  CHECK(logger::line(logger::Level::WARN, "slow") == "gamebot-camera WARN: slow");
  CHECK(logger::line(logger::Level::ERROR, "no display") == "gamebot-camera ERROR: no display");
}

TEST_CASE("messages are formatted and written to the log stream, one per line") {
  std::ostringstream captured;
  std::streambuf* old = std::clog.rdbuf(captured.rdbuf());
  logger::info("{} looks loaded", 6);
  logger::warn("cannot open {}", "/tmp/x");
  logger::error("{}", "no display");
  std::clog.rdbuf(old);
  CHECK(captured.str() ==
        "gamebot-camera INFO: 6 looks loaded\n"
        "gamebot-camera WARN: cannot open /tmp/x\n"
        "gamebot-camera ERROR: no display\n");
}
