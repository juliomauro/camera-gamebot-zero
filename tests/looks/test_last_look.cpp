// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>

#include "looks/last_look.h"
#include "support/temp_dir.h"

namespace fs = std::filesystem;
using kcam::looks::read_last_look;
using kcam::looks::write_last_look;

TEST_CASE("the last look is read back after it is written") {
  const TempDir dir;
  const fs::path file = dir.path() / "new folder" / "last_look";

  REQUIRE(write_last_look(file, "warm"));
  CHECK(read_last_look(file) == "warm");
  REQUIRE(write_last_look(file, ""));  // Natural
  CHECK(read_last_look(file).empty());
}

TEST_CASE("a missing file means Natural") {
  const TempDir dir;
  CHECK(read_last_look(dir.path() / "last_look").empty());
}

TEST_CASE("a hand-edited file is read without spaces or extra lines") {
  const TempDir dir;
  std::ofstream(dir.path() / "last_look") << "  pop \r\nsomething else\n";
  CHECK(read_last_look(dir.path() / "last_look") == "pop");
}

TEST_CASE("a file that cannot be written says so") {
  const TempDir dir;
  CHECK_FALSE(write_last_look(dir.path(), "warm"));  // a folder, not a file
}
