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

}  // namespace
