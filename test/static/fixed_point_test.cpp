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

#include <mp-units/bits/fixed_point.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework.h>
#include <mp-units/systems/angular.h>
#include <mp-units/systems/si.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <limits>
#include <type_traits>
#endif

using namespace mp_units;

namespace {

// min_width_uint_t selects the narrowest standard unsigned type that holds N bits
static_assert(std::is_same_v<detail::min_width_uint_t<1>, std::uint8_t>);
static_assert(std::is_same_v<detail::min_width_uint_t<7>, std::uint8_t>);
static_assert(std::is_same_v<detail::min_width_uint_t<8>, std::uint8_t>);
static_assert(std::is_same_v<detail::min_width_uint_t<9>, std::uint16_t>);
static_assert(std::is_same_v<detail::min_width_uint_t<31>, std::uint32_t>);
static_assert(std::is_same_v<detail::min_width_uint_t<32>, std::uint32_t>);
static_assert(std::is_same_v<detail::min_width_uint_t<33>, std::uint64_t>);

// int_power computes base^exponent (`std::ldexp(base, exponent)` would be `base * 2^exponent`,
// a factor-of-`base/2`-different value that a delegating implementation once returned)
static_assert(detail::int_power<double>(2, 8) == 256.0);
static_assert(detail::int_power<long double>(2, 8) == 256.0L);
static_assert(detail::int_power<long double>(2, 0) == 1.0L);
static_assert(detail::int_power<long double>(2, 1) == 2.0L);
static_assert(detail::int_power<long double>(2, 63) == 9223372036854775808.0L);
static_assert(detail::int_power<double>(2, -3) == 0.125);
static_assert(detail::int_power<double>(10, 3) == 1000.0);

// scale_by_magnitude<To>(M{}, value) — integer-to-integer path (exact arithmetic, no floating point)

// integral factor: exact integer multiply
static_assert(scale_by_magnitude<int>(mag<1000>, 5) == 5000);
static_assert(scale_by_magnitude<long>(mag<60>, 2l) == 120l);

// integral inverse: exact integer divide
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, 5000) == 5);
static_assert(scale_by_magnitude<int>(mag_ratio<1, 60>, 120) == 2);

// rational M (3/2 * 4 == 6): exact widened integer arithmetic (int64_t for int)
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, 4) == 6);
// (1/3 * 9 == 3)
static_assert(scale_by_magnitude<int>(mag_ratio<1, 3>, 9) == 3);

// identity
static_assert(scale_by_magnitude<int>(mag<1>, 42) == 42);

// floating-point path
static_assert(scale_by_magnitude<double>(mag_ratio<1, 2>, 1.0) == 0.5);
static_assert(scale_by_magnitude<float>(mag<3>, 1.0f) == 3.0f);

// rounding policies on the integral-inverse (pure divisor) path
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, 1567, rounded) == 2);
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, 1500, rounded) == 2);  // tie rounds to even
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, 2500, rounded) == 2);  // tie rounds to even
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, -1234, truncated) == -1);
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, -1234, rounded_down) == -2);
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, -1234, rounded_up) == -1);
static_assert(scale_by_magnitude<int>(mag_ratio<1, 1000>, 1234, rounded_up) == 2);

// rounding policies on the rational path (widened integer arithmetic)
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, 3, truncated) == 4);    // 4.5
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, 3, rounded) == 4);      // tie rounds to even
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, 5, rounded) == 8);      // 7.5, tie rounds to even
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, 3, rounded_up) == 5);   // 4.5
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, -3, truncated) == -4);  // -4.5
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, -3, rounded_down) == -5);
static_assert(scale_by_magnitude<int>(mag_ratio<3, 2>, -3, rounded) == -4);  // tie rounds to even

// `scale` remains as the deprecated name of `scale_by_magnitude`
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(scale<int>(mag<1000>, 5) == 5000);
static_assert(scale<int>(mag_ratio<3, 2>, 3, rounded) == 4);
MP_UNITS_DIAGNOSTIC_POP

// UnitMagnitudeScalable concept
static_assert(detail::UnitMagnitudeScalable<int>);
static_assert(detail::UnitMagnitudeScalable<long>);
static_assert(detail::UnitMagnitudeScalable<double>);
static_assert(detail::UnitMagnitudeScalable<float>);

// Irrational magnitude conversions with integer representation require explicit value_cast.
// deg = (π/180) rad — the conversion factor is irrational, so every integer result is approximate.
//
// Positive: value_cast compiles and produces the expected truncated integer result.
static_assert(value_cast<angular::degree>(1 * angular::radian).numerical_value_in(angular::degree) == 57);
static_assert(value_cast<angular::radian>(180 * angular::degree).numerical_value_in(angular::radian) == 3);

// Negative: implicit conversion is blocked at compile time to prevent accidental precision loss.
static_assert(!std::is_convertible_v<quantity<angular::radian, int>, quantity<angular::degree, int>>);
static_assert(!std::is_convertible_v<quantity<angular::degree, int>, quantity<angular::radian, int>>);

// Rounding policies on the irrational-factor path (deg = (π/180) rad, fixed-point multiply
// followed by a right shift). The shift floors, so every policy but `rounded_down` has to
// adjust the quotient, which makes this the most delicate of the three scaling paths.
static_assert((50 * angular::degree).in(angular::radian, truncated).numerical_value_in(angular::radian) == 0);
static_assert((50 * angular::degree).in(angular::radian, rounded).numerical_value_in(angular::radian) == 1);
static_assert((50 * angular::degree).in(angular::radian, rounded_down).numerical_value_in(angular::radian) == 0);
static_assert((50 * angular::degree).in(angular::radian, rounded_up).numerical_value_in(angular::radian) == 1);

// 120 deg is 2.0944 rad: only `rounded_up` crosses to the next integer
static_assert((120 * angular::degree).in(angular::radian, truncated).numerical_value_in(angular::radian) == 2);
static_assert((120 * angular::degree).in(angular::radian, rounded).numerical_value_in(angular::radian) == 2);
static_assert((120 * angular::degree).in(angular::radian, rounded_down).numerical_value_in(angular::radian) == 2);
static_assert((120 * angular::degree).in(angular::radian, rounded_up).numerical_value_in(angular::radian) == 3);

// negative values: `truncated` rounds towards zero, `rounded_down` towards negative infinity
static_assert((-120 * angular::degree).in(angular::radian, truncated).numerical_value_in(angular::radian) == -2);
static_assert((-120 * angular::degree).in(angular::radian, rounded).numerical_value_in(angular::radian) == -2);
static_assert((-120 * angular::degree).in(angular::radian, rounded_down).numerical_value_in(angular::radian) == -3);
static_assert((-120 * angular::degree).in(angular::radian, rounded_up).numerical_value_in(angular::radian) == -2);

// -30 deg is -0.5236 rad, so the nearest integer is -1 while truncation yields 0
static_assert((-30 * angular::degree).in(angular::radian, truncated).numerical_value_in(angular::radian) == 0);
static_assert((-30 * angular::degree).in(angular::radian, rounded).numerical_value_in(angular::radian) == -1);
static_assert((-30 * angular::degree).in(angular::radian, rounded_down).numerical_value_in(angular::radian) == -1);
static_assert((-30 * angular::degree).in(angular::radian, rounded_up).numerical_value_in(angular::radian) == 0);

// the reverse direction (rad -> deg, factor 180/π): 100 rad is 5729.578 deg
static_assert((100 * angular::radian).in(angular::degree, truncated).numerical_value_in(angular::degree) == 5729);
static_assert((100 * angular::radian).in(angular::degree, rounded).numerical_value_in(angular::degree) == 5730);
static_assert((-100 * angular::radian).in(angular::degree, truncated).numerical_value_in(angular::degree) == -5729);
static_assert((-100 * angular::radian).in(angular::degree, rounded).numerical_value_in(angular::degree) == -5730);
static_assert((-100 * angular::radian).in(angular::degree, rounded_down).numerical_value_in(angular::degree) == -5730);
static_assert((-100 * angular::radian).in(angular::degree, rounded_up).numerical_value_in(angular::degree) == -5729);

// Large-value safety: deg -> grad uses factor 10/9.  Being a pure rational, the
// computation uses exact integer arithmetic, correct on all platforms,
// including ARM / Apple Silicon where long double == double (53-bit mantissa).
static_assert(value_cast<angular::gradian>(std::int64_t{1'000'000'000'000'000'000} * angular::degree)
                .numerical_value_in(angular::gradian) == std::int64_t{1'111'111'111'111'111'111});
static_assert(value_cast<angular::gradian>(std::int64_t{-1'000'000'000'000'000'000} * angular::degree, rounded_down)
                .numerical_value_in(angular::gradian) == std::int64_t{-1'111'111'111'111'111'112});
static_assert(value_cast<angular::gradian>(std::int64_t{-1'000'000'000'000'000'000} * angular::degree, rounded)
                .numerical_value_in(angular::gradian) == std::int64_t{-1'111'111'111'111'111'111});
// 9000000000000000001 deg is 10000000000000000001.1 grad, beyond the 64-bit signed range
static_assert(value_cast<angular::gradian>(std::uint64_t{9'000'000'000'000'000'001u} * angular::degree, rounded_up)
                .numerical_value_in(angular::gradian) == std::uint64_t{10'000'000'000'000'000'002u});
static_assert(value_cast<angular::gradian>(std::uint64_t{9'000'000'000'000'000'001u} * angular::degree)
                .numerical_value_in(angular::gradian) == std::uint64_t{10'000'000'000'000'000'001u});

// A rational factor applies to the exact value, also when the denominator does not fit the
// representation type: 100 m is 1.5 of a unit of 200/3 m
inline constexpr struct two_hundred_thirds_metre final : named_unit<"u200_3", mag_ratio<200, 3> * si::metre> {
} two_hundred_thirds_metre;
static_assert(value_cast<two_hundred_thirds_metre>(quantity<si::metre, std::int8_t>{std::int8_t{100}, si::metre})
                .numerical_value_in(two_hundred_thirds_metre) == 1);
static_assert(value_cast<two_hundred_thirds_metre>(quantity<si::metre, std::int8_t>{std::int8_t{100}, si::metre},
                                                   rounded)
                .numerical_value_in(two_hundred_thirds_metre) == 2);  // a tie rounds to even
static_assert(scale_by_magnitude<std::int8_t>(mag_ratio<3, 200>, std::int8_t{-100}, rounded_down) == -2);

// The irrational factor carries 63 significant bits, so the error for a 32-bit value is far below
// what these results are from a rounding boundary. -31456134 rad is -1802303717.99797 deg, and
// -11123622 rad is -637336593.49887 deg: with a factor of 32 fractional bits, both of these rounded
// the wrong way.
static_assert(value_cast<angular::degree>(-31'456'134 * angular::radian).numerical_value_in(angular::degree) ==
              -1'802'303'717);
static_assert(value_cast<angular::degree>(31'456'134 * angular::radian, rounded_down)
                .numerical_value_in(angular::degree) == 1'802'303'717);
static_assert(value_cast<angular::degree>(-31'456'134 * angular::radian, rounded_up)
                .numerical_value_in(angular::degree) == -1'802'303'717);
static_assert(value_cast<angular::degree>(-11'123'622 * angular::radian, rounded).numerical_value_in(angular::degree) ==
              -637'336'593);

// The scaled value is computed in the type it is converted to when that is the wider one:
// 100000000 rad is 5729577951.3 deg, which only fits the 64-bit destination
static_assert(value_cast<angular::degree, std::int64_t>(100'000'000 * angular::radian)
                .numerical_value_in(angular::degree) == 5'729'577'951);
static_assert(value_cast<angular::gradian, std::int64_t>(2'000'000'000 * angular::degree)
                .numerical_value_in(angular::gradian) == 2'222'222'222);
static_assert(
  value_cast<std::int64_t>(3'000'000 * si::metre).in(si::milli<si::metre>).numerical_value_in(si::milli<si::metre>) ==
  3'000'000'000);

// A factor whose terms are too large for any 64-bit way is applied in 128 bits: one light year
// (9460730472580800 m) is 8212439646337500/1397 mi, and 1000000 ly is 5878625373183607730.85 mi
static_assert(scale_by_magnitude<std::int64_t>(mag_ratio<8'212'439'646'337'500, 1397>, 1'000'000) ==
              5'878'625'373'183'607'730);
static_assert(scale_by_magnitude<std::int64_t>(mag_ratio<8'212'439'646'337'500, 1397>, -1'000'000, rounded) ==
              -5'878'625'373'183'607'731);

// A 64-bit denominator above 2^63 divides the exact 128-bit product: 7 / 3^40 applied to 3^40 is 7, and to
// -9000000000000000000 is -5.18...
inline constexpr auto seven_per_3_40 = mag<7> / mag_power<3, 40>;
static_assert(scale_by_magnitude<std::uint64_t>(seven_per_3_40, std::uint64_t{12'157'665'459'056'928'801u}) == 7u);
static_assert(scale_by_magnitude<std::uint64_t>(seven_per_3_40, std::uint64_t{12'157'665'459'056'928'800u}) == 6u);
static_assert(scale_by_magnitude<std::int64_t>(seven_per_3_40, std::int64_t{-9'000'000'000'000'000'000}) == -5);

// A denominator too large for 64 bits divides the exact product in 128 bits: 3^39 / 10^19 is
// 0.40525551530189762..., so 1000 is 405.255...
inline constexpr auto three_39_per_ten_19 = mag_power<3, 39> / mag_power<10, 19>;
static_assert(scale_by_magnitude<int>(three_39_per_ten_19, 1000) == 405);
static_assert(scale_by_magnitude<int>(three_39_per_ten_19, 1000, rounded_up) == 406);
static_assert(scale_by_magnitude<int>(three_39_per_ten_19, -1000, rounded_down) == -406);

// A denominator beyond 128 bits exceeds the product of any value and the numerator, so the quotient
// is zero and only the rounding can step away from it: the Planck constant is 6.62607015e-34 J s
static_assert(
  (1 * si::si2019::planck_constant).in(si::joule * si::second, truncated).numerical_value_in(si::joule * si::second) ==
  0);
static_assert(value_cast<si::joule * si::second>(std::numeric_limits<int>::max() * si::si2019::planck_constant)
                .numerical_value_in(si::joule * si::second) == 0);
static_assert(
  (1 * si::si2019::planck_constant).in(si::joule * si::second, rounded_up).numerical_value_in(si::joule * si::second) ==
  1);
static_assert((-1 * si::si2019::planck_constant)
                .in(si::joule * si::second, rounded_down)
                .numerical_value_in(si::joule * si::second) == -1);
static_assert((std::int64_t{-1} * si::si2019::planck_constant)
                .in(si::joule * si::second, rounded)
                .numerical_value_in(si::joule * si::second) == 0);
static_assert((std::uint64_t{1} * si::si2019::planck_constant)
                .in(si::joule * si::second, rounded_up)
                .numerical_value_in(si::joule * si::second) == 1u);
static_assert((1 * si::metre).in(si::quetta<si::metre>, truncated).numerical_value_in(si::quetta<si::metre>) == 0);
static_assert((-1 * si::metre).in(si::quetta<si::metre>, rounded_down).numerical_value_in(si::quetta<si::metre>) == -1);

// ... and rounding to the nearest steps when twice the product exceeds the denominator, which it can
// only when the numerator is at least 2^63: 3^40 / 2^128, 2 * 5^27 / 3^81 with an odd denominator
// between 2^128 and 2^129, then 4 * 3^39 / 5^55 with one between 2^127 and 2^128
inline constexpr auto three_40_per_2_128 = mag_power<3, 40> / mag_power<2, 128>;
static_assert(scale_by_magnitude<std::uint64_t>(three_40_per_2_128, std::uint64_t{13'994'560'389'365'007'135u},
                                                rounded) == 1u);
static_assert(scale_by_magnitude<std::uint64_t>(three_40_per_2_128, std::uint64_t{13'994'560'389'365'007'134u},
                                                rounded) == 0u);
inline constexpr auto two_5_27_per_3_81 = mag<2> * mag_power<5, 27> / mag_power<3, 81>;
static_assert(scale_by_magnitude<std::uint64_t>(two_5_27_per_3_81, std::uint64_t{14'878'923'946'749'810'326u},
                                                rounded) == 1u);
static_assert(scale_by_magnitude<std::uint64_t>(two_5_27_per_3_81, std::uint64_t{14'878'923'946'749'810'325u},
                                                rounded) == 0u);
inline constexpr auto four_3_39_per_5_55 = mag<4> * mag_power<3, 39> / mag_power<5, 55>;
static_assert(scale_by_magnitude<std::int64_t>(four_3_39_per_5_55, std::int64_t{8'561'134'447'162'373'639}, rounded) ==
              1);
static_assert(scale_by_magnitude<std::int64_t>(four_3_39_per_5_55, std::int64_t{8'561'134'447'162'373'638}, rounded) ==
              0);
static_assert(scale_by_magnitude<std::int64_t>(four_3_39_per_5_55, std::int64_t{-8'561'134'447'162'373'639}, rounded) ==
              -1);
static_assert(scale_by_magnitude<std::int64_t>(four_3_39_per_5_55, std::int64_t{-8'561'134'447'162'373'638}, rounded) ==
              0);

// A floating-point rational factor that is neither a whole number nor the inverse of one is applied
// as `v * p / q`, which is correctly rounded wherever `v * p` is exact: 1609344 m are exactly 1000 mi
// (125/201168)
static_assert(scale_by_magnitude<double>(mag_ratio<125, 201'168>, 1'609'344.0) == 1000.0);
static_assert(scale_by_magnitude<int>(mag_ratio<125, 201'168>, 1'609'344.0) == 1000);
static_assert(scale_by_magnitude<int>(mag_ratio<125, 201'168>, 1'609'344.0, rounded_down) == 1000);
static_assert(scale_by_magnitude<double>(mag_ratio<125, 201'168>, 1'609'344) == 1000.0);

// The scaling runs in the more precise of two floating-point types, as `std::chrono::duration_cast`
// does in their common type: 1.1f m is 1100.0000238... mm, not the 1100.0 a `float` holds
static_assert(scale_by_magnitude<double>(mag<1000>, 1.1f) == static_cast<double>(1.1f) * 1000.0);
static_assert(value_cast<si::milli<si::metre>, double>(1.1f * si::metre).numerical_value_in(si::milli<si::metre>) ==
              static_cast<double>(1.1f) * 1000.0);
static_assert(scale_by_magnitude<double>(mag_ratio<1, 1000>, 1.1f) == static_cast<double>(1.1f) / 1000.0);

// Rounding a floating-point type wider than 64 digits: the integral part takes a 128-bit integer
#if defined(__STDCPP_FLOAT128_T__) && defined(__SIZEOF_INT128__)
static_assert(scale_by_magnitude<detail::int128_t>(mag<1>, 1e20f128, rounded) ==
              detail::int128_t{100'000'000'000} * 1'000'000'000);
static_assert(scale_by_magnitude<detail::int128_t>(mag<1>, 1e19f128 + 0.5f128, rounded) ==
              detail::int128_t{10'000'000'000} * 1'000'000'000);  // a tie rounds to even
static_assert(scale_by_magnitude<detail::int128_t>(mag<1>, -(1e19f128 + 0.5f128), rounded_down) ==
              -detail::int128_t{10'000'000'000} * 1'000'000'000 - 1);
#endif

// `value_fits_in` asks whether the value is representable after truncation, which is what the
// conversion does first
static_assert(utility::value_fits_in<unsigned>(-0.5));
static_assert(!utility::value_fits_in<unsigned>(-1.0));
static_assert(utility::value_fits_in<std::int8_t>(-128.5));
static_assert(!utility::value_fits_in<std::int8_t>(-129.0));
static_assert(utility::value_fits_in<std::int8_t>(127.5));
static_assert(!utility::value_fits_in<std::int8_t>(128.0));
// -- `lowest - 1` is no `double` apart from `lowest` for a 64-bit integer, and `lowest` itself fits
static_assert(utility::value_fits_in<std::int64_t>(-9'223'372'036'854'775'808.0));
static_assert(!utility::value_fits_in<std::int64_t>(-9'223'372'036'854'777'856.0));
static_assert(!utility::value_fits_in<std::int64_t>(9'223'372'036'854'775'808.0));
// -- a NaN or an infinity truncates to no integer at all
static_assert(!utility::value_fits_in<int>(std::numeric_limits<double>::quiet_NaN()));
static_assert(!utility::value_fits_in<int>(std::numeric_limits<double>::infinity()));
static_assert(!utility::value_fits_in<int>(-std::numeric_limits<double>::infinity()));

}  // namespace
