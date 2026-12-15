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
#include <mp-units/bits/config.h>
#include <mp-units/bits/diagnostic_annotations.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/ratio.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework/quantity_concepts.h>
#include <mp-units/framework/quantity_point_concepts.h>
#include <mp-units/framework/quantity_spec.h>
#include <mp-units/framework/reference_concepts.h>
#include <mp-units/framework/reference_operators.h>
#include <mp-units/framework/representation_concepts.h>
#include <mp-units/framework/unit.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#endif
#endif

namespace mp_units {

namespace detail {

template<QuantitySpec auto Q, Unit auto U>
using reference_t = reference<MP_UNITS_NTTP_HACK(decltype(Q)), MP_UNITS_NTTP_HACK(decltype(U))>;

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

/**
 * Quantity reference type
 *
 * Quantity reference describes all the properties of a quantity besides its
 * representation type.
 *
 * In most cases this class template is not explicitly instantiated by the user.
 * It is implicitly instantiated by the library's framework while binding a quantity
 * specification with a compatible unit.
 *
 * @code{.cpp}
 * constexpr Reference auto kmph = isq::speed[km / h];
 * QuantityOf<isq::speed> auto speed = 90 * kmph;
 * @endcode
 *
 * The following syntaxes are not allowed:
 * `2 / kmph`, `kmph * 3`, `kmph / 4`, `70 * isq::length[km] / isq::time[h]`.
 */
template<QuantitySpec Q, Unit U>
  requires detail::SymbolicArg<Q> && detail::SymbolicArg<U>
struct MP_UNITS_DISPLAY_AS(detail::reference_pretty_name) reference : detail::reference_operators {
  /**
   * Returns the quantity specification of a reference
   *
   * @code{.cpp}
   * constexpr Reference auto kmph = isq::speed[km / h];
   * constexpr bool of_reference = get_quantity_spec(kmph) == isq::speed;                     // true
   * constexpr bool of_unit = get_quantity_spec(km / h) == kind_of<isq::length / isq::time>;  // true
   * @endcode
   *
   * Code parameterized by a reference uses it to accept only the quantity that the reference
   * names:
   *
   * @code{.cpp}
   * // a total that many threads add to; `std::atomic` provides `fetch_add` only for arithmetic types,
   * // so the number is stored in the unit of the reference, and quantities go in and out
   * template<Reference auto R>
   * class shared_total {
   *   std::atomic<double> total_{};
   * public:
   *   void add(QuantityOf<get_quantity_spec(R)> auto amount)
   *   {
   *     total_.fetch_add(amount.numerical_value_in(get_unit(R)), std::memory_order_relaxed);
   *   }
   *   quantity<R> get() const { return total_.load(std::memory_order_relaxed) * R; }
   * };
   *
   * shared_total<isq::energy[J]> consumed;
   * // consumed.add(isq::torque(5. * N * m));  // ❌ a torque isn't an energy
   * @endcode
   *
   * @see @ref get_unit for the unit of a reference
   */
  [[nodiscard]] friend consteval QuantitySpec auto get_quantity_spec(reference) { return Q{}; }

  /**
   * Returns the quantity specification of a reference, for a quantity specification marked `final`
   */
  [[deprecated("2.6.0: `Q` definition should not be marked `final`")]] [[nodiscard]] friend consteval QuantitySpec auto
  get_quantity_spec(reference)
    requires std::is_final_v<Q>
  {
    return Q{};
  }

  /**
   * Returns the unit of a reference
   *
   * @code{.cpp}
   * constexpr Reference auto kmph = isq::speed[km / h];
   * constexpr bool is_kmph = get_unit(kmph) == km / h;  // true
   * @endcode
   *
   * Generic code needs it to pass a reference where the library expects a unit:
   *
   * @code{.cpp}
   * // the unit shown in the header of a CSV column, taken from the reference the column stores
   * template<Reference auto R>
   * constexpr std::string_view column_unit = unit_symbol(get_unit(R));
   *
   * constexpr std::string_view altitude_unit = column_unit<isq::height[km]>;  // "km"
   * @endcode
   *
   * @see @ref get_quantity_spec for the quantity specification of a reference
   */
  [[nodiscard]] friend consteval Unit auto get_unit(reference) { return U{}; }

  template<typename Q2, typename U2>
  [[nodiscard]] friend consteval bool operator==(reference, reference<Q2, U2>)
  {
    return Q{} == Q2{} && U{} == U2{};
  }

  template<Unit U2>
  [[nodiscard]] friend consteval bool operator==(reference, U2 u2)
  {
    return Q{} == get_quantity_spec(u2) && U{} == u2;
  }

  template<typename Q2, typename U2>
  [[nodiscard]] friend consteval detail::reference_t<Q{} * Q2{}, U{} * U2{}> operator*(reference, reference<Q2, U2>)
  {
    return {};
  }

  template<Unit U2>
  [[nodiscard]] friend consteval detail::reference_t<Q{} * get_quantity_spec(U2{}), U{} * U2{}> operator*(reference, U2)
  {
    return {};
  }

  template<Unit U1>
  [[nodiscard]] friend consteval detail::reference_t<get_quantity_spec(U1{}) * Q{}, U1{} * U{}> operator*(U1, reference)
  {
    return {};
  }

  template<typename Q2, typename U2>
  [[nodiscard]] friend consteval detail::reference_t<Q{} / Q2{}, U{} / U2{}> operator/(reference, reference<Q2, U2>)
  {
    return {};
  }

  template<Unit U2>
  [[nodiscard]] friend consteval detail::reference_t<Q{} / get_quantity_spec(U2{}), U{} / U2{}> operator/(reference, U2)
  {
    return {};
  }

  template<Unit U1>
  [[nodiscard]] friend consteval detail::reference_t<get_quantity_spec(U1{}) / Q{}, U1{} / U{}> operator/(U1, reference)
  {
    return {};
  }

  // `inverse`, `sqrt` and `cbrt` are templates so that each return type is computed only when that function is called.
  // The return type of a non-template friend is computed when its class is instantiated, which computes the three
  // results for every `reference<Q, U>` a program uses: nearly 30 % of the instantiations of code that uses typed
  // references.
  /**
   * Computes the inverse of a reference
   *
   * The quantity specification and the unit are both inverted.
   *
   * @code{.cpp}
   * quantity frequency = 50. * inverse(isq::period_duration[s]);  // 50 1/s of inverse(isq::period_duration)
   * @endcode
   *
   * @return The inverse of the reference
   *
   * @see @ref pow for any rational power
   */
  template<std::same_as<reference> R>
  [[nodiscard]] friend consteval detail::reference_t<inverse(get_quantity_spec(R{})), inverse(get_unit(R{}))> inverse(R)
  {
    return {};
  }

  /**
   * Raises a reference to the `Num/Den` power
   *
   * The quantity specification and the unit are both raised.
   *
   * @code{.cpp}
   * quantity floor_area = 20. * pow<2>(isq::length[m]);  // 20 m² of pow<2>(isq::length)
   * @endcode
   *
   * @return The reference raised to the `Num/Den` power
   *
   * @tparam Num the numerator of the exponent
   * @tparam Den the denominator of the exponent, which can't be zero
   *
   * @see @ref sqrt for the square root
   * @see @ref cbrt for the cube root
   * @see @ref inverse for the power of -1
   */
  template<std::intmax_t Num, std::intmax_t Den = 1>
    requires(Den != 0)
  [[nodiscard]] friend consteval detail::reference_t<pow<Num, Den>(Q{}), pow<Num, Den>(U{})> pow(reference)
  {
    return {};
  }

  /**
   * Computes the square root of a reference
   *
   * The root is taken of the quantity specification and of the unit. The noise of an amplifier
   * is given per square root of bandwidth, in `V/√Hz`:
   *
   * @code{.cpp}
   * quantity noise_density = 4e-9 * (isq::voltage[V] / sqrt(isq::frequency[Hz]));  // 4e-09 V/Hz^(1/2)
   * quantity bandwidth = isq::frequency(10'000. * Hz);
   * quantity noise = noise_density * sqrt(bandwidth);                              // 4e-07 V
   * @endcode
   *
   * @return The square root of the reference
   *
   * @see @ref cbrt for the cube root
   * @see @ref pow for any rational power
   */
  template<std::same_as<reference> R>
  [[nodiscard]] friend consteval detail::reference_t<sqrt(get_quantity_spec(R{})), sqrt(get_unit(R{}))> sqrt(R)
  {
    return {};
  }

  /**
   * Computes the cube root of a reference
   *
   * The root is taken of the quantity specification and of the unit. It is the reference of the
   * quantity that @ref cbrt of a quantity returns, so it names that type:
   *
   * @code{.cpp}
   * // the edge of a cubic tank with the given capacity
   * quantity<cbrt(isq::volume[m3])> tank_edge(quantity<isq::volume[m3]> capacity) { return cbrt(capacity); }
   * @endcode
   *
   * @return The cube root of the reference
   *
   * @see @ref sqrt for the square root
   * @see @ref pow for any rational power
   */
  template<std::same_as<reference> R>
  [[nodiscard]] friend consteval detail::reference_t<cbrt(get_quantity_spec(R{})), cbrt(get_unit(R{}))> cbrt(R)
  {
    return {};
  }
};

MP_UNITS_EXPORT_END

namespace detail {

// NOLINTBEGIN(readability-redundant-declaration): not redundant for every include order
[[nodiscard]] consteval Unit auto find_common_unit(Unit auto u);

template<Unit U1, UnitConvertibleTo<U1{}> U2>
[[nodiscard]] consteval Unit auto find_common_unit(U1 u1, U2 u2);
// NOLINTEND(readability-redundant-declaration)

// The common reference of a set of references. When every argument is a unit, it is the common
// unit alone if the common quantity specification is that unit's own, and otherwise keeps the
// common quantity specification, which can be narrower.
// Users reach it through `std::common_type_t` on two quantities. The name differs from the
// deprecated `mp_units::get_common_reference` for the reason given at `find_common_unit`.
template<Unit U1, Unit U2, Unit... Rest>
[[nodiscard]] consteval Reference auto find_common_reference(U1 u1, U2 u2, Rest... rest)
  requires requires {
    mp_units::detail::find_common_quantity_spec(get_quantity_spec(u1), get_quantity_spec(u2),
                                                get_quantity_spec(rest)...);
    mp_units::detail::find_common_unit(u1, u2, rest...);
  }
{
  constexpr auto common_spec = mp_units::detail::find_common_quantity_spec(
    get_quantity_spec(U1{}), get_quantity_spec(U2{}), get_quantity_spec(Rest{})...);
  constexpr auto unit = mp_units::detail::find_common_unit(U1{}, U2{}, Rest{}...);
  if constexpr (common_spec == get_quantity_spec(unit))
    return unit;
  else
    return reference_t<common_spec, unit>{};
}

template<Reference R1, Reference R2, Reference... Rest>
[[nodiscard]] consteval Reference auto find_common_reference(R1 r1, R2 r2, Rest... rest)
  requires(!(Unit<R1> && Unit<R2> && (... && Unit<Rest>))) && requires {
    mp_units::detail::find_common_quantity_spec(get_quantity_spec(r1), get_quantity_spec(r2),
                                                get_quantity_spec(rest)...);
    mp_units::detail::find_common_unit(get_unit(r1), get_unit(r2), get_unit(rest)...);
  }
{
  return reference_t<mp_units::detail::find_common_quantity_spec(get_quantity_spec(R1{}), get_quantity_spec(R2{}),
                                                                 get_quantity_spec(Rest{})...),
                     mp_units::detail::find_common_unit(get_unit(R1{}), get_unit(R2{}), get_unit(Rest{})...)>{};
}

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

/**
 * The common reference of the arguments. Use `std::common_type_t` on two quantities instead.
 */
[[deprecated("2.6.0: Use `std::common_type_t` on two quantities instead")]] [[nodiscard]] consteval Reference auto
get_common_reference(Reference auto r1, Reference auto r2, Reference auto... rest)
  requires requires { mp_units::detail::find_common_reference(r1, r2, rest...); }
{
  return mp_units::detail::find_common_reference(r1, r2, rest...);
}

MP_UNITS_EXPORT_END

namespace detail {

template<Unit auto To, Unit From>
[[nodiscard]] consteval MP_UNITS_NTTP_HACK(decltype(To)) clone_reference_with(From)
{
  return {};
}

template<Unit auto To, QuantitySpec QS, Unit U>
[[nodiscard]] consteval reference<QS, MP_UNITS_NTTP_HACK(decltype(To))> clone_reference_with(reference<QS, U>)
{
  return {};
}

// `R` with the quantity specification `QS`, which differs from R's own at most by a sign tag. It is
// built as the reference operators build theirs: a reference such as `Smpl / Hz` of
// `SampleCount / SamplingRate` is valid although `Smpl / Hz` is not a unit of that specification.
template<QuantitySpec QS, Reference R>
[[nodiscard]] consteval Reference auto with_quantity_spec(QS, R ref)
{
  if constexpr (std::is_same_v<QS, MP_UNITS_NONCONST_TYPE(get_quantity_spec(R{}))>)
    return ref;
  else if constexpr (requires { requires(get_quantity_spec(get_unit(R{})) == QS{}); })
    return get_unit(R{});
  else
    return reference<QS, MP_UNITS_NONCONST_TYPE(get_unit(R{}))>{};
}

// `R` marked with the sign `S`. A kind carries no sign, so a reference whose quantity specification
// is a kind, such as the `m` of `4. * m`, is returned unchanged.
template<sign_class S, Reference R>
[[nodiscard]] consteval Reference auto with_sign(R ref)
{
  if constexpr (QuantityKindSpec<MP_UNITS_NONCONST_TYPE(get_quantity_spec(R{}))>)
    return ref;
  else
    return with_quantity_spec(attach_sign<S>(get_quantity_spec(R{})), ref);
}

// The reference of a result that can't be negative, such as `abs(q)`
template<Reference auto R>
constexpr Reference auto non_negative_reference = with_sign<sign_class::non_negative>(R);

// A power of one value. An even numerator gives a square and an even denominator a
// principal root, so neither is negative.
// The constraint repeats the one of `pow` on a unit, so that a return type naming this variable
// template is a substitution failure: Clang before 21 substitutes it before checking the function's
// constraints (CWG2369).
template<std::intmax_t Num, std::intmax_t Den, Reference auto R>
  requires(Den != 0) && (ratio{Num, Den}.den % 2 != 0 || is_positive_canonical_unit_mag<get_unit(R)>)
constexpr Reference auto pow_reference =
  with_sign<value_pow_sign<Num, Den>(sign_of<MP_UNITS_NONCONST_TYPE(get_quantity_spec(R))>())>(pow<Num, Den>(R));

}  // namespace detail

#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS

// The pretty name of a reference, as a user writes it in code: `isq::speed[si::metre / si::second]`,
// `(isq::length / isq::duration)[si::metre / si::second]`, or `si::metre / si::second` for a
// reference that is a unit
template<typename T>
consteval std::string detail::reference_pretty_name()
{
  if constexpr (!Reference<T>)
    return {};
  else if constexpr (Unit<T>)
    return unit_pretty_name<T>();
  else {
    using Q = MP_UNITS_NONCONST_TYPE(get_quantity_spec(T{}));
    std::string spec = quantity_spec_pretty_name<Q>();
    if constexpr (is_specialization_of<Q, derived_quantity_spec>) spec = "(" + spec + ")";
    return spec + "[" + unit_pretty_name<MP_UNITS_NONCONST_TYPE(get_unit(T{}))>() + "]";
  }
}

#endif

}  // namespace mp_units
