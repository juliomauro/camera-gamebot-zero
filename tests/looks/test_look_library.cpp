// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "looks/look_library.h"
#include "support/temp_dir.h"

namespace fs = std::filesystem;
using kcam::looks::load_looks;
using kcam::looks::LookLibrary;
using kcam::looks::MAX_CUBE_FILE_BYTES;

namespace {

// A fresh, empty directory that is deleted with everything in it at the end of the test.

void write_file(const fs::path& path, const std::string& content) {
  std::ofstream file(path, std::ios::binary);
  file << content;
}

// A valid 2-point LUT whose first entry is (black_level, 0, 0), so tests can tell files apart.
std::string cube(const std::string& title, float black_level = 0.0F) {
  std::string text = title.empty() ? "" : "TITLE \"" + title + "\"\n";
  text += "LUT_3D_SIZE 2\n" + std::to_string(black_level) +
          " 0 0\n1 0 0\n0 1 0\n1 1 0\n0 0 1\n1 0 1\n0 1 1\n1 1 1\n";
  return text;
}

std::vector<std::string> ids(const LookLibrary& library) {
  std::vector<std::string> result;
  result.reserve(library.looks.size());
  for (const auto& look : library.looks) {
    result.push_back(look.id);
  }
  return result;
}

}  // namespace

TEST_CASE("loads every .cube file in a folder, sorted by id") {
  const TempDir dir;
  write_file(dir.path() / "sunset.cube", cube("Golden Sunset"));
  write_file(dir.path() / "arcade.cube", cube(""));
  write_file(dir.path() / "mono.cube", cube("Mono"));

  const LookLibrary library = load_looks({dir.path()});

  CHECK(library.problems.empty());
  REQUIRE(ids(library) == std::vector<std::string>{"arcade", "mono", "sunset"});
  CHECK(library.looks[2].name == "Golden Sunset");
  CHECK(library.looks[0].name == "arcade");  // no TITLE: the id is the name
  CHECK(library.looks[1].lut.size == 2);
}

TEST_CASE("ignores other files and does not enter subfolders") {
  const TempDir dir;
  write_file(dir.path() / "look.cube", cube(""));
  write_file(dir.path() / "notes.txt", "not a look");
  write_file(dir.path() / "look.cube.bak", cube(""));
  write_file(dir.subfolder("nested") / "hidden.cube", cube(""));
  dir.subfolder("folder.cube");  // a folder with a .cube name is not a file

  const LookLibrary library = load_looks({dir.path()});

  CHECK(library.problems.empty());
  CHECK(ids(library) == std::vector<std::string>{"look"});
}

TEST_CASE("the .cube extension is matched in any case") {
  const TempDir dir;
  write_file(dir.path() / "windows.CUBE", cube(""));
  write_file(dir.path() / "mixed.Cube", cube(""));

  CHECK(ids(load_looks({dir.path()})) == std::vector<std::string>{"mixed", "windows"});
}

TEST_CASE("a later folder replaces looks with the same id") {
  const TempDir dir;
  const fs::path built_in = dir.subfolder("built-in");
  const fs::path user     = dir.subfolder("user");
  write_file(built_in / "classic.cube", cube("Classic", 0.0F));
  write_file(built_in / "vivid.cube", cube("Vivid"));
  write_file(user / "classic.cube", cube("My Classic", 0.5F));
  write_file(user / "extra.cube", cube("Extra"));

  const LookLibrary library = load_looks({built_in, user});

  REQUIRE(ids(library) == std::vector<std::string>{"classic", "extra", "vivid"});
  CHECK(library.looks[0].name == "My Classic");
  CHECK(library.looks[0].lut.table[0].r == doctest::Approx(0.5));
}

TEST_CASE("missing folders are skipped without a problem") {
  const TempDir dir;
  write_file(dir.path() / "look.cube", cube(""));

  const LookLibrary library = load_looks({dir.path() / "does-not-exist", dir.path()});

  CHECK(library.problems.empty());
  CHECK(ids(library) == std::vector<std::string>{"look"});
}

TEST_CASE("an empty folder gives an empty library") {
  const TempDir dir;
  const LookLibrary library = load_looks({dir.path()});
  CHECK(library.looks.empty());
  CHECK(library.problems.empty());
}

TEST_CASE("a broken file is reported and the other looks still load") {
  const TempDir dir;
  write_file(dir.path() / "good.cube", cube(""));
  write_file(dir.path() / "broken.cube", "LUT_3D_SIZE 2\n0 0\n");

  const LookLibrary library = load_looks({dir.path()});

  CHECK(ids(library) == std::vector<std::string>{"good"});
  REQUIRE(library.problems.size() == 1);
  CHECK(library.problems[0].path == dir.path() / "broken.cube");
  CHECK(library.problems[0].error.line == 2);
}

TEST_CASE("a broken file does not hide a valid look with the same id in an earlier folder") {
  const TempDir dir;
  const fs::path built_in = dir.subfolder("built-in");
  const fs::path user     = dir.subfolder("user");
  write_file(built_in / "classic.cube", cube("Classic"));
  write_file(user / "classic.cube", "not a cube file\n");

  const LookLibrary library = load_looks({built_in, user});

  REQUIRE(ids(library) == std::vector<std::string>{"classic"});
  CHECK(library.looks[0].name == "Classic");
  CHECK(library.problems.size() == 1);
}

TEST_CASE("an unreadable file is reported") {
  const TempDir dir;
  fs::create_symlink(dir.path() / "missing-target.cube", dir.path() / "dangling.cube");

  const LookLibrary library = load_looks({dir.path()});

  CHECK(library.looks.empty());
  REQUIRE(library.problems.size() == 1);
  CHECK(library.problems[0].path == dir.path() / "dangling.cube");
  CHECK(library.problems[0].error.line == 0);
}

TEST_CASE("an oversized file is reported without being loaded") {
  const TempDir dir;
  const fs::path huge = dir.path() / "huge.cube";
  write_file(huge, cube(""));
  fs::resize_file(huge, MAX_CUBE_FILE_BYTES + 1);  // sparse: no real disk use

  const LookLibrary library = load_looks({dir.path()});

  CHECK(library.looks.empty());
  REQUIRE(library.problems.size() == 1);
  CHECK(library.problems[0].path == huge);
  CHECK(library.problems[0].error.message.find("large") != std::string::npos);
}

TEST_CASE("a folder path that is not a folder is reported") {
  const TempDir dir;
  const fs::path file = dir.path() / "plain-file";
  write_file(file, "hello");

  const LookLibrary library = load_looks({file});

  CHECK(library.looks.empty());
  REQUIRE(library.problems.size() == 1);
  CHECK(library.problems[0].path == file);
}
