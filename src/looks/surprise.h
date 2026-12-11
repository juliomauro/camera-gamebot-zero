// SPDX-License-Identifier: MIT
//
// The "surprise me" draw: pick another look at random, like opening a blind box.

#pragma once

#include <cstddef>
#include <optional>
#include <random>

namespace kcam::looks {

// Returns the index of a look chosen uniformly among the `look_count` looks, excluding
// `current`. A `current` outside the range counts as no current look.
// Returns nullopt when there is no other look to draw.
// The generator is passed in so that callers decide the seed and tests are reproducible.
std::optional<std::size_t> draw_surprise(std::size_t look_count,
                                         std::optional<std::size_t> current,
                                         std::mt19937& rng);

}  // namespace kcam::looks
