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

// IWYU pragma: private, include <mp-units/framework.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/ratio.h>
#include <mp-units/bits/unit_magnitude.h>
#include <mp-units/framework/symbol_text.h>
#include <mp-units/framework/unit_magnitude_concepts.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <numbers>
#include <optional>
#endif
#endif

namespace mp_units {

/**
 * A named constant that a magnitude can be a power of
 *
 * Derive a final type from it to declare an irrational factor that a unit is defined with, such
 * as π. Two constants are two different bases even when their values are equal. Two different
 * constants with an equal value and an equal symbol can't be used in one magnitude.
 *
 * @tparam Symbol the symbol of the constant in text output
 * @tparam Value the value of the constant, which must be positive (on compilers without
 *               floating-point non-type template parameters the derived type provides it as
 *               `static constexpr long double _value_`)
 */
#if !MP_UNITS_HAS_FLOATING_POINT_NTTP
MP_UNITS_EXPORT template<symbol_text Symbol>
struct mag_constant {
  static constexpr decltype(Symbol) _symbol_ = Symbol;
};
#else
MP_UNITS_EXPORT template<symbol_text Symbol, long double Value>
  requires(Value > 0)
struct mag_constant {
  static constexpr decltype(Symbol) _symbol_ = Symbol;
  static constexpr long double _value_ = Value;
};
#endif

MP_UNITS_EXPORT_BEGIN

/**
 * The magnitude of an integer or of a declared constant
 *
 * `mag<1000>` is the factor of `kilo`. The integer may be negative, which among named units only a
 * named constant may use.
 *
 * @tparam V a nonzero integer or a `mag_constant`
 */
template<detail::MagArg auto V>
  requires detail::is_nonzero_mag_arg<V> && (detail::mag_arg_is_representable(V))
// `auto`, not `UnitMagnitude auto`: a magnitude by construction, and the check costs every specialization
constexpr auto mag = detail::make_magnitude<V>();

/**
 * The magnitude of the ratio `N/D`
 *
 * The ratio is reduced to lowest terms and its sign moved to the numerator.
 *
 * @tparam N the numerator, nonzero
 * @tparam D the denominator, nonzero
 */
template<std::intmax_t N, std::intmax_t D>
  requires(detail::valid_mag_ratio(N, D))
// `auto`, not `UnitMagnitude auto`: a magnitude by construction, and the check costs every specialization
constexpr auto mag_ratio = detail::make_ratio_magnitude<N, D>();

/**
 * The magnitude of `Base` raised to the rational power `Num/Den`
 *
 * @tparam Base a positive integer or a `mag_constant`
 * @tparam Num the numerator of the exponent
 * @tparam Den the denominator of the exponent, nonzero
 */
template<detail::MagArg auto Base, int Num, int Den = 1>
  requires(Den != 0 && detail::is_positive_mag_arg<Base>)
// `auto`, not `UnitMagnitude auto`: a magnitude by construction, and the check costs every specialization
constexpr auto mag_power = pow<Num, Den>(mag<Base>);

MP_UNITS_EXPORT_END

namespace detail {

// The number π, the factor of the unit constant `pi`
#if !MP_UNITS_HAS_FLOATING_POINT_NTTP
inline constexpr struct pi_c final : mag_constant<symbol_text{u8"π" /* U+03C0 GREEK SMALL LETTER PI */, "pi"}> {
  static constexpr long double _value_ = std::numbers::pi_v<long double>;
} pi_c;
#else
inline constexpr struct pi_c final :
    mag_constant<symbol_text{u8"π" /* U+03C0 GREEK SMALL LETTER PI */, "pi"}, std::numbers::pi_v<long double> > {
} pi_c;
#endif

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

[[deprecated(
  "2.3.0: Use the `pi` unit constant in the unit expression instead")]] inline constexpr UnitMagnitude auto mag_pi =
  mag<detail::pi_c>;

/**
 * A former hint for the factorization of `N`, no longer read by anything
 */
template<std::intmax_t N>
[[deprecated("2.5.0: The factorization no longer needs a hint, so the specialization can be removed")]]
constexpr std::optional<std::intmax_t>
  known_first_factor = std::nullopt;

MP_UNITS_EXPORT_END

}  // namespace mp_units
