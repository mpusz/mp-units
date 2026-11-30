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

#pragma once

#include <mp-units/bits/config.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/ext/contracts.h>
#include <mp-units/systems/si/prefixes.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/scaling.h>
#include <mp-units/framework/zero.h>
#if MP_UNITS_HOSTED
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cmath>
#endif  // MP_UNITS_IMPORT_STD
#endif  // MP_UNITS_HOSTED
#endif  // MP_UNITS_IN_MODULE_INTERFACE

namespace mp_units::si {

MP_UNITS_EXPORT_BEGIN

#if MP_UNITS_HOSTED

/**
 * Which SI prefixes @ref invoke_with_prefixed may choose
 *
 * @code{.cpp}
 * #include <mp-units/systems/si/prefix_utils.h>
 *
 * auto print = [](auto q) { std::cout << q << '\n'; };
 * si::invoke_with_prefixed(print, 0.05 * m, m);                           // 50 mm
 * si::invoke_with_prefixed(print, 0.05 * m, m, si::prefix_range::full);   // 5 cm
 * @endcode
 */
enum class prefix_range {
  /// Only the prefixes of powers of 1000, such as `k`, `M`, and `m`
  engineering,
  /// Every prefix, `c`, `d`, `da`, and `h` included
  full
};

/**
 * Calls an invocable with a quantity scaled to an automatically selected SI prefix
 *
 * We want to print a value that may span many orders of magnitude, such as the voltage of a
 * discharging capacitor, without a long row of zeros. This function picks the prefix of `u`
 * from the order of magnitude of `q`, converts `q` to the prefixed unit, and passes the result
 * to `func`:
 *
 * @code{.cpp}
 * auto print = [](auto q) { std::cout << q << '\n'; };
 * si::invoke_with_prefixed(print, 0.001234 * V, V);                                   // 1.234 mV
 * si::invoke_with_prefixed(print, 1234. * Hz, Hz);                                    // 1.234 kHz
 * si::invoke_with_prefixed(print, 1234. * Hz, Hz, si::prefix_range::engineering, 2);  // 1234 Hz
 * @endcode
 *
 * With @ref prefix_range::engineering, only the prefixes of powers of 1000 are used, and the
 * numerical value falls in `[1, 1000)`. With @ref prefix_range::full, `c`, `d`, `da`, and `h`
 * are used too, so a value from `0.001` to below `1000` of `u` gets a single integral digit,
 * while a larger or a smaller one still falls in `[1, 1000)`. Raising `min_integral_digits`
 * shifts these ranges up by a power of ten per digit. A zero, a NaN, or an infinity is passed
 * in `u` without a prefix.
 *
 * @param func the invocable to call with the scaled quantity
 * @param q the quantity to scale, with a floating-point representation
 * @param u the unit to prefix
 * @param range which prefixes may be chosen
 * @param min_integral_digits the minimum number of digits of the integral part, at least `1`
 * @return The result of calling `func` with the scaled quantity
 *
 * @tparam Q the type of the quantity
 * @tparam Func the type of the invocable
 * @tparam U the type of the unit
 *
 * @see [Capacitor Time Curve](docs:examples/capacitor_time_curve) for printing a decaying voltage
 */
template<Quantity Q, std::invocable<Q> Func, PrefixableUnit U, auto Character = quantity_character{}>
  requires RepresentationOf<typename Q::rep, Character> && treat_as_floating_point<typename Q::rep> &&
           requires(Q::rep v) {
             requires requires { abs(v); } || requires { std::abs(v); };
             requires requires { log10(v); } || requires { std::log10(v); };
             requires requires { floor(v); } || requires { std::floor(v); };
           }
// Deferred reason 2: deduced return type.
constexpr decltype(auto) invoke_with_prefixed(Func func, Q q, U u, prefix_range range = prefix_range::engineering,
                                              int min_integral_digits = 1)
  MP_UNITS_PRE_DEFERRED(min_integral_digits >= 1)
{
  // Documented as a minimum digit count and never enforced. At zero or below, `exponent` is shifted
  // up and the function silently picks a different prefix than the one it describes.
  MP_UNITS_PRE_DEFERRED_COMPAT(min_integral_digits >= 1);
  if (q == mp_units::zero) return func(q.in(u));

  using std::abs, std::log10, std::floor;

  // Calculate the order of magnitude to determine appropriate prefix
  const auto value = q.numerical_value_in(u);
  const auto order = floor(log10(abs(value)));
  // `log10` of a NaN is a NaN and of an infinity is an infinity, and `static_cast<int>` of either
  // is undefined - `-fsanitize=float-cast-overflow` reports it on exactly this cast. A precondition
  // would be the wrong tool: a NaN reaching a formatting helper is not a caller error, and aborting
  // would be worse behavior than today's. They take the same pass-through the zero above already
  // had. Comparing against the `int` bounds rather than calling `isfinite` catches an
  // absurd-but-finite magnitude in the same test and asks nothing new of the representation.
  if (!utility::value_fits_in<int>(order)) return func(q.in(u));
  const auto mag = static_cast<int>(order);

  // Exponent ensures value has at least min_integral_digits in integral part
  // For min_integral_digits=1: select prefix giving value in [1, base) where base is 1000 or 10
  const int exponent = mag - (min_integral_digits - 1);

  // Try each SI prefix from largest to smallest
  // clang-format off
  if (exponent >= 30)                                     return func(q.in(si::quetta<U{}>));
  else if (exponent >= 27)                                return func(q.in(si::ronna<U{}>));
  else if (exponent >= 24)                                return func(q.in(si::yotta<U{}>));
  else if (exponent >= 21)                                return func(q.in(si::zetta<U{}>));
  else if (exponent >= 18)                                return func(q.in(si::exa<U{}>));
  else if (exponent >= 15)                                return func(q.in(si::peta<U{}>));
  else if (exponent >= 12)                                return func(q.in(si::tera<U{}>));
  else if (exponent >= 9)                                 return func(q.in(si::giga<U{}>));
  else if (exponent >= 6)                                 return func(q.in(si::mega<U{}>));
  else if (exponent >= 3)                                 return func(q.in(si::kilo<U{}>));
  else if (exponent >= 2 && range == prefix_range::full)  return func(q.in(si::hecto<U{}>));
  else if (exponent >= 1 && range == prefix_range::full)  return func(q.in(si::deca<U{}>));
  else if (exponent >= 0)                                 return func(q.in(U{}));
  else if (exponent >= -1 && range == prefix_range::full) return func(q.in(si::deci<U{}>));
  else if (exponent >= -2 && range == prefix_range::full) return func(q.in(si::centi<U{}>));
  else if (exponent >= -3)                                return func(q.in(si::milli<U{}>));
  else if (exponent >= -6)                                return func(q.in(si::micro<U{}>));
  else if (exponent >= -9)                                return func(q.in(si::nano<U{}>));
  else if (exponent >= -12)                               return func(q.in(si::pico<U{}>));
  else if (exponent >= -15)                               return func(q.in(si::femto<U{}>));
  else if (exponent >= -18)                               return func(q.in(si::atto<U{}>));
  else if (exponent >= -21)                               return func(q.in(si::zepto<U{}>));
  else if (exponent >= -24)                               return func(q.in(si::yocto<U{}>));
  else if (exponent >= -27)                               return func(q.in(si::ronto<U{}>));
  else                                                    return func(q.in(si::quecto<U{}>));
  // clang-format on
}

#endif  // MP_UNITS_HOSTED

MP_UNITS_EXPORT_END

}  // namespace mp_units::si
