// SPDX-License-Identifier: MIT
//
// Guards the readability of the app palette: body text must reach WCAG AA contrast
// (4.5:1) on every surface it is drawn on, in light and dark mode.

#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <set>

#include "view/colors.h"

namespace {

double channel_luminance(std::uint32_t channel) {
  const double c = static_cast<double>(channel) / 255.0;
  return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}

double relative_luminance(std::uint32_t rgb) {
  return 0.2126 * channel_luminance((rgb >> 16U) & 0xFFU) +
         0.7152 * channel_luminance((rgb >> 8U) & 0xFFU) + 0.0722 * channel_luminance(rgb & 0xFFU);
}

double contrast(std::uint32_t a, std::uint32_t b) {
  const double la = relative_luminance(a);
  const double lb = relative_luminance(b);
  return (std::max(la, lb) + 0.05) / (std::min(la, lb) + 0.05);
}

constexpr double WCAG_AA_TEXT     = 4.5;
constexpr double WCAG_AA_GRAPHICS = 3.0;

}  // namespace

TEST_CASE("the contrast formula matches known WCAG values") {
  CHECK(contrast(0x000000, 0xFFFFFF) == doctest::Approx(21.0));
  CHECK(contrast(0x777777, 0xFFFFFF) == doctest::Approx(4.48).epsilon(0.01));
}

TEST_CASE("text is readable on every background, in both modes") {
  for (const bool dark : {false, true}) {
    const view::color::Scheme& scheme = view::color::scheme(dark);
    CAPTURE(dark);
    for (const std::uint32_t background : {scheme.background, scheme.surface, scheme.bar}) {
      CAPTURE(background);
      CHECK(contrast(scheme.text, background) >= WCAG_AA_TEXT);
    }
    // The help card's keys and footer sit on the surface colour.
    CHECK(contrast(scheme.accent_text, scheme.surface) >= WCAG_AA_TEXT);
    CHECK(contrast(scheme.text_dim, scheme.surface) >= WCAG_AA_TEXT);
  }
}

TEST_CASE("notice edges stand out from the notice, in both modes") {
  for (const bool dark : {false, true}) {
    const view::color::Scheme& scheme = view::color::scheme(dark);
    CAPTURE(dark);
    for (const std::uint32_t edge : {scheme.done, scheme.warning, scheme.error}) {
      CAPTURE(edge);
      CHECK(contrast(edge, scheme.surface) >= WCAG_AA_GRAPHICS);
    }
  }
}

TEST_CASE("dark mode picks the dark scheme") {
  CHECK(&view::color::scheme(true) == &view::color::DARK);
  CHECK(&view::color::scheme(false) == &view::color::LIGHT);
  CHECK(view::color::DARK.background == view::color::LIGHT.text);  // sumi both ways
}

TEST_CASE("the rainbow ribbon has five distinct colours in Keychain Camera order") {
  const std::set<std::uint32_t> distinct(view::color::RIBBON.begin(), view::color::RIBBON.end());
  CHECK(distinct.size() == 5);
  CHECK(view::color::RIBBON[0] == 0xE63B2EU);  // aka, red first
  CHECK(view::color::RIBBON[4] == 0x2C7FB8U);  // ao, blue last
}
