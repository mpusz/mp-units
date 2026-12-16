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

// IWYU pragma: private, include <mp-units/framework/unit.h>
#include <mp-units/bits/config.h>
#include <mp-units/bits/diagnostic_annotations.h>
#include <mp-units/bits/get_associated_quantity.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/unit_magnitude.h>
#include <mp-units/bits/unit_magnitude_text.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/quantity_point_concepts.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/quantity_spec_definitions.h>
#include <mp-units/framework/reference_operators.h>
#include <mp-units/framework/symbol_text.h>
#include <mp-units/framework/symbolic_expression.h>
#include <mp-units/framework/unit_concepts.h>
#include <mp-units/framework/unit_magnitude.h>
#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <type_traits>
#if MP_UNITS_HOSTED
#include <iosfwd>
#endif
#endif
#endif

namespace mp_units {

MP_UNITS_EXPORT template<symbol_text Symbol, Unit auto U, auto...>
struct named_constant;

MP_UNITS_EXPORT template<symbol_text Symbol, UnitMagnitude auto M, PrefixableUnit auto U>
  requires(!Symbol.empty() && M != mag<1>)
struct prefixed_unit;

namespace detail {

template<UnitMagnitude auto M, Unit U>
struct scaled_unit_impl;

template<typename T>
constexpr bool is_specialization_of_scaled_unit = false;

template<typename... Expr>
struct derived_unit_impl;

/**
 * A canonical representation of a unit
 *
 * A canonical representation of a unit consists of:
 * - a reference unit being the result of extraction of all the intermediate derived units,
 * - a magnitude being a product of all the prefixes and magnitudes of extracted scaled units.
 *
 * All units having the same canonical unit are deemed equal.
 * All units having the same reference unit are convertible (their magnitude may differ and
 * is used during conversion).
 *
 * @tparam U a unit to use as a `reference_unit`
 * @tparam M a Magnitude representing an absolute scaling factor of this unit
 */
template<UnitMagnitude M, Unit U>
struct canonical_unit {
  M mag;
  U reference_unit;
};

#if !MP_UNITS_HAS_AGGREGATE_CTAD

template<UnitMagnitude M, Unit U>
canonical_unit(M, U) -> canonical_unit<M, U>;

#endif

template<Unit T, symbol_text Symbol, auto... Args>
[[nodiscard]] consteval auto get_canonical_unit_impl(T t, const named_unit<Symbol, Args...>&);

template<Unit T, symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const named_unit<Symbol, U, Args...>&);

template<Unit T, symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const named_constant<Symbol, U, Args...>&);

template<typename T, typename F, int Num, int... Den>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const power<F, Num, Den...>&);

template<Unit T, typename... Expr>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const derived_unit_impl<Expr...>&);

template<Unit T, auto M, typename U>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const scaled_unit_impl<M, U>&);

template<Unit T, symbol_text Symbol, auto M, auto U>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const prefixed_unit<Symbol, M, U>&);

template<Unit T, typename... Us>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const common_unit<Us...>&);

template<Unit U>
constexpr auto get_canonical_unit_result = get_canonical_unit_impl(U{}, U{});

template<symbol_text Symbol, auto... Args>
[[nodiscard]] consteval bool unit_mag_is_positive(const named_unit<Symbol, Args...>&);

template<symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval bool unit_mag_is_positive(const named_unit<Symbol, U, Args...>&);

template<symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval bool unit_mag_is_positive(const named_constant<Symbol, U, Args...>&);

template<typename F, int Num, int... Den>
[[nodiscard]] consteval bool unit_mag_is_positive(const power<F, Num, Den...>&);

template<typename... Expr>
[[nodiscard]] consteval bool unit_mag_is_positive(const derived_unit_impl<Expr...>&);

template<auto M, typename U>
[[nodiscard]] consteval bool unit_mag_is_positive(const scaled_unit_impl<M, U>&);

template<symbol_text Symbol, auto M, auto U>
[[nodiscard]] consteval bool unit_mag_is_positive(const prefixed_unit<Symbol, M, U>&);

template<typename... Us>
[[nodiscard]] consteval bool unit_mag_is_positive(const common_unit<Us...>&);

template<symbol_text Symbol, auto... Args>
[[nodiscard]] consteval bool used_unit_mag_is_positive(const named_unit<Symbol, Args...>&);

template<symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval bool used_unit_mag_is_positive(const named_constant<Symbol, U, Args...>&);

template<typename F, int Num, int... Den>
[[nodiscard]] consteval bool used_unit_mag_is_positive(const power<F, Num, Den...>&);

template<typename... Expr>
[[nodiscard]] consteval bool used_unit_mag_is_positive(const derived_unit_impl<Expr...>&);

template<auto M, typename U>
[[nodiscard]] consteval bool used_unit_mag_is_positive(const scaled_unit_impl<M, U>&);

template<symbol_text Symbol, auto M, auto U>
[[nodiscard]] consteval bool used_unit_mag_is_positive(const prefixed_unit<Symbol, M, U>&);

template<typename... Us>
[[nodiscard]] consteval bool used_unit_mag_is_positive(const common_unit<Us...>&);

// Exported only because `si/chrono.h` and the interface unit of the systems module use it from another
// module. The canonical form of a unit is an implementation choice, so users must not depend on it.
MP_UNITS_EXPORT [[nodiscard]] consteval auto get_canonical_unit(Unit auto u)
{
  return get_canonical_unit_result<decltype(u)>;
}

}  // namespace detail

namespace utility {

/**
 * Tests whether two units are of the same size
 *
 * Two different units may measure the same amount. `operator==` tells whether the two are
 * the same unit, and this function whether a number means the same in both, which is the case
 * when their canonical units match. Only the units are compared. `Hz` and `Bq` are equivalent,
 * although they measure quantities of different kinds. `K` and `deg_C` are equivalent too,
 * although their origins differ.
 *
 * Code that uses a numerical value as it is, without scaling it, needs this test. For example,
 * `numerical_value_ref_in` returns a reference to the stored number, so it accepts only a unit
 * equivalent to the one of the quantity:
 *
 * @code{.cpp}
 * void legacy_update(double& joules);
 *
 * template<QuantityOf<isq::energy> Q>
 *   requires std::same_as<typename Q::rep, double>
 * void update(Q& q)
 * {
 *   if constexpr (utility::equivalent(Q::unit, si::joule))
 *     legacy_update(q.numerical_value_ref_in(si::joule));
 *   else {
 *     double joules = q.numerical_value_in(si::joule);
 *     legacy_update(joules);
 *     q = joules * si::joule;
 *   }
 * }
 * @endcode
 *
 * @param lhs the first unit
 * @param rhs the second unit
 * @return `true` if a value means the same amount in both units
 *
 * @tparam Lhs the type of the first unit
 * @tparam Rhs the type of the second unit
 */
MP_UNITS_EXPORT template<Unit Lhs, Unit Rhs>
[[nodiscard]] consteval bool equivalent(Lhs lhs, Rhs rhs)
{
  if constexpr (std::is_same_v<Lhs, Rhs>)
    return true;
  else {
    const auto lhs_canonical = mp_units::detail::get_canonical_unit(lhs);
    const auto rhs_canonical = mp_units::detail::get_canonical_unit(rhs);
    return lhs_canonical.mag == rhs_canonical.mag && lhs_canonical.reference_unit == rhs_canonical.reference_unit;
  }
}

}  // namespace utility

namespace detail {

// This is evaluated for every named unit definition while system headers are being parsed, so it has to stay cheap.
// The magnitude sign is determined structurally (a `negative_tag` always sorts first in a magnitude pack), which
// avoids computing the canonical unit and prime-factorizing its magnitude only to read the sign.
template<Unit auto U>
constexpr bool defined_unit_mag_is_positive = unit_mag_is_positive(U);

// The same sign for code that uses a unit, computed by separate templates. The definitions of the
// systems leave hundreds of specializations of the templates above in the module interface, and
// with `import mp_units;` a query through them added about 1300 function declarations to every
// translation unit that compares quantities or takes a root (Clang 23).
template<Unit auto U>
constexpr bool is_positive_canonical_unit_mag = used_unit_mag_is_positive(U);

}  // namespace detail

template<UnitMagnitude auto M, Unit U>
// `mag<1>` is the empty `unit_magnitude<>`, so a single check covers both spellings
  requires(M != mag<1>) && detail::SymbolicArg<U>
struct scaled_unit;

template<detail::SymbolicTerm... Expr>
struct derived_unit;

MP_UNITS_EXPORT struct one;

namespace detail {

#if MP_UNITS_HOSTED
template<typename CharT, typename Traits, Unit U>
std::basic_ostream<CharT, Traits>& unit_to_stream(std::basic_ostream<CharT, Traits>& os, U u);
#endif

template<typename Lhs, typename Rhs>
[[nodiscard]] consteval bool can_multiply_units()
{
  if constexpr (std::is_same_v<Lhs, Rhs> || !expr_is_atom<Lhs, derived_unit, one> ||
                !expr_is_atom<Rhs, derived_unit, one>)
    return true;
  else {
    constexpr auto& lhs_key = expr_order<type_list_name_less>::key<Lhs>;
    constexpr auto& rhs_key = expr_order<type_list_name_less>::key<Rhs>;
    return detail::expr_key_less(lhs_key, rhs_key) || detail::expr_key_less(rhs_key, lhs_key);
  }
}

// Name the constraint so the diagnostic identifies a collision even without throwing constraints.
template<typename Lhs, typename Rhs>
concept NoUnitFactorTypeNameCollision = detail::can_multiply_units<Lhs, Rhs>();

// Every unit is spelled in diagnostics as code names it: `si::metre`, `si::kilo<si::metre>`
struct MP_UNITS_DISPLAY_AS_INHERITED(unit_pretty_name) unit_interface : reference_operators {
#if MP_UNITS_HOSTED
  template<typename CharT, typename Traits, Unit U>
  friend std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os, U u)
  {
    return detail::unit_to_stream(os, u);
  }
#endif

  /**
   * Scales a unit by a magnitude
   *
   * The result is a `scaled_unit`, or the unscaled unit when the magnitudes multiply to 1.
   *
   * @code{.cpp}
   * // fuel consumption, as car makers state it in Europe
   * quantity consumption = 5.5 * l / (mag<100> * km);  // 5.5 L/(100 km)
   * @endcode
   *
   * @param u the unit to scale
   * @return The unit `u` scaled by the magnitude
   *
   * @tparam M the type of the magnitude
   * @tparam U the type of the unit
   *
   * @see @ref mag for creating a magnitude
   */
  template<UnitMagnitude M, Unit U>
  [[nodiscard]] friend MP_UNITS_CONSTEVAL_HACK Unit auto operator*(M, U u)
  {
    if constexpr (std::is_same_v<M, MP_UNITS_NONCONST_TYPE(mp_units::mag<1>)>)
      return u;
    else if constexpr (is_specialization_of_scaled_unit<U>) {
      if constexpr (M{} * U::_mag_ == mag<1>)
        return U::_reference_unit_;
      else
        return scaled_unit<M{} * U::_mag_, MP_UNITS_NONCONST_TYPE(U::_reference_unit_)>{};
    } else
      return scaled_unit<M{}, U>{};
  }

  [[nodiscard]] friend consteval Unit auto operator*(Unit auto, UnitMagnitude auto)
#if MP_UNITS_HAS_DELETED_FUNCTION_MESSAGE
    = delete ("To scale a unit use `mag * unit` syntax");
#else
    = delete;
#endif

  /**
   * Divides a magnitude by a unit
   *
   * The result is `mag * inverse(u)`.
   *
   * @param mag the magnitude
   * @param u the unit
   * @return `mag * inverse(u)`
   *
   * @tparam M the type of the magnitude
   * @tparam U the type of the unit
   */
  template<UnitMagnitude M, Unit U>
  [[nodiscard]] friend MP_UNITS_CONSTEVAL_HACK Unit auto operator/(M mag, U u)
  {
    return mag * inverse(u);
  }

  /**
   * Multiplies two units
   *
   * The result is a `derived_unit`, unless it simplifies to a single unit.
   *
   * @code{.cpp}
   * // the capacity of a battery
   * quantity capacity = 2.5 * (A * h);  // 2.5 ampere hours
   * @endcode
   *
   * @param lhs the first unit
   * @param rhs the second unit
   * @return The product of the two units
   *
   * @tparam Lhs the type of the first unit
   * @tparam Rhs the type of the second unit
   */
  template<Unit Lhs, Unit Rhs>
    requires detail::NoUnitFactorTypeNameCollision<Lhs, Rhs>
  [[nodiscard]] friend MP_UNITS_CONSTEVAL_HACK Unit auto operator*(Lhs lhs, Rhs rhs)
  {
    return expr_multiply<derived_unit, one>(lhs, rhs);
  }

  /**
   * Divides two units
   *
   * The result is a `derived_unit`, unless it simplifies to a single unit.
   *
   * @code{.cpp}
   * quantity speed_limit = 50 * (km / h);  // 50 km/h
   * @endcode
   *
   * @param lhs the dividend
   * @param rhs the divisor
   * @return The quotient of the two units
   *
   * @tparam Lhs the type of the first unit
   * @tparam Rhs the type of the second unit
   */
  template<Unit Lhs, Unit Rhs>
  [[nodiscard]] friend MP_UNITS_CONSTEVAL_HACK Unit auto operator/(Lhs lhs, Rhs rhs)
  {
    return expr_divide<derived_unit, one>(lhs, rhs);
  }

  template<Unit Lhs, Unit Rhs>
  [[nodiscard]] friend consteval bool operator==(Lhs, Rhs)
  {
    return std::is_same_v<Lhs, Rhs>;
  }

  /**
   * The former name of @ref utility::equivalent
   */
  template<Unit Lhs, Unit Rhs>
  [[deprecated("2.6.0: Use `utility::equivalent` instead")]] [[nodiscard]] friend consteval bool equivalent(Lhs lhs,
                                                                                                            Rhs rhs)
  {
    return mp_units::utility::equivalent(lhs, rhs);
  }

  /**
   * Returns the unit of a unit, which is the unit itself
   *
   * A unit is a reference as well, so generic code reads the unit of both in the same way:
   *
   * @code{.cpp}
   * constexpr bool of_unit = get_unit(km) == km;                      // true
   * constexpr bool of_reference = get_unit(isq::distance[km]) == km;  // true
   * @endcode
   *
   * A function template that takes either one as its argument needs it wherever the library
   * expects a unit:
   *
   * @code{.cpp}
   * // snippet-setup: void transmit(double value);
   * // the radio driver's C API takes a `double`, so the number is sent in the unit that the
   * // reference names
   * template<Reference auto R>
   * void send(QuantityOf<get_quantity_spec(R)> auto reading)
   * {
   *   transmit(reading.numerical_value_in(get_unit(R)));
   * }
   *
   * void report(quantity<isq::speed[m / s]> wind)
   * {
   *   send<km / h>(wind);
   *   send<isq::speed[km / h]>(wind);
   * }
   * @endcode
   *
   * @param self the unit
   *
   * @tparam Self the type of the unit
   *
   * @see @ref get_quantity_spec for the quantity specification of a reference
   */
  template<Unit Self>
  [[nodiscard]] friend consteval Self get_unit(Self self)
  {
    return self;
  }

  /**
   * Returns the kind of quantity that a unit measures
   *
   * A unit doesn't know which quantity of a kind it measures, so the result is always
   * a @ref kind_of :
   *
   * @code{.cpp}
   * constexpr bool of_metre = get_quantity_spec(m) == kind_of<isq::length>;                     // true
   * constexpr bool of_derived = get_quantity_spec(km / h) == kind_of<isq::length / isq::time>;  // true
   * @endcode
   *
   * Code parameterized by a unit uses it to accept every quantity that the unit measures:
   *
   * @code{.cpp}
   * // a gauge calibrated in one unit shows any quantity that this unit measures
   * template<Unit auto U>
   * struct gauge {
   *   quantity<U> full_scale;
   *   constexpr quantity<percent> needle(QuantityOf<get_quantity_spec(U)> auto reading) const
   *   {
   *     return (reading / full_scale).in(percent);
   *   }
   * };
   *
   * constexpr gauge<kPa> tyre_gauge{400. * kPa};
   * constexpr quantity needle = tyre_gauge.needle(isq::pressure(0.22 * MPa));  // 55 %
   * @endcode
   *
   * @tparam U the type of the unit
   *
   * @see @ref get_unit for the unit of a reference
   */
  template<Unit U>
  [[nodiscard]] friend consteval QuantitySpec auto get_quantity_spec(U)
  {
    return kind_of<detail::get_associated_quantity(U{})>;
  }

  /**
   * Returns the kind of quantity that a unit measures, for a quantity specification marked `final`
   */
  template<Unit U>
    requires std::is_final_v<decltype(detail::get_associated_quantity(U{}))>
  [[deprecated(
    "2.6.0: `quantity_spec` definition of `U` should not be marked "
    "`final`")]] [[nodiscard]] friend consteval QuantitySpec auto get_quantity_spec(U)
  {
    return kind_of<detail::get_associated_quantity(U{})>;
  }

  // Clang <= 18 does not support default template arguments in friend function templates.
  // The two overloads below are a workaround. The intended library API (and the one that
  // should be proposed for ISO standardization) is a single function template:
  //
  //   template<std::intmax_t Num, std::intmax_t Den = 1, Unit U>
  //     requires(Den != 0)
  //   [[nodiscard]] friend consteval Unit auto pow(U u)
  //   {
  //     return detail::expr_pow<Num, Den, derived_unit, struct one>(u);
  //   }
  /**
   * Raises a unit to the `Num/Den` power
   *
   * @code{.cpp}
   * // the fracture toughness of a structural steel
   * quantity toughness = 50. * (MPa * pow<1, 2>(m));  // 50 MPa m^(1/2)
   * @endcode
   *
   * @param u the base
   * @return `u` raised to the `Num/Den` power
   *
   * @tparam Num the numerator of the exponent
   * @tparam Den the denominator of the exponent, which can't be zero
   * @tparam U the type of the unit
   *
   * @see @ref square for the second power
   * @see @ref cubic for the third power
   * @see @ref sqrt for the square root
   * @see @ref cbrt for the cube root
   * @see @ref inverse for the power of -1
   */
  template<std::intmax_t Num, std::intmax_t Den, Unit U>
    requires(Den != 0) &&
            // an even root of a negative magnitude isn't real
            (detail::ratio{Num, Den}.den % 2 != 0 || detail::is_positive_canonical_unit_mag<U{}>)
  [[nodiscard]] friend consteval Unit auto pow(U u)
  {
    // A root with an even index is the principal one, which is positive. The algebra simplifies
    // `pow<1, 2>(pow<2>(u))` to `u`, and that is negative if the magnitude of `u` is. Only an even
    // root checks the sign, so that an integral power doesn't instantiate that check.
    if constexpr (detail::ratio{Num, Den}.den % 2 == 0) {
      if constexpr (!detail::is_positive_canonical_unit_mag<detail::expr_pow<Num, Den, derived_unit, struct one>(U{})>)
        return mag<-1> * detail::expr_pow<Num, Den, derived_unit, struct one>(u);
      else
        return detail::expr_pow<Num, Den, derived_unit, struct one>(u);
    } else
      return detail::expr_pow<Num, Den, derived_unit, struct one>(u);
  }

  /**
   * Raises a unit to the integral power `Num`
   *
   * @param u the base
   * @return `u` raised to the power `Num`
   *
   * @tparam Num the exponent
   * @tparam U the type of the unit
   */
  template<std::intmax_t Num, Unit U>
  [[nodiscard]] friend consteval Unit auto pow(U u)
  {
    return detail::expr_pow<Num, 1, derived_unit, struct one>(u);
  }

  /**
   * Computes the square root of a unit
   *
   * @code{.cpp}
   * // the input noise density of an amplifier
   * quantity noise_density = 4. * (nV / sqrt(Hz));  // 4 nV/Hz^(1/2)
   * @endcode
   *
   * @param u the radicand
   * @return The square root of `u`
   *
   * @see @ref pow for any rational power
   */
  template<Unit U>
    requires detail::is_positive_canonical_unit_mag<U{}>
  [[nodiscard]] friend consteval Unit auto sqrt(U u)
  {
    return pow<1, 2>(u);
  }
  /**
   * Computes the cube root of a unit
   *
   * It is the unit of the cube root of a quantity, `m` for a quantity in `m³`.
   *
   * @param u the radicand
   * @return The cube root of `u`
   *
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval Unit auto cbrt(Unit auto u) { return pow<1, 3>(u); }
  /**
   * Raises a unit to the second power
   *
   * @code{.cpp}
   * quantity gravity = 9.81 * (m / square(s));  // 9.81 m/s²
   * @endcode
   *
   * @param u the unit to square
   * @return The square of `u`
   *
   * @see @ref cubic for the third power
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval Unit auto square(Unit auto u) { return pow<2>(u); }
  /**
   * Raises a unit to the third power
   *
   * @code{.cpp}
   * quantity flow = 2.5 * (cubic(m) / h);  // 2.5 m³/h
   * @endcode
   *
   * @param u the unit to cube
   * @return The cube of `u`
   *
   * @see @ref square for the second power
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval Unit auto cubic(Unit auto u) { return pow<3>(u); }
  // `one` is defined after this interface, so the identity is passed as a type
  /**
   * Computes the inverse of a unit
   *
   * @code{.cpp}
   * // the sampling rate of an audio stream
   * quantity sampling_rate = 48'000 * inverse(s);  // 48000 1/s
   * @endcode
   *
   * @param u the unit to invert
   * @return The inverse of `u`
   *
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend MP_UNITS_CONSTEVAL_HACK Unit auto inverse(Unit auto u)
  {
    return detail::expr_invert<derived_unit, struct one>(u);
  }
};

template<Unit U, bool = requires { U::_point_origin_; }>
struct propagate_point_origin {};

template<Unit U>
struct propagate_point_origin<U, true> {
  static constexpr decltype(U::_point_origin_) _point_origin_ = U::_point_origin_;
};

template<UnitMagnitude auto M, Unit U>
struct scaled_unit_impl : detail::unit_interface, detail::propagate_point_origin<U> {
  using _base_type_ = scaled_unit_impl;  // exposition only
  static constexpr decltype(M) _mag_ = M;
  static constexpr U _reference_unit_{};
};

}  // namespace detail

/**
 * Unit being a scaled version of another unit
 *
 * @tparam M magnitude describing the scale factor
 * @tparam U reference unit being scaled
 *
 * @note User should not instantiate this type! It is not exported from the C++ module. The library will
 *       instantiate this type automatically based on the unit arithmetic equation provided by the user.
 */
template<UnitMagnitude auto M, Unit U>
// `mag<1>` is the empty `unit_magnitude<>`, so a single check covers both spellings
  requires(M != mag<1>) && detail::SymbolicArg<U>
struct scaled_unit final : detail::scaled_unit_impl<M, U> {};

namespace detail {

template<auto M, Unit U>
constexpr bool is_specialization_of_scaled_unit<scaled_unit<M, U>> = true;

}  // namespace detail

/**
 * A named unit
 *
 * Defines a unit with a special name. It may be used to provide a base unit in the system
 * of units (e.g. `metre`) or a name assigned to another scaled or derived unit
 * (e.g. `hour`, `joule`).
 * Most of the named units may be composed with a prefix to create a `prefixed_unit`.
 *
 * For example:
 *
 * @code{.cpp}
 * // snippet-template: si_excerpt
 * inline constexpr struct second : named_unit<"s", kind_of<isq::duration>> {} second;
 * inline constexpr struct metre : named_unit<"m", kind_of<isq::length>> {} metre;
 * inline constexpr struct hertz : named_unit<"Hz", one / second, kind_of<isq::frequency>> {} hertz;
 * inline constexpr struct newton : named_unit<"N", kilogram * metre / square(second)> {} newton;
 * inline constexpr struct degree_Celsius : named_unit<{u8"°C", "`C"}, kelvin, ice_point> {} degree_Celsius;
 * inline constexpr struct minute : named_unit<"min", mag<60> * second> {} minute;
 * @endcode
 *
 * @note A common convention in this library is to assign the same name for a type and an object of this type.
 *       Besides defining them user never works with the unit types in the source code. All operations
 *       are done on the objects. Contrarily, the unit types are the only one visible in the compilation
 *       errors. Having them of the same names improves user experience and somehow blurs those separate domains.
 *
 * @tparam Symbol a short text representation of the unit
 */
MP_UNITS_EXPORT template<symbol_text Symbol, auto... Args>
  requires detail::NamedUnitArguments<Args...>
struct named_unit;

namespace detail {

template<auto First, auto... Rest>
[[nodiscard]] consteval auto get_point_origin_property()
{
  if constexpr (PointOrigin<MP_UNITS_NONCONST_TYPE(First)>)
    return First;
  else
    return get_point_origin_property<Rest...>();
}

// Declares `_point_origin_` when `Props` names an origin. The member sits in a layer above `Base`, so
// a unit defined in terms of another unit replaces the origin it inherits instead of making the
// name ambiguous.
template<typename Base, auto... Props>
struct with_point_origin : Base {};

template<typename Base, auto... Props>
  requires(... || PointOrigin<MP_UNITS_NONCONST_TYPE(Props)>)
struct with_point_origin<Base, Props...> : Base {
  static constexpr decltype(get_point_origin_property<Props...>()) _point_origin_ =
    get_point_origin_property<Props...>();
};

// Each specialization of `named_unit` redeclares the member, which hides the flag of the unit it is
// defined in terms of. The flag belongs to the symbol, and the new unit has a symbol of its own.
// `named_constant` and `common_unit` also derive from another unit's base, so they redeclare it too.
template<auto... Props>
constexpr bool space_before_symbol_property =
  !mp_units::contains<struct mp_units::no_space_before_unit_symbol, Props...>();

}  // namespace detail

/**
 * Specialization for unit of a specified base quantity
 *
 * Associates a unit with a specified base quantity.
 * For example `si::metre` is a unit to measure `isq::length` in the SI system.
 *
 * @note This is the preferred way to define a measurement unit for a specific base quantity.
 *
 * @note It does not have to (or sometimes even can't) be a proper system's base unit. For example
 *       a base unit of mass in the SI is `si::kilogram` but here you are about to provide an `si::gram`
 *       and it will work just fine as those two are convertible to each other. A similar case would be
 *       the `cgs::centimetre` that is a base unit for `isq::length` in the CGS system.
 *
 * @tparam Symbol a short text representation of the unit
 * @tparam QuantitySpec a specification of a base quantity to be measured with this unit
 * @tparam Props optionally, in any order, a point origin and @ref no_space_before_unit_symbol
 */
template<symbol_text Symbol, detail::QuantityKindSpec auto QS, detail::NamedUnitProperty auto Prop,
         detail::NamedUnitProperty auto... Props>
  requires(!Symbol.empty()) && (detail::BaseDimension<MP_UNITS_NONCONST_TYPE(detail::dimension_of<decltype(QS)>)> ||
                                detail::remove_kind(QS) == dimensionless)
struct named_unit<Symbol, QS, Prop, Props...> : detail::with_point_origin<detail::unit_interface, Prop, Props...> {
  using _base_type_ = named_unit;  // exposition only
  // `decltype(X)` and not `auto`, here and in the specializations below: the initializer of an `auto` static
  // member is evaluated with every instantiation of the class, the one of a typed member only when it is first used.
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique base unit identifier
  static constexpr decltype(QS) _quantity_spec_ = QS;
  static constexpr bool _space_before_symbol_ = detail::space_before_symbol_property<Prop, Props...>;
};

// A unit without properties derives from its base directly: a `with_point_origin` layer would cost
// every unit a class template instantiation and a constraint check.
template<symbol_text Symbol, detail::QuantityKindSpec auto QS>
  requires(!Symbol.empty()) && (detail::BaseDimension<MP_UNITS_NONCONST_TYPE(detail::dimension_of<decltype(QS)>)> ||
                                detail::remove_kind(QS) == dimensionless)
struct named_unit<Symbol, QS> : detail::unit_interface {
  using _base_type_ = named_unit;                       // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique base unit identifier
  static constexpr decltype(QS) _quantity_spec_ = QS;
  static constexpr bool _space_before_symbol_ = true;
};

/**
 * Specialization for a unit with special name
 *
 * Allows assigning a special name to another scaled or derived unit (e.g. `hour`, `joule`).
 *
 * @tparam Symbol a short text representation of the unit
 * @tparam Unit a unit for which we provide a special name
 * @tparam Props optionally, in any order, a point origin and @ref no_space_before_unit_symbol
 */
template<symbol_text Symbol, Unit auto U, detail::NamedUnitProperty auto Prop, detail::NamedUnitProperty auto... Props>
  requires(!Symbol.empty()) && detail::defined_unit_mag_is_positive<U>
struct named_unit<Symbol, U, Prop, Props...> :
    detail::with_point_origin<typename decltype(U)::_base_type_, Prop, Props...> {
  using _base_type_ = named_unit;                       // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique unit identifier
  static constexpr bool _space_before_symbol_ = detail::space_before_symbol_property<Prop, Props...>;
};

template<symbol_text Symbol, Unit auto U>
  requires(!Symbol.empty()) && detail::defined_unit_mag_is_positive<U>
struct named_unit<Symbol, U> : decltype(U)::_base_type_ {
  using _base_type_ = named_unit;                       // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique unit identifier
  static constexpr bool _space_before_symbol_ = true;
};

/**
 * Specialization for a unit with special name valid only for a specific quantity
 *
 * The same as the above but additionally limits the usage of this unit to provided quantities.
 *
 * @tparam Symbol a short text representation of the unit
 * @tparam Unit a unit for which we provide a special name
 * @tparam QuantitySpec a specification of a quantity to be measured with this unit
 * @tparam Props optionally, in any order, a point origin and @ref no_space_before_unit_symbol
 */
template<symbol_text Symbol, Unit auto U, detail::QuantityKindSpec auto QS, detail::NamedUnitProperty auto Prop,
         detail::NamedUnitProperty auto... Props>
  requires(!Symbol.empty()) &&
          (detail::dimension_of<decltype(QS)> ==
           detail::dimension_of<MP_UNITS_NONCONST_TYPE(detail::get_associated_quantity(U))>) &&
          detail::defined_unit_mag_is_positive<U>
struct named_unit<Symbol, U, QS, Prop, Props...> :
    detail::with_point_origin<typename decltype(U)::_base_type_, Prop, Props...> {
  using _base_type_ = named_unit;                       // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique unit identifier
  static constexpr decltype(QS) _quantity_spec_ = QS;
  static constexpr bool _space_before_symbol_ = detail::space_before_symbol_property<Prop, Props...>;
};

template<symbol_text Symbol, Unit auto U, detail::QuantityKindSpec auto QS>
  requires(!Symbol.empty()) &&
          (detail::dimension_of<decltype(QS)> ==
           detail::dimension_of<MP_UNITS_NONCONST_TYPE(detail::get_associated_quantity(U))>) &&
          detail::defined_unit_mag_is_positive<U>
struct named_unit<Symbol, U, QS> : decltype(U)::_base_type_ {
  using _base_type_ = named_unit;                       // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique unit identifier
  static constexpr decltype(QS) _quantity_spec_ = QS;
  static constexpr bool _space_before_symbol_ = true;
};

/**
 * Relative standard uncertainty of a measured constant
 *
 * Wraps the relative standard uncertainty (GUM/CODATA `u_r`) of a measured constant as an exact
 * symbolic magnitude so that no representation type is imposed at the definition point. It is
 * metadata only - it never participates in unit equality, conversion factors, or symbolic
 * simplification.
 *
 * A measured constant declares exactly one of `relative_uncertainty` and
 * `uncertainty` - whichever form its source publishes. The published pair is mutually
 * rounded, so carrying both would embed a contradiction. This form is invariant under a change
 * of unit, so it is the right choice for a constant whose defining unit has no published
 * absolute uncertainty.
 *
 * For example:
 *
 * @code{.cpp}
 * inline constexpr struct newtonian_constant_of_gravitation final :
 *     named_constant<"G", mag_ratio<667'430, 100'000> * mag_power<10, -11> * m3 / kg / s2,
 *                    relative_uncertainty{mag_ratio<22, 10> * mag_power<10, -5>}> {}
 * newtonian_constant_of_gravitation;
 * @endcode
 *
 * @tparam M an exact magnitude representing the relative standard uncertainty
 */
MP_UNITS_EXPORT template<UnitMagnitude M>
  requires detail::SymbolicArg<M>
struct relative_uncertainty {
  M magnitude;
};

#if !MP_UNITS_HAS_AGGREGATE_CTAD

template<UnitMagnitude M>
relative_uncertainty(M) -> relative_uncertainty<M>;

#endif

/**
 * Absolute standard uncertainty of a measured constant
 *
 * Wraps the standard uncertainty (GUM/CODATA `u`) of a measured constant as an exact symbolic
 * expression of the same shape as the constant's value: a magnitude times a unit of the same
 * dimension. Spelling the unit out makes the expression self-contained - the relative form
 * derives as an exact ratio of two canonical magnitudes, with the units cancelling exactly.
 * Like `relative_uncertainty`, it is metadata only.
 *
 * A measured constant declares exactly one of the two wrappers - whichever form its source
 * publishes. Metrology tables (e.g., CODATA) tabulate the absolute uncertainty next to the
 * value, both rounded consistently, so a definition transcribing a table row should use this
 * form; deriving it from a published `u_r` instead can be off by several percent in the last
 * digit.
 *
 * For example:
 *
 * @code{.cpp}
 * inline constexpr struct newtonian_constant_of_gravitation final :
 *     named_constant<"G", mag_ratio<667'430, 100'000> * mag_power<10, -11> * m3 / kg / s2,
 *                    uncertainty{mag_ratio<15, 10> * mag_power<10, -15> * m3 / kg / s2}> {}
 * newtonian_constant_of_gravitation;
 * @endcode
 *
 * @tparam U a unit expression representing the standard uncertainty in the constant's dimension
 */
MP_UNITS_EXPORT template<Unit U>
  requires detail::SymbolicArg<U>
struct uncertainty {
  U unit;
};

#if !MP_UNITS_HAS_AGGREGATE_CTAD

template<Unit U>
uncertainty(U) -> uncertainty<U>;

#endif

/**
 * Named constant definition
 *
 * It is very similar to `named_unit` but:
 * - allows negative exponents in the unit definition (TODO )
 * - does not allow the constant to be associated with a `quantity_spec`
 * - does not allow the constant to be prefixed
 *
 * @tparam Symbol a short text representation of the constant
 * @tparam Unit a unit that we use to define a constant
 */
template<symbol_text Symbol, Unit auto U>
  requires(!Symbol.empty())
struct named_constant<Symbol, U> : decltype(U)::_base_type_ {
  using _base_type_ = named_constant;                   // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique constant identifier
  static constexpr bool _space_before_symbol_ = true;   // its own symbol, so not inherited from `U`
};

/**
 * Specialization for a measured constant declaring its relative standard uncertainty
 *
 * The same as the above but additionally stores the relative standard uncertainty of a constant
 * that is measured rather than exact by definition. The value transcribes the entry published in
 * the source metrology table (e.g., CODATA).
 *
 * @tparam Symbol a short text representation of the constant
 * @tparam Unit a unit that we use to define a constant
 * @tparam RSU the relative standard uncertainty of the measured value
 */
// The magnitude is deduced from the wrapper's type instead of being read from the `RSU` value
// (`decltype(RSU)` + member access in a constraint misfires on gcc-12), which also spares a
// detection trait for the wrapper.
template<symbol_text Symbol, Unit auto U, typename M, relative_uncertainty<M> RSU>
  requires(!Symbol.empty()) && detail::magnitude_is_positive<M{}>
struct named_constant<Symbol, U, RSU> : decltype(U)::_base_type_ {
  using _base_type_ = named_constant;                   // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique constant identifier
  static constexpr bool _space_before_symbol_ = true;   // its own symbol, so not inherited from `U`
  static constexpr auto _relative_standard_uncertainty_ = M{};
};

namespace detail {

// The unit expression with every magnitude dropped. Magnitudes never change the reference unit,
// so two units that are the same type here are always convertible.
template<typename U>
struct unscaled_unit_impl {
  using type = U;
};

template<auto M, typename U>
struct unscaled_unit_impl<scaled_unit<M, U>> : unscaled_unit_impl<U> {};

template<typename... Us>
struct unscaled_unit_impl<derived_unit<Us...>> {
  using type = derived_unit<typename unscaled_unit_impl<Us>::type...>;
};

template<typename... Us>
struct unscaled_unit_impl<per<Us...>> {
  using type = per<typename unscaled_unit_impl<Us>::type...>;
};

template<typename F, int Num, int... Den>
struct unscaled_unit_impl<power<F, Num, Den...>> {
  using type = power<typename unscaled_unit_impl<F>::type, Num, Den...>;
};

// A measured constant checks this before `ConvertibleUnits`. Every constant in the CODATA headers
// writes its value and its uncertainty in the same unit, and recognizing that without computing two
// canonical units cuts the instantiations of `codata2022.h` by 16%.
template<typename U1, typename U2>
constexpr bool same_unscaled_unit =
  std::is_same_v<typename unscaled_unit_impl<U1>::type, typename unscaled_unit_impl<U2>::type>;

}  // namespace detail

/**
 * Specialization for a measured constant declaring its absolute standard uncertainty
 *
 * The same as the above but stores the standard uncertainty in the form the source metrology
 * table publishes it: an absolute value in a unit of the constant's own dimension. The relative
 * form derives on demand as an exact ratio of canonical magnitudes.
 *
 * @tparam Symbol a short text representation of the constant
 * @tparam Unit a unit that we use to define a constant
 * @tparam SU the standard uncertainty of the measured value
 */
template<symbol_text Symbol, Unit auto U, typename SUU, uncertainty<SUU> SU>
  requires(!Symbol.empty()) && detail::defined_unit_mag_is_positive<SUU{}> &&
          (detail::same_unscaled_unit<SUU, MP_UNITS_NONCONST_TYPE(U)> || detail::ConvertibleUnits<SUU{}, U>)
struct named_constant<Symbol, U, SU> : decltype(U)::_base_type_ {
  using _base_type_ = named_constant;                   // exposition only
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique constant identifier
  static constexpr bool _space_before_symbol_ = true;   // its own symbol, so not inherited from `U`
  static constexpr auto _standard_uncertainty_ = SUU{};
};

/**
 * A prefixed unit
 *
 * Defines a new unit that is a scaled version of another unit with the scaling
 * factor specified by a predefined prefix.
 *
 * For example:
 *
 * @code{.cpp}
 * // snippet-template: si_excerpt
 * template<PrefixableUnit U>
 *   requires(!std::is_const_v<U>)
 * struct kilo_ : prefixed_unit<"k", mag_power<10, 3>, U{}> {};
 *
 * template<PrefixableUnit auto U>
 * constexpr kilo_<decltype(U)> kilo;
 *
 * inline constexpr auto kilogram = kilo<gram>;
 * @endcode
 *
 * The `requires` clause rejects a `const` unit type, because `kilo_<const gram>` would be a
 * different type from `kilo_<gram>`.
 *
 * @tparam Symbol a prefix text to prepend to a unit symbol
 * @tparam M scaling factor of the prefix
 * @tparam U a named unit to be prefixed
 */
MP_UNITS_EXPORT template<symbol_text Symbol, UnitMagnitude auto M, PrefixableUnit auto U>
  requires(!Symbol.empty() && M != mag<1>)  // `scaled_unit` rejected a unit-magnitude prefix; keep doing so
// `PrefixableUnit` guarantees a named unit, so `M * U` always reduces to `scaled_unit<M, U>`. A prefixed unit is
// that scaled unit with a symbol of its own, and it carries the two members of `scaled_unit_impl` itself instead
// of deriving from it: `si/unit_symbols.h` defines one prefixed unit per prefix and unit, about 670 per translation
// unit, and the base would be one more class instantiation for each of them. The conversion engine and the text
// output dispatch on `prefixed_unit` next to `scaled_unit_impl`.
struct prefixed_unit : detail::unit_interface, detail::propagate_point_origin<MP_UNITS_NTTP_HACK(decltype(U))> {
  using _base_type_ = prefixed_unit;  // exposition only
  static constexpr decltype(M) _mag_ = M;
  static constexpr MP_UNITS_NTTP_HACK(decltype(U)) _reference_unit_{};
  // The type is spelled out because the initializer of an `auto` static member is evaluated with every instantiation of
  // the class, and most programs never print the symbols of the prefixed units they include.
  static constexpr decltype(Symbol + U._symbol_) _symbol_ = Symbol + U._symbol_;
};

namespace detail {

template<auto... Args>
constexpr bool is_specialization_of_prefixed_unit<prefixed_unit<Args...>> = true;

template<Unit U1, UnitConvertibleTo<U1{}> U2>
[[nodiscard]] consteval Unit auto get_common_scaled_unit(U1, U2)
{
  constexpr auto canonical_lhs = mp_units::detail::get_canonical_unit(U1{});
  constexpr auto canonical_rhs = mp_units::detail::get_canonical_unit(U2{});
  constexpr auto common_mag = common_magnitude(canonical_lhs.mag, canonical_rhs.mag);
  if constexpr (common_mag == mag<1>)
    return canonical_lhs.reference_unit;
  else
    return scaled_unit<common_mag, MP_UNITS_NONCONST_TYPE(canonical_lhs.reference_unit)>{};
}

[[nodiscard]] consteval Unit auto get_common_scaled_unit(Unit auto u1, Unit auto u2, Unit auto u3, Unit auto... rest)
  requires requires { get_common_scaled_unit(get_common_scaled_unit(u1, u2), u3, rest...); }
{
  return get_common_scaled_unit(get_common_scaled_unit(u1, u2), u3, rest...);
}

template<Unit U1, Unit U2, Unit... Rest>
constexpr auto common_unit_scaled_result = get_common_scaled_unit(U1{}, U2{}, Rest{}...);

}  // namespace detail

/**
 * Measurement unit for an accumulation of two quantities of different units
 *
 * While adding two quantities of different units we can often identify which of those unit should be used
 * to prevent data truncation. For example, adding `1 * m + 1 * mm` will end up in a quantity expressed in
 * millimeters. However, for some cases this is not possible. Choosing any of the units from the arguments
 * of the addition would result in a data truncation. For example, a common unit for `1 * km + 1 * mi` is
 * `[8/125] m`. Instead of returning such a complex unit type the library will return a `common_unit<mi, km>`.
 * This type is convertible to both `mi` and `km` without risking data truncation, but is not equal to any
 * of them.
 *
 * @note User should not instantiate this type! It is not exported from the C++ module. The library will
 *       instantiate this type automatically based on the unit arithmetic equation provided by the user.
 */
template<Unit U1, Unit U2, Unit... Rest>
  requires detail::SymbolicArg<U1> && detail::SymbolicArg<U2> && (... && detail::SymbolicArg<Rest>)
struct common_unit final : decltype(detail::common_unit_scaled_result<U1, U2, Rest...>)::_base_type_ {
  using _base_type_ = common_unit;  // exposition only
  static constexpr auto _common_unit_ = detail::common_unit_scaled_result<U1, U2, Rest...>;
  static constexpr bool _space_before_symbol_ = true;  // printed as a list, not as the inherited symbol
};

namespace detail {

template<typename... Expr>
struct derived_unit_impl : detail::unit_interface, detail::expr_fractions<one, Expr...> {
  using _base_type_ = derived_unit_impl;  // exposition only
};

}  // namespace detail

/**
 * Measurement unit for a derived quantity
 *
 * Derived units are defined as products of powers of the base units.
 *
 * Instead of using a raw list of exponents this library decided to use expression template syntax to make types
 * more digestable for the user. The positive exponents are ordered first and all negative exponents are put as a list
 * into the `per<...>` class template. If a power of exponent is different than `1` the unit type is enclosed in
 * `power<Dim, Num, Den>` class template. Otherwise, it is just put directly in the list without any wrapper. There
 * is also one special case. In case all of the exponents are negative then the `one` being a coherent unit of
 * a dimensionless quantity is put in the front to increase the readability.
 *
 * For example:
 *
 * @code{.cpp}
 * // snippet-template: si_excerpt
 * static_assert(inverse(second) == derived_unit<struct one, per<struct second>>{});
 * static_assert(one / inverse(second) == second);
 * static_assert(one * second == second);
 * static_assert(metre * metre == derived_unit<power<struct metre, 2>>{});
 * static_assert(metre * second == derived_unit<struct metre, struct second>{});
 * static_assert(metre / second == derived_unit<struct metre, per<struct second>>{});
 * static_assert(metre / square(second) == derived_unit<struct metre, per<power<struct second, 2>>>{});
 * static_assert(watt / joule == derived_unit<struct watt, per<struct joule>>{});
 * @endcode
 *
 * Every unit in the library has its internal canonical representation being the list of exponents of named base units
 * (with the exception of `kilogram` which is represented as `gram` here) and a scaling ratio represented with a
 * magnitude.
 *
 * Two units are deemed convertible if their canonical version has units of the same type.
 * Two units are equivalent when they are convertible and their canonical versions have the same scaling ratios.
 *
 * The above means that:
 * - `1/s` and `Hz` are both convertible and equal
 * - `m` and `km` are convertible but not equal
 * - `m` and `m²` ane not convertible and not equal
 *
 * @note This also means that units like `hertz` and `becquerel` are also considered convertible and equal.
 *
 * @tparam Us a parameter pack consisting tokens allowed in the unit specification
 *            (units, `power<U, Num, Den>`, `per<...>`)
 *
 * @note User should not instantiate this type! It is not exported from the C++ module. The library will
 *       instantiate this type automatically based on the unit arithmetic equation provided by the user.
 */
template<detail::SymbolicTerm... Expr>
struct derived_unit final : detail::derived_unit_impl<Expr...> {};

/**
 * The unit of a quantity of dimension one
 *
 * A ratio of two quantities of the same dimension converts to it:
 *
 * @code{.cpp}
 * quantity zoom = (2. * km / (500. * m)).in(one);  // 4
 * @endcode
 *
 * @see @ref percent for hundredths
 * @see @ref per_mille for thousandths
 * @see @ref parts_per_million for millionths
 * @see [Dimensionless Quantities](docs:users_guide/framework_basics/dimensionless_quantities) in the
 * User's Guide
 */
// clang-format off
MP_UNITS_EXPORT inline constexpr struct one final : detail::derived_unit_impl<> {} one;
// clang-format on

#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS

namespace detail {

template<symbol_text Symbol, auto M, auto U>
void prefixed_unit_base(const prefixed_unit<Symbol, M, U>&);

template<typename... Us>
consteval std::string common_unit_pretty_name(common_unit<Us...>)
{
  std::string text;
  ((text += (text.empty() ? "" : ", ") + unit_pretty_name<Us>()), ...);
  return "common_unit<" + text + ">";
}

}  // namespace detail

// The pretty name of a unit, as a user writes it in code: `si::metre`,
// `si::kilo<si::metre>` (the variable template rather than the class template `kilo_` it names), or
// `si::metre / pow<2>(si::second)`. The symbol alone would not say which system a unit comes from,
// and a diagnostic doesn't show which symbols the code brought into scope. Empty for a class that
// only helps to define units, such as `named_unit<"m", kind_of<isq::length>>`, which keeps the name
// it is declared with.
template<typename T>
consteval std::string detail::unit_pretty_name()
{
  if constexpr (!Unit<T>)
    return {};
  else {
    constexpr std::meta::info type = ^^T;
    constexpr bool is_template = std::meta::has_template_arguments(type);
    if constexpr (is_template && std::meta::template_of(type) == ^^derived_unit)
      return fraction_pretty_name(typename T::_num_{}, typename T::_den_{},
                                  []<typename U>() { return unit_pretty_name<U>(); });
    else if constexpr (is_template && std::meta::template_of(type) == ^^scaled_unit) {
      std::string text = "(";
      (void)magnitude_symbol<char>(std::back_inserter(text), T::_mag_, unit_symbol_formatting{});
      return text + " " + unit_pretty_name<MP_UNITS_NONCONST_TYPE(T::_reference_unit_)>() + ")";
    } else if constexpr (is_template && std::meta::template_of(type) == ^^common_unit)
      return common_unit_pretty_name(T{});
    else if constexpr (is_template && requires { prefixed_unit_base(T{}); }) {
      // A prefix class template `kilo_` is named in code through the variable template `kilo`;
      // without one, the class template is spelled instead.
      const specialization_name code = specialization_code_name(type);
      if (code.complete) return code.name;
      constexpr std::meta::info tmpl = std::meta::template_of(type);
      const std::string prefix =
        code.name.empty() ? strip_library_namespace(scope_prefix(tmpl)) + std::string(std::meta::identifier_of(tmpl))
                          : code.name;
      return prefix + "<" + unit_pretty_name<MP_UNITS_NONCONST_TYPE(T::_reference_unit_)>() + ">";
    } else
      return type_pretty_name<T>();
  }
}

#endif

}  // namespace mp_units
