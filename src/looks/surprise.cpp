// SPDX-License-Identifier: MIT

#include "looks/surprise.h"

namespace kcam::looks {

std::optional<std::size_t> draw_surprise(std::size_t look_count,
                                         std::optional<std::size_t> current,
                                         std::mt19937& rng) {
  const bool has_current       = current.has_value() && *current < look_count;
  const std::size_t candidates = has_current ? look_count - 1 : look_count;
  if (candidates == 0) {
    return std::nullopt;
  }
  // Draw among the candidates, then skip over the current look: every other look
  // keeps exactly the same probability.
  std::size_t drawn = std::uniform_int_distribution<std::size_t>(0, candidates - 1)(rng);
  if (has_current && drawn >= *current) {
    ++drawn;
  }
  return drawn;
}

}  // namespace kcam::looks
