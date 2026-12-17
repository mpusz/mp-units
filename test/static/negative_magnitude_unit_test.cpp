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


// A unit may have a negative magnitude: a named constant such as the electron g-factor is a negative
// number, and `quantity * constant` keeps the constant in the unit. The value of such a quantity is
// its numerical value times the unit's magnitude, so everything that orders a numerical value, or
// reads its sign, has to take the sign of the magnitude into account. One unit of `neg_m` below is
// -2 m.

#include <mp-units/bits/compiler.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework.h>
#include <mp-units/math.h>
#include <mp-units/overflow_policies.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <compare>
#include <cstdint>
#include <limits>
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

inline constexpr auto neg_m = mag<-2> * m;
inline constexpr auto neg_m2 = mag<-2> * m2;

// The conversion to `m` is correct
static_assert((2. * neg_m).numerical_value_in(m) == -4.);
static_assert(2. * neg_m == -4. * m);

// A signed integral value converts as exactly as with a positive factor: the sign isn't an overflow
static_assert((2 * neg_m).in(m) == -4 * m);
static_assert(2 * neg_m == -4 * m);
static_assert((5 * m).in(neg_m, truncated) == -2 * neg_m);
static_assert(value_cast<neg_m>(4 * m) == -2 * neg_m);
// an unsigned type can't hold the result of a negative factor
template<typename Q, auto U>
concept invalid_conversion = !requires(Q qty) { qty.in(U); };
static_assert(invalid_conversion<quantity<neg_m, unsigned>, m>);
static_assert(!invalid_conversion<quantity<neg_m, int>, m>);
// -128 fits an `int8_t`, so a factor of -128 overflows only some values, and -129 every one
static_assert(!invalid_conversion<quantity<mag<-128> * m, std::int8_t>, m>);
static_assert((std::int8_t{1} * (mag<-128> * m)).in(m) == std::int8_t{-128} * m);
static_assert(invalid_conversion<quantity<mag<-129> * m, std::int8_t>, m>);
static_assert(invalid_conversion<quantity<mag<128> * m, std::int8_t>, m>);
// -1 times the lowest value is a constant expression, so it isn't UB
[[maybe_unused]] constexpr auto lowest_negated = (std::numeric_limits<int>::min() * (mag<-1> * m)).in(m);

// ============================================================================
// Ordering
// ============================================================================

// against zero
static_assert(2. * neg_m < zero);
static_assert(!(2. * neg_m > zero));
static_assert((2. * neg_m <=> zero) == std::partial_ordering::less);
static_assert((-2. * neg_m <=> zero) == std::partial_ordering::greater);
static_assert(0. * neg_m == zero);
static_assert(2 * neg_m < zero);
static_assert(-2 * neg_m > zero);

// two values in the same unit: -4 m is greater than -6 m
static_assert(2. * neg_m > 3. * neg_m);
static_assert(!(2. * neg_m < 3. * neg_m));
static_assert(2 * neg_m > 3 * neg_m);
static_assert(std::int8_t{2} * neg_m > 3 * neg_m);
// an unsigned and a signed integer take another path
static_assert(2 * neg_m > 3U * neg_m);
static_assert(3U * neg_m < 2 * neg_m);

// against a positive unit: these convert to `m`
static_assert(2. * neg_m < 3. * m);
static_assert(2. * neg_m < -3. * m);
static_assert(-2. * neg_m > 3. * m);

static_assert(std::max(2. * neg_m, 3. * neg_m) == 2. * neg_m);
static_assert(std::min(2. * neg_m, 3. * neg_m) == 3. * neg_m);

MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(is_lt_zero(2. * neg_m));
static_assert(!is_gt_zero(2. * neg_m));
static_assert(is_lteq_zero(2. * neg_m));
static_assert(!is_gteq_zero(2. * neg_m));
static_assert(is_gt_zero(-2. * neg_m));
MP_UNITS_DIAGNOSTIC_POP

// `min()` and `max()` give the lowest and the highest value, so their numbers are swapped
static_assert(quantity<neg_m, int>::min().numerical_value_in(neg_m) == std::numeric_limits<int>::max());
static_assert(quantity<neg_m, int>::max().numerical_value_in(neg_m) == std::numeric_limits<int>::min());
static_assert(quantity<neg_m, int>::min() < quantity<neg_m, int>::max());
static_assert(std::numeric_limits<quantity<neg_m, int>>::lowest() == quantity<neg_m, int>::min());
static_assert(std::numeric_limits<quantity<neg_m, double>>::infinity() > zero);
static_assert(std::numeric_limits<quantity<neg_m, double>>::epsilon() > zero);
static_assert(std::numeric_limits<quantity<neg_m, double>>::round_error() > zero);
static_assert(std::numeric_limits<quantity<neg_m, double>>::denorm_min() > zero);

// ============================================================================
// abs
// ============================================================================

#if MP_UNITS_HOSTED && (__cpp_lib_constexpr_cmath || MP_UNITS_COMP_GCC)
static_assert(abs(-2. * neg_m) == 4. * m);
static_assert(abs(2. * neg_m) == 4. * m);
static_assert(abs(2 * neg_m) == 4 * m);
static_assert(abs(-2 * neg_m) == 4 * m);
static_assert(abs(2. * neg_m) > zero);

// the magnitude of a vector quantity is non-negative too
static_assert((2. * isq::displacement[neg_m]).magnitude() == 4. * m);
static_assert((-2. * isq::displacement[neg_m]).magnitude() == 4. * m);
#endif

// A non-negative value in `neg_m` has a non-positive number, which an unsigned integer holds only
// as 0, so neither `abs()` nor `magnitude()` is offered for one there
template<typename Q>
concept has_abs = requires(Q value) { abs(value); };
template<typename Q>
concept has_magnitude = requires(Q value) { value.magnitude(); };

static_assert(!has_abs<quantity<neg_m, unsigned>>);
static_assert(!has_magnitude<quantity<neg_m, unsigned>>);
#if MP_UNITS_HOSTED
static_assert(has_magnitude<quantity<m, unsigned>>);
static_assert(has_magnitude<quantity<neg_m, int>>);
#endif

// ============================================================================
// Roots and powers
// ============================================================================

#if MP_UNITS_HOSTED
// an even root of a negative-magnitude unit isn't real
template<typename Q>
concept invalid_sqrt = !requires(Q qty) { sqrt(qty); };
static_assert(invalid_sqrt<quantity<neg_m2>>);
static_assert(invalid_sqrt<quantity<neg_m2, int>>);
static_assert(!invalid_sqrt<quantity<mag<2> * m2>>);

template<typename Q, std::intmax_t Num, std::intmax_t Den>
concept invalid_pow = !requires(Q qty) { pow<Num, Den>(qty); };
static_assert(invalid_pow<quantity<neg_m2>, 1, 2>);
static_assert(invalid_pow<quantity<neg_m2>, 3, 2>);
static_assert(invalid_pow<quantity<neg_m2>, -1, 2>);
static_assert(invalid_pow<quantity<neg_m2>, 2, 4>);
static_assert(invalid_pow<quantity<neg_m2>, 1, 4>);
// an odd root and an integral power are real
static_assert(!invalid_pow<quantity<neg_m2>, 1, 3>);
static_assert(!invalid_pow<quantity<neg_m2>, 2, 1>);
static_assert(!invalid_pow<quantity<neg_m2>, 4, 2>);
static_assert(!invalid_pow<quantity<neg_m2>, 3, 1>);
#endif

// an even root of a power of a negative-magnitude unit is the principal one
static_assert(get_canonical_unit(sqrt(pow<2>(neg_m))).mag == mag<2>);
static_assert(get_canonical_unit(pow<3, 2>(pow<2>(neg_m))).mag == mag<8>);
static_assert(get_canonical_unit(cbrt(pow<3>(neg_m))).mag == mag<-2>);

// the square root of a negative-magnitude unit, or of a reference to one, is rejected as `pow` is
template<auto U>
concept invalid_unit_sqrt = !requires { sqrt(U); };
static_assert(invalid_unit_sqrt<neg_m2>);
static_assert(invalid_unit_sqrt<isq::area[neg_m2]>);
static_assert(!invalid_unit_sqrt<mag<2> * m2>);
static_assert(!invalid_unit_sqrt<isq::area[mag<2> * m2]>);

// A square of a negative-magnitude unit is a positive unit, and its root is real. An odd power
// stays negative.
#if MP_UNITS_HOSTED && (__cpp_lib_constexpr_cmath || MP_UNITS_COMP_GCC)
static_assert(sqrt(4. * pow<2>(neg_m)) == 4. * m);
static_assert(pow<2>(2. * neg_m) == 16. * m2);
static_assert(pow<3>(1. * neg_m) == -8. * m3);
#endif

// ============================================================================
// Rounding to a whole number of a negative-magnitude unit
// ============================================================================

// 5 m lies between 4 m (-2 neg_m) and 6 m (-3 neg_m), and -5 m between -6 m (3 neg_m) and -4 m (2 neg_m)
static_assert(floor<neg_m>(5 * m) == -2 * neg_m);
static_assert(ceil<neg_m>(5 * m) == -3 * neg_m);
static_assert(floor<neg_m>(-5 * m) == 3 * neg_m);
static_assert(ceil<neg_m>(-5 * m) == 2 * neg_m);
// the nearest whole number, and the even one in a tie
static_assert(round<neg_m>(5 * m) == -2 * neg_m);
static_assert(round<neg_m>(7 * m) == -4 * neg_m);
static_assert(round<neg_m>(-3 * m) == 2 * neg_m);

#if MP_UNITS_HOSTED && (__cpp_lib_constexpr_cmath || MP_UNITS_COMP_GCC)
static_assert(floor<neg_m>(5. * m) == -2. * neg_m);
static_assert(ceil<neg_m>(5. * m) == -3. * neg_m);
static_assert(floor<neg_m>(-5. * m) == 3. * neg_m);
static_assert(ceil<neg_m>(-5. * m) == 2. * neg_m);
static_assert(round<neg_m>(5.2 * m) == -3. * neg_m);
static_assert(round<neg_m>(4.8 * m) == -2. * neg_m);
static_assert(round<neg_m>(5. * m) == -2. * neg_m);
static_assert(round<neg_m>(7. * m) == -4. * neg_m);
#endif

// the rounding policies of a conversion round the value, as floor and ceil do
static_assert((5. * m).in<int>(neg_m, rounded_down) == -2 * neg_m);
static_assert((5. * m).in<int>(neg_m, rounded_up) == -3 * neg_m);
static_assert((-5. * m).in<int>(neg_m, rounded_down) == 3 * neg_m);
static_assert((-5. * m).in<int>(neg_m, rounded_up) == 2 * neg_m);
static_assert((5. * m).in<int>(neg_m, rounded) == -2 * neg_m);
static_assert((5 * m).in(neg_m, rounded_down) == -2 * neg_m);
static_assert((5 * m).in(neg_m, rounded_up) == -3 * neg_m);
// a narrowing in the same unit, too
static_assert((2.5 * neg_m).in<int>(neg_m, rounded_down) == 3 * neg_m);
static_assert((2.5 * neg_m).in<int>(neg_m, rounded_up) == 2 * neg_m);

// ============================================================================
// non_negative(x)
// ============================================================================

// -2 neg_m is 4 m: a non-negative value whose number is negative
static_assert(non_negative(-2. * neg_m) == 4. * m);

// an infinity has a sign too: -inf m is negative, and so is +inf neg_m
inline constexpr double inf = std::numeric_limits<double>::infinity();
static_assert(!detail::value_is_non_negative(-inf));
static_assert(detail::value_is_non_negative(inf));
static_assert(!detail::value_is_non_positive(inf));
static_assert(detail::value_is_non_positive(-inf));
static_assert(!detail::value_is_non_negative(-inf * m));
static_assert(!detail::value_is_non_negative(inf * neg_m));
static_assert(detail::value_is_non_negative(-inf * neg_m));
static_assert(!detail::value_in_is_non_negative<neg_m>(inf));

// ============================================================================
// Bounds of a point
// ============================================================================

// a non-negative quantity is checked at its natural origin
using length_pt = quantity_point<isq::length[neg_m], natural_point_origin<isq::length>>;
static_assert(length_pt::is_within_bounds(-2. * isq::length[neg_m], natural_point_origin<isq::length>));
static_assert(!length_pt::is_within_bounds(2. * isq::length[neg_m], natural_point_origin<isq::length>));

// a range given in metres checks the value of a point stored in `neg_m`
QUANTITY_SPEC(neg_mag_track, isq::length);
inline constexpr struct track_origin final : absolute_point_origin<neg_mag_track, check_in_range{-10. * m, 10. * m}> {
} track_origin;
using track_pt = quantity_point<neg_mag_track[neg_m], track_origin>;
static_assert(track_pt::is_within_bounds(4. * neg_mag_track[neg_m], track_origin));    // -8 m
static_assert(track_pt::is_within_bounds(-4. * neg_mag_track[neg_m], track_origin));   // 8 m
static_assert(!track_pt::is_within_bounds(6. * neg_mag_track[neg_m], track_origin));   // -12 m
static_assert(!track_pt::is_within_bounds(-6. * neg_mag_track[neg_m], track_origin));  // 12 m

QUANTITY_SPEC(neg_mag_clamped, isq::length);
inline constexpr struct clamped_origin final :
    absolute_point_origin<neg_mag_clamped, clamp_to_range{-10. * m, 10. * m}> {
} clamped_origin;
static_assert(quantity_point<neg_mag_clamped[neg_m], clamped_origin>{4. * neg_mag_clamped[neg_m], clamped_origin}
                .delta_from(clamped_origin) == -8. * m);
static_assert(quantity_point<neg_mag_clamped[neg_m], clamped_origin>{6. * neg_mag_clamped[neg_m], clamped_origin}
                .delta_from(clamped_origin) == -10. * m);
static_assert(quantity_point<neg_mag_clamped[neg_m], clamped_origin>{-6. * neg_mag_clamped[neg_m], clamped_origin}
                .delta_from(clamped_origin) == 10. * m);

QUANTITY_SPEC(neg_mag_wrapped, isq::length);
inline constexpr struct wrapped_origin final : absolute_point_origin<neg_mag_wrapped, wrap_to_range{-10 * m, 10 * m}> {
} wrapped_origin;
// 12 m wraps to -8 m, and -12 m to 8 m
static_assert(quantity_point<neg_mag_wrapped[neg_m], wrapped_origin, int>{-6 * neg_mag_wrapped[neg_m], wrapped_origin}
                .delta_from(wrapped_origin) == -8 * m);
static_assert(quantity_point<neg_mag_wrapped[neg_m], wrapped_origin, int>{6 * neg_mag_wrapped[neg_m], wrapped_origin}
                .delta_from(wrapped_origin) == 8 * m);
static_assert(quantity_point<neg_mag_wrapped[neg_m], wrapped_origin>{-6. * neg_mag_wrapped[neg_m], wrapped_origin}
                .delta_from(wrapped_origin) == -8. * m);

QUANTITY_SPEC(neg_mag_reflected, isq::length);
inline constexpr struct reflected_origin final :
    absolute_point_origin<neg_mag_reflected, reflect_in_range{-10 * m, 10 * m}> {
} reflected_origin;
// 12 m reflects to 8 m, and -12 m to -8 m
static_assert(quantity_point<neg_mag_reflected[neg_m], reflected_origin, int>{-6 * neg_mag_reflected[neg_m],
                                                                              reflected_origin}
                .delta_from(reflected_origin) == 8 * m);
static_assert(quantity_point<neg_mag_reflected[neg_m], reflected_origin, int>{6 * neg_mag_reflected[neg_m],
                                                                              reflected_origin}
                .delta_from(reflected_origin) == -8 * m);
static_assert(quantity_point<neg_mag_reflected[neg_m], reflected_origin>{-6. * neg_mag_reflected[neg_m],
                                                                         reflected_origin}
                .delta_from(reflected_origin) == 8. * m);

}  // namespace
