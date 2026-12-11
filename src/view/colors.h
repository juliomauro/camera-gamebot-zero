// SPDX-License-Identifier: MIT
//
// Keychain Camera's colours (docs/design.md): washi paper, sumi ink and a rainbow ribbon.
// Text contrast is checked by tests/view/test_palette.cpp.

#pragma once

#include <array>
#include <cstdint>

namespace view::color {

// The five ribbon stripes, top to bottom: aka, daidai, kiiro, midori, ao.
constexpr std::array<std::uint32_t, 5> RIBBON = {0xe63b2e, 0xf39237, 0xf7c844, 0x43a35b, 0x2c7fb8};

struct Scheme {
  std::uint32_t background;  // the screen
  std::uint32_t surface;     // panels and the help card
  std::uint32_t bar;         // title and key bars
  std::uint32_t border;
  std::uint32_t text;
  std::uint32_t text_dim;     // the help footer
  std::uint32_t accent;       // aka: LVGL's main colour
  std::uint32_t accent_text;  // aka dark or light enough to read: keys in the help
  std::uint32_t info;         // ao: LVGL's secondary colour
  std::uint32_t done;         // a notice that went well
  std::uint32_t warning;      // the exit hint
  std::uint32_t error;
};

// One field per line, in the order of Scheme (C++17 has no designated initialisers).
constexpr Scheme LIGHT = {
    0xf5efe3,  // background: washi
    0xebe3d3,  // surface
    0xe6dcc8,  // bar
    0xd6ccb8,  // border
    0x1e1c1a,  // text: sumi
    0x675f52,  // text_dim: darker than the template's, to read on the card
    0xe63b2e,  // accent: aka
    0xb3261e,  // accent_text: deep aka
    0x2c7fb8,  // info: ao
    0x3a8a4f,  // done: midori, deep enough to see on paper
    0xb35d10,  // warning: daidai, deep enough to see on paper
    0xb3261e,  // error: deep aka, readable on paper
};

constexpr Scheme DARK = {
    0x1e1c1a,  // background: sumi
    0x2a2724,  // surface
    0x121110,  // bar
    0x4a4640,  // border
    0xece6da,  // text: washi-tinted
    0x9a9386,  // text_dim
    0xe63b2e,  // accent: aka
    0xff6b5e,  // accent_text: light aka
    0x7fb6e0,  // info
    0x5dbb73,  // done
    0xf39237,  // warning
    0xff6b5e,  // error
};

constexpr const Scheme& scheme(bool dark) { return dark ? DARK : LIGHT; }

}  // namespace view::color
