// SPDX-License-Identifier: MIT

#include <doctest/doctest.h>

#include <cstddef>
#include <optional>
#include <random>
#include <vector>

#include "looks/surprise.h"

using kcam::looks::draw_surprise;

namespace {

constexpr std::mt19937::result_type SEED = 20261127;

// How many times each index was drawn in `draws` attempts. Fails the test on nullopt.
std::vector<int> histogram(std::size_t look_count,
                           std::optional<std::size_t> current,
                           int draws,
                           std::mt19937& rng) {
  std::vector<int> counts(look_count, 0);
  for (int i = 0; i < draws; ++i) {
    const auto drawn = draw_surprise(look_count, current, rng);
    if (!drawn.has_value()) {
      FAIL("draw_surprise returned nothing");
      return counts;
    }
    REQUIRE(*drawn < look_count);
    ++counts[*drawn];
  }
  return counts;
}

// Pearson chi-square statistic of `counts` against a uniform distribution over the
// indexes in `expected_indexes`.
double chi_square(const std::vector<int>& counts,
                  const std::vector<std::size_t>& expected_indexes) {
  int total = 0;
  for (const std::size_t i : expected_indexes) {
    total += counts[i];
  }
  const double expected = static_cast<double>(total) / static_cast<double>(expected_indexes.size());
  double statistic      = 0.0;
  for (const std::size_t i : expected_indexes) {
    const double difference = static_cast<double>(counts[i]) - expected;
    statistic += difference * difference / expected;
  }
  return statistic;
}

// Chi-square critical values at p = 0.001 for 4 and 5 degrees of freedom: a fair draw
// exceeds them once in a thousand seeds, and the seed is fixed, so the test is stable.
constexpr double CRITICAL_4_DOF = 18.467;
constexpr double CRITICAL_5_DOF = 20.515;

}  // namespace

TEST_CASE("there is nothing to draw without looks") {
  std::mt19937 rng(SEED);
  CHECK_FALSE(draw_surprise(0, std::nullopt, rng).has_value());
}

TEST_CASE("with a single look there is nothing else to draw") {
  std::mt19937 rng(SEED);
  CHECK_FALSE(draw_surprise(1, 0, rng).has_value());
}

TEST_CASE("with a single look and none selected, that look is drawn") {
  std::mt19937 rng(SEED);
  CHECK(draw_surprise(1, std::nullopt, rng) == std::optional<std::size_t>{0});
}

TEST_CASE("with two looks the other one is always drawn") {
  std::mt19937 rng(SEED);
  for (int i = 0; i < 100; ++i) {
    CHECK(draw_surprise(2, 0, rng) == std::optional<std::size_t>{1});
    CHECK(draw_surprise(2, 1, rng) == std::optional<std::size_t>{0});
  }
}

TEST_CASE("the current look is never drawn, and the others are drawn fairly") {
  std::mt19937 rng(SEED);
  const std::vector<int> counts = histogram(6, 3, 60000, rng);

  CHECK(counts[3] == 0);
  CHECK(chi_square(counts, {0, 1, 2, 4, 5}) < CRITICAL_4_DOF);
}

TEST_CASE("the first and the last look can be the current one") {
  std::mt19937 rng(SEED);
  const std::vector<int> first_current = histogram(5, 0, 20000, rng);
  const std::vector<int> last_current  = histogram(5, 4, 20000, rng);

  CHECK(first_current[0] == 0);
  CHECK(last_current[4] == 0);
  CHECK(chi_square(first_current, {1, 2, 3, 4}) < CRITICAL_4_DOF);
  CHECK(chi_square(last_current, {0, 1, 2, 3}) < CRITICAL_4_DOF);
}

TEST_CASE("with no current look every look is drawn fairly") {
  std::mt19937 rng(SEED);
  const std::vector<int> counts = histogram(6, std::nullopt, 60000, rng);
  CHECK(chi_square(counts, {0, 1, 2, 3, 4, 5}) < CRITICAL_5_DOF);
}

TEST_CASE("a current index out of range counts as no current look") {
  std::mt19937 rng(SEED);
  const std::vector<int> counts = histogram(4, 9, 20000, rng);
  for (const int count : counts) {
    CHECK(count > 0);
  }
}

TEST_CASE("the same seed gives the same sequence of surprises") {
  std::mt19937 first(SEED);
  std::mt19937 second(SEED);
  for (int i = 0; i < 1000; ++i) {
    const auto a = draw_surprise(7, 2, first);
    REQUIRE(a.has_value());
    REQUIRE(a == draw_surprise(7, 2, second));
  }
}
