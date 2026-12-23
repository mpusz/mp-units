// The MIT License (MIT)
//
// Copyright (c) 2018 Mateusz Pusz
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.

#include "almost_equals.h"
#include <catch2/catch_template_test_macros.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cmath>
#include <cstdint>
#include <limits>
#include <numbers>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/angular.h>
#include <mp-units/systems/si.h>
#endif

using namespace mp_units;
using namespace mp_units::angular;
using namespace mp_units::angular::unit_symbols;

inline constexpr struct half_revolution final : named_unit<"hrev", π * radian> {
} half_revolution;
inline constexpr auto hrev = half_revolution;

TEST_CASE("value_cast should not truncate for valid inputs", "[value_cast]")
{
  SECTION("num > den > 1, irr = 1")
  {
    REQUIRE_THAT(value_cast<grad>(9 * deg), AlmostEquals(10 * grad));
    REQUIRE_THAT(value_cast<grad>(360 * deg), AlmostEquals(400 * grad));
  }

  SECTION("1 < num < den, irr = 1")
  {
    REQUIRE_THAT(value_cast<deg>(10 * grad), AlmostEquals(9 * deg));
    REQUIRE_THAT(value_cast<deg>(400 * grad), AlmostEquals(360 * deg));
  }


  SECTION("num > den = 1, irr > 1")
  {
    REQUIRE_THAT(value_cast<rad>(1 * rev), AlmostEquals(6 * rad));
    REQUIRE_THAT(value_cast<rad>(5 * rev), AlmostEquals(31 * rad));
    REQUIRE_THAT(value_cast<rad>(10 * rev), AlmostEquals(63 * rad));
    REQUIRE_THAT(value_cast<rad>(20 * rev), AlmostEquals(126 * rad));
  }

  SECTION("1 = num < den, irr < 1")
  {
    REQUIRE_THAT(value_cast<rev>(6 * rad), AlmostEquals(1 * rev));
    REQUIRE_THAT(value_cast<rev>(31 * rad), AlmostEquals(5 * rev));
    REQUIRE_THAT(value_cast<rev>(63 * rad), AlmostEquals(10 * rev));
    REQUIRE_THAT(value_cast<rev>(126 * rad), AlmostEquals(20 * rev));
  }

  SECTION("rational = 1, irrational > 1")
  {
    REQUIRE_THAT(value_cast<rad>(1 * hrev), AlmostEquals(3 * rad));
    REQUIRE_THAT(value_cast<rad>(10 * hrev), AlmostEquals(31 * rad));
    REQUIRE_THAT(value_cast<rad>(20 * hrev), AlmostEquals(63 * rad));
    REQUIRE_THAT(value_cast<rad>(40 * hrev), AlmostEquals(126 * rad));
  }

  SECTION("rational = 1, irrational < 1")
  {
    REQUIRE_THAT(value_cast<hrev>(3 * rad), AlmostEquals(1 * hrev));
    REQUIRE_THAT(value_cast<hrev>(31 * rad), AlmostEquals(10 * hrev));
    REQUIRE_THAT(value_cast<hrev>(63 * rad), AlmostEquals(20 * hrev));
    REQUIRE_THAT(value_cast<hrev>(126 * rad), AlmostEquals(40 * hrev));
  }

  SECTION("rational > 1, irrational < 1")
  {
    // rad -> deg: factor = 180/π ≈ 57.296
    REQUIRE_THAT(value_cast<deg>(1 * rad), AlmostEquals(57 * deg));
    REQUIRE_THAT(value_cast<deg>(3 * rad), AlmostEquals(171 * deg));
    REQUIRE_THAT(value_cast<deg>(6 * rad), AlmostEquals(343 * deg));
    REQUIRE_THAT(value_cast<deg>(9 * rad), AlmostEquals(515 * deg));
  }

  SECTION("rational < 1, irrational > 1")
  {
    // deg -> rad: factor = π/180 ≈ 0.01745
    REQUIRE_THAT(value_cast<rad>(180 * deg), AlmostEquals(3 * rad));
    REQUIRE_THAT(value_cast<rad>(360 * deg), AlmostEquals(6 * rad));
    REQUIRE_THAT(value_cast<rad>(540 * deg), AlmostEquals(9 * rad));
    REQUIRE_THAT(value_cast<rad>(1080 * deg), AlmostEquals(18 * rad));
  }
}


TEMPLATE_TEST_CASE("value_cast should not overflow internally for valid inputs", "[value_cast]", std::int8_t,
                   std::uint8_t, std::int16_t, std::uint16_t, std::int32_t, std::uint32_t)
{
  // max()/20: small enough so that none of the tested factors are likely to cause overflow, but still be nonzero;
  // the "easy" test to verify the test itself is good.
  std::vector<TestType> test_values = {static_cast<TestType>(std::numeric_limits<TestType>::max() / 20),
                                       static_cast<TestType>(std::numeric_limits<TestType>::max() - 1)};
  if (std::is_signed_v<TestType>) {
    test_values.push_back(static_cast<TestType>(std::numeric_limits<TestType>::min() + 1));
  }

  for (TestType tv : test_values) {
    SECTION("grad <-> deg")
    {
      auto deg_number = static_cast<TestType>(std::trunc(0.9 * tv));
      auto grad_number = static_cast<TestType>(std::round(deg_number / 0.9));
      INFO(MP_UNITS_STD_FMT::format("{} deg ~ {} grad", deg_number, grad_number));
      REQUIRE_THAT(value_cast<grad>(deg_number * deg), AlmostEquals(grad_number * grad));
      REQUIRE_THAT(value_cast<deg>(grad_number * grad), AlmostEquals(deg_number * deg));
    }


    SECTION("rad <-> rev")
    {
      auto rev_number = static_cast<TestType>(std::trunc(0.5 * std::numbers::inv_pi * tv));
      auto rad_number = static_cast<TestType>(std::round(2 * std::numbers::pi * rev_number));
      INFO(MP_UNITS_STD_FMT::format("{} rev ~ {} rad", rev_number, rad_number));
      REQUIRE_THAT(value_cast<rad>(rev_number * rev), AlmostEquals(rad_number * rad));
      REQUIRE_THAT(value_cast<rev>(rad_number * rad), AlmostEquals(rev_number * rev));
    }

    SECTION("deg -> rad")
    {
      // The factor π/180 has rational numerator 1, so the compile-time
      // scaling_overflows_non_zero_values check passes for all integral
      // representation types — any degree value can be converted to radians
      // without internal intermediate overflow.
      // (The reverse, rad -> deg, has factor 180/π whose rational numerator 180
      //  exceeds the range of int8_t, so that direction is correctly rejected at
      //  compile time for that type and is covered by the narrower-value tests
      //  for types where 180 fits within the range.)
      auto deg_number = tv;
      auto rad_number = static_cast<TestType>(std::trunc(std::numbers::pi / 180.0 * deg_number));
      INFO(MP_UNITS_STD_FMT::format("{} deg ~ {} rad", deg_number, rad_number));
      REQUIRE_THAT(value_cast<rad>(deg_number * deg), AlmostEquals(rad_number * rad));
    }
  }
}

TEST_CASE("an irrational factor honors every rounding policy", "[value_cast][rounding]")
{
  // The reference is computed in `long double`, which is exact to better than 1e-6 deg for these
  // values also where it is a `double`, so a value that close to a rounding boundary is skipped.
  // A factor with 32 fractional bits got about one of these in 500 wrong.
  const long double factor = 180.0L / std::numbers::pi_v<long double>;
  for (int value = -37'000'000; value <= 37'000'000; value += 997) {  // 37000000 rad is 2.1e9 deg
    const long double exact = value * factor;
    const long double frac = exact - std::floor(exact);
    if (frac < 1e-6L || frac > 1 - 1e-6L || std::abs(frac - 0.5L) < 1e-6L) continue;
    INFO(value << " rad");
    CHECK(value_cast<deg>(value * rad).numerical_value_in(deg) == static_cast<int>(std::trunc(exact)));
    CHECK(value_cast<deg>(value * rad, rounded).numerical_value_in(deg) == static_cast<int>(std::floor(exact + 0.5L)));
    CHECK(value_cast<deg>(value * rad, rounded_down).numerical_value_in(deg) == static_cast<int>(std::floor(exact)));
    CHECK(value_cast<deg>(value * rad, rounded_up).numerical_value_in(deg) == static_cast<int>(std::ceil(exact)));
  }
}

TEST_CASE("floating-point scaling rounds once", "[value_cast]")
{
  // the values are not constants, so the run-time code path is the one tested
  volatile double metres = 1'609'344.0;
  volatile float single = 1.1f;

  SECTION("a rational factor applies to the exact value: 1609344 m are 1000 mi")
  {
    CHECK(scale_by_magnitude<double>(mag_ratio<125, 201'168>, metres) == 1000.0);
    CHECK(scale_by_magnitude<int>(mag_ratio<125, 201'168>, metres) == 1000);
  }

  SECTION("the scaling runs in the more precise type")
  {
    const float value = single;
    CHECK(value_cast<si::milli<si::metre>, double>(value * si::metre).numerical_value_in(si::milli<si::metre>) ==
          static_cast<double>(value) * 1000.0);
  }
}

// `utility::value_fits_in` is the debug precondition of the narrowing in a conversion to an integer.
// The conversion truncates first, so the bounds are those of the truncated value.
TEST_CASE("a conversion to an integer accepts every value that truncates into range", "[value_cast][nan]")
{
  volatile double below_zero = -0.5;
  volatile double below_lowest = -128.5;

  SECTION("values that truncate into range")
  {
    CHECK(value_cast<unsigned>(below_zero * si::metre).numerical_value_in(si::metre) == 0u);
    CHECK(value_cast<std::int8_t>(below_lowest * si::metre).numerical_value_in(si::metre) == -128);
    CHECK(utility::value_fits_in<unsigned>(-0.5));
    CHECK(utility::value_fits_in<std::int64_t>(-9'223'372'036'854'775'808.0));
    CHECK_FALSE(utility::value_fits_in<unsigned>(-1.0));
  }

  // The deliberate exception to NaN propagation: a NaN truncates to no integer at all, so the
  // predicate rejects it. It fails when the comparisons are rewritten in a form a NaN passes.
  SECTION("a NaN does not fit")
  {
    CHECK_FALSE(utility::value_fits_in<int>(std::numeric_limits<double>::quiet_NaN()));
    CHECK_FALSE(utility::value_fits_in<unsigned>(std::numeric_limits<double>::quiet_NaN()));
    CHECK_FALSE(utility::value_fits_in<std::int64_t>(std::numeric_limits<long double>::quiet_NaN()));
  }
}
