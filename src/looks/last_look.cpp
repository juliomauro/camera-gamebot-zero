// SPDX-License-Identifier: MIT

#include "looks/last_look.h"

#include <cctype>
#include <fstream>

namespace kcam::looks {

std::string read_last_look(const std::filesystem::path& file) {
  std::ifstream input(file);
  std::string id;
  std::getline(input, id);
  const auto is_space = [](char c) { return std::isspace(static_cast<unsigned char>(c)) != 0; };
  while (!id.empty() && is_space(id.back())) {
    id.pop_back();
  }
  std::size_t start = 0;
  while (start < id.size() && is_space(id[start])) {
    ++start;
  }
  return id.substr(start);
}

bool write_last_look(const std::filesystem::path& file, const std::string& id) {
  std::error_code error;
  std::filesystem::create_directories(file.parent_path(), error);
  std::ofstream output(file, std::ios::trunc);
  output << id << '\n';
  output.close();
  return !output.fail();
}

}  // namespace kcam::looks
