// SPDX-License-Identifier: MIT
//
// The looks shipped with Keychain Camera (assets/looks) must all load cleanly and behave as
// their names promise.

#include <doctest/doctest.h>

#include <string>
#include <vector>

#include "looks/apply_lut.h"
#include "looks/look_library.h"
#include "support/test_paths.h"

using kcam::looks::apply_lut;
using kcam::looks::load_looks;
using kcam::looks::Look;
using kcam::looks::LookLibrary;
using kcam::looks::Rgb;

namespace {

LookLibrary builtin() { return load_looks({builtin_looks_dir()}); }

const Look* find(const LookLibrary& library, const std::string& id) {
  for (const Look& look : library.looks) {
    if (look.id == id) {
      return &look;
    }
  }
  return nullptr;
}

}  // namespace

TEST_CASE("every built-in look loads without problems") {
  const LookLibrary library = builtin();

  for (const auto& problem : library.problems) {
    FAIL_CHECK(problem.path.string()
               << " line " << problem.error.line << ": " << problem.error.message);
  }
  std::vector<std::string> ids;
  for (const Look& look : library.looks) {
    ids.push_back(look.id);
    CHECK(look.lut.size == 17);
    CHECK_FALSE(look.name.empty());
  }
  CHECK(ids == std::vector<std::string>{"cool", "faded", "mono", "pop", "warm"});
}

TEST_CASE("built-in looks do what their names say") {
  const LookLibrary library = builtin();
  const Rgb grey{0.5F, 0.5F, 0.5F};
  const Rgb orange{0.9F, 0.5F, 0.2F};

  const Look* mono = find(library, "mono");
  REQUIRE(mono != nullptr);
  const Rgb mono_orange = apply_lut(mono->lut, orange);
  CHECK(mono_orange.r == doctest::Approx(mono_orange.g).epsilon(0.01));
  CHECK(mono_orange.g == doctest::Approx(mono_orange.b).epsilon(0.01));

  const Look* warm = find(library, "warm");
  REQUIRE(warm != nullptr);
  const Rgb warm_grey = apply_lut(warm->lut, grey);
  CHECK(warm_grey.r > warm_grey.b);

  const Look* cool = find(library, "cool");
  REQUIRE(cool != nullptr);
  const Rgb cool_grey = apply_lut(cool->lut, grey);
  CHECK(cool_grey.b > cool_grey.r);

  const Look* faded = find(library, "faded");
  REQUIRE(faded != nullptr);
  CHECK(apply_lut(faded->lut, {0.0F, 0.0F, 0.0F}).r > 0.05F);  // lifted blacks

  const Look* pop = find(library, "pop");
  REQUIRE(pop != nullptr);
  const Rgb pop_orange = apply_lut(pop->lut, orange);
  CHECK(pop_orange.r - pop_orange.b > orange.r - orange.b);  // more saturated
}
