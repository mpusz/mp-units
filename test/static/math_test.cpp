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

#include <mp-units/bits/compiler.h>
#include <mp-units/math.h>  // IWYU pragma: keep
#include <mp-units/systems/angular.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/yard_pound.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <type_traits>
#endif
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using namespace mp_units::yard_pound::unit_symbols;

template<typename T1, typename T2, typename... Ts>
[[nodiscard]] consteval bool compare(T1 v1, T2 v2, Ts... vs)
{
  return std::is_same_v<T1, T2> && v1 == v2 && (... && (v1 == vs));
}

template<auto Length, auto Time>
concept invalid_math_arguments = requires {
  requires !requires { exp(Length); };       // not dimensionless
  requires !requires { floor<s>(Length); };  // unit of a different quantity
  requires !requires { ceil<s>(Length); };
  requires !requires { round<s>(Length); };
  requires !requires { hypot(Length, Time); };  // no common quantity
  requires !requires { fmod(Length, Time); };
  requires !requires { remainder(Length, Time); };
  requires !requires { inverse<m>(Time); };   // the inverse of a duration is not a length
  requires !requires { pow<1, 0>(Length); };  // zero denominator
};
static_assert(invalid_math_arguments<2. * m, 2. * s>);

// a number converts to an angle only explicitly, so a trigonometric function doesn't take one
template<auto Number, auto Length>
concept invalid_trig_arguments = requires {
  requires !requires { si::sin(Number); };
  requires !requires { si::cos(Number); };
  requires !requires { si::tan(Number); };
  requires !requires { si::sin(Length); };  // not an angle
};
static_assert(invalid_trig_arguments<0.5 * one, 2. * m>);

// a trigonometric function takes every angle: a strict kind under an angular measure, its children, and
// their differences too, but still no other dimensionless quantity
QUANTITY_SPEC(test_bearing, isq::angular_measure, strict_kind);
QUANTITY_SPEC(test_wind_bearing, test_bearing);
QUANTITY_SPEC(test_cleanliness, dimensionless, strict_kind);
QUANTITY_SPEC(test_angular_bearing, angular::angle, strict_kind);

template<auto Angle>
concept trig_argument = requires {
  si::sin(Angle);
  si::cos(Angle);
  si::tan(Angle);
};
static_assert(trig_argument<30. * deg>);
static_assert(trig_argument<isq::loss_angle(0.01 * rad)>);  // IEC 80000-6 6-55: δ = arctan d
static_assert(trig_argument<test_bearing(30. * deg)>);
static_assert(trig_argument<test_bearing(30 * deg)>);
static_assert(trig_argument<test_wind_bearing(30. * deg)>);
static_assert(trig_argument<test_bearing(30. * deg) - test_bearing(40. * deg)>);
static_assert(trig_argument<isq::angular_velocity(1. * rad / s) * isq::duration(1. * s)>);

template<auto Number, auto StrictKind, auto Solid>
concept invalid_trig_strict_kind_arguments = requires {
  requires !requires { si::sin(Number); };
  requires !requires { si::cos(StrictKind); };  // a dimensionless strict kind is no angle
  requires !requires { si::tan(Solid); };       // nor is a solid angle
};
static_assert(invalid_trig_strict_kind_arguments<dimensionless(0.5 * one), test_cleanliness(0.5 * one),
                                                 isq::solid_angular_measure(1. * sr)>);

template<auto Angle>
concept angular_trig_argument = requires {
  angular::sin(Angle);
  angular::cos(Angle);
  angular::tan(Angle);
};
static_assert(angular_trig_argument<30. * angular::unit_symbols::deg>);
static_assert(angular_trig_argument<test_angular_bearing(30. * angular::unit_symbols::deg)>);

#if __cpp_lib_constexpr_cmath || MP_UNITS_COMP_GCC

template<auto One>
concept invalid_fma = requires {
  requires !requires { fma(2 * m, One, 2 * s); };
  requires !requires { fma(2 * m, One, 2 * cm); };
};
static_assert(invalid_fma<1 * one>);

// the unit of `a * x` is not equivalent to the unit of the point `b`
template<auto Point>
concept invalid_point_fma = requires { requires !requires { fma(2. * m / s, 3. * s, Point); }; };
static_assert(invalid_point_fma<point<cm>(1.)>);

static_assert(compare(fma(2. * m / s, 3. * s, point<m>(1.)), point<m>(7.)));
static_assert(compare(fma(2. * (K / s), 3. * s, point<deg_C>(20.)), point<deg_C>(26.)));
static_assert(compare(fma(2 * m / s, 3 * s, point<m>(1)), point<m>(7.)));
static_assert(compare(fma(2 * (K / s), 3 * s, point<deg_C>(20)), point<deg_C>(26.)));
static_assert(compare(midpoint(point<deg_C>(12.), point<deg_C>(20.)), point<deg_C>(16.)));
static_assert(compare(midpoint(point<m>(1), point<m>(4)), point<m>(2)));
static_assert(compare(midpoint(point<m>(4), point<m>(1)), point<m>(3)));
static_assert(compare(midpoint(point<m>(1), point<cm>(300)), point<cm>(200)));
static_assert(compare(lerp(point<m>(0.), point<m>(10.), 0.25), point<m>(2.5)));
static_assert(compare(lerp(point<m>(0.), point<cm>(1000.), 0.25), point<cm>(250.)));

static_assert(compare(fma(2.0 * s, 3.0 * Hz, 1.0 * one), 7.0 * one));
static_assert(compare(fma(2.0 * one, 3.0 * m, 1.0 * m), 7.0 * m));
static_assert(compare(fma(2.0 * m, 3.0 * one, 1.0 * m), 7.0 * m));
static_assert(compare(fma(2 * m, 3.0f * m, 1.0 * m2), 7.0 * m2));
static_assert(compare(fma(2.0f * m, 3.0f * m, 1 * m2), 7.0 * m2));
static_assert(compare(fma(isq::width(2.0 * m), 2.0 * one, isq::height(3.0 * m)), isq::length(7.0 * m)));
static_assert(compare(fmod(4.0 * km, 3.0 * km), 1.0 * km));
static_assert(compare(fmod(-4.0 * km, 3.0 * km), -1.0 * km));
static_assert(compare(fmod(9.0 * km, -3.0 * km), 0.0 * km));
static_assert(compare(fmod(9.5 * km, -2000 * m), 1500.0 * m));
static_assert(compare(fmod(3 * km, 2 * km), 1.0 * km));
static_assert(compare(fmod(4 * km, 2.5f * km), 1.5 * km));
static_assert(compare(remainder(4.0 * km, 3.0 * km), 1.0 * km));
static_assert(compare(remainder(-4.0 * km, 3.0 * km), -1.0 * km));
static_assert(compare(remainder(9.0 * km, -3.0 * km), 0.0 * km));
static_assert(compare(remainder(9.5 * km, -2000 * m), -500.0 * m));
static_assert(compare(remainder(3 * km, 2 * km), -1.0 * km));
static_assert(compare(remainder(4 * km, 2.75f * km), 1.25 * km));
static_assert(compare(pow<0>(2 * m), 1 * one));
static_assert(compare(pow<1>(2 * m), 2 * m));
static_assert(compare(pow<2>(2 * m), 4 * pow<2>(m), 4 * m2));
static_assert(compare(pow<2>(2 * km), 4 * pow<2>(km), 4 * square(km)));
static_assert(compare(pow<2>(2 * ft), 4 * pow<2>(ft), 4 * square(ft)));
static_assert(isfinite(2 * m));
static_assert(isfinite(2.0 * one));
static_assert(!isfinite(std::numeric_limits<double>::quiet_NaN() * one));
static_assert(!isfinite(std::numeric_limits<double>::infinity() * km));
static_assert(!isinf(2 * m));
static_assert(!isinf(2.0 * one));
static_assert(isinf(std::numeric_limits<double>::infinity() * one));
static_assert(!isnan(2 * m));
static_assert(!isnan(std::numeric_limits<double>::infinity() * one));
static_assert(isnan(std::numeric_limits<double>::quiet_NaN() * m));
static_assert(isfinite(point<si::metre>(2.)));
static_assert(!isfinite(point<si::metre>(std::numeric_limits<double>::infinity())));
static_assert(!isfinite(point<si::metre>(-std::numeric_limits<double>::infinity())));
static_assert(!isfinite(point<si::metre>(std::numeric_limits<double>::quiet_NaN())));
static_assert(isfinite(point<si::degree_Celsius>(2.)));
static_assert(!isfinite(point<si::degree_Celsius>(std::numeric_limits<double>::infinity())));
static_assert(!isfinite(point<si::degree_Celsius>(-std::numeric_limits<double>::infinity())));
static_assert(!isfinite(point<si::degree_Celsius>(std::numeric_limits<double>::quiet_NaN())));
static_assert(isfinite(point<si::metre>(2)));
static_assert(!isinf(point<si::metre>(2.)));
static_assert(isinf(point<si::metre>(std::numeric_limits<double>::infinity())));
static_assert(isinf(point<si::metre>(-std::numeric_limits<double>::infinity())));
static_assert(!isinf(point<si::metre>(std::numeric_limits<double>::quiet_NaN())));
static_assert(!isinf(point<si::degree_Celsius>(2.)));
static_assert(isinf(point<si::degree_Celsius>(std::numeric_limits<double>::infinity())));
static_assert(isinf(point<si::degree_Celsius>(-std::numeric_limits<double>::infinity())));
static_assert(!isinf(point<si::degree_Celsius>(std::numeric_limits<double>::quiet_NaN())));
static_assert(!isinf(point<si::metre>(2)));
static_assert(!isnan(point<si::metre>(2.)));
static_assert(!isnan(point<si::metre>(std::numeric_limits<double>::infinity())));
static_assert(!isnan(point<si::metre>(-std::numeric_limits<double>::infinity())));
static_assert(isnan(point<si::metre>(std::numeric_limits<double>::quiet_NaN())));
static_assert(!isnan(point<si::degree_Celsius>(2.)));
static_assert(!isnan(point<si::degree_Celsius>(std::numeric_limits<double>::infinity())));
static_assert(!isnan(point<si::degree_Celsius>(-std::numeric_limits<double>::infinity())));
static_assert(isnan(point<si::degree_Celsius>(std::numeric_limits<double>::quiet_NaN())));
static_assert(!isnan(point<si::metre>(2)));
static_assert(compare(sqrt(4 * m2), 2 * m));
static_assert(compare(sqrt(4 * square(km)), 2 * km));
static_assert(compare(sqrt(4 * square(ft)), 2 * ft));
static_assert(compare(cbrt(8 * m3), 2 * m));
static_assert(compare(cbrt(8 * cubic(km)), 2 * km));
static_assert(compare(cbrt(8 * cubic(ft)), 2 * ft));
static_assert(compare(pow<1, 4>(4 * m2 * (4 * m2)), 2 * m));
static_assert(compare(pow<1, 4>(4 * square(km) * (4 * square(km))), 2 * km));
static_assert(compare(pow<1, 4>(4 * square(ft) * (4 * square(ft))), 2 * ft));
static_assert(compare(pow<1, 4>(4. * m2), std::sqrt(2.) * sqrt(m)));
static_assert(compare(pow<1, 4>(4. * square(km)), std::sqrt(2.) * sqrt(km)));
static_assert(compare(pow<1, 4>(4. * square(ft)), std::sqrt(2.) * sqrt(ft)));

static_assert(compare(pow<0>(2 * isq::length[m]), 1 * dimensionless[one]));
static_assert(compare(pow<1>(2 * isq::length[m]), 2 * isq::length[m]));
static_assert(compare(pow<2>(2 * isq::length[m]), 4 * pow<2>(isq::length)[pow<2>(m)], 4 * isq::area[m2]));
static_assert(compare(pow<2>(2 * isq::length[km]), 4 * pow<2>(isq::length)[pow<2>(km)], 4 * isq::area[square(km)]));
static_assert(compare(pow<2>(2 * isq::length[ft]), 4 * pow<2>(isq::length)[pow<2>(ft)], 4 * isq::area[square(ft)]));
static_assert(compare(sqrt(4 * isq::area[m2]), 2 * pow<1, 2>(isq::area)[m], 2 * isq::length[m]));
static_assert(compare(sqrt(4 * isq::area[square(km)]), 2 * pow<1, 2>(isq::area)[km], 2 * isq::length[km]));
static_assert(compare(sqrt(4 * isq::area[square(ft)]), 2 * pow<1, 2>(isq::area)[ft], 2 * isq::length[ft]));
static_assert(compare(cbrt(8 * isq::volume[m3]), 2 * pow<1, 3>(isq::volume)[m], 2 * isq::length[m]));
static_assert(compare(cbrt(8 * isq::volume[cubic(km)]), 2 * pow<1, 3>(isq::volume)[km], 2 * isq::length[km]));
static_assert(compare(cbrt(8 * isq::volume[cubic(ft)]), 2 * pow<1, 3>(isq::volume)[ft], 2 * isq::length[ft]));
static_assert(compare(pow<1, 4>(4 * isq::area[m2] * (4 * isq::area[m2])), 2 * pow<1, 2>(isq::area)[m],
                      2 * isq::length[m]));
static_assert(compare(pow<1, 4>(4 * isq::area[square(km)] * (4 * isq::area[square(km)])), 2 * pow<1, 2>(isq::area)[km],
                      2 * isq::length[km]));
static_assert(compare(pow<1, 4>(4 * isq::area[square(ft)] * (4 * isq::area[square(ft)])), 2 * pow<1, 2>(isq::area)[ft],
                      2 * isq::length[ft]));
static_assert(compare(pow<1, 4>(4. * isq::area[m2]), std::sqrt(2.) * pow<1, 4>(isq::area)[sqrt(m)],
                      std::sqrt(2.) * sqrt(isq::length[m])));
static_assert(compare(pow<1, 4>(4. * isq::area[square(km)]), std::sqrt(2.) * pow<1, 4>(isq::area)[sqrt(km)],
                      std::sqrt(2.) * sqrt(isq::length[km])));
static_assert(compare(pow<1, 4>(4. * isq::area[square(ft)]), std::sqrt(2.) * pow<1, 4>(isq::area)[sqrt(ft)],
                      std::sqrt(2.) * sqrt(isq::length[ft])));

// floor
// integral types
static_assert(compare(floor<si::second>(1 * s), 1 * s));
static_assert(compare(floor<si::second>(1000 * ms), 1 * s));
static_assert(compare(floor<si::second>(1001 * ms), 1 * s));
static_assert(compare(floor<si::second>(1999 * ms), 1 * s));
static_assert(compare(floor<si::second>(-1000 * ms), -1 * s));
static_assert(compare(floor<si::second>(-999 * ms), -1 * s));

static_assert(compare(floor<si::second>(1 * isq::duration[s]), 1 * isq::duration[s]));
static_assert(compare(floor<si::second>(1000 * isq::duration[ms]), 1 * isq::duration[s]));
static_assert(compare(floor<si::second>(1001 * isq::duration[ms]), 1 * isq::duration[s]));
static_assert(compare(floor<si::second>(1999 * isq::duration[ms]), 1 * isq::duration[s]));
static_assert(compare(floor<si::second>(-1000 * isq::duration[ms]), -1 * isq::duration[s]));
static_assert(compare(floor<si::second>(-999 * isq::duration[ms]), -1 * isq::duration[s]));

// floating-point
static_assert(compare(floor<si::second>(1.3 * s), 1. * s));
static_assert(compare(floor<si::second>(-1.3 * s), -2. * s));
static_assert(compare(floor<si::second>(1000. * ms), 1. * s));
static_assert(compare(floor<si::second>(1001. * ms), 1. * s));
static_assert(compare(floor<si::second>(1999. * ms), 1. * s));
static_assert(compare(floor<si::second>(-1000. * ms), -1. * s));
static_assert(compare(floor<si::second>(-999. * ms), -1. * s));

static_assert(compare(floor<si::second>(1.3 * isq::duration[s]), 1. * isq::duration[s]));
static_assert(compare(floor<si::second>(-1.3 * isq::duration[s]), -2. * isq::duration[s]));
static_assert(compare(floor<si::second>(1000. * isq::duration[ms]), 1. * isq::duration[s]));
static_assert(compare(floor<si::second>(1001. * isq::duration[ms]), 1. * isq::duration[s]));
static_assert(compare(floor<si::second>(1999. * isq::duration[ms]), 1. * isq::duration[s]));
static_assert(compare(floor<si::second>(-1000. * isq::duration[ms]), -1. * isq::duration[s]));
static_assert(compare(floor<si::second>(-999. * isq::duration[ms]), -1. * isq::duration[s]));

// derived units
static_assert(compare(floor<si::kilo<si::newton>>(1500 * N), 1 * kN));
static_assert(compare(floor<si::kilo<si::newton>>(2500 * N), 2 * kN));
static_assert(compare(floor<si::kilo<si::newton>>(-1500 * N), -2 * kN));
static_assert(compare(floor<si::kilo<si::newton>>(-2500 * N), -3 * kN));
static_assert(compare(floor<si::kilo<si::newton>>(1500 * isq::force[N]), 1 * isq::force[kN]));
static_assert(compare(floor<si::kilo<si::newton>>(2500 * isq::force[N]), 2 * isq::force[kN]));
static_assert(compare(floor<si::kilo<si::newton>>(-1500 * isq::force[N]), -2 * isq::force[kN]));
static_assert(compare(floor<si::kilo<si::newton>>(-2500 * isq::force[N]), -3 * isq::force[kN]));
static_assert(compare(floor<si::kilo<si::newton>>(1500. * N), 1. * kN));
static_assert(compare(floor<si::kilo<si::newton>>(2500. * N), 2. * kN));
static_assert(compare(floor<si::kilo<si::newton>>(-1500. * N), -2. * kN));
static_assert(compare(floor<si::kilo<si::newton>>(-2500. * N), -3. * kN));
static_assert(compare(floor<si::kilo<si::newton>>(1500. * isq::force[N]), 1. * isq::force[kN]));
static_assert(compare(floor<si::kilo<si::newton>>(2500. * isq::force[N]), 2. * isq::force[kN]));
static_assert(compare(floor<si::kilo<si::newton>>(-1500. * isq::force[N]), -2. * isq::force[kN]));
static_assert(compare(floor<si::kilo<si::newton>>(-2500. * isq::force[N]), -3. * isq::force[kN]));
// equivalent units
static_assert(compare(floor<si::newton>(1.7 * (kg * m / s2)), 1. * N));
static_assert(compare(floor<si::newton>(-1.7 * (kg * m / s2)), -2. * N));
static_assert(compare(floor<kg * m / s2>(1.7 * N), 1. * (kg * m / s2)));
static_assert(compare(floor<kg * m / s2>(-1.7 * N), -2. * (kg * m / s2)));
static_assert(compare(floor<si::kilo<si::newton>>(1.7 * (kg * km / s2)), 1. * kN));
static_assert(compare(floor<si::kilo<si::newton>>(-1.7 * (kg * km / s2)), -2. * kN));

// ceil
// integral types
static_assert(compare(ceil<si::second>(1 * s), 1 * s));
static_assert(compare(ceil<si::second>(1000 * ms), 1 * s));
static_assert(compare(ceil<si::second>(1001 * ms), 2 * s));
static_assert(compare(ceil<si::second>(1999 * ms), 2 * s));
static_assert(compare(ceil<si::second>(-1000 * ms), -1 * s));
static_assert(compare(ceil<si::second>(-999 * ms), 0 * s));

static_assert(compare(ceil<si::second>(1 * isq::duration[s]), 1 * isq::duration[s]));
static_assert(compare(ceil<si::second>(1000 * isq::duration[ms]), 1 * isq::duration[s]));
static_assert(compare(ceil<si::second>(1001 * isq::duration[ms]), 2 * isq::duration[s]));
static_assert(compare(ceil<si::second>(1999 * isq::duration[ms]), 2 * isq::duration[s]));
static_assert(compare(ceil<si::second>(-1000 * isq::duration[ms]), -1 * isq::duration[s]));
static_assert(compare(ceil<si::second>(-999 * isq::duration[ms]), 0 * isq::duration[s]));

// floating-point
static_assert(compare(ceil<si::second>(1.3 * s), 2. * s));
static_assert(compare(ceil<si::second>(-1.3 * s), -1. * s));
static_assert(compare(ceil<si::second>(1000. * ms), 1. * s));
static_assert(compare(ceil<si::second>(1001. * ms), 2. * s));
static_assert(compare(ceil<si::second>(1999. * ms), 2. * s));
static_assert(compare(ceil<si::second>(-1000. * ms), -1. * s));
static_assert(compare(ceil<si::second>(-999. * ms), 0. * s));

static_assert(compare(ceil<si::second>(1.3 * isq::duration[s]), 2. * isq::duration[s]));
static_assert(compare(ceil<si::second>(-1.3 * isq::duration[s]), -1. * isq::duration[s]));
static_assert(compare(ceil<si::second>(1000. * isq::duration[ms]), 1. * isq::duration[s]));
static_assert(compare(ceil<si::second>(1001. * isq::duration[ms]), 2. * isq::duration[s]));
static_assert(compare(ceil<si::second>(1999. * isq::duration[ms]), 2. * isq::duration[s]));
static_assert(compare(ceil<si::second>(-1000. * isq::duration[ms]), -1. * isq::duration[s]));
static_assert(compare(ceil<si::second>(-999. * isq::duration[ms]), 0. * isq::duration[s]));

// derived units
static_assert(compare(ceil<si::kilo<si::newton>>(1500 * N), 2 * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(2500 * N), 3 * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(-1500 * N), -1 * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(-2500 * N), -2 * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(1500 * isq::force[N]), 2 * isq::force[kN]));
static_assert(compare(ceil<si::kilo<si::newton>>(2500 * isq::force[N]), 3 * isq::force[kN]));
static_assert(compare(ceil<si::kilo<si::newton>>(-1500 * isq::force[N]), -1 * isq::force[kN]));
static_assert(compare(ceil<si::kilo<si::newton>>(-2500 * isq::force[N]), -2 * isq::force[kN]));
static_assert(compare(ceil<si::kilo<si::newton>>(1500. * N), 2. * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(2500. * N), 3. * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(-1500. * N), -1. * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(-2500. * N), -2. * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(1500. * isq::force[N]), 2. * isq::force[kN]));
static_assert(compare(ceil<si::kilo<si::newton>>(2500. * isq::force[N]), 3. * isq::force[kN]));
static_assert(compare(ceil<si::kilo<si::newton>>(-1500. * isq::force[N]), -1. * isq::force[kN]));
static_assert(compare(ceil<si::kilo<si::newton>>(-2500. * isq::force[N]), -2. * isq::force[kN]));
// equivalent units
static_assert(compare(ceil<si::newton>(1.7 * (kg * m / s2)), 2. * N));
static_assert(compare(ceil<si::newton>(-1.7 * (kg * m / s2)), -1. * N));
static_assert(compare(ceil<kg * m / s2>(1.7 * N), 2. * (kg * m / s2)));
static_assert(compare(ceil<kg * m / s2>(-1.7 * N), -1. * (kg * m / s2)));
static_assert(compare(ceil<si::kilo<si::newton>>(1.7 * (kg * km / s2)), 2. * kN));
static_assert(compare(ceil<si::kilo<si::newton>>(-1.7 * (kg * km / s2)), -1. * kN));

// round
// integral types
static_assert(compare(round<si::second>(1 * s), 1 * s));
static_assert(compare(round<si::second>(1000 * ms), 1 * s));
static_assert(compare(round<si::second>(1001 * ms), 1 * s));
static_assert(compare(round<si::second>(1499 * ms), 1 * s));
static_assert(compare(round<si::second>(1500 * ms), 2 * s));
static_assert(compare(round<si::second>(1999 * ms), 2 * s));
static_assert(compare(round<si::second>(2500 * ms), 2 * s));
static_assert(compare(round<si::second>(3500 * ms), 4 * s));
static_assert(compare(round<si::second>(-1000 * ms), -1 * s));
static_assert(compare(round<si::second>(-1001 * ms), -1 * s));
static_assert(compare(round<si::second>(-1499 * ms), -1 * s));
static_assert(compare(round<si::second>(-1500 * ms), -2 * s));
static_assert(compare(round<si::second>(-1999 * ms), -2 * s));
static_assert(compare(round<si::second>(-2500 * ms), -2 * s));
static_assert(compare(round<si::second>(-3500 * ms), -4 * s));

static_assert(compare(round<si::second>(1 * isq::duration[s]), 1 * isq::duration[s]));
static_assert(compare(round<si::second>(1000 * isq::duration[ms]), 1 * isq::duration[s]));
static_assert(compare(round<si::second>(1001 * isq::duration[ms]), 1 * isq::duration[s]));
static_assert(compare(round<si::second>(1499 * isq::duration[ms]), 1 * isq::duration[s]));
static_assert(compare(round<si::second>(1500 * isq::duration[ms]), 2 * isq::duration[s]));
static_assert(compare(round<si::second>(1999 * isq::duration[ms]), 2 * isq::duration[s]));
static_assert(compare(round<si::second>(2500 * isq::duration[ms]), 2 * isq::duration[s]));
static_assert(compare(round<si::second>(3500 * isq::duration[ms]), 4 * isq::duration[s]));
static_assert(compare(round<si::second>(-1000 * isq::duration[ms]), -1 * isq::duration[s]));
static_assert(compare(round<si::second>(-1001 * isq::duration[ms]), -1 * isq::duration[s]));
static_assert(compare(round<si::second>(-1499 * isq::duration[ms]), -1 * isq::duration[s]));
static_assert(compare(round<si::second>(-1500 * isq::duration[ms]), -2 * isq::duration[s]));
static_assert(compare(round<si::second>(-1999 * isq::duration[ms]), -2 * isq::duration[s]));
static_assert(compare(round<si::second>(-2500 * isq::duration[ms]), -2 * isq::duration[s]));
static_assert(compare(round<si::second>(-3500 * isq::duration[ms]), -4 * isq::duration[s]));

// floating-point
static_assert(compare(round<si::second>(1.3 * s), 1. * s));
static_assert(compare(round<si::second>(1.5 * s), 2. * s));
static_assert(compare(round<si::second>(2.5 * s), 2. * s));
static_assert(compare(round<si::second>(3.5 * s), 4. * s));
static_assert(compare(round<si::second>(-1.3 * s), -1. * s));
static_assert(compare(round<si::second>(-1.5 * s), -2. * s));
static_assert(compare(round<si::second>(-2.5 * s), -2. * s));
static_assert(compare(round<si::second>(-3.5 * s), -4. * s));
static_assert(compare(round<si::second>(1000. * ms), 1. * s));
static_assert(compare(round<si::second>(1001. * ms), 1. * s));
static_assert(compare(round<si::second>(1499. * ms), 1. * s));
static_assert(compare(round<si::second>(1500. * ms), 2. * s));
static_assert(compare(round<si::second>(1999. * ms), 2. * s));
static_assert(compare(round<si::second>(2500. * ms), 2. * s));
static_assert(compare(round<si::second>(3500. * ms), 4. * s));
static_assert(compare(round<si::second>(-1000. * ms), -1. * s));
static_assert(compare(round<si::second>(-1001. * ms), -1. * s));
static_assert(compare(round<si::second>(-1499. * ms), -1. * s));
static_assert(compare(round<si::second>(-1500. * ms), -2. * s));
static_assert(compare(round<si::second>(-1999. * ms), -2. * s));
static_assert(compare(round<si::second>(-2500. * ms), -2. * s));
static_assert(compare(round<si::second>(-3500. * ms), -4. * s));

static_assert(compare(round<si::second>(1.3 * isq::duration[s]), 1. * isq::duration[s]));
static_assert(compare(round<si::second>(1.5 * isq::duration[s]), 2. * isq::duration[s]));
static_assert(compare(round<si::second>(2.5 * isq::duration[s]), 2. * isq::duration[s]));
static_assert(compare(round<si::second>(3.5 * isq::duration[s]), 4. * isq::duration[s]));
static_assert(compare(round<si::second>(-1.3 * isq::duration[s]), -1. * isq::duration[s]));
static_assert(compare(round<si::second>(-1.5 * isq::duration[s]), -2. * isq::duration[s]));
static_assert(compare(round<si::second>(-2.5 * isq::duration[s]), -2. * isq::duration[s]));
static_assert(compare(round<si::second>(-3.5 * isq::duration[s]), -4. * isq::duration[s]));
static_assert(compare(round<si::second>(1000. * isq::duration[ms]), 1. * isq::duration[s]));
static_assert(compare(round<si::second>(1001. * isq::duration[ms]), 1. * isq::duration[s]));
static_assert(compare(round<si::second>(1499. * isq::duration[ms]), 1. * isq::duration[s]));
static_assert(compare(round<si::second>(1500. * isq::duration[ms]), 2. * isq::duration[s]));
static_assert(compare(round<si::second>(1999. * isq::duration[ms]), 2. * isq::duration[s]));
static_assert(compare(round<si::second>(2500. * isq::duration[ms]), 2. * isq::duration[s]));
static_assert(compare(round<si::second>(3500. * isq::duration[ms]), 4. * isq::duration[s]));
static_assert(compare(round<si::second>(-1000. * isq::duration[ms]), -1. * isq::duration[s]));
static_assert(compare(round<si::second>(-1001. * isq::duration[ms]), -1. * isq::duration[s]));
static_assert(compare(round<si::second>(-1499. * isq::duration[ms]), -1. * isq::duration[s]));
static_assert(compare(round<si::second>(-1500. * isq::duration[ms]), -2. * isq::duration[s]));
static_assert(compare(round<si::second>(-1999. * isq::duration[ms]), -2. * isq::duration[s]));
static_assert(compare(round<si::second>(-2500. * isq::duration[ms]), -2. * isq::duration[s]));
static_assert(compare(round<si::second>(-3500. * isq::duration[ms]), -4. * isq::duration[s]));

// derived units
static_assert(compare(round<si::kilo<si::newton>>(1500 * N), 2 * kN));
static_assert(compare(round<si::kilo<si::newton>>(2500 * N), 2 * kN));
static_assert(compare(round<si::kilo<si::newton>>(-1500 * N), -2 * kN));
static_assert(compare(round<si::kilo<si::newton>>(-2500 * N), -2 * kN));
static_assert(compare(round<si::kilo<si::newton>>(1500 * isq::force[N]), 2 * isq::force[kN]));
static_assert(compare(round<si::kilo<si::newton>>(2500 * isq::force[N]), 2 * isq::force[kN]));
static_assert(compare(round<si::kilo<si::newton>>(-1500 * isq::force[N]), -2 * isq::force[kN]));
static_assert(compare(round<si::kilo<si::newton>>(-2500 * isq::force[N]), -2 * isq::force[kN]));
static_assert(compare(round<si::kilo<si::newton>>(1500. * N), 2. * kN));
static_assert(compare(round<si::kilo<si::newton>>(2500. * N), 2. * kN));
static_assert(compare(round<si::kilo<si::newton>>(-1500. * N), -2. * kN));
static_assert(compare(round<si::kilo<si::newton>>(-2500. * N), -2. * kN));
static_assert(compare(round<si::kilo<si::newton>>(1500. * isq::force[N]), 2. * isq::force[kN]));
static_assert(compare(round<si::kilo<si::newton>>(2500. * isq::force[N]), 2. * isq::force[kN]));
static_assert(compare(round<si::kilo<si::newton>>(-1500. * isq::force[N]), -2. * isq::force[kN]));
static_assert(compare(round<si::kilo<si::newton>>(-2500. * isq::force[N]), -2. * isq::force[kN]));
// equivalent units
static_assert(compare(round<si::newton>(1.7 * (kg * m / s2)), 2. * N));
static_assert(compare(round<si::newton>(-1.7 * (kg * m / s2)), -2. * N));
static_assert(compare(round<si::newton>(2.5 * (kg * m / s2)), 2. * N));
static_assert(compare(round<si::newton>(-2.5 * (kg * m / s2)), -2. * N));
static_assert(compare(round<kg * m / s2>(1.7 * N), 2. * (kg * m / s2)));
static_assert(compare(round<kg * m / s2>(-1.7 * N), -2. * (kg * m / s2)));
static_assert(compare(round<kg * m / s2>(2.5 * N), 2. * (kg * m / s2)));
static_assert(compare(round<kg * m / s2>(-2.5 * N), -2. * (kg * m / s2)));
static_assert(compare(round<si::kilo<si::newton>>(1.7 * (kg * km / s2)), 2. * kN));
static_assert(compare(round<si::kilo<si::newton>>(-1.7 * (kg * km / s2)), -2. * kN));
static_assert(compare(round<si::kilo<si::newton>>(2.5 * (kg * km / s2)), 2. * kN));
static_assert(compare(round<si::kilo<si::newton>>(-2.5 * (kg * km / s2)), -2. * kN));

#endif

// an integral type raised to an integral exponent multiplies: the result is exact, and is
// constant-evaluated without a `constexpr` `std::pow`
static_assert(compare(pow<2>(3 * m), 9 * m2));
static_assert(compare(pow<3>(-2 * m), -8 * m3));
static_assert(compare(pow<4, 2>(-3 * m), 9 * m2));
static_assert(compare(pow<5>(std::int8_t{2} * m), std::int8_t{32} * pow<5>(m)));
static_assert(compare(pow<-2>(1 * m), 1 / m2));
static_assert(compare(pow<-1>(2 * m), 0 / m));
// above 2^53, where a `double` can't hold every integer
static_assert(pow<2>(std::int64_t{3'037'000'499} * m).numerical_value_in(m2) == 9'223'372'030'926'249'001);
// an unsigned type wraps as it does, instead of overflowing the `int` it promotes to
static_assert(compare(pow<2>(std::uint16_t{65'535} * m), std::uint16_t{1} * m2));

// non-truncating
static_assert(compare(kind_of<isq::duration>(inverse<us>(250 * Hz)), 4000 * us));
static_assert(compare(kind_of<isq::duration>(inverse<us>(250 * kHz)), 4 * us));
static_assert(compare(kind_of<isq::duration>(inverse<ks>(250 * uHz)), 4 * ks));

// truncating
static_assert(compare(kind_of<isq::duration>(inverse<s>(1 * kHz)), 0 * s));

// floating-point representation does not truncate
static_assert(compare(kind_of<isq::duration>(inverse<s>(1. * kHz)), 0.001 * s));

// check if constraints work properly for a derived unit of a narrowed kind
static_assert(compare(kind_of<isq::frequency>(inverse<Hz>(1 * s)), 1 * Hz));

// overflow in conversion
template<auto Q>
concept overflowing_inverse = requires { requires !requires { inverse<si::hertz>(Q); }; };
static_assert(overflowing_inverse<10'000'000 * si::femto<si::second>>);

}  // namespace
