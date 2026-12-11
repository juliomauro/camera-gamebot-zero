// SPDX-License-Identifier: MIT
//
// Where tests find the repository's assets. On the CardputerZero the source tree is not
// there, so KCAM_ASSETS_DIR can point at a copied assets folder instead.

#pragma once

#include <cstdlib>
#include <filesystem>

inline std::filesystem::path assets_dir() {
  if (const char* dir = std::getenv("KCAM_ASSETS_DIR")) {
    return dir;
  }
  return KCAM_SOURCE_DIR "/assets";
}

inline std::filesystem::path builtin_looks_dir() { return assets_dir() / "looks"; }
