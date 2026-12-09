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
#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers.hpp>
#include <mp-units/bits/diagnostics.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cmath>
#include <complex>
#include <limits>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/math.h>
#include <mp-units/systems/angular.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/usc.h>
#endif

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

inline constexpr struct mean_sea_level final : mp_units::absolute_point_origin<mp_units::isq::altitude> {
} mean_sea_level;

// classical

TEST_CASE("math operations", "[math]")
{
  SECTION("'pow<N>()' on quantity changes the value and the dimension accordingly")
  {
    SECTION("'pow<0>(q)' returns '1'") { CHECK(pow<0>(2 * isq::length[m]) == 1 * one); }

    SECTION("'pow<1>(q)' returns 'q'") { CHECK(pow<1>(2 * isq::length[m]) == 2 * isq::length[m]); }

    SECTION("'pow<2>(q)' squares both the value and a dimension")
    {
      CHECK(pow<2>(2 * isq::length[m]) == 4 * isq::area[m2]);
    }

    SECTION("'pow<3>(q)' cubes both the value and a dimension")
    {
      CHECK(pow<3>(2 * isq::length[m]) == 8 * isq::volume[m3]);
    }
  }

  SECTION("'sqrt()' on quantity changes the value and the dimension accordingly")
  {
    REQUIRE(sqrt(4 * isq::area[m2]) == 2 * isq::length[m]);
  }

  SECTION("'cbrt()' on quantity changes the value and the dimension accordingly")
  {
    REQUIRE(cbrt(8 * isq::volume[m3]) == 2 * isq::length[m]);
  }

  SECTION("'fma()' on quantity changes the value and the dimension accordingly")
  {
    REQUIRE(fma(1.0 * isq::length[m], 2.0 * one, 2.0 * isq::length[m]) == 4.0 * isq::length[m]);
    REQUIRE(fma(isq::speed(10.0 * m / s), isq::duration(2.0 * s), isq::height(42.0 * m)) == isq::length(62.0 * m));
  }

  SECTION("'fma()' on a quantity point adds the product to the point")
  {
    REQUIRE(fma(2. * m / s, 3. * s, point<m>(1.)) == point<m>(7.));
    REQUIRE(fma(2. * (K / s), 3. * s, point<deg_C>(20.)) == point<deg_C>(26.));
    REQUIRE(fma(2 * m / s, 3 * s, point<m>(1)) == point<m>(7.));
    REQUIRE(fma(2 * (K / s), 3 * s, point<deg_C>(20)) == point<deg_C>(26.));
  }

  SECTION("fmod functions")
  {
    SECTION("fmod should work on the same quantities")
    {
      REQUIRE(fmod(4. * isq::length[km], 3. * isq::length[km]) == 1. * isq::length[km]);
      REQUIRE(fmod(-9. * isq::length[km], 3. * isq::length[km]) == -0. * isq::length[km]);
      REQUIRE(fmod(3 * isq::length[km], 2 * isq::length[km]) == 1 * isq::length[km]);
      REQUIRE(fmod(4 * isq::length[km], 2.5f * isq::length[km]) == 1.5 * isq::length[km]);
    }
    SECTION("fmod should work with different units of the same dimension")
    {
      REQUIRE(fmod(4. * isq::length[km], 3000. * isq::length[m]) == 1000. * isq::length[m]);
      REQUIRE(fmod(-9. * isq::length[km], 3000. * isq::length[m]) == -0. * isq::length[m]);
      REQUIRE(fmod(3. * isq::length[km], 2000. * isq::length[m]) == 1000 * isq::length[m]);
      REQUIRE(fmod(4 * isq::length[km], 2500 * isq::length[m]) == 1500 * isq::length[m]);
    }
  }

  SECTION("remainder functions")
  {
    SECTION("remainder should work on the same quantities")
    {
      REQUIRE(remainder(4. * isq::length[km], 3. * isq::length[km]) == 1. * isq::length[km]);
      REQUIRE(remainder(-9. * isq::length[km], 3. * isq::length[km]) == -0. * isq::length[km]);
      REQUIRE(remainder(3 * isq::length[km], 2 * isq::length[km]) == -1 * isq::length[km]);
      REQUIRE(remainder(4 * isq::length[km], 2.75f * isq::length[km]) == 1.25 * isq::length[km]);
    }
    SECTION("remainder should work with different units of the same dimension")
    {
      REQUIRE(remainder(4. * isq::length[km], 3000. * isq::length[m]) == 1000. * isq::length[m]);
      REQUIRE(remainder(-9. * isq::length[km], 3000. * isq::length[m]) == -0. * isq::length[m]);
      REQUIRE(remainder(3. * isq::length[km], 2000. * isq::length[m]) == -1000 * isq::length[m]);
      REQUIRE(remainder(4 * isq::length[km], 2750 * isq::length[m]) == 1250 * isq::length[m]);
    }
  }

  SECTION("'isfinite()' accepts dimensioned arguments") { REQUIRE(isfinite(4.0 * isq::length[m])); }

  SECTION("'isinf()' accepts dimensioned arguments") { REQUIRE(!isinf(4.0 * isq::length[m])); }

  SECTION("'isnan()' accepts dimensioned arguments") { REQUIRE(!isnan(4.0 * isq::length[m])); }

  SECTION("'isfinite()', 'isinf()', and 'isnan()' accept quantity points")
  {
    constexpr double inf = std::numeric_limits<double>::infinity();
    constexpr double nan = std::numeric_limits<double>::quiet_NaN();

    REQUIRE(isfinite(point<m>(2.)));
    REQUIRE(!isfinite(point<m>(inf)));
    REQUIRE(!isfinite(point<m>(-inf)));
    REQUIRE(!isfinite(point<m>(nan)));
    REQUIRE(isfinite(point<deg_C>(2.)));
    REQUIRE(!isfinite(point<deg_C>(inf)));
    REQUIRE(!isfinite(point<deg_C>(-inf)));
    REQUIRE(!isfinite(point<deg_C>(nan)));
    REQUIRE(isfinite(point<m>(2)));

    REQUIRE(!isinf(point<m>(2.)));
    REQUIRE(isinf(point<m>(inf)));
    REQUIRE(isinf(point<m>(-inf)));
    REQUIRE(!isinf(point<m>(nan)));
    REQUIRE(!isinf(point<deg_C>(2.)));
    REQUIRE(isinf(point<deg_C>(inf)));
    REQUIRE(isinf(point<deg_C>(-inf)));
    REQUIRE(!isinf(point<deg_C>(nan)));
    REQUIRE(!isinf(point<m>(2)));

    REQUIRE(!isnan(point<m>(2.)));
    REQUIRE(!isnan(point<m>(inf)));
    REQUIRE(!isnan(point<m>(-inf)));
    REQUIRE(isnan(point<m>(nan)));
    REQUIRE(!isnan(point<deg_C>(2.)));
    REQUIRE(!isnan(point<deg_C>(inf)));
    REQUIRE(!isnan(point<deg_C>(-inf)));
    REQUIRE(isnan(point<deg_C>(nan)));
    REQUIRE(!isnan(point<m>(2)));
  }


  SECTION("'pow<Num, Den>()' on quantity changes the value and the dimension accordingly")
  {
    REQUIRE(pow<1, 4>(16 * isq::area[m2]) == sqrt(4 * isq::length[m]));
  }

  // `exp` is deprecated, and still has to compute the right value until it is removed
  MP_UNITS_DIAGNOSTIC_PUSH
  MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
  SECTION("'exp()' raises e to the number in the unit `one`")
  {
    REQUIRE_THAT(exp(1. * one), AlmostEquals(std::exp(1.) * one));
    REQUIRE_THAT(exp(50. * percent), AlmostEquals(std::exp(0.5) * one));
    REQUIRE_THAT(exp(isq::length(3. * m) / isq::length(2. * km)), AlmostEquals(std::exp(0.0015) * one));
  }
  MP_UNITS_DIAGNOSTIC_POP

  SECTION("absolute functions on quantity returns the absolute value")
  {
    SECTION("'abs()' on a negative quantity returns the abs")
    {
      SECTION("integral representation") { REQUIRE(abs(-1 * isq::length[m]) == 1 * isq::length[m]); }

      SECTION("floating-point representation") { REQUIRE(abs(-1. * isq::length[m]) == 1 * isq::length[m]); }
    }

    SECTION("'abs()' on a positive quantity returns the abs")
    {
      SECTION("integral representation") { REQUIRE(abs(1 * isq::length[m]) == 1 * isq::length[m]); }

      SECTION("floating-point representation") { REQUIRE(abs(1. * isq::length[m]) == 1 * isq::length[m]); }
    }
  }

  SECTION("floor functions")
  {
    SECTION("floor 1 second with target unit second should be 1 second")
    {
      REQUIRE(floor<si::second>(1 * isq::duration[s]) == 1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<s>(1)) == point<s>(1));
    }
    SECTION("floor 1000 milliseconds with target unit second should be 1 second")
    {
      REQUIRE(floor<si::second>(1000 * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(1000)) == point<s>(1));
    }
    SECTION("floor 1001 milliseconds with target unit second should be 1 second")
    {
      REQUIRE(floor<si::second>(1001 * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(1001)) == point<s>(1));
    }
    SECTION("floor 1999 milliseconds with target unit second should be 1 second")
    {
      REQUIRE(floor<si::second>(1999 * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(1999)) == point<s>(1));
    }
    SECTION("floor -1000 milliseconds with target unit second should be -1 second")
    {
      REQUIRE(floor<si::second>(-1000 * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(-1000)) == point<s>(-1));
    }
    SECTION("floor -999 milliseconds with target unit second should be -1 second")
    {
      REQUIRE(floor<si::second>(-999 * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(-999)) == point<s>(-1));
    }
    SECTION("floor 1.3 seconds with target unit second should be 1 second")
    {
      REQUIRE(floor<si::second>(1.3 * isq::duration[s]) == 1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<s>(1.3)) == point<s>(1));
    }
    SECTION("floor -1.3 seconds with target unit second should be -2 seconds")
    {
      REQUIRE(floor<si::second>(-1.3 * isq::duration[s]) == -2 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<s>(-1.3)) == point<s>(-2));
    }
    SECTION("floor 1001. milliseconds with target unit second should be 1 second")
    {
      REQUIRE(floor<si::second>(1001. * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(1001.)) == point<s>(1));
    }
    SECTION("floor 1999. milliseconds with target unit second should be 1 second")
    {
      REQUIRE(floor<si::second>(1999. * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(1999.)) == point<s>(1));
    }
    SECTION("floor -1000. milliseconds with target unit second should be -1 second")
    {
      REQUIRE(floor<si::second>(-1000. * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(-1000.)) == point<s>(-1));
    }
    SECTION("floor -999. milliseconds with target unit second should be -1 second")
    {
      REQUIRE(floor<si::second>(-999. * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(floor<si::second>(point<ms>(-999.)) == point<s>(-1));
    }

    SECTION("floor newtons with target unit kilonewton")
    {
      REQUIRE(floor<si::kilo<si::newton>>(1500 * isq::force[N]) == 1 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(1500. * isq::force[N]) == 1 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(1500)) == point<kN>(1));
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(1500.)) == point<kN>(1));
      REQUIRE(floor<si::kilo<si::newton>>(2500 * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(2500. * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(2500)) == point<kN>(2));
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(2500.)) == point<kN>(2));
      REQUIRE(floor<si::kilo<si::newton>>(-1500 * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(-1500. * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(-1500)) == point<kN>(-2));
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(-1500.)) == point<kN>(-2));
      REQUIRE(floor<si::kilo<si::newton>>(-2500 * isq::force[N]) == -3 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(-2500. * isq::force[N]) == -3 * isq::force[kN]);
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(-2500)) == point<kN>(-3));
      REQUIRE(floor<si::kilo<si::newton>>(point<N>(-2500.)) == point<kN>(-3));
    }
    SECTION("floor between equivalent units")
    {
      REQUIRE(floor<si::newton>(1.7 * (kg * m / s2)) == 1. * N);
      REQUIRE(floor<si::newton>(point<kg * m / s2>(1.7)) == point<N>(1.));
      REQUIRE(floor<kg * m / s2>(1.7 * N) == 1. * (kg * m / s2));
      REQUIRE(floor<kg * m / s2>(point<N>(1.7)) == point<kg * m / s2>(1.));
      REQUIRE(floor<si::kilo<si::newton>>(1.7 * (kg * km / s2)) == 1. * kN);
      REQUIRE(floor<si::kilo<si::newton>>(point<kg * km / s2>(1.7)) == point<kN>(1.));
      REQUIRE(floor<si::newton>(-1.7 * (kg * m / s2)) == -2. * N);
      REQUIRE(floor<si::newton>(point<kg * m / s2>(-1.7)) == point<N>(-2.));
      REQUIRE(floor<kg * m / s2>(-1.7 * N) == -2. * (kg * m / s2));
      REQUIRE(floor<kg * m / s2>(point<N>(-1.7)) == point<kg * m / s2>(-2.));
      REQUIRE(floor<si::kilo<si::newton>>(-1.7 * (kg * km / s2)) == -2. * kN);
      REQUIRE(floor<si::kilo<si::newton>>(point<kg * km / s2>(-1.7)) == point<kN>(-2.));
    }
  }

  SECTION("ceil functions")
  {
    SECTION("ceil 1 second with target unit second should be 1 second")
    {
      REQUIRE(ceil<si::second>(1 * isq::duration[s]) == 1 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<s>(1)) == point<s>(1));
    }
    SECTION("ceil 1000 milliseconds with target unit second should be 1 second")
    {
      REQUIRE(ceil<si::second>(1000 * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(1000)) == point<s>(1));
    }
    SECTION("ceil 1001 milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(ceil<si::second>(1001 * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(1001)) == point<s>(2));
    }
    SECTION("ceil 1999 milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(ceil<si::second>(1999 * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(1999)) == point<s>(2));
    }
    SECTION("ceil -1000 milliseconds with target unit second should be -1 second")
    {
      REQUIRE(ceil<si::second>(-1000 * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(-1000)) == point<s>(-1));
    }
    SECTION("ceil -999 milliseconds with target unit second should be 0 seconds")
    {
      REQUIRE(ceil<si::second>(-999 * isq::duration[ms]) == 0 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(-999)) == point<s>(0));
    }
    SECTION("ceil 1.3 seconds with target unit second should be 2 seconds")
    {
      REQUIRE(ceil<si::second>(1.3 * isq::duration[s]) == 2 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<s>(1.3)) == point<s>(2));
    }
    SECTION("ceil -1.3 seconds with target unit second should be -1 second")
    {
      REQUIRE(ceil<si::second>(-1.3 * isq::duration[s]) == -1 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<s>(-1.3)) == point<s>(-1));
    }
    SECTION("ceil 1001. milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(ceil<si::second>(1001. * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(1001.)) == point<s>(2));
    }
    SECTION("ceil 1999. milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(ceil<si::second>(1999. * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(1999.)) == point<s>(2));
    }
    SECTION("ceil -1000. milliseconds with target unit second should be -1 second")
    {
      REQUIRE(ceil<si::second>(-1000. * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(-1000.)) == point<s>(-1));
    }
    SECTION("ceil -999. milliseconds with target unit second should be 0 seconds")
    {
      REQUIRE(ceil<si::second>(-999. * isq::duration[ms]) == 0 * isq::duration[s]);
      REQUIRE(ceil<si::second>(point<ms>(-999.)) == point<s>(0));
    }
    SECTION("ceil newtons with target unit kilonewton")
    {
      REQUIRE(ceil<si::kilo<si::newton>>(1500 * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(1500. * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(1500)) == point<kN>(2));
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(1500.)) == point<kN>(2));
      REQUIRE(ceil<si::kilo<si::newton>>(2500 * isq::force[N]) == 3 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(2500. * isq::force[N]) == 3 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(2500)) == point<kN>(3));
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(2500.)) == point<kN>(3));
      REQUIRE(ceil<si::kilo<si::newton>>(-1500 * isq::force[N]) == -1 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(-1500. * isq::force[N]) == -1 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(-1500)) == point<kN>(-1));
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(-1500.)) == point<kN>(-1));
      REQUIRE(ceil<si::kilo<si::newton>>(-2500 * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(-2500. * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(-2500)) == point<kN>(-2));
      REQUIRE(ceil<si::kilo<si::newton>>(point<N>(-2500.)) == point<kN>(-2));
    }
    SECTION("ceil between equivalent units")
    {
      REQUIRE(ceil<si::newton>(1.7 * (kg * m / s2)) == 2. * N);
      REQUIRE(ceil<si::newton>(point<kg * m / s2>(1.7)) == point<N>(2.));
      REQUIRE(ceil<kg * m / s2>(1.7 * N) == 2. * (kg * m / s2));
      REQUIRE(ceil<kg * m / s2>(point<N>(1.7)) == point<kg * m / s2>(2.));
      REQUIRE(ceil<si::kilo<si::newton>>(1.7 * (kg * km / s2)) == 2. * kN);
      REQUIRE(ceil<si::kilo<si::newton>>(point<kg * km / s2>(1.7)) == point<kN>(2.));
      REQUIRE(ceil<si::newton>(-1.7 * (kg * m / s2)) == -1. * N);
      REQUIRE(ceil<si::newton>(point<kg * m / s2>(-1.7)) == point<N>(-1.));
      REQUIRE(ceil<kg * m / s2>(-1.7 * N) == -1. * (kg * m / s2));
      REQUIRE(ceil<kg * m / s2>(point<N>(-1.7)) == point<kg * m / s2>(-1.));
      REQUIRE(ceil<si::kilo<si::newton>>(-1.7 * (kg * km / s2)) == -1. * kN);
      REQUIRE(ceil<si::kilo<si::newton>>(point<kg * km / s2>(-1.7)) == point<kN>(-1.));
    }
  }

  SECTION("round functions")
  {
    SECTION("round 1 second with target unit second should be 1 second")
    {
      REQUIRE(round<si::second>(1 * isq::duration[s]) == 1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<s>(1)) == point<s>(1));
    }
    SECTION("round 1000 milliseconds with target unit second should be 1 second")
    {
      REQUIRE(round<si::second>(1000 * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1000)) == point<s>(1));
    }
    SECTION("round 1001 milliseconds with target unit second should be 1 second")
    {
      REQUIRE(round<si::second>(1001 * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1001)) == point<s>(1));
    }
    SECTION("round 1499 milliseconds with target unit second should be 1 second")
    {
      REQUIRE(round<si::second>(1499 * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1499)) == point<s>(1));
    }
    SECTION("round 1500 milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(round<si::second>(1500 * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1500)) == point<s>(2));
    }
    SECTION("round 1999 milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(round<si::second>(1999 * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1999)) == point<s>(2));
    }
    SECTION("round -1000 milliseconds with target unit second should be -1 second")
    {
      REQUIRE(round<si::second>(-1000 * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1000)) == point<s>(-1));
    }
    SECTION("round -1001 milliseconds with target unit second should be -1 second")
    {
      REQUIRE(round<si::second>(-1001 * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1001)) == point<s>(-1));
    }
    SECTION("round -1499 milliseconds with target unit second should be -1 second")
    {
      REQUIRE(round<si::second>(-1499 * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1499)) == point<s>(-1));
    }
    SECTION("round -1500 milliseconds with target unit second should be -2 seconds")
    {
      REQUIRE(round<si::second>(-1500 * isq::duration[ms]) == -2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1500)) == point<s>(-2));
    }
    SECTION("round -1999 milliseconds with target unit second should be -2 seconds")
    {
      REQUIRE(round<si::second>(-1999 * isq::duration[ms]) == -2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1999)) == point<s>(-2));
    }
    SECTION("round 1000. milliseconds with target unit second should be 1 second")
    {
      REQUIRE(round<si::second>(1000. * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1000.)) == point<s>(1));
    }
    SECTION("round 1001. milliseconds with target unit second should be 1 second")
    {
      REQUIRE(round<si::second>(1001. * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1001.)) == point<s>(1));
    }
    SECTION("round 1499. milliseconds with target unit second should be 1 second")
    {
      REQUIRE(round<si::second>(1499. * isq::duration[ms]) == 1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1499.)) == point<s>(1));
    }
    SECTION("round 1500. milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(round<si::second>(1500. * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1500.)) == point<s>(2));
    }
    SECTION("round 1999. milliseconds with target unit second should be 2 seconds")
    {
      REQUIRE(round<si::second>(1999. * isq::duration[ms]) == 2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(1999.)) == point<s>(2));
    }
    SECTION("round -1000. milliseconds with target unit second should be -1 second")
    {
      REQUIRE(round<si::second>(-1000. * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1000.)) == point<s>(-1));
    }
    SECTION("round -1001. milliseconds with target unit second should be -1 second")
    {
      REQUIRE(round<si::second>(-1001. * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1001.)) == point<s>(-1));
    }
    SECTION("round -1499. milliseconds with target unit second should be -1 second")
    {
      REQUIRE(round<si::second>(-1499. * isq::duration[ms]) == -1 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1499.)) == point<s>(-1));
    }
    SECTION("round -1500. milliseconds with target unit second should be -2 seconds")
    {
      REQUIRE(round<si::second>(-1500. * isq::duration[ms]) == -2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1500.)) == point<s>(-2));
    }
    SECTION("round -1999. milliseconds with target unit second should be -2 seconds")
    {
      REQUIRE(round<si::second>(-1999. * isq::duration[ms]) == -2 * isq::duration[s]);
      REQUIRE(round<si::second>(point<ms>(-1999.)) == point<s>(-2));
    }
    SECTION("round newtons with target unit kilonewton")
    {
      REQUIRE(round<si::kilo<si::newton>>(1500 * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(1500. * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(point<N>(1500)) == point<kN>(2));
      REQUIRE(round<si::kilo<si::newton>>(point<N>(1500.)) == point<kN>(2));
      REQUIRE(round<si::kilo<si::newton>>(2500 * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(2500. * isq::force[N]) == 2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(point<N>(2500)) == point<kN>(2));
      REQUIRE(round<si::kilo<si::newton>>(point<N>(2500.)) == point<kN>(2));
      REQUIRE(round<si::kilo<si::newton>>(-1500 * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(-1500. * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(point<N>(-1500)) == point<kN>(-2));
      REQUIRE(round<si::kilo<si::newton>>(point<N>(-1500.)) == point<kN>(-2));
      REQUIRE(round<si::kilo<si::newton>>(-2500 * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(-2500. * isq::force[N]) == -2 * isq::force[kN]);
      REQUIRE(round<si::kilo<si::newton>>(point<N>(-2500)) == point<kN>(-2));
      REQUIRE(round<si::kilo<si::newton>>(point<N>(-2500.)) == point<kN>(-2));
    }
    SECTION("round between equivalent units")
    {
      REQUIRE(round<si::newton>(1.7 * (kg * m / s2)) == 2. * N);
      REQUIRE(round<si::newton>(point<kg * m / s2>(1.7)) == point<N>(2.));
      REQUIRE(round<kg * m / s2>(1.7 * N) == 2. * (kg * m / s2));
      REQUIRE(round<kg * m / s2>(point<N>(1.7)) == point<kg * m / s2>(2.));
      REQUIRE(round<si::kilo<si::newton>>(1.7 * (kg * km / s2)) == 2. * kN);
      REQUIRE(round<si::kilo<si::newton>>(point<kg * km / s2>(1.7)) == point<kN>(2.));
      REQUIRE(round<si::newton>(-1.7 * (kg * m / s2)) == -2. * N);
      REQUIRE(round<si::newton>(point<kg * m / s2>(-1.7)) == point<N>(-2.));
      REQUIRE(round<kg * m / s2>(-1.7 * N) == -2. * (kg * m / s2));
      REQUIRE(round<kg * m / s2>(point<N>(-1.7)) == point<kg * m / s2>(-2.));
      REQUIRE(round<si::kilo<si::newton>>(-1.7 * (kg * km / s2)) == -2. * kN);
      REQUIRE(round<si::kilo<si::newton>>(point<kg * km / s2>(-1.7)) == point<kN>(-2.));
      REQUIRE(round<si::newton>(2.5 * (kg * m / s2)) == 2. * N);
      REQUIRE(round<si::newton>(point<kg * m / s2>(2.5)) == point<N>(2.));
      REQUIRE(round<kg * m / s2>(2.5 * N) == 2. * (kg * m / s2));
      REQUIRE(round<kg * m / s2>(point<N>(2.5)) == point<kg * m / s2>(2.));
      REQUIRE(round<si::kilo<si::newton>>(2.5 * (kg * km / s2)) == 2. * kN);
      REQUIRE(round<si::kilo<si::newton>>(point<kg * km / s2>(2.5)) == point<kN>(2.));
      REQUIRE(round<si::newton>(-2.5 * (kg * m / s2)) == -2. * N);
      REQUIRE(round<si::newton>(point<kg * m / s2>(-2.5)) == point<N>(-2.));
      REQUIRE(round<kg * m / s2>(-2.5 * N) == -2. * (kg * m / s2));
      REQUIRE(round<kg * m / s2>(point<N>(-2.5)) == point<kg * m / s2>(-2.));
      REQUIRE(round<si::kilo<si::newton>>(-2.5 * (kg * km / s2)) == -2. * kN);
      REQUIRE(round<si::kilo<si::newton>>(point<kg * km / s2>(-2.5)) == point<kN>(-2.));
    }
  }

  // Regression tests for https://github.com/mpusz/mp-units/issues/808
  // `floor`/`ceil`/`round` with integer representation must not rely on the deprecated
  // `Rep * reference` operator, which is ill-formed for offset units (e.g. temperatures).
  SECTION("floor/ceil/round with offset units and integer representation")
  {
    constexpr auto ddeg_C = si::deci<si::degree_Celsius>;  // 0.1 °C steps

    SECTION("floor with a degree Celsius target")
    {
      REQUIRE(floor<deg_C>(delta<ddeg_C>(15)) == delta<deg_C>(1));    // floor(1.5) == 1
      REQUIRE(floor<deg_C>(delta<ddeg_C>(14)) == delta<deg_C>(1));    // floor(1.4) == 1
      REQUIRE(floor<deg_C>(delta<ddeg_C>(-15)) == delta<deg_C>(-2));  // floor(-1.5) == -2
      REQUIRE(floor<deg_C>(delta<ddeg_C>(-14)) == delta<deg_C>(-2));  // floor(-1.4) == -2
    }
    SECTION("ceil with a degree Celsius target")
    {
      REQUIRE(ceil<deg_C>(delta<ddeg_C>(15)) == delta<deg_C>(2));    // ceil(1.5) == 2
      REQUIRE(ceil<deg_C>(delta<ddeg_C>(14)) == delta<deg_C>(2));    // ceil(1.4) == 2
      REQUIRE(ceil<deg_C>(delta<ddeg_C>(-15)) == delta<deg_C>(-1));  // ceil(-1.5) == -1
      REQUIRE(ceil<deg_C>(delta<ddeg_C>(-14)) == delta<deg_C>(-1));  // ceil(-1.4) == -1
    }
    SECTION("round with a degree Celsius target (round half to even)")
    {
      REQUIRE(round<deg_C>(delta<ddeg_C>(15)) == delta<deg_C>(2));    // round(1.5) == 2 (even)
      REQUIRE(round<deg_C>(delta<ddeg_C>(14)) == delta<deg_C>(1));    // round(1.4) == 1
      REQUIRE(round<deg_C>(delta<ddeg_C>(25)) == delta<deg_C>(2));    // round(2.5) == 2 (even)
      REQUIRE(round<deg_C>(delta<ddeg_C>(-15)) == delta<deg_C>(-2));  // round(-1.5) == -2 (even)
      REQUIRE(round<deg_C>(delta<ddeg_C>(-14)) == delta<deg_C>(-1));  // round(-1.4) == -1
    }
    SECTION("round across offset units (the originally reported case)")
    {
      REQUIRE(round<usc::degree_Fahrenheit>(delta<deg_C>(1)) ==
              delta<usc::degree_Fahrenheit>(2));  // 1 Δ°C == 1.8 Δ°F -> 2 Δ°F
    }
  }

  SECTION("floor/ceil/round with offset units and integer representation as quantity points")
  {
    constexpr auto ddeg_C = si::deci<si::degree_Celsius>;  // 0.1 °C steps

    SECTION("floor with a degree Fahrenheit target")
    {
      // -12.5 °C -> 9.5 °F => 9 °F
      REQUIRE(floor<usc::degree_Fahrenheit>(point<ddeg_C>(-125)) == point<usc::degree_Fahrenheit>(9));
      // -17 °C -> 1.4 °F => 1 °F
      REQUIRE(floor<usc::degree_Fahrenheit>(point<ddeg_C>(-170)) == point<usc::degree_Fahrenheit>(1));
      // -18 °C -> -0.4 °F => -1 °F
      REQUIRE(floor<usc::degree_Fahrenheit>(point<ddeg_C>(-180)) == point<usc::degree_Fahrenheit>(-1));
      // -22.5 °C -> -8.5 °F => -9 °F
      REQUIRE(floor<usc::degree_Fahrenheit>(point<ddeg_C>(-225)) == point<usc::degree_Fahrenheit>(-9));
    }
    SECTION("ceil with a degree Fahrenheit target")
    {
      // -12.5 °C -> 9.5 °F => 10 °F
      REQUIRE(ceil<usc::degree_Fahrenheit>(point<ddeg_C>(-125)) == point<usc::degree_Fahrenheit>(10));
      // -17 °C -> 1.4 °F => 2 °F
      REQUIRE(ceil<usc::degree_Fahrenheit>(point<ddeg_C>(-170)) == point<usc::degree_Fahrenheit>(2));
      // -18 °C -> -0.4 °F => 0 °F
      REQUIRE(ceil<usc::degree_Fahrenheit>(point<ddeg_C>(-180)) == point<usc::degree_Fahrenheit>(0));
      // -22.5 °C -> -8.5 °F => -8 °F
      REQUIRE(ceil<usc::degree_Fahrenheit>(point<ddeg_C>(-225)) == point<usc::degree_Fahrenheit>(-8));
    }
    SECTION("round with a degree Fahrenheit target (round half to even)")
    {
      // -12.5 °C -> 9.5 °F => 10 °F (even)
      REQUIRE(round<usc::degree_Fahrenheit>(point<ddeg_C>(-125)) == point<usc::degree_Fahrenheit>(10));
      // -17 °C -> 1.4 °F => 1 °F
      REQUIRE(round<usc::degree_Fahrenheit>(point<ddeg_C>(-170)) == point<usc::degree_Fahrenheit>(1));
      // -18 °C -> -0.4 °F => 0 °F
      REQUIRE(round<usc::degree_Fahrenheit>(point<ddeg_C>(-180)) == point<usc::degree_Fahrenheit>(0));
      // -22.5 °C -> -8.5 °F => -8 °F (even)
      REQUIRE(round<usc::degree_Fahrenheit>(point<ddeg_C>(-225)) == point<usc::degree_Fahrenheit>(-8));
    }
  }

  SECTION("hypot functions")
  {
    SECTION("hypot should work on the same quantities")
    {
      REQUIRE(hypot(3. * isq::length[km], 4. * isq::length[km]) == 5. * isq::length[km]);
      REQUIRE(hypot(2. * isq::length[km], 3. * isq::length[km], 6. * isq::length[km]) == 7. * isq::length[km]);
    }
    SECTION("hypot should work with different units of the same dimension")
    {
      REQUIRE(hypot(3. * isq::length[km], 4000. * isq::length[m]) == 5. * isq::length[km]);
      REQUIRE(hypot(2. * isq::length[km], 3000. * isq::length[m], 6. * isq::length[km]) == 7. * isq::length[km]);
    }
    SECTION("hypot should use the common unit of every argument, whatever their order")
    {
      REQUIRE(hypot(2 * isq::length[km], 6 * isq::length[km], 3000 * isq::length[m]) == 7000 * isq::length[m]);
      REQUIRE(hypot(2 * isq::length[km], 3000 * isq::length[m], 6 * isq::length[km]) == 7000 * isq::length[m]);
      REQUIRE(hypot(3000 * isq::length[m], 2 * isq::length[km], 6 * isq::length[km]) == 7000 * isq::length[m]);
      // `km` strictly divides `2 km`, which is dropped before `2 km` and `3 m` could give way to `m`
      using km_and_3_m =
        decltype(hypot(1. * isq::length[km], 1. * isq::length[mag<2> * km], 1. * isq::length[mag<3> * m]));
      STATIC_REQUIRE(std::is_same_v<decltype(hypot(1. * isq::length[mag<2> * km], 1. * isq::length[mag<3> * m],
                                                   1. * isq::length[km])),
                                    km_and_3_m>);
      STATIC_REQUIRE(km_and_3_m::unit != si::metre);
    }
  }

  SECTION("lerp functions")
  {
    SECTION("lerp should work on the same quantity points")
    {
      SECTION("default origins")
      {
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[m]>(100.), 0.0) == point<isq::altitude[m]>(99.));
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[m]>(100.), 0.5) ==
                point<isq::altitude[m]>(99.5));
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[m]>(100.), 1.0) ==
                point<isq::altitude[m]>(100.));
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[m]>(100.), 2.0) ==
                point<isq::altitude[m]>(101.));
      }

      SECTION("custom origins")
      {
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(100. * m), 0.0) ==
                mean_sea_level + isq::height(99. * m));
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(100. * m), 0.5) ==
                mean_sea_level + isq::height(99.5 * m));
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(100. * m), 1.0) ==
                mean_sea_level + isq::height(100. * m));
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(100. * m), 2.0) ==
                mean_sea_level + isq::height(101. * m));
      }
    }

    SECTION("lerp should work with different units of the same dimension")
    {
      SECTION("default origins")
      {
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[cm]>(10'000.), 0.0) ==
                point<isq::altitude[m]>(99.));
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[cm]>(10'000.), 0.5) ==
                point<isq::altitude[m]>(99.5));
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[cm]>(10'000.), 1.0) ==
                point<isq::altitude[m]>(100.));
        REQUIRE(lerp(point<isq::altitude[m]>(99.), point<isq::altitude[cm]>(10'000.), 2.0) ==
                point<isq::altitude[m]>(101.));
      }

      SECTION("custom origins")
      {
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(10'000. * cm), 0.0) ==
                mean_sea_level + isq::height(99. * m));
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(10'000. * cm), 0.5) ==
                mean_sea_level + isq::height(99.5 * m));
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(10'000. * cm), 1.0) ==
                mean_sea_level + isq::height(100. * m));
        REQUIRE(lerp(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(10'000. * cm), 2.0) ==
                mean_sea_level + isq::height(101. * m));
      }
    }

    SECTION("lerp should return a point in the common unit")
    {
      REQUIRE(lerp(point<m>(0.), point<m>(10.), 0.25) == point<m>(2.5));

      const quantity_point mixed = lerp(point<m>(0.), point<cm>(1000.), 0.25);
      REQUIRE(mixed == point<cm>(250.));
      STATIC_REQUIRE(decltype(mixed)::unit == cm);
    }
  }

  SECTION("midpoint functions")
  {
    SECTION("midpoint should work on the same quantity points")
    {
      REQUIRE(midpoint(point<isq::altitude[m]>(99.), point<isq::altitude[m]>(100.)) == point<isq::altitude[m]>(99.5));
      REQUIRE(midpoint(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(100. * m)) ==
              mean_sea_level + isq::height(99.5 * m));
    }

    SECTION("midpoint should work with different units of the same dimension")
    {
      REQUIRE(midpoint(point<isq::altitude[m]>(99.), point<isq::altitude[cm]>(10'000.)) ==
              point<isq::altitude[m]>(99.5));
      REQUIRE(midpoint(mean_sea_level + isq::height(99. * m), mean_sea_level + isq::height(10'000. * cm)) ==
              mean_sea_level + isq::height(99.5 * m));
    }

    SECTION("midpoint should work on points with an origin other than zero")
    {
      REQUIRE(midpoint(point<deg_C>(12.), point<deg_C>(20.)) == point<deg_C>(16.));
    }

    SECTION("midpoint of integral points should round towards the first argument")
    {
      REQUIRE(midpoint(point<m>(1), point<m>(4)) == point<m>(2));
      REQUIRE(midpoint(point<m>(4), point<m>(1)) == point<m>(3));
    }

    SECTION("midpoint should return a point in the common unit")
    {
      const quantity_point mixed = midpoint(point<m>(1), point<cm>(300));
      REQUIRE(mixed == point<cm>(200));
      STATIC_REQUIRE(decltype(mixed)::unit == cm);
    }
  }

  SECTION("SI trigonometric functions")
  {
    SECTION("sin")
    {
      REQUIRE_THAT(si::sin(0 * deg), AlmostEquals(0. * one));
      REQUIRE_THAT(si::sin(90 * deg), AlmostEquals(1. * one));
      REQUIRE_THAT(si::sin(180 * deg), AlmostEquals(0. * one));
      REQUIRE_THAT(si::sin(270 * deg), AlmostEquals(-1. * one));
    }

    SECTION("cos")
    {
      REQUIRE_THAT(si::cos(0 * deg), AlmostEquals(1. * one));
      REQUIRE_THAT(si::cos(90 * deg), AlmostEquals(0. * one));
      REQUIRE_THAT(si::cos(180 * deg), AlmostEquals(-1. * one));
      REQUIRE_THAT(si::cos(270 * deg), AlmostEquals(0. * one));
    }

    SECTION("tan")
    {
      REQUIRE_THAT(si::tan(0 * deg), AlmostEquals(0. * one));
      REQUIRE_THAT(si::tan(45. * deg), AlmostEquals(1. * one));
      REQUIRE_THAT(si::tan(135. * deg), AlmostEquals(-1. * one));
      REQUIRE_THAT(si::tan(180. * deg), AlmostEquals(0. * one));
    }
  }

  SECTION("SI inverse trigonometric functions")
  {
    SECTION("asin")
    {
      REQUIRE_THAT(si::asin(-1 * one), AlmostEquals(-90. * deg));
      REQUIRE_THAT(si::asin(0 * one), AlmostEquals(0. * deg));
      REQUIRE_THAT(si::asin(1 * one), AlmostEquals(90. * deg));
    }

    SECTION("acos")
    {
      REQUIRE_THAT(si::asin(-1 * one), AlmostEquals(-90. * deg));
      REQUIRE_THAT(si::asin(0 * one), AlmostEquals(0. * deg));
      REQUIRE_THAT(si::asin(1 * one), AlmostEquals(90. * deg));
    }

    SECTION("atan")
    {
      REQUIRE_THAT(si::atan(-1 * one), AlmostEquals(-45. * deg));
      REQUIRE_THAT(si::atan(0 * one), AlmostEquals(0. * deg));
      REQUIRE_THAT(si::atan(1 * one), AlmostEquals(45. * deg));
    }
  }

  SECTION("SI atan2 functions")
  {
    SECTION("atan2 should work on the same quantities")
    {
      REQUIRE_THAT(si::atan2(-1. * isq::length[km], 1. * isq::length[km]), AlmostEquals(-45. * deg));
      REQUIRE_THAT(si::atan2(0. * isq::length[km], 1. * isq::length[km]), AlmostEquals(0. * deg));
      REQUIRE_THAT(si::atan2(1. * isq::length[km], 1. * isq::length[km]), AlmostEquals(45. * deg));
    }
    SECTION("atan2 should work with different units of the same dimension")
    {
      REQUIRE_THAT(si::atan2(-1. * isq::length[km], 1000. * isq::length[m]), AlmostEquals(-45. * deg));
      REQUIRE_THAT(si::atan2(0. * isq::length[km], 1000. * isq::length[m]), AlmostEquals(0. * deg));
      REQUIRE_THAT(si::atan2(1. * isq::length[km], 1000. * isq::length[m]), AlmostEquals(45. * deg));
    }
  }

  SECTION("Angle trigonometric functions")
  {
    using namespace mp_units::angular;
    using namespace mp_units::angular::unit_symbols;
    using mp_units::angular::unit_symbols::deg;

    SECTION("sin")
    {
      REQUIRE_THAT(sin(0 * angle[deg]), AlmostEquals(0. * one));
      REQUIRE_THAT(sin(90 * angle[deg]), AlmostEquals(1. * one));
      REQUIRE_THAT(sin(180 * angle[deg]), AlmostEquals(0. * one));
      REQUIRE_THAT(sin(270 * angle[deg]), AlmostEquals(-1. * one));

      REQUIRE_THAT(sin(0 * angle[grad]), AlmostEquals(0. * one));
      REQUIRE_THAT(sin(100 * angle[grad]), AlmostEquals(1. * one));
      REQUIRE_THAT(sin(200 * angle[grad]), AlmostEquals(0. * one, 2));
      REQUIRE_THAT(sin(300 * angle[grad]), AlmostEquals(-1. * one));
    }

    SECTION("cos")
    {
      REQUIRE_THAT(cos(0 * angle[deg]), AlmostEquals(1. * one));
      REQUIRE_THAT(cos(90 * angle[deg]), AlmostEquals(0. * one));
      REQUIRE_THAT(cos(180 * angle[deg]), AlmostEquals(-1. * one));
      REQUIRE_THAT(cos(270 * angle[deg]), AlmostEquals(0. * one));

      REQUIRE_THAT(cos(0 * angle[grad]), AlmostEquals(1. * one));
      REQUIRE_THAT(cos(100 * angle[grad]), AlmostEquals(0. * one));
      REQUIRE_THAT(cos(200 * angle[grad]), AlmostEquals(-1. * one));
      REQUIRE_THAT(cos(300 * angle[grad]), AlmostEquals(0. * one));
    }

    SECTION("tan")
    {
      REQUIRE_THAT(tan(0 * angle[deg]), AlmostEquals(0. * one));
      REQUIRE_THAT(tan(45 * angle[deg]), AlmostEquals(1. * one));
      REQUIRE_THAT(tan(135 * angle[deg]), AlmostEquals(-1. * one));
      REQUIRE_THAT(tan(180 * angle[deg]), AlmostEquals(0. * one));

      REQUIRE_THAT(tan(0 * angle[grad]), AlmostEquals(0. * one));
      REQUIRE_THAT(tan(50 * angle[grad]), AlmostEquals(1. * one));
      REQUIRE_THAT(tan(150 * angle[grad]), AlmostEquals(-1. * one));
      REQUIRE_THAT(tan(200 * angle[grad]), AlmostEquals(0. * one, 2));
    }
  }

  SECTION("Angle inverse trigonometric functions")
  {
    using namespace mp_units::angular;
    using namespace mp_units::angular::unit_symbols;
    using mp_units::angular::unit_symbols::deg;

    SECTION("asin")
    {
      REQUIRE_THAT(asin(-1 * one), AlmostEquals(-90. * angle[deg]));
      REQUIRE_THAT(asin(0 * one), AlmostEquals(0. * angle[deg]));
      REQUIRE_THAT(asin(1 * one), AlmostEquals(90. * angle[deg]));
    }

    SECTION("acos")
    {
      REQUIRE_THAT(asin(-1 * one), AlmostEquals(-90. * angle[deg]));
      REQUIRE_THAT(asin(0 * one), AlmostEquals(0. * angle[deg]));
      REQUIRE_THAT(asin(1 * one), AlmostEquals(90. * angle[deg]));
    }

    SECTION("atan")
    {
      REQUIRE_THAT(atan(-1 * one), AlmostEquals(-45. * angle[deg]));
      REQUIRE_THAT(atan(0 * one), AlmostEquals(0. * angle[deg]));
      REQUIRE_THAT(atan(1 * one), AlmostEquals(45. * angle[deg]));
    }
  }

  SECTION("Angle atan2 functions")
  {
    using namespace mp_units::angular;
    using namespace mp_units::angular::unit_symbols;
    using mp_units::angular::unit_symbols::deg;

    SECTION("atan2 should work on the same quantities")
    {
      REQUIRE_THAT(atan2(-1. * isq::length[km], 1. * isq::length[km]), AlmostEquals(-45. * angle[deg]));
      REQUIRE_THAT(atan2(0. * isq::length[km], 1. * isq::length[km]), AlmostEquals(0. * angle[deg]));
      REQUIRE_THAT(atan2(1. * isq::length[km], 1. * isq::length[km]), AlmostEquals(45. * angle[deg]));
    }
    SECTION("atan2 should work with different units of the same dimension")
    {
      REQUIRE_THAT(atan2(-1. * isq::length[km], 1000. * isq::length[m]), AlmostEquals(-45. * angle[deg]));
      REQUIRE_THAT(atan2(0. * isq::length[km], 1000. * isq::length[m]), AlmostEquals(0. * angle[deg]));
      REQUIRE_THAT(atan2(1. * isq::length[km], 1000. * isq::length[m]), AlmostEquals(45. * angle[deg]));
    }
  }

  SECTION("inverse functions")
  {
    SECTION("inverse of time quantity returns frequency")
    {
      auto period = 2.0 * isq::duration[s];
      auto frequency = inverse<si::hertz>(period);
      REQUIRE(frequency == 0.5 * isq::frequency[Hz]);
    }

    SECTION("inverse works with runtime values")
    {
      // Test the specific case that fails with consteval
      double runtime_value = 3.0;
      auto period = runtime_value * isq::duration[s];
      auto frequency = inverse<si::hertz>(period);
      auto expected = (1.0 / 3.0) * isq::frequency[Hz];
      REQUIRE_THAT(frequency, AlmostEquals(expected));
    }

    SECTION("inverse with different input units")
    {
      auto period_ms = 500.0 * isq::duration[ms];
      auto frequency = inverse<si::hertz>(period_ms);
      REQUIRE(frequency == 2.0 * isq::frequency[Hz]);
    }
  }
}

// Every contract in this library that can meet a NaN is spelled `!(v < 0)` and not `v >= 0`. Both
// read the same, so nothing but a test stops the next person from "simplifying" one into the other;
// every comparison with a NaN is false, so the positive form reports a NaN as negative, and on a
// `quantity` it is worse than it looks - `>=` rewrites to `(lhs <=> rhs) >= 0` and
// `partial_ordering::unordered >= 0` is false too. These sections fail loudly when a predicate is
// flipped.
TEST_CASE("rounding a quantity point to a unit with another origin", "[math][round]")
{
  // 21.7 °C is 294.85 K, and the result is measured from the origin of the target unit
  SECTION("a floating-point representation")
  {
    REQUIRE(floor<si::kelvin>(point<deg_C>(21.7)) == point<K>(294.));
    REQUIRE(ceil<si::kelvin>(point<deg_C>(21.7)) == point<K>(295.));
    REQUIRE(round<si::kelvin>(point<deg_C>(21.7)) == point<K>(295.));
  }

  SECTION("an integral representation")
  {
    REQUIRE(floor<si::kelvin>(point<deg_C>(21)) == point<K>(294));
    REQUIRE(ceil<si::kelvin>(point<deg_C>(21)) == point<K>(295));
  }
}

TEST_CASE("rounding a quantity point measured from a user-defined origin", "[math][round]")
{
  SECTION("a floating-point representation")
  {
    const quantity_point altitude = mean_sea_level + isq::altitude(1500.7 * m);
    REQUIRE(floor<si::kilo<si::metre>>(altitude) == mean_sea_level + isq::altitude(1. * km));
    REQUIRE(ceil<si::kilo<si::metre>>(altitude) == mean_sea_level + isq::altitude(2. * km));
    REQUIRE(round<si::kilo<si::metre>>(altitude) == mean_sea_level + isq::altitude(2. * km));
    // a tie goes to the even value
    REQUIRE(round<si::kilo<si::metre>>(mean_sea_level + isq::altitude(2500. * m)) ==
            mean_sea_level + isq::altitude(2. * km));
  }

  SECTION("an integral representation")
  {
    const quantity_point altitude = mean_sea_level + isq::altitude(1501 * m);
    REQUIRE(floor<si::kilo<si::metre>>(altitude) == mean_sea_level + isq::altitude(1 * km));
    REQUIRE(ceil<si::kilo<si::metre>>(altitude) == mean_sea_level + isq::altitude(2 * km));
    REQUIRE(round<si::kilo<si::metre>>(altitude) == mean_sea_level + isq::altitude(2 * km));
    REQUIRE(round<si::kilo<si::metre>>(mean_sea_level + isq::altitude(2500 * m)) ==
            mean_sea_level + isq::altitude(2 * km));
  }
}

TEST_CASE("'abs()' and 'sqrt()' postconditions accept what they must", "[math][nan]")
{
  const auto nan = std::numeric_limits<double>::quiet_NaN();

  SECTION("a NaN propagates through abs") { REQUIRE(isnan(abs(nan * isq::length[m]))); }

  SECTION("a NaN propagates through sqrt") { REQUIRE(isnan(sqrt(nan * isq::area[m2]))); }

  // a negative argument violates the precondition, which reads `!(v < 0)`, so a NaN passes
  SECTION("a NaN propagates through an even root") { REQUIRE(isnan(pow<1, 2>(nan * isq::area[m2]))); }

  // The predicate is made total through `detail::value_is_non_negative` rather than guarded at the
  // call site, because a declaration contract cannot be wrapped in `if constexpr`. A complex
  // representation has no ordering, and both functions support one, so an unguarded predicate turns
  // these into hard compile errors.
  SECTION("a complex representation is still accepted")
  {
    // The parts are compared separately rather than the whole `std::complex`: Catch2's expression
    // decomposition cannot take `complex == complex` apart in a modules build.
    const auto abs_c = abs(quantity{std::complex<double>{3.0, -4.0}, m}).numerical_value_in(m);
    REQUIRE(abs_c.real() == 5.0);
    REQUIRE(abs_c.imag() == 0.0);
    (void)sqrt(quantity{std::complex<double>{-4.0, 0.0}, m2});
  }
}

// `hypot`, an even `pow`, and `exp` can't return a negative value either, and their postconditions
// use the same predicate, so a NaN and an infinity have to pass through them too.
TEST_CASE("'hypot()', 'pow()', and 'exp()' postconditions accept what they must", "[math][nan]")
{
  const auto nan = std::numeric_limits<double>::quiet_NaN();
  const auto inf = std::numeric_limits<double>::infinity();

  SECTION("a NaN propagates through hypot")
  {
    REQUIRE(isnan(hypot(nan * isq::length[m], 1.0 * isq::length[m])));
    REQUIRE(isnan(hypot(nan * isq::length[m], 1.0 * isq::length[m], 1.0 * isq::length[m])));
  }

  SECTION("an even power of a negative value is non-negative")
  {
    REQUIRE(pow<2>(-3.0 * isq::length[m]) == 9.0 * isq::area[m2]);
    REQUIRE(pow<4, 2>(-3.0 * isq::length[m]) == 9.0 * isq::area[m2]);
    REQUIRE(pow<3>(-3.0 * isq::length[m]) == -27.0 * isq::volume[m3]);
  }

  SECTION("a NaN propagates through an even power")
  {
    REQUIRE(isnan(pow<2>(nan * isq::length[m])));
    REQUIRE(isnan(pow<4, 2>(nan * isq::length[m])));
  }

  SECTION("an odd root of a negative value is real")
  {
    const quantity cube_root = pow<1, 3>(-8.0 * isq::volume[m3]);
    const quantity square_of_cube_root = pow<2, 3>(-8.0 * isq::volume[m3]);
    const quantity inverse_cube_root = pow<-1, 3>(-8.0 * isq::volume[m3]);
    const quantity unreduced = pow<2, 6>(-8.0 * isq::volume[m3]);
    const quantity integral = pow<1, 3>(-8 * isq::volume[m3]);
    REQUIRE_THAT(cube_root, AlmostEquals(-2.0 * isq::length[m]));
    REQUIRE_THAT(square_of_cube_root, AlmostEquals(4.0 * isq::area[m2]));
    REQUIRE_THAT(inverse_cube_root, AlmostEquals(-0.5 / isq::length[m]));
    REQUIRE_THAT(unreduced, AlmostEquals(-2.0 * isq::length[m]));
    REQUIRE(integral == -2 * isq::length[m]);
  }

  SECTION("a NaN propagates through an odd root") { REQUIRE(isnan(pow<1, 3>(nan * isq::volume[m3]))); }

  MP_UNITS_DIAGNOSTIC_PUSH
  MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
  SECTION("a NaN propagates through exp") { REQUIRE(isnan(exp(nan * one))); }

  SECTION("exp of minus infinity is zero") { REQUIRE(exp(-inf * one) == 0.0 * one); }
  MP_UNITS_DIAGNOSTIC_POP
}

// In a unit with a negative magnitude a non-negative value has a non-positive number, so these results
// are checked with `!(0 < v)`, and a NaN has to pass that too. One unit of `neg_m` is -2 m.
TEST_CASE("results in a unit with a negative magnitude", "[math][nan]")
{
  constexpr auto neg_m = mag<-2> * m;
  const auto nan = std::numeric_limits<double>::quiet_NaN();

  SECTION("hypot is non-negative")
  {
    REQUIRE(hypot(3. * neg_m, 4. * neg_m) == 10. * m);
    REQUIRE(hypot(-3. * neg_m, -4. * neg_m) == 10. * m);
    REQUIRE(hypot(2. * neg_m, 4. * neg_m, 4. * neg_m) == 12. * m);
    REQUIRE(hypot(2. * neg_m, 4. * neg_m, 4. * neg_m) > zero);
  }

  SECTION("abs is non-negative") { REQUIRE(abs(2. * neg_m) == 4. * m); }

  SECTION("a NaN propagates through abs") { REQUIRE(isnan(abs(nan * neg_m))); }

  SECTION("a NaN propagates through hypot")
  {
    REQUIRE(isnan(hypot(nan * neg_m, 1. * neg_m)));
    REQUIRE(isnan(hypot(nan * neg_m, 1. * neg_m, 1. * neg_m)));
  }

  SECTION("a NaN passes non_negative") { REQUIRE(isnan(non_negative(nan * neg_m))); }
}

// `round` breaks a tie by testing the parity of the lower candidate, which casts it to
// `std::int64_t`. Once the ULP reaches 1 the value is already integral, the two candidates compare
// equal, and the difference test reports a tie that is not one - so a huge value took the tie path
// and cast 1e300 to an integer, which is undefined and which `-fsanitize=float-cast-overflow`
// reports. That sanitizer is not part of `-fsanitize=undefined`.
TEST_CASE("'round()' on values it cannot round", "[math][round][nan]")
{
  const auto nan = std::numeric_limits<double>::quiet_NaN();
  const auto inf = std::numeric_limits<double>::infinity();

  SECTION("a NaN propagates")
  {
    REQUIRE(isnan(round<si::metre>(nan * isq::length[m])));
    REQUIRE(isnan(floor<si::metre>(nan * isq::length[m])));
    REQUIRE(isnan(ceil<si::metre>(nan * isq::length[m])));
  }

  SECTION("an infinity propagates") { REQUIRE(round<si::metre>(inf * isq::length[m]) == inf * isq::length[m]); }

  SECTION("a value too large for the tie-break cast is its own rounding")
  {
    REQUIRE(round<si::metre>(1e300 * isq::length[m]) == 1e300 * isq::length[m]);
    REQUIRE(round<si::metre>(-1e300 * isq::length[m]) == -1e300 * isq::length[m]);
  }

  SECTION("ties still round to even")
  {
    REQUIRE(round<si::metre>(0.5 * isq::length[m]) == 0 * isq::length[m]);
    REQUIRE(round<si::metre>(1.5 * isq::length[m]) == 2 * isq::length[m]);
    REQUIRE(round<si::metre>(2.5 * isq::length[m]) == 2 * isq::length[m]);
    REQUIRE(round<si::metre>(3.5 * isq::length[m]) == 4 * isq::length[m]);
    REQUIRE(round<si::metre>(-1.5 * isq::length[m]) == -2 * isq::length[m]);
    REQUIRE(round<si::metre>(-2.5 * isq::length[m]) == -2 * isq::length[m]);
  }
}
