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
// -1 times the lowest value is a constant expression, so it isn't UB
[[maybe_unused]] constexpr auto lowest_negated = (std::numeric_limits<int>::min() * (mag<-1> * m)).in(m);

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

}  // namespace
