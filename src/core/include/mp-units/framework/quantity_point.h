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
#include <mp-units/compat_macros.h>
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/quantity.h>
#include <mp-units/framework/quantity_point_concepts.h>
#include <mp-units/framework/rounding.h>
#include <mp-units/overflow_policies.h>
#if MP_UNITS_HOSTED
#include <mp-units/bits/ostream.h>
#endif

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <bit>
#include <compare>  // IWYU pragma: export
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#if MP_UNITS_HAS_EXPECTED
#include <expected>
#endif
#endif
#endif

namespace mp_units {

namespace detail {

template<detail::PointOrigin PO>
constexpr bool is_specialization_of_natural_point_origin = false;

// exported so that `utility::uncertain` can name it from its module
MP_UNITS_EXPORT template<detail::PointOrigin PO>
[[nodiscard]] consteval bool is_natural_point_origin(PO)
{
  return is_specialization_of_natural_point_origin<PO>;
}

template<detail::PointOrigin PO>
[[deprecated("2.6.0: Use `is_natural_point_origin` instead")]] [[nodiscard]] consteval bool is_zeroth_point_origin(
  PO po)
{
  return is_natural_point_origin(po);
}

template<typename FwdQ, detail::PointOrigin PO, Quantity Q = std::remove_cvref_t<FwdQ>>
  requires PointOriginFor<PO, Q::quantity_spec>
[[nodiscard]] constexpr QuantityPoint auto make_quantity_point(FwdQ&& q, PO po)
{
  if constexpr (detail::is_natural_point_origin(PO{}))
    return quantity_point{std::forward<FwdQ>(q)};
  else
    return quantity_point{std::forward<FwdQ>(q), po};
}

// Re-expresses a compile-time origin displacement in its "origin displacement unit": the coarsest
// sub-multiple of the coherent (reference) unit in which the displacement is still represented
// exactly. Feeding this into the common-unit machinery instead of the unit an origin happens to be
// stored in produces the most efficient common unit for point differences (e.g. the offset of the
// Celsius origin stored as `273150 mK` is re-expressed as `5463 (1/20 K)`, so that a temperature
// point difference is no longer forced down to millikelvins). The displacement is re-expressed only when
// that unit is an integer multiple greater than one of the unit it is stored in, so it is never finer than the
// stored unit: a `3 km` origin offset stays `3 km`, a `-27 cm` one stays in `cm` rather than `(1/100 m)`
// (a named unit reads better than the scaled unit of the same magnitude), and a `5 in` one stays in `in`
// rather than becoming `127 mm`, which would make a difference of two inch points finer than an inch. An
// irrational displacement has no such unit and is kept as stored.
// The displacement between two origins is a compile-time constant, so it is passed as an NTTP.
template<Quantity auto Q>
[[nodiscard]] consteval Quantity auto coarsen_origin_displacement()
{
  constexpr auto v = Q.numerical_value_in(Q.unit);
  // A zero displacement has no magnitude to derive a unit from, and a non-integral value, or one whose absolute
  // value leaves std::intmax_t, cannot seed a magnitude. Each is kept as stored.
  if constexpr (!std::integral<decltype(v)>)
    return Q;
  else if constexpr (v == 0 || !std::in_range<std::intmax_t>(v) ||
                     std::cmp_equal(v, std::numeric_limits<std::intmax_t>::min()))
    return Q;
  else {
    constexpr auto canonical = mp_units::detail::get_canonical_unit(Q.unit);
    constexpr auto value_in_coherent_unit = mag<detail::abs(static_cast<std::intmax_t>(v))> * canonical.mag;
    // The coarsest unit computed below is used only when it is an integer multiple greater than one of the unit
    // of `Q`: `(1/20 K)` is 50 `mK`, while `m` is no multiple of `km`, nor `mm` of `in`. For an irrational value
    // (an origin stored in a unit scaled by pi) the product below is irrational, so neither it nor its inverse is
    // an integer and the value is kept as stored.
    if constexpr (is_integral(canonical.mag * denominator(value_in_coherent_unit)) ||
                  !is_integral(pow<-1>(canonical.mag * denominator(value_in_coherent_unit))))
      return Q;
    else {
      constexpr Unit auto coarsest = pow<-1>(denominator(value_in_coherent_unit)) * canonical.reference_unit;
      return Q.in(coarsest, truncated);
    }
  }
}

// `true` if `Anc` is `PO` or an origin that `PO` is defined relative to, directly or through others
template<typename Anc, PointOrigin PO>
[[nodiscard]] consteval bool is_origin_or_ancestor_of(PO)
{
  if constexpr (std::is_same_v<PO, Anc>)
    return true;
  else if constexpr (is_derived_from_specialization_of_v<PO, relative_point_origin>)
    return is_origin_or_ancestor_of<Anc>(PO::_quantity_point_.point_origin);
  else
    return false;
}

// The nearest origin that `PO1` and `PO2` are, or are defined relative to, found by type. `void` when there
// is none, as for two natural origins that only compare equal.
template<PointOrigin PO1, PointOrigin PO2>
[[nodiscard]] consteval auto nearest_common_origin(PO1, PO2)
{
  if constexpr (is_origin_or_ancestor_of<PO2>(PO1{}))
    return std::type_identity<PO2>{};
  else if constexpr (is_derived_from_specialization_of_v<PO2, relative_point_origin>)
    return nearest_common_origin(PO1{}, PO2::_quantity_point_.point_origin);
  else
    return std::type_identity<void>{};
}

// The sum of the deltas that define `PO` relative to its ancestor `Anc`. Each is re-expressed in its origin
// displacement unit before it is added, so that the sum is not computed in the finest unit on the path, where
// a large integral offset could overflow.
template<typename Anc, PointOrigin PO>
[[nodiscard]] consteval Quantity auto offset_from_ancestor(PO)
{
  constexpr auto parent = PO::_quantity_point_.point_origin;
  constexpr auto own = coarsen_origin_displacement<PO::_quantity_point_.delta_from(parent)>();
  if constexpr (std::is_same_v<MP_UNITS_NONCONST_TYPE(parent), Anc>)
    return own;
  else
    return own + offset_from_ancestor<Anc>(parent);
}

// An origin offset is a compile-time constant, and the library's arithmetic computes it in the common unit
// of the deltas on the way, where an integral value can wrap even when the offset itself fits (`500'000'000 in
// + 1 cm` is `1'270'000'001 cm`, but `63'500'000'050` of the `(1/5000 m)` that `in` and `cm` share). When
// every delta holds an integer, the offset is computed exactly in std::intmax_t instead, and an
// operation whose offset doesn't fit the type of its result is ill-formed.

// The integral type other than `bool` that a representation type holds its values in: the type itself, or the
// one a wrapper such as `constrained<int>` wraps and converts to. `void` for any other type, such as a
// floating-point one or a vector of integers.
template<typename Rep>
[[nodiscard]] consteval auto exact_integer_type()
{
  if constexpr (std::integral<Rep> && !std::is_same_v<Rep, bool>)
    return std::type_identity<Rep>{};
  else if constexpr (requires { typename representation_underlying_type<Rep>::type; }) {
    using underlying = representation_underlying_type<Rep>::type;
    if constexpr (std::integral<underlying> && !std::is_same_v<underlying, bool> &&
                  requires(const Rep& value) { static_cast<underlying>(value); })
      return std::type_identity<underlying>{};
    else
      return std::type_identity<void>{};
  } else
    return std::type_identity<void>{};
}

template<typename Rep>
using exact_integer_t = decltype(detail::exact_integer_type<std::remove_cv_t<Rep>>())::type;

// A value computed exactly, or none when it is no whole number of the unit asked for or leaves
// std::intmax_t. Not std::optional: MSVC rejects a call to a consteval function returning it from a
// variable template initializer (C2440).
struct exact_integer {
  std::intmax_t value = 0;
  bool exists = false;
};

[[nodiscard]] consteval exact_integer exact_add(exact_integer lhs, exact_integer rhs)
{
  if (!lhs.exists || !rhs.exists ||
      (rhs.value > 0 && lhs.value > std::numeric_limits<std::intmax_t>::max() - rhs.value) ||
      (rhs.value < 0 && lhs.value < std::numeric_limits<std::intmax_t>::min() - rhs.value))
    return {};
  return {lhs.value + rhs.value, true};
}

[[nodiscard]] consteval exact_integer exact_subtract(exact_integer lhs, exact_integer rhs)
{
  if (!lhs.exists || !rhs.exists ||
      (rhs.value < 0 && lhs.value > std::numeric_limits<std::intmax_t>::max() + rhs.value) ||
      (rhs.value > 0 && lhs.value < std::numeric_limits<std::intmax_t>::min() + rhs.value))
    return {};
  return {lhs.value - rhs.value, true};
}

// `value * factor` for a positive factor, or none when it leaves std::intmax_t
[[nodiscard]] consteval exact_integer exact_scale(std::intmax_t value, std::intmax_t factor)
{
  if (value > std::numeric_limits<std::intmax_t>::max() / factor ||
      value < std::numeric_limits<std::intmax_t>::min() / factor)
    return {};
  return {value * factor, true};
}

[[nodiscard]] consteval UnitMagnitude auto common_magnitude_of(UnitMagnitude auto first) { return first; }

[[nodiscard]] consteval UnitMagnitude auto common_magnitude_of(UnitMagnitude auto first, UnitMagnitude auto second,
                                                               UnitMagnitude auto... rest)
{
  return detail::common_magnitude_of(common_magnitude(first, second), rest...);
}

// The compile-time deltas on the way from an origin to its absolute origin
template<Quantity auto... Qs>
struct quantity_terms {};

// The value of the delta Q as an integer number of the unit of magnitude M
template<UnitMagnitude auto M, Quantity auto Q>
[[nodiscard]] consteval exact_integer exact_value_in()
{
  using integer = exact_integer_t<typename decltype(Q)::rep>;
  const integer value = static_cast<integer>(Q.numerical_value_in(Q.unit));
  constexpr UnitMagnitude auto factor = mp_units::detail::get_canonical_unit(Q.unit).mag / M;
  // a zero is zero in any unit, also in one in an irrational ratio to M (`0 deg` against `rad`)
  if (value == 0) return {0, true};
  if constexpr (!is_integral(factor))
    return {};
  else {
    // declared `auto` because a type that depends on no template parameter is instantiated where the template is
    // defined, which every translation unit that includes the framework pays for
    constexpr auto multiplier = try_get_value<std::uintmax_t>(factor);
    if (!multiplier || !std::in_range<std::intmax_t>(*multiplier) || !std::in_range<std::intmax_t>(value)) return {};
    return detail::exact_scale(static_cast<std::intmax_t>(value), static_cast<std::intmax_t>(*multiplier));
  }
}

// `true` if every delta holds an integer (see exact_integer_type)
template<typename Terms>
constexpr bool integral_terms = false;

template<Quantity auto... Qs>
constexpr bool integral_terms<quantity_terms<Qs...>> =
  (... && !std::is_void_v<exact_integer_t<typename decltype(Qs)::rep>>);

// The sum of the deltas Pos minus the sum of the deltas Neg as an integer number of the unit of magnitude M,
// or none when it is no whole number of that unit or a step leaves std::intmax_t
template<UnitMagnitude auto M, Quantity auto... Pos, Quantity auto... Neg>
[[nodiscard]] consteval exact_integer exact_sum_in(quantity_terms<Pos...>, quantity_terms<Neg...>)
{
  // every delta is a whole number of the magnitude they share with M, so the sum is formed there
  constexpr UnitMagnitude auto common = detail::common_magnitude_of(
    M, mp_units::detail::get_canonical_unit(Pos.unit).mag..., mp_units::detail::get_canonical_unit(Neg.unit).mag...);
  exact_integer sum{0, true};
  ((sum = detail::exact_add(sum, detail::exact_value_in<common, Pos>())), ...);
  ((sum = detail::exact_subtract(sum, detail::exact_value_in<common, Neg>())), ...);
  constexpr auto divisor = try_get_value<std::uintmax_t>(M / common);
  if (!sum.exists || !divisor || !std::in_range<std::intmax_t>(*divisor) ||
      sum.value % static_cast<std::intmax_t>(*divisor) != 0)
    return {};
  return {sum.value / static_cast<std::intmax_t>(*divisor), true};
}

// `true` if the compile-time offset Off is a whole number of the unit of Q that the representation type of Q
// holds, or if either doesn't hold integers. An unsigned type that isn't promoted in arithmetic also
// holds a negative offset whose magnitude it holds: adding it modulo 2^N gives what subtracting the magnitude
// does, as `300 K` as `unsigned` minus `ice_point` shows.
template<Quantity Q, Quantity auto Off>
[[nodiscard]] consteval bool offset_fits_in()
{
  using integer = exact_integer_t<typename Q::rep>;
  if constexpr (std::is_same_v<Q, MP_UNITS_NONCONST_TYPE(Off)> || std::is_void_v<integer> ||
                std::is_void_v<exact_integer_t<typename MP_UNITS_NONCONST_TYPE(Off)::rep>>)
    return true;
  else {
    const exact_integer value = detail::exact_sum_in<mp_units::detail::get_canonical_unit(Q::unit).mag>(
      quantity_terms<Off>{}, quantity_terms<>{});
    if constexpr (std::is_unsigned_v<integer> && std::is_same_v<decltype(integer{} + integer{}), integer>)
      if (value.exists && value.value < 0 && value.value != std::numeric_limits<std::intmax_t>::min())
        return std::in_range<integer>(-value.value);
    return value.exists && std::in_range<integer>(value.value);
  }
}

template<Quantity auto Q, Quantity auto... Qs>
[[nodiscard]] consteval quantity_terms<Q, Qs...> prepend_term(quantity_terms<Qs...>)
{
  return {};
}

// The deltas from `PO` to its absolute origin
template<PointOrigin PO>
[[nodiscard]] consteval auto path_to_absolute(PO)
{
  if constexpr (is_derived_from_specialization_of_v<PO, absolute_point_origin>)
    return quantity_terms<>{};
  else {
    constexpr auto parent = PO::_quantity_point_.point_origin;
    return detail::prepend_term<PO::_quantity_point_.delta_from(parent)>(detail::path_to_absolute(parent));
  }
}

// `true` if the offset between two origins of the same absolute origin is computed exactly
template<PointOrigin PO1, PointOrigin PO2>
constexpr bool exact_origin_offset = integral_terms<decltype(detail::path_to_absolute(PO1{}))> &&
                                     integral_terms<decltype(detail::path_to_absolute(PO2{}))>;

// The offset of `PO1` from `PO2` as an integer number of the unit of magnitude M (see exact_sum_in)
template<UnitMagnitude auto M, PointOrigin PO1, PointOrigin PO2>
[[nodiscard]] consteval exact_integer exact_origin_offset_in()
{
  return detail::exact_sum_in<M>(detail::path_to_absolute(PO1{}), detail::path_to_absolute(PO2{}));
}

// `-q`. For an unsigned representation type that isn't promoted in arithmetic it is spelled as a subtraction
// from zero, which gives the same type and value, and which MSVC doesn't warn about (C4146).
template<Quantity Q>
[[nodiscard]] constexpr Quantity auto negated_quantity(const Q& q)
{
  if constexpr (std::is_unsigned_v<typename Q::rep> &&
                std::is_same_v<decltype(typename Q::rep{} - typename Q::rep{}), typename Q::rep>)
    return Q::zero() - q;
  else
    return -q;
}

// `true` if `PO` is defined directly relative to `Parent` with a delta that holds an integer. Their
// offset is then that delta, or its negation, and no sum is formed.
template<typename PO, typename Parent, bool = is_derived_from_specialization_of_v<PO, relative_point_origin>>
constexpr bool integral_child_origin_of = false;

template<typename PO, typename Parent>
constexpr bool integral_child_origin_of<PO, Parent, true> =
  std::is_same_v<MP_UNITS_NONCONST_TYPE(PO::_quantity_point_.point_origin), Parent> &&
  !std::is_void_v<exact_integer_t<typename MP_UNITS_NONCONST_TYPE(PO::_quantity_point_)::rep>>;

// The delta that `PO` stores from the origin it is defined relative to, in its origin displacement unit
template<PointOrigin PO>
constexpr Quantity auto stored_offset =
  detail::coarsen_origin_displacement<PO::_quantity_point_.delta_from(PO::_quantity_point_.point_origin)>();

// `true` if the stored offset of `PO`, negated when Negate is true, is within std::intmax_t and fits the
// representation type the library gives it
template<PointOrigin PO, bool Negate>
[[nodiscard]] consteval bool stored_offset_representable()
{
  constexpr auto value = stored_offset<PO>.numerical_value_in(stored_offset<PO>.unit);
  if constexpr (!std::in_range<std::intmax_t>(value))
    return false;
  else if constexpr (!Negate)
    return true;
  else if constexpr (std::cmp_equal(value, std::numeric_limits<std::intmax_t>::min()))
    return false;
  else
    return std::in_range<exact_integer_t<typename decltype(detail::negated_quantity(stored_offset<PO>))::rep>>(
      -static_cast<std::intmax_t>(value));
}

// The offset of `PO1` from `PO2` as the library's arithmetic computes it, before it is re-expressed in its
// origin displacement unit. Two relative origins are measured along their definitions, from the nearest origin
// they share, so that only the units the offsets on that path are stored in take part (`ice_point + 1 deg_F` is
// `1 deg_F` from `ice_point`, not a value in the `mK` that `ice_point` is stored in). An absolute operand is that
// origin, also when the deltas hold integers: the offset is then computed exactly (see origin_offset),
// and only the type of this one is used.
template<PointOrigin PO1, PointOrigin PO2>
[[nodiscard]] constexpr Quantity auto raw_origin_offset()
{
  using common = decltype(detail::nearest_common_origin(PO1{}, PO2{}))::type;
  if constexpr (!std::is_same_v<PO1, PO2> && !std::is_void_v<common> &&
                ((is_derived_from_specialization_of_v<PO1, relative_point_origin> &&
                  is_derived_from_specialization_of_v<PO2, relative_point_origin>) ||
                 exact_origin_offset<PO1, PO2>)) {
    if constexpr (std::is_same_v<PO1, common>)
      return detail::negated_quantity(detail::offset_from_ancestor<common>(PO2{}));
    else if constexpr (std::is_same_v<PO2, common>)
      return detail::offset_from_ancestor<common>(PO1{});
    else
      return detail::offset_from_ancestor<common>(PO1{}) - detail::offset_from_ancestor<common>(PO2{});
  } else if constexpr (is_derived_from_specialization_of_v<PO1, relative_point_origin> &&
                       is_derived_from_specialization_of_v<PO2, relative_point_origin>)
    return PO1::_quantity_point_ - PO2::_quantity_point_;
  else if constexpr (is_derived_from_specialization_of_v<PO1, absolute_point_origin>)
    return PO1{} - PO2::_quantity_point_;
  else if constexpr (is_derived_from_specialization_of_v<PO2, absolute_point_origin>)
    return PO1::_quantity_point_ - PO2{};
  else
    return PO1::_quantity_point_ - PO2::_quantity_point_;
}

// The exact offset of `PO1` from `PO2` as an integer number of the unit of Raw, the type of the raw offset
template<PointOrigin PO1, PointOrigin PO2, Quantity Raw>
constexpr exact_integer exact_raw_origin_offset =
  detail::exact_origin_offset_in<mp_units::detail::get_canonical_unit(Raw::unit).mag, PO1, PO2>();

// The exact offset re-expressed in its origin displacement unit, in std::intmax_t. Only valid when
// exact_raw_origin_offset has a value.
template<PointOrigin PO1, PointOrigin PO2, Quantity Raw>
[[nodiscard]] consteval Quantity auto wide_origin_offset()
{
  constexpr exact_integer value = exact_raw_origin_offset<PO1, PO2, Raw>;
  return detail::coarsen_origin_displacement<quantity<Raw::reference, std::intmax_t>{value.value, Raw::reference}>();
}

// `true` if `PO1 - PO2` is computed exactly and fits its representation type in its unit, or if it is not
// computed exactly
template<PointOrigin PO1, PointOrigin PO2>
[[nodiscard]] consteval bool origin_offset_representable()
{
  if constexpr (integral_child_origin_of<PO1, PO2>)
    return detail::stored_offset_representable<PO1, false>();
  else if constexpr (integral_child_origin_of<PO2, PO1>)
    return detail::stored_offset_representable<PO2, true>();
  else {
    using raw = decltype(detail::raw_origin_offset<PO1, PO2>());
    if constexpr (!exact_origin_offset<PO1, PO2> || std::is_void_v<exact_integer_t<typename raw::rep>>)
      return true;
    else if constexpr (!exact_raw_origin_offset<PO1, PO2, raw>.exists)
      return false;
    else {
      constexpr Quantity auto wide = detail::wide_origin_offset<PO1, PO2, raw>();
      return std::in_range<exact_integer_t<typename raw::rep>>(wide.numerical_value_in(wide.unit));
    }
  }
}

template<PointOrigin PO1, PointOrigin PO2>
consteval auto origin_offset_representable_message()
{
  return explain_text<"the offset of origin '{}' from '{}' overflows the '{}' representation type">(
    pretty_name(PO1{}), pretty_name(PO2{}),
    type_pretty_name<typename decltype(detail::raw_origin_offset<PO1, PO2>())::rep>());
}

template<typename PO1, typename PO2>
concept OriginOffsetRepresentable MP_UNITS_EXPLAIN(origin_offset_representable_message) =
  origin_offset_representable<PO1, PO2>();

// Not constexpr, so that reaching it in the computation of an origin offset is a compile-time error naming
// the reason
inline void origin_offset_does_not_fit() {}

// `PO1 - PO2` in its origin displacement unit, computed exactly where every delta on the way holds a standard
// integer. Only valid when origin_offset_representable.
template<PointOrigin PO1, PointOrigin PO2>
[[nodiscard]] consteval Quantity auto origin_offset()
{
  if constexpr (integral_child_origin_of<PO1, PO2>)
    return stored_offset<PO1>;
  else if constexpr (integral_child_origin_of<PO2, PO1>)
    return detail::negated_quantity(stored_offset<PO2>);
  else {
    using raw = decltype(detail::raw_origin_offset<PO1, PO2>());
    if constexpr (!exact_origin_offset<PO1, PO2> || std::is_void_v<exact_integer_t<typename raw::rep>>)
      return detail::coarsen_origin_displacement<detail::raw_origin_offset<PO1, PO2>()>();
    else {
      if (!detail::origin_offset_representable<PO1, PO2>()) detail::origin_offset_does_not_fit();
      constexpr Quantity auto wide = detail::wide_origin_offset<PO1, PO2, raw>();
      using integer = exact_integer_t<typename raw::rep>;
      return quantity<wide.reference, typename raw::rep>{
        static_cast<typename raw::rep>(static_cast<integer>(wide.numerical_value_in(wide.unit))), wide.reference};
    }
  }
}

// The exact sign of the sum of the deltas Pos minus the sum of the deltas Neg, or none where it can't be
// computed exactly
template<Quantity auto... Pos, Quantity auto... Neg>
[[nodiscard]] consteval exact_integer exact_difference_sign(quantity_terms<Pos...> pos, quantity_terms<Neg...> neg)
{
  if constexpr (sizeof...(Pos) + sizeof...(Neg) == 0)
    return {0, true};
  else {
    const exact_integer difference = detail::exact_sum_in<detail::common_magnitude_of(
      mp_units::detail::get_canonical_unit(Pos.unit).mag..., mp_units::detail::get_canonical_unit(Neg.unit).mag...)>(
      pos, neg);
    return {(difference.value > 0) - (difference.value < 0), difference.exists};
  }
}

template<PointOrigin PO1, PointOrigin PO2>
constexpr exact_integer exact_origin_sign =
  detail::exact_difference_sign(detail::path_to_absolute(PO1{}), detail::path_to_absolute(PO2{}));

// `true` if two origins of the same absolute origin are compared by their exact offset
template<PointOrigin PO1, PointOrigin PO2>
constexpr bool exact_origin_comparison = requires {
  requires exact_origin_offset<PO1, PO2>;
  requires same_absolute_point_origins(PO1{}, PO2{});
  requires exact_origin_sign<PO1, PO2>.exists;
};


struct point_origin_interface {
  /**
   * Returns the quantity specification of a point origin
   *
   * It is the quantity specification that the origin is defined with. Generic code that gets an
   * origin uses it to build points of that quantity, where a plain `metres * m` would give a point
   * of any length:
   *
   * @code{.cpp}
   * inline constexpr struct mean_sea_level final : absolute_point_origin<isq::altitude> {} mean_sea_level;
   *
   * // a CSV column stores raw numbers measured from the origin it is configured with
   * template<auto Origin, Unit auto U>
   * QuantityPoint auto parse_cell(double value)
   * {
   *   return Origin + get_quantity_spec(Origin)(value * U);
   * }
   *
   * QuantityPointOf<isq::altitude> auto summit = parse_cell<mean_sea_level, m>(8848.86);
   * @endcode
   *
   * @param po the point origin
   *
   * @tparam PO the type of the point origin
   */
  template<detail::PointOrigin PO>
  [[nodiscard]] friend consteval QuantitySpec auto get_quantity_spec(PO po)
  {
    return po._quantity_spec_;
  }

  template<detail::PointOrigin PO, typename FwdQ, Quantity Q = std::remove_cvref_t<FwdQ>>
    requires PointOriginFor<PO, Q::quantity_spec>
  [[nodiscard]] friend constexpr QuantityPoint auto operator+(PO po, FwdQ&& q)
  {
    return quantity_point{std::forward<FwdQ>(q), po};
  }

  template<typename FwdQ, detail::PointOrigin PO, Quantity Q = std::remove_cvref_t<FwdQ>>
    requires PointOriginFor<PO, Q::quantity_spec>
  [[nodiscard]] friend constexpr QuantityPoint auto operator+(FwdQ&& q, PO po)
  {
    return po + std::forward<FwdQ>(q);
  }

  template<detail::PointOrigin PO, Quantity Q>
    requires PointOriginFor<PO, Q::quantity_spec>
  [[nodiscard]] friend constexpr QuantityPoint auto operator-(PO po, const Q& q)
    requires requires { -q; }
  {
    return po + (-q);
  }

  template<detail::PointOrigin PO1, detail::SameAbsolutePointOriginAs<PO1{}> PO2>
    requires(PointOriginFor<PO2, get_quantity_spec(PO1{})> || PointOriginFor<PO1, get_quantity_spec(PO2{})>) &&
            (is_derived_from_specialization_of_v<PO1, relative_point_origin> ||
             is_derived_from_specialization_of_v<PO2, relative_point_origin>) &&
            detail::OriginOffsetRepresentable<PO1, PO2>
  [[nodiscard]] friend constexpr Quantity auto operator-(PO1, PO2)
  {
    return detail::origin_offset<PO1, PO2>();
  }

  template<detail::PointOrigin PO1, detail::PointOrigin PO2>
  [[nodiscard]] friend consteval bool operator==(PO1 po1, PO2 po2)
  {
    if constexpr (is_derived_from_specialization_of_v<PO1, absolute_point_origin> &&
                  is_derived_from_specialization_of_v<PO2, absolute_point_origin>)
      return std::is_same_v<PO1, PO2> ||
             (detail::is_natural_point_origin(po1) && detail::is_natural_point_origin(po2) &&
              mp_units::utility::interconvertible(get_quantity_spec(po1), get_quantity_spec(po2)));
    else if constexpr (std::is_same_v<PO1, PO2>)
      return true;
    else if constexpr (detail::integral_child_origin_of<PO1, PO2>)
      return PO1::_quantity_point_.delta_from(po2) == mp_units::zero;
    else if constexpr (detail::integral_child_origin_of<PO2, PO1>)
      return PO2::_quantity_point_.delta_from(po1) == mp_units::zero;
    else if constexpr (detail::exact_origin_comparison<PO1, PO2>)
      return detail::exact_origin_sign<PO1, PO2>.value == 0;
    // Otherwise by their stored deltas. Where those don't compare either, because an offset on the way doesn't
    // fit, the origins are unequal: a zero offset always fits.
    else if constexpr (is_derived_from_specialization_of_v<PO1, relative_point_origin> &&
                       is_derived_from_specialization_of_v<PO2, relative_point_origin>) {
      if constexpr (requires { PO1::_quantity_point_ == PO2::_quantity_point_; })
        return PO1::_quantity_point_ == PO2::_quantity_point_;
      else
        return false;
    } else if constexpr (is_derived_from_specialization_of_v<PO1, relative_point_origin>) {
      if constexpr (requires { PO1::_quantity_point_.delta_from(PO1::_quantity_point_.absolute_point_origin); })
        return detail::same_absolute_point_origins(po1, po2) &&
               PO1::_quantity_point_.delta_from(PO1::_quantity_point_.absolute_point_origin) == mp_units::zero;
      else
        return false;
    } else if constexpr (is_derived_from_specialization_of_v<PO2, relative_point_origin>) {
      if constexpr (requires { PO2::_quantity_point_.delta_from(PO2::_quantity_point_.absolute_point_origin); })
        return detail::same_absolute_point_origins(po1, po2) &&
               PO2::_quantity_point_.delta_from(PO2::_quantity_point_.absolute_point_origin) == mp_units::zero;
      else
        return false;
    }
  }
};

}  // namespace detail

namespace detail {

// A bounds policy is recognized by a `min` or `max` data member, static or not. A static member function
// of that name, which a quantity has, doesn't count: naming it through an object yields a function, not
// an object.
template<typename R>
concept ObjectReference = std::is_object_v<std::remove_reference_t<R>>;

template<typename T>
concept HasMinDataMember = requires(const T& arg) {
  { arg.min } -> ObjectReference;
};

template<typename T>
concept HasMaxDataMember = requires(const T& arg) {
  { arg.max } -> ObjectReference;
};

template<auto Arg>
constexpr bool is_bounds_arg =
  HasMinDataMember<std::remove_cvref_t<decltype(Arg)>> || HasMaxDataMember<std::remove_cvref_t<decltype(Arg)>>;

template<auto... Args>
consteval int bounds_arg_count()
{
  return (0 + ... + (is_bounds_arg<Args> ? 1 : 0));
}

// Selects the unique bounds policy argument from a variadic NTTP pack,
// regardless of order. Returns `undefined` when no bounds argument is present.
template<auto... Args>
  requires(sizeof...(Args) == 0)
consteval auto bounds_arg()
{
  return utility::unspecified;
}

template<auto First, auto... Rest>
consteval auto bounds_arg()
{
  if constexpr (is_bounds_arg<First>)
    return First;
  else
    return bounds_arg<Rest...>();
}

}  // namespace detail

/**
 * A point origin that is not defined in terms of another origin
 *
 * A type derived from it is the zero of an independent scale of the quantity `QS`. Points measured
 * from two absolute origins convert into each other only through a @ref frame_projection that
 * connects the origins. They don't subtract or compare, even when they share the quantity and the
 * unit, and the two origins don't subtract either:
 *
 * @code{.cpp}
 * // an altitude above mean sea level and one above the ellipsoid differ by the geoid undulation
 * inline constexpr struct mean_sea_level final :
 *   absolute_point_origin<isq::altitude> {} mean_sea_level;
 * inline constexpr struct height_above_ellipsoid final :
 *   absolute_point_origin<isq::altitude> {} height_above_ellipsoid;
 *
 * quantity_point baro = mean_sea_level + 1200. * m;
 * quantity_point gnss = height_above_ellipsoid + 1240. * m;
 * quantity above_sea = baro - mean_sea_level;  // 1200 m
 * // quantity diff = gnss - baro;              // ❌ unrelated origins
 * @endcode
 *
 * `Args` may hold one bounds policy. It limits the values of the points measured from the origin
 * and from every @ref relative_point_origin defined relative to it that states no bounds of its own:
 *
 * @code{.cpp}
 * inline constexpr struct geo_latitude : quantity_spec<isq::angular_measure> {} geo_latitude;
 * inline constexpr struct equator final :
 *   absolute_point_origin<geo_latitude, check_in_range{-90. * deg, 90. * deg}> {} equator;
 *
 * quantity_point lat = equator + 54.25 * deg;
 * @endcode
 *
 * A bounds policy is a class with a `min` or a `max` data member, or both, and a call operator
 * that takes the quantity to store. The data members declare the range, which
 * `quantity_point::min()` and `quantity_point::max()` report. The return type of the call operator
 * sets the kind of the policy:
 *
 * - A checking policy returns `bool` and tells whether the value lies in its domain. The value is
 *   stored unchanged. A rejected one is reported through the `constraint_violation_handler` of
 *   the representation type or, when there is none, violates a precondition of the operation that
 *   stores it.
 * - An adjusting policy returns the quantity to store.
 *
 * A policy whose call operator returns anything else, even a type convertible to `bool`, doesn't
 * compile. The policy is applied when a point is constructed from a quantity, when it is converted
 * from another point, including a change of the unit or of the origin, and by `++`, `--`, `+=`, and
 * `-=`.
 *
 * The library provides the following policies:
 *
 * - @ref check_in_range, a checking policy for a range
 * - @ref clamp_to_range, which stores the nearest end of the range
 * - @ref wrap_to_range, which wraps a periodic value into the range
 * - @ref reflect_in_range, which folds the value back at each end
 * - @ref check_non_negative, a checking policy for a value that must not be negative
 * - @ref clamp_non_negative, which stores zero for a negative value
 *
 * @tparam QS the quantity specification of the points measured from the origin
 * @tparam Args an optional bounds policy
 *
 * @see [The Affine Space](docs:users_guide/framework_basics/the_affine_space#absolute-point-origin) in the
 * User's Guide
 */
MP_UNITS_EXPORT template<QuantitySpec auto QS, auto... Args>
struct absolute_point_origin : detail::point_origin_interface {
  static_assert(detail::bounds_arg_count<Args...>() <= 1, "at most one bounds policy may be provided");
  static_assert((detail::is_bounds_arg<Args> && ...), "an argument of a point origin must be a bounds policy");
  static constexpr QuantitySpec auto _quantity_spec_ = QS;
  static constexpr auto _bounds_ = detail::bounds_arg<Args...>();
};

/**
 * A point origin defined as a point measured from another origin
 *
 * `QP` places the origin at a fixed offset from an absolute origin or from another relative one, so
 * origins stack. All the origins that share an absolute origin form one scale: points measured from
 * any of them subtract, compare, and convert into each other, and so do the origins themselves:
 *
 * @code{.cpp}
 * // snippet-template: systems
 * // a thermostat works with offsets from the temperature it keeps
 * inline constexpr struct room_reference_temp final :
 *   relative_point_origin<point<deg_C>(21.)> {} room_reference_temp;
 *
 * quantity_point temp = room_reference_temp + delta<deg_C>(1.5);
 * quantity above_ice_point = temp - si::ice_point;         // 22.5 °C
 * quantity_point celsius = temp.point_for(si::ice_point);  // the same point, 22.5 °C from the ice point
 * quantity offset = room_reference_temp - si::ice_point;   // 21 °C
 * @endcode
 *
 * `Args` may hold one bounds policy, as for @ref absolute_point_origin.
 *
 * An origin without bounds of its own inherits those of the nearest origin above it that has
 * them. A value is translated into the frame of that origin, and the policy is applied there. A
 * value that the policy changed is translated back, and a value that it let through is stored as
 * it was. If the representation type isn't floating-point, the quantity type of the point has to
 * hold the offset to that origin exactly, as it has to hold the bounds. An `int` point measured
 * from an origin 0.5 m above its bounded ancestor, or an `int` kilometre point 1500 m above it, is
 * rejected. If the representation type is floating-point, the offset may round.
 *
 * The bounds of an origin that states its own have to fit within those of every bounded origin
 * above it, translated into the frame of that origin by the offset that converts a point. This is
 * checked at compile time:
 *
 * - If the nearest bounded origin above it has a lower or an upper bound, the origin has to
 *   declare that bound too.
 * - The bounds are compared by value and by exclusivity. Where the ancestor excludes an end and
 *   the origin includes it, the end of the origin has to lie strictly inside the range of the
 *   ancestor. An origin whose nearest bounded ancestor uses @ref wrap_to_range ends strictly below
 *   the maximum of that ancestor, unless it excludes its own maximum too.
 * - A user-defined checking policy is compared by its `min` and `max` as well, and its predicate
 *   is not consulted.
 *
 * The check adds the offset to each bound as converting a point does, so a point of the quantity
 * type of a bound, at that bound, converted to a point of a bounded origin above it, is accepted by
 * the bounds of that origin. A point with another representation type or unit rounds differently, so at the
 * edge of the range it can still end up outside the range of an ancestor by the rounding of the
 * offsets. Defining the origin or naming a point type in a declaration doesn't run the check. It
 * runs when the point type is completed (by a variable of it, `sizeof`, or a trait such as
 * `std::is_trivially_copyable`) or when the bounds of the origin are first used, for example when
 * a point is constructed from a quantity, in arithmetic, in `quantity_point::is_within_bounds`, or
 * in `quantity_point::min()`.
 *
 * @tparam QP the point that the origin lies at
 * @tparam Args an optional bounds policy
 *
 * @see [The Affine Space](docs:users_guide/framework_basics/the_affine_space#relative-point-origin) in the
 * User's Guide
 */
MP_UNITS_EXPORT template<QuantityPoint auto QP, auto... Args>
struct relative_point_origin : detail::point_origin_interface {
  static_assert(detail::bounds_arg_count<Args...>() <= 1, "at most one bounds policy may be provided");
  static_assert((detail::is_bounds_arg<Args> && ...), "an argument of a point origin must be a bounds policy");
  static constexpr QuantityPoint auto _quantity_point_ = QP;
  static constexpr QuantitySpec auto _quantity_spec_ = []() {
    // select the strongest of specs
    if constexpr (detail::QuantityKindSpec<decltype(QP.quantity_spec)>)
      return get_quantity_spec(QP.point_origin);
    else
      return QP.quantity_spec;
  }();
  static constexpr detail::PointOrigin auto _absolute_point_origin_ = QP.absolute_point_origin;
  static constexpr auto _bounds_ = detail::bounds_arg<Args...>();
};

namespace detail {

template<auto... Args>
constexpr bool is_specialization_of_absolute_point_origin<absolute_point_origin<Args...>> = true;

template<auto... Args>
constexpr bool is_specialization_of_relative_point_origin<relative_point_origin<Args...>> = true;

// Conditional base class for natural_point_origin_: applies check_non_negative bounds
// when QS is tagged non_negative with real_scalar character, otherwise no bounds.
template<QuantitySpec auto QS, bool = QS._is_non_negative_>
struct natural_origin_base {
  using type = absolute_point_origin<QS>;
};

template<QuantitySpec auto QS>
struct natural_origin_base<QS, true> {
  using type = absolute_point_origin<QS, check_non_negative{}>;
};

template<QuantitySpec auto QS>
using natural_origin_base_t = natural_origin_base<QS>::type;

}  // namespace detail

template<QuantitySpec auto QS>
struct natural_point_origin_ final : detail::natural_origin_base_t<QS> {};

/**
 * The natural origin of the quantity `QS`, its zero
 *
 * Code rarely names it. A point created with @ref point, or a `quantity_point` declared with no
 * origin, is measured from it when its unit has no origin of its own, and `delta_from_zero()`
 * reads how far such a point lies from zero. A point measured from an origin of the user's own,
 * like `mean_height` below, has no `delta_from_zero()`, so code names the natural origin to ask the
 * same question:
 *
 * @code{.cpp}
 * // the mean height of adults, an origin for a height distribution
 * inline constexpr struct mean_height final :
 *   relative_point_origin<point<isq::height[mm]>(1700.)> {} mean_height;
 *
 * quantity_point tall = mean_height + 250. * mm;
 * quantity from_mean = tall.delta_from(mean_height);                        // 250 mm
 * quantity from_zero = tall.delta_from(natural_point_origin<isq::height>);  // 1950 mm
 * @endcode
 *
 * For a quantity defined with @ref non_negative, it checks that no point lies below zero. A kind,
 * as in `point<m>`, is never checked.
 *
 * @tparam QS the quantity specification of the points measured from it
 *
 * @see [The Affine Space](docs:users_guide/framework_basics/the_affine_space#natural_point_originquantityspec)
 * in the User's Guide
 */
MP_UNITS_EXPORT template<QuantitySpec auto QS>
constexpr natural_point_origin_<QS> natural_point_origin;

template<QuantitySpec auto QS>
using zeroth_point_origin_ [[deprecated("2.6.0: Use `natural_point_origin_` instead")]] = natural_point_origin_<QS>;

/**
 * The former name of @ref natural_point_origin
 */
MP_UNITS_EXPORT template<QuantitySpec auto QS>
[[deprecated("2.6.0: Use `natural_point_origin` instead")]]
constexpr natural_point_origin_<QS>
  zeroth_point_origin = natural_point_origin<QS>;

namespace detail {

template<auto QS>
constexpr bool is_specialization_of_natural_point_origin<natural_point_origin_<QS>> = true;

}  // namespace detail


/**
 * Returns the origin of a quantity point that names none
 *
 * If the unit of `R` defines an origin, as the degree Celsius does with the ice point, the
 * function returns it. Otherwise, it returns @ref natural_point_origin of the quantity. A
 * `quantity_point` without an origin argument and a point created with @ref point are measured
 * from the result.
 *
 * The origin comes before the representation type in the template parameters of
 * `quantity_point`, so a point type with a representation other than `double` has to name an
 * origin. This function names the default one:
 *
 * @code{.cpp}
 * using sensor_reading = quantity_point<deg_C, default_point_origin(deg_C), std::int16_t>;
 * sensor_reading reading = point<deg_C>(std::int16_t{21});
 * @endcode
 *
 * Code that doesn't use custom point origins but often needs another representation type can
 * wrap this in an alias template:
 *
 * @code{.cpp}
 * template<Reference auto R, RepresentationOf<get_quantity_spec(R)> Rep>
 * using point_with_rep = quantity_point<R, default_point_origin(R), Rep>;
 *
 * point_with_rep<deg_C, std::int16_t> reading = point<deg_C>(std::int16_t{21});
 * point_with_rep<m, int> mark = point<m>(5);
 * @endcode
 *
 * @tparam R the type of the reference
 *
 * @see @ref natural_point_origin for the origin at the zero of a quantity
 * @see [The Affine Space](docs:users_guide/framework_basics/the_affine_space#quantity_point) in the User's Guide
 */
MP_UNITS_EXPORT template<Reference R>
[[nodiscard]] consteval PointOriginFor<get_quantity_spec(R{})> auto default_point_origin(R)
{
  if constexpr (requires { get_unit(R{})._point_origin_; })
    return get_unit(R{})._point_origin_;
  else
    return natural_point_origin<get_quantity_spec(R{})>;
}

namespace detail {

template<detail::PointOrigin PO>
[[nodiscard]] consteval detail::PointOrigin auto get_absolute_point_origin(PO po)
{
  if constexpr (is_derived_from_specialization_of_v<PO, absolute_point_origin>)
    return po;
  else
    return po._quantity_point_.absolute_point_origin;
}

}  // namespace detail

namespace detail {

// Compiles to the quantity offset from PO's own _quantity_point_ reference origin,
// i.e., the value stored in the relative_point_origin<QP> template argument.
// Only valid when PO is a relative_point_origin.
template<detail::PointOrigin PO>
  requires requires { PO::_quantity_point_; }
[[nodiscard]] consteval auto offset_from_parent(PO)
{
  constexpr auto parent_po = PO::_quantity_point_.point_origin;
  return PO::_quantity_point_.delta_from(parent_po);
}

// True iff PO carries a bounds policy of its own (a _bounds_ member that is not unspecified).
// Unlike has_quantity_bounds_v, it runs no nesting check. The character of the quantity isn't
// consulted: bounds need an ordered quantity type, which bounds_orderable requires of the point.
template<detail::PointOrigin PO>
[[nodiscard]] consteval bool has_own_bounds(PO)
{
  if constexpr (requires { PO::_bounds_; })
    return utility::specified<decltype(PO::_bounds_)>;
  else
    return false;
}

// True iff an origin above PO (PO itself excluded) carries bounds of its own.
template<detail::PointOrigin PO>
[[nodiscard]] consteval bool has_bounded_ancestor(PO)
{
  if constexpr (is_derived_from_specialization_of_v<PO, relative_point_origin>) {
    constexpr auto parent_po = PO::_quantity_point_.point_origin;
    return has_own_bounds(parent_po) || has_bounded_ancestor(parent_po);
  } else {
    return false;
  }
}

// The nearest origin above PO (PO itself excluded) that carries bounds of its own.
// Only valid when has_bounded_ancestor(PO) is true.
template<detail::PointOrigin PO>
[[nodiscard]] consteval auto nearest_bounded_ancestor(PO)
{
  constexpr auto parent_po = PO::_quantity_point_.point_origin;
  if constexpr (has_own_bounds(parent_po))
    return parent_po;
  else
    return nearest_bounded_ancestor(parent_po);
}

// True iff the bounds policy excludes its min (max) from the range, i.e. stores it as an
// exclusive_bound.
template<typename Policy>
[[nodiscard]] consteval bool excludes_min(const Policy&)
{
  if constexpr (requires { Policy::min; })
    return is_exclusive_bound<decltype(Policy::min)>;
  else
    return false;
}

template<typename Policy>
[[nodiscard]] consteval bool excludes_max(const Policy&)
{
  if constexpr (requires { Policy::max; })
    return is_exclusive_bound<decltype(Policy::max)>;
  else
    return false;
}

// A bound of a strict-kind origin is usually written with a bare unit (`-180 * deg`), a quantity of the
// parent's kind that is neither added to nor compared with an offset of the strict kind. The nesting
// check gives such a bound the specification of the offset; any other bound is compared as it is.
template<Quantity Offset, typename B>
[[nodiscard]] consteval auto bound_value_for(const B& bound)
{
  if constexpr (requires { bound_value(bound) + std::declval<Offset>(); })
    return bound_value(bound);
  else
    return Offset::quantity_spec(bound_value(bound));
}

// True iff the lower (upper) bound of PO, translated into the frame of its bounded ancestor A by the
// offset that converts a point of PO into a point of A, lies within the bounds of A. Bounds are
// compared with their exclusivity: an excluded bound of A needs an included bound of PO strictly
// inside it. True when A or PO has no such bound.
template<detail::PointOrigin PO, detail::PointOrigin A>
[[nodiscard]] consteval bool lower_bound_nests_in(PO, A)
{
  if constexpr (requires { A::_bounds_.min; } && requires { PO::_bounds_.min; }) {
    constexpr auto offset = PO{} - A{};
    const auto translated = bound_value_for<decltype(offset)>(PO::_bounds_.min) + offset;
    const auto bound = bound_value_for<decltype(offset)>(A::_bounds_.min);
    if constexpr (excludes_min(A::_bounds_) && !excludes_min(PO::_bounds_))
      return translated > bound;
    else
      return translated >= bound;
  } else
    return true;
}

template<detail::PointOrigin PO, detail::PointOrigin A>
[[nodiscard]] consteval bool upper_bound_nests_in(PO, A)
{
  if constexpr (requires { A::_bounds_.max; } && requires { PO::_bounds_.max; }) {
    constexpr auto offset = PO{} - A{};
    const auto translated = bound_value_for<decltype(offset)>(PO::_bounds_.max) + offset;
    const auto bound = bound_value_for<decltype(offset)>(A::_bounds_.max);
    if constexpr (excludes_max(A::_bounds_) && !excludes_max(PO::_bounds_))
      return translated < bound;
    else
      return translated <= bound;
  } else
    return true;
}

// Checks the bounds of PO against those of its bounded ancestor A and of every bounded origin above A
template<detail::PointOrigin PO, detail::PointOrigin A>
[[nodiscard]] consteval bool bounds_nest_in(PO, A)
{
  static_assert(lower_bound_nests_in(PO{}, A{}),
                "relative origin lower bound violates the bounds of an origin above it");
  static_assert(upper_bound_nests_in(PO{}, A{}),
                "relative origin upper bound violates the bounds of an origin above it");
  if constexpr (has_bounded_ancestor(A{}))
    return bounds_nest_in(PO{}, nearest_bounded_ancestor(A{}));
  else
    return true;
}

// Cached boolean with the value of has_own_bounds(PO{}), whose instantiation also runs the nesting
// check. When PO is a relative_point_origin with a bounded ancestor, the lambda validates at compile
// time that PO's range nests within the range of every bounded origin above it. A side bounded in the
// nearest bounded ancestor must be bounded in PO as well. Each range is compared in the frame of the
// ancestor, translated by the offset that converts a point, so that a point at a bound of PO
// converted to an ancestor is accepted by that ancestor's bounds. Comparing with the nearest
// bounded ancestor alone would not do: its range nests in the one above up to the rounding of the
// offsets, so the rounding would add up over the chain. The variable is instantiated when PO's bounds
// are first used, and the compiler caches it, so the static_asserts fire once per origin rather than
// at each enforce_bounds call.
template<detail::PointOrigin PO>
constexpr bool has_quantity_bounds_v = [] {
  if constexpr (has_own_bounds(PO{})) {
    static_assert(
      requires { PO::_bounds_.min; } || requires { PO::_bounds_.max; },
      "bounds policy must have at least a 'min' or 'max' member");
    if constexpr (has_bounded_ancestor(PO{})) {
      constexpr auto ancestor_po = nearest_bounded_ancestor(PO{});
      using ancestor_po_t = MP_UNITS_NONCONST_TYPE(ancestor_po);
      static_assert(has_quantity_bounds_v<ancestor_po_t>);  // validates the rest of the chain
      if constexpr (requires { ancestor_po_t::_bounds_.min; })
        static_assert(
          requires { PO::_bounds_.min; }, "relative origin must have a lower bound because an origin above it has one");
      if constexpr (requires { ancestor_po_t::_bounds_.max; })
        static_assert(
          requires { PO::_bounds_.max; },
          "relative origin must have an upper bound because an origin above it has one");
      static_assert(bounds_nest_in(PO{}, ancestor_po));
    }
    return true;
  } else {
    return false;
  }
}();

template<typename PO>
concept HasQuantityBounds = detail::PointOrigin<PO> && has_quantity_bounds_v<PO>;

// Returns true if PO or any ancestor has quantity_bounds defined.
template<detail::PointOrigin PO>
consteval bool any_ancestor_has_bounds(PO)
{
  if constexpr (HasQuantityBounds<PO>)
    return true;
  else if constexpr (is_derived_from_specialization_of_v<PO, relative_point_origin>)
    return any_ancestor_has_bounds(PO::_quantity_point_.point_origin);
  else
    return false;
}

// Returns the nearest (self or ancestor) PointOrigin that has bounds defined.
// Only valid when any_ancestor_has_bounds<PO>() is true.
template<detail::PointOrigin PO>
[[nodiscard]] consteval auto bounds_po_for(PO po)
{
  if constexpr (HasQuantityBounds<PO>)
    return po;
  else {
    constexpr auto parent_po = PO::_quantity_point_.point_origin;
    return bounds_po_for(parent_po);
  }
}

// Returns the compile-time cumulative quantity offset from PO's frame to the
// nearest bounds-owning ancestor's frame.
// Only valid when !HasQuantityBounds<PO> && any_ancestor_has_bounds<PO>() is true.
template<detail::PointOrigin PO>
[[nodiscard]] consteval auto bounds_offset(PO)
{
  static_assert(is_derived_from_specialization_of_v<PO, relative_point_origin>,
                "bounds_offset requires a relative_point_origin with a bounds-owning ancestor");
  return PO{} - detail::bounds_po_for(PO{});
}

// True iff each bound of the policy is exact in V (see bound_exact_in).
template<Quantity V, typename Policy>
[[nodiscard]] consteval bool policy_bounds_exact_in(const Policy& policy)
{
  bool exact = true;
  if constexpr (requires { policy.min; }) exact = exact && bound_exact_in<V>(policy.min);
  if constexpr (requires { policy.max; }) exact = exact && bound_exact_in<V>(policy.max);
  return exact;
}

// The offset from PO's frame to the frame of its bounds owner, in the representation of Q. A
// floating-point representation keeps the offset's unit. Any other one is converted to Q's unit too, so
// the translated value stays in Q's quantity type, which bounds_exact_in requires to be exact.
// Only valid when !HasQuantityBounds<PO> && any_ancestor_has_bounds(PO) is true.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] constexpr Quantity auto bounds_offset_in()
{
  constexpr auto off = bounds_offset(PO);
  if constexpr (treat_as_floating_point<typename Q::rep>)
    return value_cast<typename Q::rep>(off);
  else
    return value_cast<Q::unit, typename Q::rep>(off);
}

// True iff a value of Q can be stored where the bounds in PO's chain apply. A bounds policy converts
// each bound to Q and orders Q against it, so Q must be ordered. Without bounds any Q qualifies, such
// as a vector at the natural origin of a quantity kind.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] consteval bool bounds_orderable()
{
  if constexpr (!any_ancestor_has_bounds(PO))
    return true;
  else
    return std::three_way_comparable<Q>;
}

// True iff each bound of the bounds owner is exact in the type the check runs in. So must be the
// offset into the owner's frame, unless Q's representation is a floating-point one. A truncated
// constant would move the bound.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] consteval bool bounds_exact_in()
{
  if constexpr (!bounds_orderable<PO, Q>())
    return false;
  else if constexpr (HasQuantityBounds<MP_UNITS_NONCONST_TYPE(PO)>)
    return policy_bounds_exact_in<Q>(PO._bounds_);
  else if constexpr (!any_ancestor_has_bounds(PO))
    return true;
  else if constexpr (!requires { PO - bounds_po_for(PO); })
    return false;
  else if constexpr (!requires { value_cast<Q::unit, typename Q::rep>(bounds_offset(PO)); })
    return false;
  else if constexpr (!treat_as_floating_point<typename Q::rep> && !offset_fits_in<Q, bounds_offset(PO)>())
    return false;
  else {
    constexpr auto bpo = bounds_po_for(PO);
    using translated = decltype(std::declval<const Q&>() + bounds_offset_in<PO, Q>());
    if constexpr (!treat_as_floating_point<typename Q::rep>)
      if (bounds_offset_in<PO, Q>() != bounds_offset(PO)) return false;
    return policy_bounds_exact_in<translated>(bpo._bounds_);
  }
}

// Apply bounds to q (expressed relative to PO's origin frame).
// Uses compile-time lookup to find the bounds owner and its offset from PO — at most a
// single runtime translate/apply/un-translate with no recursive function calls.
template<detail::PointOrigin auto PO, auto R, typename Rep>
constexpr quantity<R, Rep> enforce_bounds(const quantity<R, Rep>& q)
{
  static_assert(bounds_exact_in<PO, quantity<R, Rep>>(),
                "the point's quantity type cannot hold a bound or the offset to the origin whose bounds apply");
  if constexpr (HasQuantityBounds<MP_UNITS_NONCONST_TYPE(PO)>) {
    // Direct bounds on PO — apply without any translation.
    return apply_bounds_policy(PO._bounds_, q);
  } else if constexpr (any_ancestor_has_bounds(PO)) {
    // No direct bounds — locate the bounds-owning ancestor and its cumulative offset,
    // both resolved entirely at compile time.
    constexpr auto bpo = bounds_po_for(PO);
    // The offset in the same rep as q, so that the arithmetic preserves Rep (e.g.,
    // constrained<double, throw_policy>) and check_non_negative uses the correct violation
    // handler instead of making the bounds a precondition.
    const auto typed_off = bounds_offset_in<PO, quantity<R, Rep>>();
    // Single flat: translate to owner's frame, apply policy, translate back. When the policy let
    // the value through unchanged, q itself is returned: translating back could round it to a
    // neighboring value in a floating-point representation.
    const auto in_owner_frame = q + typed_off;
    const auto result = apply_bounds_policy(bpo._bounds_, in_owner_frame);
    if (result == in_owner_frame) return q;
    // The offset is a quantity of the origins, so the translated value was widened to it from a
    // child quantity of the point. Translated back, it is the point's own quantity again.
    return quantity<R, Rep>{result - typed_off};
  } else {
    // No bounds anywhere in the chain — return q unchanged.  The explicit `else` is
    // important: MSVC Debug doesn't dead-code-eliminate after the always-returning
    // `if constexpr` branches above, so a bare fallthrough `return q;` here would trip
    // C4702 "unreachable code" on instantiations where one of the branches above is
    // taken.
    return q;
  }
}

// Tells whether `enforce_bounds<PO>(q)` would accept q without reporting a violation. It mirrors
// enforce_bounds: the same bounds owner, the same offset arithmetic, and the same call of the
// checking policy's predicate. Only valid when `enforced_bounds_check<PO, Q>()` is true.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] constexpr bool bounds_contain(const Q& q)
{
  static_assert(bounds_exact_in<PO, Q>(),
                "the point's quantity type cannot hold a bound or the offset to the origin whose bounds apply");
  if constexpr (HasQuantityBounds<MP_UNITS_NONCONST_TYPE(PO)>) {
    return PO._bounds_(q);
  } else if constexpr (any_ancestor_has_bounds(PO)) {
    constexpr auto bpo = bounds_po_for(PO);
    return bpo._bounds_(q + bounds_offset_in<PO, Q>());
  } else {
    return true;
  }
}

// True iff the bounds policy that enforce_bounds applies to a value of type Q at PO is a checking
// one, i.e. its operator() returns `bool` for the value it is handed (vacuously true when there are
// no bounds at all). Construction applies only that policy, and the nesting check in
// has_quantity_bounds_v keeps its range within those of the origins above.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] consteval bool enforced_bounds_check()
{
  if constexpr (HasQuantityBounds<MP_UNITS_NONCONST_TYPE(PO)>) {
    return CheckingPolicyFor<decltype(PO._bounds_), Q>;
  } else if constexpr (any_ancestor_has_bounds(PO)) {
    constexpr auto bpo = bounds_po_for(PO);
    return CheckingPolicyFor<decltype(bpo._bounds_), decltype(std::declval<const Q&>() + bounds_offset_in<PO, Q>())>;
  } else {
    return true;
  }
}

// `T` is the underlying type of the representation wrapper `Rep`, such as `double` of `constrained<double>`.
template<typename T, typename Rep>
concept UnderlyingRepresentationOf = (!std::same_as<T, Rep>) && requires {
  typename representation_underlying_type_t<Rep>;
} && std::same_as<T, representation_underlying_type_t<Rep>>;

// True iff the zero delta at PO, the origin itself, lies within the range of the policy that construction
// applies. As in the nesting rule, the range is that of the policy's `min` and `max`, so the answer is known
// at compile time for every policy. Without bounds it is true, and with bounds but without a zero of Q,
// false.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] consteval bool origin_within_bounds()
{
  if constexpr (!any_ancestor_has_bounds(PO))
    return true;
  else if constexpr (!requires { Q::zero(); })
    return false;
  else if constexpr (!bounds_exact_in<PO, Q>())
    return false;
  else if constexpr (HasQuantityBounds<MP_UNITS_NONCONST_TYPE(PO)>)
    return within_bounds(PO._bounds_, Q::zero());
  else
    return within_bounds(bounds_po_for(PO)._bounds_, Q::zero() + bounds_offset_in<PO, Q>());
}

// True iff a special value of Q, from `std::numeric_limits`, lies within the range that the bounds at PO
// declare by their `min` and `max`, as for default construction. A NaN lies in no range, and +∞ in exactly
// those without an upper end, so neither goes through any arithmetic: a constant expression can't produce
// or consume a NaN portably. Without bounds it is true.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] consteval bool limit_within_bounds(const Q& val)
{
  if constexpr (!any_ancestor_has_bounds(PO))
    return true;
  else if constexpr (!bounds_exact_in<PO, Q>())
    return false;
  else {
    constexpr auto bpo = bounds_po_for(PO);
    if (val != val) return false;
    if constexpr (requires { Q::max(); })
      if (Q::max() < val) return !requires { bpo._bounds_.max; };
    if constexpr (HasQuantityBounds<MP_UNITS_NONCONST_TYPE(PO)>)
      return within_bounds(PO._bounds_, val);
    else
      return within_bounds(bpo._bounds_, val + bounds_offset_in<PO, Q>());
  }
}

// True iff storing a value of type Q at PO applies a checking policy.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] consteval bool construction_checks_bounds()
{
  return any_ancestor_has_bounds(PO) && enforced_bounds_check<PO, Q>();
}

// True iff no checking policy applies to the points constructed when a point of type QP is projected to
// the absolute origin ToAbs: the point at the absolute origin of QP that the library passes to the
// projection, unless QP is measured from there already, and the point the projection returns. Other
// points that the projection constructs are not covered.
template<QuantityPoint QP, detail::PointOrigin auto ToAbs>
[[nodiscard]] consteval bool projection_checks_no_bounds()
{
  using at_src = decltype(std::declval<const QP&>().point_for(QP::absolute_point_origin));
  using at_tgt = decltype(std::declval<const QP&>().point_for(ToAbs));
  return (QP::point_origin == QP::absolute_point_origin ||
          !construction_checks_bounds<at_src::point_origin, typename at_src::quantity_type>()) &&
         !construction_checks_bounds<at_tgt::point_origin, typename at_tgt::quantity_type>();
}

// The bounds precondition of storing v (expressed relative to PO's origin frame) at PO. It holds
// unless the enforced policy is a checking one, the representation has no
// constraint_violation_handler to report a rejection to, and the policy rejects v. Where it can
// fail, it is the precondition of the quantity_point constructors, increments, decrements, and
// compound assignments that store v.
template<detail::PointOrigin auto PO, Quantity Q>
[[nodiscard]] constexpr bool bounds_precondition(const Q& v)
{
  if constexpr (any_ancestor_has_bounds(PO) && enforced_bounds_check<PO, Q>() &&
                !HasConstraintViolationHandler<typename Q::rep>)
    return bounds_contain<PO>(v);
  else
    return true;
}

// The value a compound assignment or an increment computes. Its precondition tests that value, and
// the operation stores it only after the bounds policy has seen it, so a handler that throws leaves
// the point unchanged.
template<Quantity Q, Quantity Q2>
[[nodiscard]] constexpr Q added(Q lhs, const Q2& rhs)
{
  lhs += rhs;
  return lhs;
}

template<Quantity Q, Quantity Q2>
[[nodiscard]] constexpr Q subtracted(Q lhs, const Q2& rhs)
{
  lhs -= rhs;
  return lhs;
}

template<Quantity Q>
[[nodiscard]] constexpr Q incremented(Q q)
{
  ++q;
  return q;
}

template<Quantity Q>
[[nodiscard]] constexpr Q decremented(Q q)
{
  --q;
  return q;
}

// An origin a quantity is asked from is related to the point's own, which means both are measured
// from the same absolute origin. Only `delta_from(origin)` and the point-minus-origin operators
// ask it, with an argument the `PointOrigin` constraint before it has already admitted, so the
// sentence is not gated.
template<typename PO, auto PointPO>
consteval auto origin_related_to_message()
{
  return explain_text<"a point measured from '{}' has no quantity from the unrelated origin '{}'">(pretty_name(PointPO),
                                                                                                   pretty_name(PO{}));
}

template<typename PO, auto PointPO>
concept SameAbsoluteOriginAsPoint MP_UNITS_EXPLAIN(origin_related_to_message) = same_absolute_point_origins(PO{},
                                                                                                            PointPO);

template<typename PO, auto PointPO>
concept OriginRelatedTo = detail::PointOrigin<PO> && SameAbsoluteOriginAsPoint<PO, PointPO>;

// The offset between the origins `From` and `To` can be added to a quantity of type `Q`, and the type of the
// sum holds it. The offset is converted to the unit of the sum at run time, so an offset that doesn't fit
// there would be wrong for every value of `Q`, while an overflow of the value itself stays the caller's.
template<typename Q, auto From, auto To>
consteval auto offset_fits_message()
{
  return explain_text<
    "the offset of origin '{}' from '{}', expressed in '{}', overflows the '{}' representation "
    "type">(pretty_name(From), pretty_name(To), pretty_name(decltype(std::declval<const Q&>() + (From - To))::unit),
            type_pretty_name<typename decltype(std::declval<const Q&>() + (From - To))::rep>());
}

template<typename Q, auto From, auto To>
concept OffsetFits MP_UNITS_EXPLAIN(offset_fits_message) =
  offset_fits_in<decltype(std::declval<const Q&>() + (From - To)), From - To>();

template<typename Q, auto From, auto To>
concept OriginOffsetAddableTo =
  requires { From - To; } && requires(const Q& q) { q + (From - To); } && OffsetFits<Q, From, To>;

// The origin that `qp - po` subtracts the point origin of `qp` from: `po` itself, or the absolute origin of
// `qp` when `po` is an absolute origin
template<auto PO1, PointOrigin PO2>
[[nodiscard]] consteval PointOrigin auto subtracted_origin(PO2 po)
{
  if constexpr (is_derived_from_specialization_of_v<PO2, ::mp_units::absolute_point_origin>)
    return detail::get_absolute_point_origin(PO1);
  else
    return po;
}

// Two points whose origins are measured from the same absolute origin, which is what their difference
// and their comparison need. `QuantityPoint<QP2>` leads because `qp - origin` makes the
// point-minus-point overload a candidate with the origin as `QP2`, and that is valid code.
template<typename QP, typename Other>
consteval auto points_share_absolute_origin_message()
{
  return explain_text<
    "points measured from '{}' and from '{}' are unrelated, as the origins have no common absolute "
    "origin">(pretty_name(Other::point_origin), pretty_name(QP::point_origin));
}

template<typename QP, typename Other>
concept PointsShareAbsoluteOrigin MP_UNITS_EXPLAIN(points_share_absolute_origin_message) =
  same_absolute_point_origins(QP::absolute_point_origin, Other::absolute_point_origin);

template<typename QP, typename Other>
concept PointsOfTheSameAbsoluteOrigin =
  QuantityPoint<QP> && QuantityPoint<Other> && PointsShareAbsoluteOrigin<QP, Other>;

// A quantity that can be added to or subtracted from a point, one whose reference is of the origin's
// quantity.
// Asked from a `requires` clause rather than as a `ReferenceOfOrigin<PO1> auto R2` placeholder in the
// heads below, because GCC 12 leaves the dependent `PO1` unsubstituted in such a placeholder's
// constraint (its note reads `[with R = si::second; PO = PO1]`) and so rejects a valid `qp + q`.
template<auto R, auto PO>
consteval auto reference_of_origin_message()
{
  return explain_text<"a quantity of '{}' cannot be added to or subtracted from a point of '{}'">(
    pretty_name(remove_kind(get_quantity_spec(R))), pretty_name(remove_kind(get_quantity_spec(PO))));
}

template<auto R, auto PO>
concept ReferenceOfOrigin MP_UNITS_EXPLAIN(reference_of_origin_message) =
  ReferenceOf<MP_UNITS_NTTP_HACK(decltype(R)), get_quantity_spec(PO)>;

template<auto R, auto PO>
consteval auto measured_from_natural_origin_message()
{
  return explain_text<"'delta_from_zero()' needs a point measured from the natural origin, not from '{}'">(
    pretty_name(PO));
}

template<auto R, auto PO>
concept MeasuredFromNaturalOrigin MP_UNITS_EXPLAIN(measured_from_natural_origin_message) = PO ==
                                                                                           default_point_origin(R);

// The default point origin of a unit `ToU` for a point of reference `R`
template<auto R, auto ToU>
constexpr PointOrigin auto default_point_origin_in = default_point_origin(make_reference(get_quantity_spec(R), ToU));

// The origin of `qp.in(ToU)` for a point of reference `R` measured from the origin `PO`. A point measured from
// the default origin of its unit moves to the default origin of the new unit, whether that unit names an
// origin (`deg_C`) or has the natural one (`si::volt`). A point measured from any other origin keeps it, and so
// does a point whose absolute origin the new unit's default origin doesn't share.
template<auto R, auto PO, auto ToU>
[[nodiscard]] consteval PointOrigin auto in_target_origin()
{
  if constexpr ((PO == default_point_origin(R)) && (default_point_origin_in<R, ToU> != PO) &&
                same_absolute_point_origins(default_point_origin_in<R, ToU>, PO))
    return default_point_origin_in<R, ToU>;
  else
    return PO;
}

template<auto R, auto PO, auto ToU>
concept ReanchoringConversion = (in_target_origin<R, PO, ToU>() != PO);

template<auto R, auto PO, auto U>
consteval auto unit_origin_related_message()
{
  return explain_text<"the origin '{}' of unit '{}' is unrelated to the origin '{}' of the point">(
    pretty_name(default_point_origin_in<R, U>), pretty_name(U), pretty_name(PO));
}

// A point at the default origin of its unit converts to a unit that names its own origin only when both origins
// share an absolute origin
template<auto R, auto PO, auto ToU>
concept UnitOriginReachable MP_UNITS_EXPLAIN(unit_origin_related_message) =
  !((PO == default_point_origin(R)) && requires { ToU._point_origin_; }) ||
  same_absolute_point_origins(default_point_origin_in<R, ToU>, PO);

// The offset that `qp.in(ToU)` adds to a point it moves from `From` to `To`. An integral offset that is a whole
// number of `ToU` is expressed in `ToU`, so that a point measured from the origin `point<mV>(-10'000)` converts
// to volts without a rounding policy. A point of a floating-point `Rep` needs no rounding policy, so it adds the
// offset as it is.
template<auto From, auto To, auto ToU, typename Rep>
[[nodiscard]] consteval Quantity auto reanchoring_offset()
{
  constexpr Quantity auto offset = From - subtracted_origin<From>(To);
  constexpr auto value = offset.numerical_value_in(offset.unit);
  if constexpr (treat_as_floating_point<Rep> || !std::integral<decltype(value)>)
    return offset;
  else if constexpr (value == 0 || !std::in_range<std::intmax_t>(value) ||
                     std::cmp_equal(value, std::numeric_limits<std::intmax_t>::min()))
    return offset;
  else {
    constexpr UnitMagnitude auto value_in_to_u = mag<detail::abs(static_cast<std::intmax_t>(value))> *
                                                 mp_units::detail::get_canonical_unit(offset.unit).mag /
                                                 mp_units::detail::get_canonical_unit(ToU).mag;
    if constexpr (is_integral(value_in_to_u))
      return offset.in(ToU, truncated);
    else
      return offset;
  }
}

// `qp.in(ToU)` is available for a point of type `quantity_point<R, PO, Rep>` unless the point moves to a new
// origin whose offset can't be added to it, or the unit's own origin is unrelated to the point
template<auto R, auto PO, typename Rep, auto ToU>
concept ConvertibleOrigin =
  Unit<MP_UNITS_NTTP_HACK(decltype(ToU))> && UnitOriginReachable<R, PO, ToU> &&
  (!ReanchoringConversion<R, PO, ToU> ||
   OriginOffsetAddableTo<quantity<R, Rep>, PO, subtracted_origin<PO>(in_target_origin<R, PO, ToU>())>);

// The quantity that a conversion of a point to `ToU` converts: the point's delta from the new origin when the
// point moves to it, the point's own delta otherwise. The conversion of the point is available when the
// conversion of this quantity is, so an integral `point<deg_C>(20).in(K)` needs a rounding policy, as 20 °C is
// 293.15 K.
template<auto R, auto PO, typename Rep, auto ToU>
  requires ConvertibleOrigin<R, PO, Rep, ToU>
[[nodiscard]] consteval auto conversion_source_identity()
{
  if constexpr (ReanchoringConversion<R, PO, ToU>)
    return std::type_identity<decltype(std::declval<const quantity<R, Rep>&>() +
                                       reanchoring_offset<PO, in_target_origin<R, PO, ToU>(), ToU, Rep>())>{};
  else
    return std::type_identity<quantity<R, Rep>>{};
}

template<auto R, auto PO, typename Rep, auto ToU>
using conversion_source = typename decltype(conversion_source_identity<R, PO, Rep, ToU>())::type;

template<auto R, auto PO>
consteval auto measured_from_unit_origin_message()
{
  return explain_text<"'numerical_value_in' needs a point measured from the default origin of its unit, not from '{}'">(
    pretty_name(PO));
}

template<auto R, auto PO>
concept MeasuredFromUnitOrigin MP_UNITS_EXPLAIN(measured_from_unit_origin_message) = PO == default_point_origin(R);

template<auto R, auto PO, auto U>
concept UnitOriginRelated MP_UNITS_EXPLAIN(unit_origin_related_message) =
  same_absolute_point_origins(default_point_origin_in<R, U>, PO);

// `qp.in(U)` measures the point from the default origin of `U`, which `numerical_value_in(U)` reads the value from
template<auto R, auto PO, auto U>
concept ReadableInUnit =
  Unit<MP_UNITS_NTTP_HACK(decltype(U))> && MeasuredFromUnitOrigin<R, PO> && UnitOriginRelated<R, PO, U>;

// Hidden-friend interface for `quantity_point`. Provides heterogeneous binary and comparison
// operators between any two `quantity_point<R1, PO1, Rep1>` and `quantity_point<R2, PO2, Rep2>`
// specializations (and between a `quantity_point` and a `quantity` or a `PointOrigin`). Made
// findable only via ADL.
struct quantity_point_iface {
  // operator+ (qp + q)
  template<auto R1, auto PO1, typename Rep1, auto R2, typename Rep2>
    requires ReferenceOfOrigin<R2, PO1>
  [[nodiscard]] friend constexpr QuantityPoint auto operator+(const quantity_point<R1, PO1, Rep1>& qp,
                                                              const quantity<R2, Rep2>& q)
    requires requires { qp.quantity_ref_from(PO1) + q; }
  {
    return detail::make_quantity_point(qp.quantity_ref_from(PO1) + q, PO1);
  }

  // operator+ (q + qp)
  template<auto R1, typename Rep1, auto R2, auto PO2, typename Rep2>
    requires ReferenceOfOrigin<R1, PO2>
  [[nodiscard]] friend constexpr QuantityPoint auto operator+(const quantity<R1, Rep1>& q,
                                                              const quantity_point<R2, PO2, Rep2>& qp)
    requires requires { q + qp.quantity_ref_from(PO2); }
  {
    return qp + q;
  }

  // operator- (qp - q)
  template<auto R1, auto PO1, typename Rep1, auto R2, typename Rep2>
    requires ReferenceOfOrigin<R2, PO1>
  [[nodiscard]] friend constexpr QuantityPoint auto operator-(const quantity_point<R1, PO1, Rep1>& qp,
                                                              const quantity<R2, Rep2>& q)
    requires requires { qp.quantity_ref_from(PO1) - q; }
  {
    return detail::make_quantity_point(qp.quantity_ref_from(PO1) - q, PO1);
  }

  // operator- (qp - qp)
  template<auto R1, auto PO1, typename Rep1, PointsOfTheSameAbsoluteOrigin<quantity_point<R1, PO1, Rep1>> QP2>
  [[nodiscard]] friend constexpr Quantity auto operator-(const quantity_point<R1, PO1, Rep1>& lhs, const QP2& rhs)
    // TODO consider constraining it for both branches
    requires requires { lhs.quantity_ref_from(PO1) - rhs.quantity_ref_from(QP2::point_origin); } &&
             ((PO1 == QP2::point_origin) ||
              OriginOffsetAddableTo<decltype(lhs.quantity_ref_from(PO1) - rhs.quantity_ref_from(QP2::point_origin)),
                                    PO1, QP2::point_origin>)
  {
    if constexpr (PO1 == QP2::point_origin)
      return lhs.quantity_ref_from(PO1) - rhs.quantity_ref_from(QP2::point_origin);
    else
      return lhs.quantity_ref_from(PO1) - rhs.quantity_ref_from(QP2::point_origin) + (PO1 - QP2::point_origin);
  }

  // operator- (qp - po)
  template<auto R1, auto PO1, typename Rep1, OriginRelatedTo<PO1> PO2>
    requires ReferenceOf<MP_UNITS_NTTP_HACK(decltype(R1)), get_quantity_spec(PO2{})>
  [[nodiscard]] friend constexpr Quantity auto operator-(const quantity_point<R1, PO1, Rep1>& qp, PO2 po)
    requires(PO1 == PO2{}) || OriginOffsetAddableTo<quantity<R1, Rep1>, PO1, detail::subtracted_origin<PO1>(PO2{})>
  {
    if constexpr (PO1 == po)
      return qp.quantity_ref_from(PO1);
    else if constexpr (is_derived_from_specialization_of_v<PO2, ::mp_units::absolute_point_origin>) {
      if constexpr (PO1 == quantity_point<R1, PO1, Rep1>::absolute_point_origin)
        return qp.quantity_ref_from(PO1);
      else
        return qp.quantity_ref_from(PO1) + (PO1 - quantity_point<R1, PO1, Rep1>::absolute_point_origin);
    } else
      // add the displacement as `PO1 - po` gives it, not as `po` is stored, so that `qp - po` is `qp` minus the
      // point at zero from `po`: `0 deg_F - ice_point` is `-160 (1/9 K)`, not a value in `(1/9000 K)`
      return qp.quantity_ref_from(PO1) + (PO1 - po);
  }

  // operator- (po - qp)
  template<auto R2, auto PO2, typename Rep2, OriginRelatedTo<PO2> PO1>
    requires ReferenceOf<MP_UNITS_NTTP_HACK(decltype(R2)), get_quantity_spec(PO1{})>
  [[nodiscard]] friend constexpr Quantity auto operator-(PO1 po, const quantity_point<R2, PO2, Rep2>& qp)
    requires requires { -(qp - po); }
  {
    return -(qp - po);
  }

  // operator==
  // Across origins, both sides are first expressed as offsets from the absolute origin. That needs
  // arithmetic with the origin offset, which a representation such as `constrained` may not support,
  // so that expression is part of the constraint.
  template<auto R1, auto PO1, typename Rep1, PointsOfTheSameAbsoluteOrigin<quantity_point<R1, PO1, Rep1>> QP2>
    requires std::equality_comparable_with<quantity<R1, Rep1>, typename QP2::quantity_type>
  [[nodiscard]] friend constexpr bool operator==(const quantity_point<R1, PO1, Rep1>& lhs, const QP2& rhs)
    requires(PO1 == QP2::point_origin) ||
            requires { lhs - lhs.absolute_point_origin == rhs - rhs.absolute_point_origin; }
  {
    if constexpr (PO1 == QP2::point_origin)
      return lhs.quantity_ref_from(PO1) == rhs.quantity_ref_from(QP2::point_origin);
    else
      return lhs - lhs.absolute_point_origin == rhs - rhs.absolute_point_origin;
  }

  // operator<=>
  template<auto R1, auto PO1, typename Rep1, PointsOfTheSameAbsoluteOrigin<quantity_point<R1, PO1, Rep1>> QP2>
    requires std::three_way_comparable_with<quantity<R1, Rep1>, typename QP2::quantity_type>
  [[nodiscard]] friend constexpr auto operator<=>(const quantity_point<R1, PO1, Rep1>& lhs, const QP2& rhs)
    requires(PO1 == QP2::point_origin) ||
            requires { lhs - lhs.absolute_point_origin <=> rhs - rhs.absolute_point_origin; }
  {
    if constexpr (PO1 == QP2::point_origin)
      return lhs.quantity_ref_from(PO1) <=> rhs.quantity_ref_from(QP2::point_origin);
    else
      return lhs - lhs.absolute_point_origin <=> rhs - rhs.absolute_point_origin;
  }

#if MP_UNITS_HOSTED

  template<typename CharT, typename Traits, auto R, auto PO, typename Rep>
    requires(PO == default_point_origin(R))
  friend std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os,
                                                       const quantity_point<R, PO, Rep>& qp)
    requires requires { os << qp.delta_from_zero(); }
  {
    return os << qp.delta_from_zero();
  }

#endif  // MP_UNITS_HOSTED
};

// Re-expresses a range bound as the point's own quantity type. That conversion is value-preserving
// for every bounded point type the shipped policies can instantiate (they construct the point's
// quantity type from the bound, which the framework only permits when nothing is lost), so the bound
// is reported exactly. A user-defined bounds policy that does not need such a construction may
// declare a bound that only converts by truncating; that one is rounded *inwards*, because a `min`
// rounded towards negative infinity or a `max` rounded towards positive infinity would report
// a range wider than the declared one and admit values outside it.
template<RoundingPolicy Policy, Quantity ToQ, Quantity Q>
[[nodiscard]] constexpr ToQ bound_as(const Q& bound)
{
  if constexpr (std::convertible_to<Q, ToQ>)
    return ToQ{bound};
  else
    return value_cast<ToQ>(bound, Policy{});
}

// The floating-point type a representation is stepped through by one value at a time: the
// representation itself, or the one it wraps (constrained<double>). void when there is none.
template<typename Rep>
[[nodiscard]] consteval auto stepping_type()
{
  if constexpr (std::floating_point<Rep>)
    return std::type_identity<Rep>{};
  else if constexpr (requires { typename representation_underlying_type<Rep>::type; }) {
    using underlying = representation_underlying_type<Rep>::type;
    if constexpr (std::floating_point<underlying>)
      return std::type_identity<underlying>{};
    else
      return std::type_identity<void>{};
  } else
    return std::type_identity<void>{};
}

template<typename Rep>
using stepping_type_t = decltype(stepping_type<Rep>())::type;

// True iff next_after can step T at compile time: an IEEE 754 binary32 or binary64 type, whose
// neighbouring values have neighbouring bit patterns.
template<typename T>
[[nodiscard]] consteval bool is_steppable()
{
  if constexpr (std::floating_point<T>)
    return std::numeric_limits<T>::is_iec559 && (sizeof(T) == 4 || sizeof(T) == 8);
  else
    return false;
}

template<typename T>
constexpr bool steppable = is_steppable<T>();

// The neighbour of a finite x towards positive (up) or negative infinity.
template<typename T>
  requires steppable<T>
[[nodiscard]] constexpr T next_after(T x, bool up)
{
  using bits_type = std::conditional_t<sizeof(T) == 4, std::uint32_t, std::uint64_t>;
  if (x == T{0}) return up ? std::numeric_limits<T>::denorm_min() : -std::numeric_limits<T>::denorm_min();
  auto bits = std::bit_cast<bits_type>(x);
  if ((x > T{0}) == up)
    ++bits;
  else
    --bits;
  return std::bit_cast<T>(bits);
}

// Where min() (Lower) or max() of a point of Q at PO comes from.
enum class point_limit_source : std::uint8_t { none, own_bound, inherited_bound, representation };

template<detail::PointOrigin auto PO, Quantity Q, bool Lower>
[[nodiscard]] consteval point_limit_source limit_source()
{
  constexpr bool rep_limit = Lower ? requires { Q::min(); } : requires { Q::max(); };
  constexpr auto rep_source = rep_limit ? point_limit_source::representation : point_limit_source::none;
  if constexpr (!bounds_exact_in<PO, Q>())
    return point_limit_source::none;
  else if constexpr (HasQuantityBounds<MP_UNITS_NONCONST_TYPE(PO)>) {
    if constexpr (Lower ? requires { PO._bounds_.min; } : requires { PO._bounds_.max; })
      return (Lower ? excludes_min(PO._bounds_) : excludes_max(PO._bounds_)) ? point_limit_source::none
                                                                             : point_limit_source::own_bound;
    else
      return rep_source;
  } else if constexpr (any_ancestor_has_bounds(PO)) {
    constexpr auto bpo = bounds_po_for(PO);
    if constexpr (Lower ? requires { bpo._bounds_.min; } : requires { bpo._bounds_.max; }) {
      if constexpr (Lower ? excludes_min(bpo._bounds_) : excludes_max(bpo._bounds_))
        return point_limit_source::none;
      else if constexpr (treat_as_floating_point<typename Q::rep> && !steppable<stepping_type_t<typename Q::rep>>)
        return point_limit_source::none;
      else
        return point_limit_source::inherited_bound;
    } else
      return rep_source;
  } else
    return rep_source;
}

// The lowest (Lower) or highest value of Q at PO that the bound of PO's nearest bounded ancestor
// accepts. It is translated from that bound in one step, which is exact for a representation that
// is not floating-point. A floating-point one rounds, so the result is then moved one value at a
// time to the last one that the policy's comparison still accepts after the translation that
// enforcement applies.
template<detail::PointOrigin auto PO, Quantity Q, bool Lower>
[[nodiscard]] consteval Q inherited_limit()
{
  constexpr auto bpo = bounds_po_for(PO);
  const auto offset = bounds_offset_in<PO, Q>();
  using translated = decltype(std::declval<const Q&>() + offset);
  const auto accepts = [&](const Q& candidate) {
    if constexpr (Lower)
      return above_lower_bound(translated{candidate + offset}, bpo._bounds_.min);
    else
      return below_upper_bound(translated{candidate + offset}, bpo._bounds_.max);
  };
  Q limit = [&] {
    if constexpr (Lower)
      return Q{bound_in<translated>(bpo._bounds_.min) - offset};
    else
      return Q{bound_in<translated>(bpo._bounds_.max) - offset};
  }();
  if constexpr (treat_as_floating_point<typename Q::rep>) {
    using step_type = stepping_type_t<typename Q::rep>;
    const auto step = [](const Q& value, bool up) {
      const auto next = next_after(static_cast<step_type>(value.numerical_value_in(Q::unit)), up);
      return Q{static_cast<typename Q::rep>(next), Q::reference};
    };
    // Inwards (up for a lower bound) until accepted, then outwards while still accepted.
    while (!accepts(limit)) limit = step(limit, Lower);
    while (accepts(step(limit, !Lower))) limit = step(limit, !Lower);
  }
  return limit;
}

// `type` is the delta of the point `QP` from the point origin `PO`, before it is converted to the
// `quantity_type` of a point measured from `PO`. Measured from another origin, its unit, representation
// type, and quantity specification are the common ones of `QP` and of the displacement of the origins.
// `own_spec_type` is that delta as a quantity of the specification of `QP`: whether a point converts
// implicitly depends on its own specification, not on the one the displacement brings in (a height measured
// from an origin displaced by an altitude stays a height). Both are `void` when there is no such delta, as
// some compilers (e.g. Clang 16) evaluate the `explicit` specifier of a converting constructor, which names
// them, before its constraint.
template<auto PO, typename QP>
struct delta_from_origin_type {
  using type = void;
  using own_spec_type = void;
};

// The origins are compared only when they share an absolute point origin: comparing two relative origins
// of different frames compares their points, which is ill-formed.
template<auto PO, typename QP>
concept PointOfTheSameFrameAs = QuantityPoint<QP> && (detail::same_absolute_point_origins(PO, QP::point_origin));

template<auto PO, typename QP>
  requires PointOfTheSameFrameAs<PO, QP> && (PO == QP::point_origin)
struct delta_from_origin_type<PO, QP> {
  using type = QP::quantity_type;
  using own_spec_type = type;
};

template<auto PO, typename QP>
  requires PointOfTheSameFrameAs<PO, QP> && (!(PO == QP::point_origin)) && requires(const QP& qp) { qp - PO; }
struct delta_from_origin_type<PO, QP> {
  using type = decltype(std::declval<const QP&>() - PO);
  using own_spec_type = quantity<QP::quantity_spec[type::unit], typename type::rep>;
};

template<auto PO, typename QP>
using delta_from_origin_t = delta_from_origin_type<PO, QP>::type;

}  // namespace detail

#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS

namespace detail {

template<PointOrigin PO>
consteval std::string point_origin_pretty_name(PO)
{
  return type_pretty_name<PO>();
}

template<QuantitySpec auto QS>
consteval std::string point_origin_pretty_name(natural_point_origin_<QS>)
{
  return "natural_point_origin<" + pretty_name(QS) + ">";
}

// `mp_units::quantity_point<isq::altitude[m], mean_sea_level>`; the origin is left out when it is the default
// one and the representation type is the default `double`
template<typename QP>
consteval std::string quantity_point_pretty_name()
{
  std::string text = "mp_units::quantity_point<" + pretty_name(QP::reference);
  if constexpr (!std::is_same_v<MP_UNITS_NONCONST_TYPE(QP::point_origin),
                                MP_UNITS_NONCONST_TYPE(default_point_origin(QP::reference))> ||
                !std::is_same_v<typename QP::rep, double>)
    text += ", " + point_origin_pretty_name(QP::point_origin);
  return text + rep_argument_pretty_name<typename QP::rep>() + ">";
}

}  // namespace detail

#endif

MP_UNITS_EXPORT_BEGIN

#if MP_UNITS_HAS_EXPECTED

/**
 * The error returned by @ref quantity_point::try_make for a value that
 * @ref quantity_point::is_within_bounds rejects.
 */
struct bounds_violation {
  // By reference: MSVC 14.51 rejects copying this empty class out of a std::expected in a
  // constant expression as a read of an uninitialized member.
  [[nodiscard]] friend constexpr bool operator==(const bounds_violation&, const bounds_violation&) = default;
};

#endif  // MP_UNITS_HAS_EXPECTED

/**
 * A quantity point
 *
 * An absolute quantity measured from an origin.
 *
 * The origin may limit the values of the point with a bounds policy, its own or one inherited
 * from an origin above it (see @ref absolute_point_origin and @ref relative_point_origin). A policy
 * compares a value with its bounds in the quantity type of the point, so that type has to hold
 * each bound exactly. Otherwise the policy would compare against a rounded bound. A point whose
 * quantity type can't hold a bound offers no constructor from a quantity, no `is_within_bounds`,
 * and no `try_make`:
 *
 * @code{.cpp}
 * inline constexpr struct tape_start final :
 *   absolute_point_origin<isq::length, check_in_range{0.1 * m, 10. * m}> {} tape_start;
 * inline constexpr struct tape_start_f final :
 *   absolute_point_origin<isq::length, check_in_range{0.1f * m, 10.f * m}> {} tape_start_f;
 *
 * quantity_point<isq::length[m], tape_start> p1{0.5 * m, tape_start};              // OK
 * quantity_point<isq::length[m], tape_start_f, float> p2{0.5f * m, tape_start_f};  // OK
 * // quantity_point<isq::length[m], tape_start, float> p3{0.5f * m, tape_start};   // ❌
 * @endcode
 *
 * `p3` doesn't compile because the `double` value of `0.1` isn't a `float` value. A bound with a
 * small integral value, such as `-90. * deg`, is exact in `float`. For a floating-point
 * representation, the bound has to be exact only in its own unit. Scaling it to the unit of the
 * point may round, because the scaling can't be exact in general (0.3048 m per foot has no exact
 * binary form).
 *
 * `std::numeric_limits` is specialized for a quantity point whose representation type has a
 * specialization. Its `min()` and `max()` return
 * @ref min and @ref max of the point and exist only where those do. `lowest()` returns `min()`.
 * For a point without bounds, the other members follow the representation type. Where bounds
 * apply, each of `epsilon()`, `round_error()`, `infinity()`, `quiet_NaN()`, `signaling_NaN()`, and
 * `denorm_min()` is offered only where its value, measured from the origin, lies within the range
 * that the bounds declare by their `min` and `max`. For a floating-point representation:
 *
 * - On a range from zero upwards, as with @ref check_non_negative, `infinity()` is offered, and so
 *   are the positive finite values of `epsilon()`, `round_error()`, and `denorm_min()`.
 * - On `[-10°, 10°]` only those three are, and on `(-∞, 0]` none of the six.
 * - A NaN lies in no range, so `quiet_NaN()` and `signaling_NaN()` are not offered where bounds
 *   apply, even with a policy such as @ref clamp_to_range that would store one.
 *
 * `has_infinity`, `has_quiet_NaN`, and `has_signaling_NaN` are `true` exactly where the matching
 * member is offered and the representation type has that value. `is_iec559` is `false` wherever
 * bounds apply, since a range doesn't hold every value of the format.
 *
 * @tparam R a reference of the quantity point providing all information about quantity properties
 * @tparam PO a type that represents the origin point from which the quantity point is measured from
 * @tparam Rep a type to be used to represent values of a quantity point
 */
template<Reference auto R, PointOriginFor<get_quantity_spec(R)> auto PO = default_point_origin(R),
         RepresentationOf<get_quantity_spec(R)> Rep = double>
class MP_UNITS_DISPLAY_AS(detail::quantity_point_pretty_name) quantity_point : public detail::quantity_point_iface {
public:
  // member types and values
  static constexpr Reference auto reference = R;
  static constexpr QuantitySpec auto quantity_spec = get_quantity_spec(reference);
  // Read through `detail::dimension_of` rather than `get_dimension(quantity_spec)`: the same value, without one
  // accessor instantiation per quantity point type.
  static constexpr Dimension auto dimension = detail::dimension_of<MP_UNITS_NONCONST_TYPE(quantity_spec)>;
#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  // Deprecated in 2.6.0. Ill-formed for a point of a quantity kind, which admits every character. Omitted on
  // MSVC up to 19.52 (see `MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK`).
  [[deprecated(
    "2.6.0: a quantity's character is no longer a value to inspect; ask "
    "`QuantityPointOf<QP, quantity_tensor_order::vector>`, `QuantityPointOf<QP, quantity_field::complex>`, or "
    "another character instead")]] static constexpr quantity_character character =
    detail::definite_character<quantity_spec._character_>();
#endif
  static constexpr Unit auto unit = get_unit(reference);
  static constexpr detail::PointOrigin auto absolute_point_origin = detail::get_absolute_point_origin(PO);
  static constexpr detail::PointOrigin auto point_origin = PO;
  using rep = Rep;
  using quantity_type = quantity<reference, Rep>;

  quantity_type quantity_from_origin_is_an_implementation_detail_;  // needs to be public for a structural type

  // static member functions
  /**
   * Returns the lowest point that the bounds of the origin accept
   *
   * The bounds are those of the origin or, for a relative origin without bounds of its own, those
   * of its nearest bounded ancestor translated into the frame of the point. When there is no lower
   * bound, the function returns the lowest point that the representation type can hold.
   *
   * For a floating-point representation, the translation of an inherited bound rounds. The
   * function then returns the lowest value that the bound of the ancestor accepts, which can
   * differ from the translated bound by the rounding of each offset.
   *
   * Not offered where the bounds exclude their lower end, where the quantity type of the point
   * can't hold a bound exactly, or for an inherited bound with a floating-point representation
   * other than IEEE 754 binary32 or binary64, such as the 80-bit x87 `long double`.
   *
   * @see @ref max for the highest point
   */
  [[nodiscard]] static constexpr quantity_point min()
    requires(detail::limit_source<PO, quantity_type, true>() != detail::point_limit_source::none)
  {
    constexpr auto source = detail::limit_source<PO, quantity_type, true>();
    if constexpr (source == detail::point_limit_source::own_bound) {
      // zero_quantity_t signals a [0, ∞) policy: return the natural zero for this
      // quantity type directly — correct quantity spec, no unit scaling required.
      if constexpr (std::same_as<std::remove_cvref_t<decltype(PO._bounds_.min)>, detail::zero_quantity_t>)
        return {quantity_type::zero(), PO};
      else
        return {detail::bound_as<rounded_up_t, quantity_type>(detail::bound_value(PO._bounds_.min)), PO};
    } else if constexpr (source == detail::point_limit_source::inherited_bound) {
      constexpr quantity_type limit = detail::inherited_limit<PO, quantity_type, true>();
      return {limit, PO};
    } else {
      return {quantity_type::min(), PO};
    }
  }

  /**
   * Returns the highest point that the bounds of the origin accept
   *
   * The counterpart of @ref min for the upper bound. The bound comes from the same origin, and its
   * translation rounds in the same way. When there is no upper bound, as with
   * @ref check_non_negative, the function returns the highest point that the representation type
   * can hold.
   *
   * Not offered under the conditions stated for @ref min, here for the upper end. A
   * @ref wrap_to_range policy always excludes its maximum, so a point with that policy has no
   * `max()`.
   *
   * @see @ref min for the lowest point
   */
  [[nodiscard]] static constexpr quantity_point max()
    requires(detail::limit_source<PO, quantity_type, false>() != detail::point_limit_source::none)
  {
    constexpr auto source = detail::limit_source<PO, quantity_type, false>();
    if constexpr (source == detail::point_limit_source::own_bound)
      return {detail::bound_as<rounded_down_t, quantity_type>(detail::bound_value(PO._bounds_.max)), PO};
    else if constexpr (source == detail::point_limit_source::inherited_bound) {
      constexpr quantity_type limit = detail::inherited_limit<PO, quantity_type, false>();
      return {limit, PO};
    } else
      return {quantity_type::max(), PO};
  }

  [[nodiscard]] static constexpr quantity_point zero()
    requires(PO == default_point_origin(R)) && requires { quantity_type::zero(); }
  {
    return {quantity_type::zero(), PO};
  }

  /**
   * Tells whether constructing `quantity_point{q, po}` would pass the bounds of the point's origin.
   *
   * `q` is converted to `quantity_type` and passed to the `bool operator()` of the bounds policy that
   * construction enforces. That is the policy of `point_origin` or, for a relative origin without
   * bounds of its own, the policy of its nearest bounded ancestor, with `q` translated into that
   * ancestor's frame. Origins further up are not tested, and construction does not apply their
   * policies either. The compile-time nesting check places the enforced bounds within theirs, up to
   * the rounding described in @ref relative_point_origin. No point is constructed, so a rejected value neither calls
   * the representation's violation handler nor violates a precondition.
   *
   * The conversion to `quantity_type` comes first, as in the constructor, so an integral narrowing
   * conversion happens before the test. The representation type does that conversion and the
   * translation into the frame of an ancestor. One that checks its own arithmetic, such as
   * `utility::safe_int`, can still throw or terminate there.
   *
   * Offered when the enforced bounds policy is a checking policy, such as @ref check_in_range,
   * @ref check_non_negative, or a user-defined policy whose `operator()` returns `bool`. Also offered
   * when the point has no bounds, where it always returns `true`. An adjusting policy, such as
   * @ref clamp_to_range, replaces an out-of-range value instead of rejecting it, so the function is not
   * offered for it.
   *
   * @see @ref try_make for the same test returning the constructed point
   */
  template<typename FwdQ, QuantityOf<quantity_spec> Q = std::remove_cvref_t<FwdQ>>
    requires(detail::bounds_exact_in<PO, quantity_type>()) && (detail::enforced_bounds_check<PO, quantity_type>()) &&
            std::constructible_from<quantity_type, FwdQ>
  [[nodiscard]] static constexpr bool is_within_bounds(FwdQ&& q, decltype(PO))
  {
    return detail::bounds_contain<PO>(quantity_type{std::forward<FwdQ>(q)});
  }

  template<typename FwdQ, QuantityOf<quantity_spec> Q = std::remove_cvref_t<FwdQ>>
    requires(detail::bounds_exact_in<PO, quantity_type>()) && (detail::enforced_bounds_check<PO, quantity_type>()) &&
            std::constructible_from<quantity_type, FwdQ> && (PO == default_point_origin(R))
  [[nodiscard]] static constexpr bool is_within_bounds(FwdQ&& q)
  {
    return detail::bounds_contain<PO>(quantity_type{std::forward<FwdQ>(q)});
  }

  /**
   * Tells whether converting `qp` with `quantity_point{qp}` would pass the bounds of the point's origin.
   *
   * The value tested is the one the selected converting constructor stores: `qp` measured from
   * `point_origin`, for a point from the same absolute origin, projected with `frame_projection` for a
   * point from another absolute origin, or imported for a point-like type. It is then tested as by the
   * overload taking a quantity and an origin.
   *
   * Offered under the same conditions as that overload. For a point from another absolute origin, it
   * also requires that no checking policy applies to the point that the projection returns, nor to the
   * point that it is given unless `qp` is measured from its absolute origin. A checking policy there
   * would report a rejected value as a precondition violation or through a handler, instead of
   * returning `false`. It doesn't cover anything the projection does itself.
   */
  template<typename QP>
    requires(QuantityPoint<QP> || detail::QuantityPointLike<QP>) && (!std::same_as<QP, quantity_point>) &&
            std::constructible_from<quantity_point, const QP&> && (detail::bounds_exact_in<PO, quantity_type>()) &&
            (detail::enforced_bounds_check<PO, quantity_type>()) &&
            (!QuantityPoint<QP> || QuantityPointOf<QP, absolute_point_origin> ||
             detail::projection_checks_no_bounds<QP, absolute_point_origin>())
  [[nodiscard]] static constexpr bool is_within_bounds(const QP& qp)
  {
    return detail::bounds_contain<PO>(quantity_from_any_point(qp));
  }

#if MP_UNITS_HAS_EXPECTED
  /**
   * Constructs `quantity_point{q, po}`, or returns @ref bounds_violation for a value that
   * @ref is_within_bounds rejects. The overload without an origin takes a quantity at the default
   * origin, and the overload taking a point of another type or a point-like value constructs
   * `quantity_point{qp}`.
   *
   * The value is converted and tested once. A rejected value is never stored, and a value that passes
   * is stored without being tested again. This makes it the wide-contract counterpart of the
   * constructor, whose precondition a rejected value violates when the representation has no
   * `constraint_violation_handler`. The same function can be written over `std::optional` or another
   * error type from @ref is_within_bounds and the constructor. The constructor then tests the value a
   * second time, and a point from another absolute origin is projected again. Available where
   * `<expected>` is.
   *
   * @see @ref is_within_bounds for the test alone
   */
  template<typename FwdQ>
    requires requires(const FwdQ& q) { is_within_bounds(q, PO); } &&
             std::constructible_from<quantity_point, FwdQ, decltype(PO)>
  [[nodiscard]] static constexpr std::expected<quantity_point, bounds_violation> try_make(FwdQ&& q, decltype(PO))
  {
    return stored_if_within_bounds(quantity_type{std::forward<FwdQ>(q)});
  }

  template<typename FwdQ, QuantityOf<quantity_spec> Q = std::remove_cvref_t<FwdQ>>
    requires requires(const FwdQ& q) { is_within_bounds(q); } && std::constructible_from<quantity_point, FwdQ>
  [[nodiscard]] static constexpr std::expected<quantity_point, bounds_violation> try_make(FwdQ&& q)
  {
    return stored_if_within_bounds(quantity_type{std::forward<FwdQ>(q)});
  }

  template<typename QP>
    requires(QuantityPoint<QP> || detail::QuantityPointLike<QP>) && requires(const QP& qp) { is_within_bounds(qp); }
  [[nodiscard]] static constexpr std::expected<quantity_point, bounds_violation> try_make(const QP& qp)
  {
    return stored_if_within_bounds(quantity_from_any_point(qp));
  }
#endif

  // construction and assignment
  /**
   * Default-constructs a point whose origin has no bounds, as its representation type is.
   *
   * Default-initialization, as in `quantity_point p;`, leaves the delta from the origin
   * indeterminate for a representation such as `double`. Value-initialization, as in
   * `quantity_point{}`, stores a zero delta, which is the origin itself.
   */
  [[nodiscard]] quantity_point()
    requires(!detail::any_ancestor_has_bounds(PO))
  = default;

  /**
   * Default-constructs a point whose origin has bounds, own or inherited, at the origin itself.
   *
   * Default-initialization and value-initialization both store a zero delta, which is the origin
   * itself, so a bounded point never holds an indeterminate value. The constructor
   * is offered only where the origin lies within the range of the policy.
   */
  [[nodiscard]] constexpr quantity_point()
    requires(detail::any_ancestor_has_bounds(PO) && detail::bounds_orderable<PO, quantity_type>() &&
             detail::origin_within_bounds<PO, quantity_type>())
      : quantity_from_origin_is_an_implementation_detail_(quantity_type::zero())
  {
  }

  template<typename FwdQ, QuantityOf<quantity_spec> Q = std::remove_cvref_t<FwdQ>>
    requires std::constructible_from<quantity_type, FwdQ> && (point_origin == default_point_origin(R)) &&
             (detail::bounds_orderable<PO, quantity_type>()) && (detail::bounds_exact_in<PO, quantity_type>())
  [[nodiscard]] constexpr explicit quantity_point(FwdQ&& q)
    MP_UNITS_PRE_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(quantity_type{q})) :
      quantity_from_origin_is_an_implementation_detail_(
        detail::enforce_bounds<point_origin>(quantity_type{std::forward<FwdQ>(q)}))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(
      detail::bounds_precondition<point_origin>(quantity_from_origin_is_an_implementation_detail_));
  }

  template<typename FwdQ, QuantityOf<quantity_spec> Q = std::remove_cvref_t<FwdQ>>
    requires std::constructible_from<quantity_type, FwdQ> && (detail::bounds_orderable<PO, quantity_type>()) &&
             (detail::bounds_exact_in<PO, quantity_type>())
  [[nodiscard]] constexpr quantity_point(FwdQ&& q, decltype(PO))
    MP_UNITS_PRE_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(quantity_type{q})) :
      quantity_from_origin_is_an_implementation_detail_(
        detail::enforce_bounds<point_origin>(quantity_type{std::forward<FwdQ>(q)}))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(
      detail::bounds_precondition<point_origin>(quantity_from_origin_is_an_implementation_detail_));
  }

  template<typename FwdQ, detail::PointOrigin PO2, Quantity Q = std::remove_cvref_t<FwdQ>>
    requires PointOriginFor<PO2, Q::quantity_spec> && std::constructible_from<quantity_type, FwdQ> &&
             detail::SameAbsolutePointOriginAs<PO2, PO> &&
             (detail::bounds_exact_in<PO2{}, quantity<Q::reference, typename Q::rep>>()) &&
             (detail::bounds_orderable<PO, quantity_type>()) && (detail::bounds_exact_in<PO, quantity_type>())
  [[nodiscard]] constexpr quantity_point(FwdQ&& q, PO2) :
      quantity_point(
        quantity_point<std::remove_reference_t<Q>::reference, PO2{}, typename std::remove_reference_t<Q>::rep>{
          std::forward<FwdQ>(q), PO2{}})
  {
  }

  // Both the delta from the new origin and the point's own delta must convert: the displacement of
  // the origins widens the first to the origins' quantity, which alone would let a width become a
  // height just by being measured from another origin.
  template<QuantityPointOf<absolute_point_origin> QP>
    requires std::constructible_from<quantity_type, detail::delta_from_origin_t<point_origin, QP>> &&
             std::constructible_from<quantity_type,
                                     typename detail::delta_from_origin_type<point_origin, QP>::own_spec_type>
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  [[nodiscard]] constexpr explicit(
    !std::convertible_to<typename detail::delta_from_origin_type<point_origin, QP>::own_spec_type, quantity_type>)
    quantity_point(const QP& qp)
      MP_UNITS_PRE_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(quantity_from_point(qp))) :
      quantity_from_origin_is_an_implementation_detail_(detail::enforce_bounds<point_origin>(quantity_from_point(qp)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(
      detail::bounds_precondition<point_origin>(quantity_from_origin_is_an_implementation_detail_));
  }

  template<QuantityPoint QP>
    requires(!QuantityPointOf<QP, absolute_point_origin>) && requires(const QP& src) {
      { src.point_for(absolute_point_origin) } -> QuantityPointOf<absolute_point_origin>;
      quantity_type{src.point_for(absolute_point_origin) - point_origin};
    }
  [[nodiscard]] constexpr explicit quantity_point(const QP& qp)
    MP_UNITS_PRE_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(quantity_from_projected_point(qp))) :
      quantity_from_origin_is_an_implementation_detail_(
        detail::enforce_bounds<point_origin>(quantity_from_projected_point(qp)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(
      detail::bounds_precondition<point_origin>(quantity_from_origin_is_an_implementation_detail_));
  }

  template<detail::QuantityPointLike QP>
    requires(quantity_point_like_traits<QP>::point_origin == point_origin) &&
            std::constructible_from<quantity_type, quantity<quantity_point_like_traits<QP>::reference,
                                                            typename quantity_point_like_traits<QP>::rep>>
  [[nodiscard]] constexpr explicit(
    quantity_point_like_traits<QP>::explicit_import ||
    !std::convertible_to<
      quantity<quantity_point_like_traits<QP>::reference, typename quantity_point_like_traits<QP>::rep>, quantity_type>)
    // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
    quantity_point(const QP& qp)
      MP_UNITS_PRE_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(quantity_from_point_like(qp))) :
      quantity_from_origin_is_an_implementation_detail_(
        detail::enforce_bounds<point_origin>(quantity_from_point_like(qp)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(
      detail::bounds_precondition<point_origin>(quantity_from_origin_is_an_implementation_detail_));
  }

  template<detail::SameAbsolutePointOriginAs<absolute_point_origin> NewPO>
    requires requires(const quantity_point qp) { qp - NewPO{}; }
  [[nodiscard]] constexpr QuantityPointOf<(NewPO{})> auto point_for(NewPO new_origin) const
  {
    if constexpr (std::is_same_v<NewPO, MP_UNITS_NONCONST_TYPE(point_origin)>)
      return *this;
    else {
      // The offset of an origin may have a plain representation, so `*this - new_origin` can yield the
      // underlying type of a wrapper such as `constrained`. The point then keeps Rep, and with it the
      // violation handler of Rep. Any other change of representation, such as an integral promotion,
      // still happens.
      const auto delta = *this - new_origin;
      using delta_type = std::remove_cvref_t<decltype(delta)>;
      using same_rep = quantity_point<delta_type::reference, NewPO{}, Rep>;
      if constexpr (detail::UnderlyingRepresentationOf<typename delta_type::rep, Rep> &&
                    std::constructible_from<same_rep, delta_type, NewPO>)
        return same_rep{delta, new_origin};
      else
        return ::mp_units::quantity_point{delta, new_origin};
    }
  }

  template<detail::PointOrigin NewPO, typename... Args>
    requires detail::HasFrameProjection<absolute_point_origin, detail::get_absolute_point_origin(NewPO{})> &&
             requires(quantity_point<reference, absolute_point_origin, Rep> at_src, Args... args) {
               {
                 frame_projection<absolute_point_origin, detail::get_absolute_point_origin(NewPO{})>(at_src, args...)
               } -> QuantityPointOf<detail::get_absolute_point_origin(NewPO{})>;
             }
  [[nodiscard]] constexpr QuantityPointOf<(NewPO{})> auto point_for(NewPO new_origin, Args&&... args) const
  {
    auto at_src = point_for(absolute_point_origin);
    constexpr detail::PointOrigin auto abs_tgt = detail::get_absolute_point_origin(NewPO{});
    auto at_tgt = frame_projection<absolute_point_origin, abs_tgt>(at_src, std::forward<Args>(args)...);
    if constexpr (std::is_same_v<NewPO, MP_UNITS_NONCONST_TYPE(abs_tgt)>)
      return at_tgt;
    else
      return at_tgt.point_for(new_origin);
  }

  // data access
  template<detail::PointOrigin PO2>
    requires(PO2{} == point_origin)
  [[nodiscard]] constexpr quantity_type& quantity_ref_from(PO2) & noexcept
  {
    return quantity_from_origin_is_an_implementation_detail_;
  }

  template<detail::PointOrigin PO2>
    requires(PO2{} == point_origin)
  [[nodiscard]] constexpr const quantity_type& quantity_ref_from(PO2) const& noexcept
  {
    return quantity_from_origin_is_an_implementation_detail_;
  }

  template<detail::PointOrigin PO2>
    requires(PO2{} == point_origin)
  constexpr const quantity_type&& quantity_ref_from(PO2) const&& noexcept
#if MP_UNITS_HAS_DELETED_FUNCTION_MESSAGE
    = delete ("Can't form a reference to a temporary");
#else
    = delete;
#endif

  template<detail::OriginRelatedTo<PO> PO2>
    requires requires(const quantity_point qp) { qp - PO2{}; }
  [[nodiscard]] constexpr Quantity auto delta_from(PO2) const
  {
    return *this - PO2{};
  }

  template<detail::PointsOfTheSameAbsoluteOrigin<quantity_point> QP>
    requires requires(const quantity_point self, const QP& other) { self - other; }
  [[nodiscard]] constexpr Quantity auto delta_from(const QP& qp) const
  {
    return *this - qp;
  }

  [[nodiscard]] constexpr const quantity_type& delta_from_zero() const noexcept
    requires detail::MeasuredFromNaturalOrigin<R, PO>
  {
    return quantity_ref_from(PO);
  }

  template<detail::OriginRelatedTo<PO> PO2>
    requires requires(const quantity_point qp) { qp - PO2{}; }
  [[deprecated("2.6.0: Use `delta_from` instead")]] [[nodiscard]] constexpr Quantity auto quantity_from(PO2 po) const
  {
    return delta_from(po);
  }

  template<detail::PointsOfTheSameAbsoluteOrigin<quantity_point> QP>
    requires requires(const quantity_point self, const QP& other) { self - other; }
  [[deprecated("2.6.0: Use `delta_from` instead")]] [[nodiscard]] constexpr Quantity auto quantity_from(
    const QP& qp) const
  {
    return delta_from(qp);
  }

  [[deprecated("2.6.0: Use `delta_from_zero` instead")]] [[nodiscard]] constexpr const quantity_type&
  quantity_from_zero() const noexcept
    requires(PO == default_point_origin(R))
  {
    return delta_from_zero();
  }

  // Extracts the numerical value of the point on the scale of `U` (measured from the default
  // point origin of that unit). This is the exact inverse of `point<U>(value)` and is provided
  // only for points that use `default_point_origin(R)` - the same condition under which text
  // output and `delta_from_zero()` are available. Points with a custom origin have no unique
  // numerical representation, so their value must be requested from an explicit origin via
  // `delta_from(origin).numerical_value_in(U)`.
  template<UnitOf<quantity_spec> U>
    requires detail::ReadableInUnit<R, PO, U{}> && detail::ConvertibleOrigin<R, PO, Rep, U{}> &&
             requires(const detail::conversion_source<R, PO, Rep, U{}>& q) { q.in(U{}); }
  [[nodiscard]] constexpr RepresentationOf<quantity_spec> auto numerical_value_in(U) const
  {
    return in(U{}).delta_from_zero().numerical_value_in(U{});
  }

  template<UnitOf<quantity_spec> U, detail::RoundingPolicy Policy>
    requires detail::ReadableInUnit<R, PO, U{}> && detail::ConvertibleOrigin<R, PO, Rep, U{}> &&
             requires(const detail::conversion_source<R, PO, Rep, U{}>& q, Policy policy) { q.in(U{}, policy); }
  [[nodiscard]] constexpr RepresentationOf<quantity_spec> auto numerical_value_in(U, Policy policy) const
  {
    return in(U{}, policy).delta_from_zero().numerical_value_in(U{});
  }

  // Not `noexcept`, unlike the overloads above: converting to `ToRep` may throw, as a checked
  // representation does on overflow.
  template<RepresentationOf<quantity_spec> ToRep, UnitOf<quantity_spec> U>
    requires detail::ReadableInUnit<R, PO, U{}> && detail::ConvertibleOrigin<R, PO, Rep, U{}> &&
             requires(const detail::conversion_source<R, PO, Rep, U{}>& q) { q.template in<ToRep>(U{}); }
  [[nodiscard]] constexpr RepresentationOf<quantity_spec> auto numerical_value_in(U) const
  {
    return in<ToRep>(U{}).delta_from_zero().numerical_value_in(U{});
  }

  template<RepresentationOf<quantity_spec> ToRep, UnitOf<quantity_spec> U, detail::RoundingPolicy Policy>
    requires detail::ReadableInUnit<R, PO, U{}> && detail::ConvertibleOrigin<R, PO, Rep, U{}> &&
             requires(const detail::conversion_source<R, PO, Rep, U{}>& q, Policy policy) {
               q.template in<ToRep>(U{}, policy);
             }
  [[nodiscard]] constexpr RepresentationOf<quantity_spec> auto numerical_value_in(U, Policy policy) const
  {
    return in<ToRep>(U{}, policy).delta_from_zero().numerical_value_in(U{});
  }

  template<UnitOf<quantity_spec> U>
    requires detail::ReadableInUnit<R, PO, U{}> && detail::ConvertibleOrigin<R, PO, Rep, U{}> &&
             requires(const detail::conversion_source<R, PO, Rep, U{}>& q) { q.in(U{}, truncated); }
  [[deprecated(
    "2.6.0: use `numerical_value_in(unit, policy)` with a rounding policy (e.g. `truncated`) "
    "instead")]] [[nodiscard]] constexpr RepresentationOf<quantity_spec> auto force_numerical_value_in(U) const
  {
    return numerical_value_in(U{}, truncated);
  }

private:
  template<UnitOf<quantity_spec> ToU, std::invocable<quantity_type> ConvertFn>
  [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto in_impl(ToU, ConvertFn convert) const
  {
    if constexpr (detail::ReanchoringConversion<R, PO, ToU{}>) {
      return ::mp_units::quantity_point{
        convert(quantity_ref_from(point_origin) +
                detail::reanchoring_offset<PO, detail::in_target_origin<R, PO, ToU{}>(), ToU{}, Rep>()),
        detail::in_target_origin<R, PO, ToU{}>()};
    } else {
      return ::mp_units::quantity_point{convert(quantity_ref_from(point_origin)), point_origin};
    }
  }

public:
  // unit conversions
  template<UnitOf<quantity_spec> ToU>
    requires detail::ConvertibleOrigin<R, PO, Rep, ToU{}> &&
             requires(const detail::conversion_source<R, PO, Rep, ToU{}>& q) { q.in(ToU{}); }
  [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto in(ToU) const
  {
    return in_impl(ToU{}, [](const auto& q) { return q.in(ToU{}); });
  }

  template<RepresentationOf<quantity_spec> ToRep>
    requires detail::RepConstructibleFrom<ToRep, rep>
  [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto in() const
  {
    return ::mp_units::quantity_point{quantity_ref_from(point_origin).template in<ToRep>(), point_origin};
  }

  template<RepresentationOf<quantity_spec> ToRep, UnitOf<quantity_spec> ToU>
    requires detail::ConvertibleOrigin<R, PO, Rep, ToU{}> &&
             requires(const detail::conversion_source<R, PO, Rep, ToU{}>& q) { q.template in<ToRep>(ToU{}); }
  [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto in(ToU) const
  {
    return in_impl(ToU{}, [](const auto& q) { return q.template in<ToRep>(ToU{}); });
  }

  template<UnitOf<quantity_spec> ToU, detail::RoundingPolicy Policy>
    requires detail::ConvertibleOrigin<R, PO, Rep, ToU{}> &&
             requires(const detail::conversion_source<R, PO, Rep, ToU{}>& q, Policy policy) { q.in(ToU{}, policy); }
  [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto in(ToU, Policy policy) const
  {
    return in_impl(ToU{}, [policy](const auto& q) { return q.in(ToU{}, policy); });
  }

  template<RepresentationOf<quantity_spec> ToRep, detail::RoundingPolicy Policy>
    requires std::constructible_from<ToRep, rep> && detail::ValidRoundingPolicyFor<Policy, rep, ToRep>
  [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto in(Policy policy) const
  {
    return ::mp_units::quantity_point{quantity_ref_from(point_origin).template in<ToRep>(policy), point_origin};
  }

  template<RepresentationOf<quantity_spec> ToRep, UnitOf<quantity_spec> ToU, detail::RoundingPolicy Policy>
    requires detail::ConvertibleOrigin<R, PO, Rep, ToU{}> &&
             requires(const detail::conversion_source<R, PO, Rep, ToU{}>& q, Policy policy) {
               q.template in<ToRep>(ToU{}, policy);
             }
  [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto in(ToU, Policy policy) const
  {
    return in_impl(ToU{}, [policy](const auto& q) { return q.template in<ToRep>(ToU{}, policy); });
  }

  template<UnitOf<quantity_spec> ToU>
    requires detail::ConvertibleOrigin<R, PO, Rep, ToU{}> &&
             requires(const detail::conversion_source<R, PO, Rep, ToU{}>& q) { q.in(ToU{}, truncated); }
  [[deprecated(
    "2.6.0: use `in(unit, policy)` with a rounding policy (e.g. `truncated`) "
    "instead")]] [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto force_in(ToU) const
  {
    return in(ToU{}, truncated);
  }

  template<RepresentationOf<quantity_spec> ToRep>
    requires std::constructible_from<ToRep, rep>
  [[deprecated("2.6.0: use `in<Rep>(policy)` with a rounding policy (e.g. `truncated`) instead")]] [[nodiscard]]
  constexpr QuantityPointOf<quantity_spec> auto force_in() const
  {
    return in<ToRep>(truncated);
  }

  template<RepresentationOf<quantity_spec> ToRep, UnitOf<quantity_spec> ToU>
    requires detail::ConvertibleOrigin<R, PO, Rep, ToU{}> &&
             requires(const detail::conversion_source<R, PO, Rep, ToU{}>& q) { q.template in<ToRep>(ToU{}, truncated); }
  [[deprecated(
    "2.6.0: use `in<Rep>(unit, policy)` with a rounding policy (e.g. `truncated`) "
    "instead")]] [[nodiscard]] constexpr QuantityPointOf<quantity_spec> auto force_in(ToU) const
  {
    return in<ToRep>(ToU{}, truncated);
  }

  // conversion operators
  template<typename QP_, detail::QuantityPointLike QP = std::remove_cvref_t<QP_>>
    requires(point_origin == quantity_point_like_traits<QP>::point_origin) &&
            std::convertible_to<quantity_type, quantity<quantity_point_like_traits<QP>::reference,
                                                        typename quantity_point_like_traits<QP>::rep>>
  [[nodiscard]] explicit(
    quantity_point_like_traits<QP>::explicit_export ||
    !std::convertible_to<quantity_type, quantity<quantity_point_like_traits<QP>::reference,
                                                 typename quantity_point_like_traits<QP>::rep>>) constexpr
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  operator QP_() const& noexcept(
    noexcept(quantity_point_like_traits<QP>::from_numerical_value(
      quantity_from_origin_is_an_implementation_detail_.numerical_value_is_an_implementation_detail_)) &&
    std::is_nothrow_copy_constructible_v<rep>)
  {
    return quantity_point_like_traits<QP>::from_numerical_value(
      quantity_from_origin_is_an_implementation_detail_.numerical_value_is_an_implementation_detail_);
  }

  template<typename QP_, detail::QuantityPointLike QP = std::remove_cvref_t<QP_>>
    requires(point_origin == quantity_point_like_traits<QP>::point_origin) &&
            std::convertible_to<quantity_type, quantity<quantity_point_like_traits<QP>::reference,
                                                        typename quantity_point_like_traits<QP>::rep>>
  [[nodiscard]] explicit(
    quantity_point_like_traits<QP>::explicit_export ||
    !std::convertible_to<quantity_type, quantity<quantity_point_like_traits<QP>::reference,
                                                 typename quantity_point_like_traits<QP>::rep>>) constexpr
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  operator QP_() && noexcept(
    noexcept(quantity_point_like_traits<QP>::from_numerical_value(
      quantity_from_origin_is_an_implementation_detail_.numerical_value_is_an_implementation_detail_)) &&
    std::is_nothrow_move_constructible_v<rep>)
  {
    return quantity_point_like_traits<QP>::from_numerical_value(
      std::move(quantity_from_origin_is_an_implementation_detail_).numerical_value_is_an_implementation_detail_);
  }

  // member unary operators
  constexpr quantity_point& operator++() &
    requires requires { ++quantity_from_origin_is_an_implementation_detail_; }
  MP_UNITS_PRE_CONSTEVAL_HACK(
    detail::bounds_precondition<point_origin>(detail::incremented(quantity_from_origin_is_an_implementation_detail_)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(
      detail::incremented(quantity_from_origin_is_an_implementation_detail_)));
    quantity_from_origin_is_an_implementation_detail_ =
      detail::enforce_bounds<point_origin>(detail::incremented(quantity_from_origin_is_an_implementation_detail_));
    return *this;
  }

  [[nodiscard]] constexpr quantity_point operator++(int)
    requires requires { quantity_from_origin_is_an_implementation_detail_++; }
  MP_UNITS_PRE_CONSTEVAL_HACK(
    detail::bounds_precondition<point_origin>(detail::incremented(quantity_from_origin_is_an_implementation_detail_)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(
      detail::incremented(quantity_from_origin_is_an_implementation_detail_)));
    auto old_quantity = quantity_from_origin_is_an_implementation_detail_;
    quantity_from_origin_is_an_implementation_detail_ =
      detail::enforce_bounds<point_origin>(detail::incremented(quantity_from_origin_is_an_implementation_detail_));
    return {old_quantity, PO};
  }

  constexpr quantity_point& operator--() &
    requires requires { --quantity_from_origin_is_an_implementation_detail_; }
  MP_UNITS_PRE_CONSTEVAL_HACK(
    detail::bounds_precondition<point_origin>(detail::decremented(quantity_from_origin_is_an_implementation_detail_)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(
      detail::decremented(quantity_from_origin_is_an_implementation_detail_)));
    quantity_from_origin_is_an_implementation_detail_ =
      detail::enforce_bounds<point_origin>(detail::decremented(quantity_from_origin_is_an_implementation_detail_));
    return *this;
  }

  [[nodiscard]] constexpr quantity_point operator--(int)
    requires requires { quantity_from_origin_is_an_implementation_detail_--; }
  MP_UNITS_PRE_CONSTEVAL_HACK(
    detail::bounds_precondition<point_origin>(detail::decremented(quantity_from_origin_is_an_implementation_detail_)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(
      detail::decremented(quantity_from_origin_is_an_implementation_detail_)));
    auto old_quantity = quantity_from_origin_is_an_implementation_detail_;
    quantity_from_origin_is_an_implementation_detail_ =
      detail::enforce_bounds<point_origin>(detail::decremented(quantity_from_origin_is_an_implementation_detail_));
    return {old_quantity, PO};
  }

  // compound assignment operators
  template<auto R2, typename Rep2>
    requires(mp_units::utility::implicitly_convertible(get_quantity_spec(R2), quantity_spec)) &&
            detail::ImplicitConversion<get_unit(R2), Rep2, unit, rep> &&
            requires(const quantity_type q) { quantity_from_origin_is_an_implementation_detail_ += q; }
            constexpr quantity_point& operator+=(const quantity<R2, Rep2>& q) &
            MP_UNITS_PRE_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(
              detail::added(quantity_from_origin_is_an_implementation_detail_, q)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(
      detail::bounds_precondition<point_origin>(detail::added(quantity_from_origin_is_an_implementation_detail_, q)));
    quantity_from_origin_is_an_implementation_detail_ =
      detail::enforce_bounds<point_origin>(detail::added(quantity_from_origin_is_an_implementation_detail_, q));
    return *this;
  }

  template<auto R2, typename Rep2>
    requires(mp_units::utility::implicitly_convertible(get_quantity_spec(R2), quantity_spec)) &&
            detail::ImplicitConversion<get_unit(R2), Rep2, unit, rep> &&
            requires(const quantity_type q) { quantity_from_origin_is_an_implementation_detail_ -= q; }
            constexpr quantity_point& operator-=(const quantity<R2, Rep2>& q) &
            MP_UNITS_PRE_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(
              detail::subtracted(quantity_from_origin_is_an_implementation_detail_, q)))
  {
    MP_UNITS_EXPECTS_CONSTEVAL_HACK(detail::bounds_precondition<point_origin>(
      detail::subtracted(quantity_from_origin_is_an_implementation_detail_, q)));
    quantity_from_origin_is_an_implementation_detail_ =
      detail::enforce_bounds<point_origin>(detail::subtracted(quantity_from_origin_is_an_implementation_detail_, q));
    return *this;
  }

private:
  // The value each converting constructor stores, shared by its precondition and its initializer.
  template<QuantityPointOf<absolute_point_origin> QP>
  [[nodiscard]] static constexpr quantity_type quantity_from_point(const QP& qp)
  {
    if constexpr (point_origin == QP::point_origin)
      return quantity_type{qp.quantity_ref_from(point_origin)};
    else
      return quantity_type{qp - point_origin};
  }

  // The projection stops at the absolute origin of this point, and the delta is measured from
  // point_origin there. The bounds of point_origin are then applied only by the caller, and not also by
  // a point constructed at point_origin before it.
  template<QuantityPoint QP>
  [[nodiscard]] static constexpr quantity_type quantity_from_projected_point(const QP& qp)
  {
    return quantity_type{qp.point_for(absolute_point_origin) - point_origin};
  }

  // Stores a value that try_make has already tested against the bounds of the origin, if there are any,
  // without testing it again.
  struct unchecked_t {};
  constexpr quantity_point(unchecked_t, const quantity_type& q) : quantity_from_origin_is_an_implementation_detail_(q)
  {
  }

#if MP_UNITS_HAS_EXPECTED
  [[nodiscard]] static constexpr std::expected<quantity_point, bounds_violation> stored_if_within_bounds(
    const quantity_type& v)
  {
    if (!detail::bounds_contain<PO>(v)) return std::unexpected(bounds_violation{});
    return quantity_point{unchecked_t{}, v};
  }
#endif

  // The value that the converting constructor selected by `quantity_point{qp}` stores.
  template<typename QP>
  [[nodiscard]] static constexpr quantity_type quantity_from_any_point(const QP& qp)
  {
    if constexpr (QuantityPointOf<QP, absolute_point_origin>)
      return quantity_from_point(qp);
    else if constexpr (QuantityPoint<QP>)
      return quantity_from_projected_point(qp);
    else
      return quantity_from_point_like(qp);
  }

  template<detail::QuantityPointLike QP>
  [[nodiscard]] static constexpr quantity_type quantity_from_point_like(const QP& qp)
  {
    return quantity_type{quantity_point_like_traits<QP>::to_numerical_value(qp),
                         get_unit(quantity_point_like_traits<QP>::reference)};
  }
};

// CTAD
// The representation type is spelled through a defaulted template parameter so that Clang
// diagnostics show the plain type rather than `typename Q::rep` (see the `quantity` guides).
#if MP_UNITS_QUANTITY_POINT_CTAD_HACK
template<QuantityPoint QP, typename Rep = QP::rep>
quantity_point(QP qp) -> quantity_point<QP::reference, QP::point_origin, Rep>;
#endif

template<Quantity Q, typename Rep = Q::rep>
quantity_point(Q q) -> quantity_point<Q::reference, default_point_origin(Q::reference), Rep>;

template<Quantity Q, PointOriginFor<Q::quantity_spec> PO, typename Rep = Q::rep>
quantity_point(Q q, PO) -> quantity_point<Q::reference, PO{}, Rep>;

template<detail::QuantityPointLike QP, typename Rep = quantity_point_like_traits<QP>::rep>
quantity_point(QP)
  -> quantity_point<quantity_point_like_traits<QP>::reference, quantity_point_like_traits<QP>::point_origin, Rep>;


MP_UNITS_EXPORT_END

}  // namespace mp_units

template<auto R, auto PO, typename Rep>
  requires std::numeric_limits<Rep>::is_specialized
class std::numeric_limits<mp_units::quantity_point<R, PO, Rep>> : public std::numeric_limits<Rep> {
  using quantity_limits = std::numeric_limits<mp_units::quantity<R, Rep>>;

public:
  static constexpr mp_units::quantity_point<R, PO, Rep> min() noexcept
    requires requires { mp_units::quantity_point<R, PO, Rep>::min(); }
  {
    return mp_units::quantity_point<R, PO, Rep>::min();
  }

  static constexpr mp_units::quantity_point<R, PO, Rep> max() noexcept
    requires requires { mp_units::quantity_point<R, PO, Rep>::max(); }
  {
    return mp_units::quantity_point<R, PO, Rep>::max();
  }

  // The lowest value of a point is its min(): the lower bound of its origin or of its nearest bounded
  // ancestor, or the lowest value of the representation without one.
  static constexpr mp_units::quantity_point<R, PO, Rep> lowest() noexcept
    requires requires { mp_units::quantity_point<R, PO, Rep>::min(); }
  {
    return min();
  }

  // The members below construct a special value of the representation as a point. Each is offered only
  // where its value lies within the range that the bounds declare by their `min` and `max`, the rule of
  // default construction. So `infinity()` is offered with `check_non_negative`, whose range has no upper
  // end, but not with `check_in_range`, and a NaN, which lies in no range, is never offered where bounds
  // apply.
  static constexpr mp_units::quantity_point<R, PO, Rep> epsilon() noexcept
    requires requires { quantity_limits::epsilon(); } &&
             (mp_units::detail::limit_within_bounds<PO>(quantity_limits::epsilon()))
  {
    return {quantity_limits::epsilon(), PO};
  }

  static constexpr mp_units::quantity_point<R, PO, Rep> round_error() noexcept
    requires requires { quantity_limits::round_error(); } &&
             (mp_units::detail::limit_within_bounds<PO>(quantity_limits::round_error()))
  {
    return {quantity_limits::round_error(), PO};
  }

  static constexpr mp_units::quantity_point<R, PO, Rep> infinity() noexcept
    requires requires { quantity_limits::infinity(); } &&
             (mp_units::detail::limit_within_bounds<PO>(quantity_limits::infinity()))
  {
    return {quantity_limits::infinity(), PO};
  }

  static constexpr mp_units::quantity_point<R, PO, Rep> quiet_NaN() noexcept
    requires requires { quantity_limits::quiet_NaN(); } &&
             (mp_units::detail::limit_within_bounds<PO>(quantity_limits::quiet_NaN()))
  {
    return {quantity_limits::quiet_NaN(), PO};
  }

  static constexpr mp_units::quantity_point<R, PO, Rep> signaling_NaN() noexcept
    requires requires { quantity_limits::signaling_NaN(); } &&
             (mp_units::detail::limit_within_bounds<PO>(quantity_limits::quiet_NaN()))
  {
    return {quantity_limits::signaling_NaN(), PO};
  }

  static constexpr mp_units::quantity_point<R, PO, Rep> denorm_min() noexcept
    requires requires { quantity_limits::denorm_min(); } &&
             (mp_units::detail::limit_within_bounds<PO>(quantity_limits::denorm_min()))
  {
    return {quantity_limits::denorm_min(), PO};
  }

  // Each flag holds where its member is offered. is_iec559 promises every value of the format, which a
  // range doesn't have, so it is false wherever bounds apply. [numeric.limits.members] requires the three
  // flags above it to be true wherever it is.
  static constexpr bool has_infinity = std::numeric_limits<Rep>::has_infinity && requires { infinity(); };
  static constexpr bool has_quiet_NaN = std::numeric_limits<Rep>::has_quiet_NaN && requires { quiet_NaN(); };
  static constexpr bool has_signaling_NaN =
    std::numeric_limits<Rep>::has_signaling_NaN && requires { signaling_NaN(); };
  static constexpr bool is_iec559 =
    !mp_units::detail::any_ancestor_has_bounds(PO) && std::numeric_limits<Rep>::is_iec559;
};

#if MP_UNITS_HOSTED

template<auto R, auto PO, typename Rep, typename Char>
  requires(PO == default_point_origin(R))
struct MP_UNITS_STD_FMT::formatter<mp_units::quantity_point<R, PO, Rep>, Char> :
    MP_UNITS_STD_FMT::formatter<typename mp_units::quantity_point<R, PO, Rep>::quantity_type, Char> {
  template<typename FormatContext>
  auto format(const mp_units::quantity_point<R, PO, Rep>& qp, FormatContext& ctx) const -> decltype(ctx.out())
  {
    return MP_UNITS_STD_FMT::formatter<typename mp_units::quantity_point<R, PO, Rep>::quantity_type, Char>::format(
      qp.delta_from_zero(), ctx);
  }
};

#endif  // MP_UNITS_HOSTED
