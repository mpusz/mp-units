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

#include <mp-units/bits/constexpr_math.h>
#include <mp-units/bits/type_list.h>
#include <mp-units/bits/unit_magnitude.h>
#include <mp-units/ext/inplace_vector.h>
#include <mp-units/ext/type_name.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/symbol_text.h>
#include <mp-units/framework/symbolic_expression.h>
#include <mp-units/framework/unit_concepts.h>
#include <mp-units/framework/unit_definitions.h>
#include <mp-units/framework/unit_magnitude.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <string_view>
#include <type_traits>
#if defined(__cpp_impl_reflection)
#include <meta>
#include <string>
#endif
#endif
#endif

namespace mp_units::detail {

#if defined(__cpp_impl_reflection) && !defined(MP_UNITS_IMPORT_STD)

// The qualified name of an entity, which is the same with every compiler that supports reflection,
// or `nullptr` when the entity or one of its enclosing scopes has no name (a template
// specialization or an unnamed namespace) or is a function (a local class, whose name would not
// tell the overloads of the function apart)
consteval const char* portable_qualified_name(std::meta::info entity)
{
  std::string name;
  for (; entity != ^^::; entity = std::meta::parent_of(entity)) {
    if (std::meta::is_function(entity) || !std::meta::has_identifier(entity)) return nullptr;
    name = name.empty() ? std::string{std::meta::identifier_of(entity)}
                        : std::string{std::meta::identifier_of(entity)} + "::" + name;
  }
  return std::define_static_string(name);
}

#endif

// The identity of a measured constant: its qualified name where `portable_qualified_name` provides
// one, and otherwise the implementation-defined name of its type, which differs between compilers
template<typename T>
[[nodiscard]] consteval std::string_view measured_constant_identity()
{
#if defined(__cpp_impl_reflection) && !defined(MP_UNITS_IMPORT_STD)
  if (const char* name = portable_qualified_name(^^T)) return name;
#endif
  return mp_units::detail::type_name<T>();
}

template<Unit T, auto M, typename U>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const scaled_unit_impl<M, U>&)
{
  auto base = mp_units::detail::get_canonical_unit(U{});
  return canonical_unit{M * base.mag, base.reference_unit};
}

template<Unit T, typename... Us>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const common_unit<Us...>& u)
{
  return mp_units::detail::get_canonical_unit(u._common_unit_);
}

template<Unit T, symbol_text Symbol, auto M, auto U>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const prefixed_unit<Symbol, M, U>&)
{
  auto base = mp_units::detail::get_canonical_unit(U);
  return canonical_unit{M * base.mag, base.reference_unit};
}

template<Unit T, symbol_text Symbol, auto... Args>
[[nodiscard]] consteval auto get_canonical_unit_impl(T t, const named_unit<Symbol, Args...>&)
{
  return canonical_unit{mag<1>, t};
}

template<Unit T, symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const named_unit<Symbol, U, Args...>&)
{
  return mp_units::detail::get_canonical_unit(U);
}

template<Unit T, symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const named_constant<Symbol, U, Args...>&)
{
  return mp_units::detail::get_canonical_unit(U);
}

template<typename F, int Num, int... Den, typename... Us>
[[nodiscard]] consteval auto get_canonical_unit_impl(const power<F, Num, Den...>&, const type_list<Us...>&)
{
  auto mag = (mp_units::mag<1> * ... * pow<Num, Den...>(get_canonical_unit_impl(Us{}, Us{}).mag));
  auto ref_unit = (one * ... * pow<Num, Den...>(get_canonical_unit_impl(Us{}, Us{}).reference_unit));
  return canonical_unit{mag, ref_unit};
}

template<typename T, typename F, int Num, int... Den>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const power<F, Num, Den...>&)
{
  auto base = mp_units::detail::get_canonical_unit(F{});
  if constexpr (requires { typename decltype(base.reference_unit)::_num_; }) {
    auto num = get_canonical_unit_impl(power<F, Num, Den...>{}, typename decltype(base.reference_unit)::_num_{});
    auto den = get_canonical_unit_impl(power<F, Num, Den...>{}, typename decltype(base.reference_unit)::_den_{});
    return canonical_unit{pow<Num, Den...>(base.mag) * num.mag / den.mag, num.reference_unit / den.reference_unit};
  } else {
    return canonical_unit{pow<Num, Den...>(base.mag),
                          derived_unit<power<decltype(base.reference_unit), Num, Den...>>{}};
  }
}

template<typename... Us>
[[nodiscard]] consteval auto get_canonical_unit_impl(const type_list<Us...>&)
{
  auto unit_magnitude = (mp_units::mag<1> * ... * get_canonical_unit_impl(Us{}, Us{}).mag);
  auto ref_unit = (one * ... * get_canonical_unit_impl(Us{}, Us{}).reference_unit);
  return canonical_unit{unit_magnitude, ref_unit};
}

template<Unit T, typename... Expr>
[[nodiscard]] consteval auto get_canonical_unit_impl(T, const derived_unit_impl<Expr...>&)
{
  auto num = get_canonical_unit_impl(typename derived_unit<Expr...>::_num_{});
  auto den = get_canonical_unit_impl(typename derived_unit<Expr...>::_den_{});
  return canonical_unit{num.mag / den.mag, num.reference_unit / den.reference_unit};
}

// A negative canonical magnitude can only originate from a `negative_tag` in a `scaled_unit` magnitude or
// in a `named_constant` definition, and such a tag always sorts first in a magnitude pack.  This allows
// determining the sign structurally in O(expression tree) without forming any magnitude products.
template<symbol_text Symbol, auto... Args>
[[nodiscard]] consteval bool unit_mag_is_positive(const named_unit<Symbol, Args...>&)
{
  return true;
}

template<symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval bool unit_mag_is_positive(const named_unit<Symbol, U, Args...>&)
{
  return mp_units::detail::unit_mag_is_positive(U);
}

template<symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval bool unit_mag_is_positive(const named_constant<Symbol, U, Args...>&)
{
  return mp_units::detail::unit_mag_is_positive(U);
}

template<typename F, int Num, int... Den>
[[nodiscard]] consteval bool unit_mag_is_positive(const power<F, Num, Den...>&)
{
  // an even exponent numerator makes the result positive regardless of the base sign
  return mp_units::detail::unit_mag_is_positive(F{}) || Num % 2 == 0;
}

template<typename... Us>
[[nodiscard]] consteval bool unit_mag_is_positive(const type_list<Us...>&)
{
  // the result is positive if and only if the number of negative factors is even
  return (0U + ... + static_cast<unsigned>(!mp_units::detail::unit_mag_is_positive(Us{}))) % 2 == 0;
}

template<typename... Expr>
[[nodiscard]] consteval bool unit_mag_is_positive(const derived_unit_impl<Expr...>&)
{
  // the sign of a factor is the same no matter if it ends up in the numerator or the denominator
  return mp_units::detail::unit_mag_is_positive(typename derived_unit<Expr...>::_num_{}) ==
         mp_units::detail::unit_mag_is_positive(typename derived_unit<Expr...>::_den_{});
}

template<auto M, typename U>
[[nodiscard]] consteval bool unit_mag_is_positive(const scaled_unit_impl<M, U>&)
{
  return check_magnitude_is_positive(M) == mp_units::detail::unit_mag_is_positive(U{});
}

template<symbol_text Symbol, auto M, auto U>
[[nodiscard]] consteval bool unit_mag_is_positive(const prefixed_unit<Symbol, M, U>&)
{
  return check_magnitude_is_positive(M) == mp_units::detail::unit_mag_is_positive(U);
}

template<typename... Us>
[[nodiscard]] consteval bool unit_mag_is_positive(const common_unit<Us...>& u)
{
  return mp_units::detail::unit_mag_is_positive(u._common_unit_);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// `conversion_relative_uncertainty` — the relative standard uncertainty of the conversion factor between two units,
// derived from the measured constants appearing in their definitions.
//
// Both unit expression trees are walked, accumulating the net exponent of every measured constant (identified by its
// type). A constant appearing on both sides cancels here exactly as its central value cancels in the magnitude ratio,
// so no spurious uncertainty is reported for e.g. a solar-mass -> Earth-mass conversion where `G` contributes to both
// units. The surviving contributions are combined in quadrature (first-order propagation) under a cross-constant
// independence assumption; the covariances CODATA publishes between its values are not modeled.
//
// The same two-argument dispatch as in `get_canonical_unit_impl` is used: the first argument preserves the actual
// derived type (needed to identify the constant and read its metadata), the second selects the overload by base.

// unit expressions reference only a handful of constants; the cap is a sanity bound, not a design limit
inline constexpr std::size_t max_measured_constants = 16;
using measured_constant_contributions = inplace_vector<measured_constant_term, max_measured_constants>;

consteval void add_measured_constant_contribution(measured_constant_contributions& out, std::string_view id,
                                                  std::intmax_t num, std::intmax_t den, long double rel_uncertainty)
{
  for (measured_constant_term& contrib : out)
    if (contrib.constant_id == id) {
      // sum of exponents: a/b + c/d = (a*d + c*b)/(b*d); the values are tiny, no normalization needed
      contrib.exponent_num = contrib.exponent_num * den + num * contrib.exponent_den;
      contrib.exponent_den = contrib.exponent_den * den;
      return;
    }
  out.push_back(measured_constant_term{id, num, den, rel_uncertainty});
}

template<typename T, symbol_text Symbol, auto... Args>
consteval void collect_measured_constants(T, const named_unit<Symbol, Args...>&, measured_constant_contributions&,
                                          std::intmax_t, std::intmax_t);

template<typename T, symbol_text Symbol, Unit auto U, auto... Args>
consteval void collect_measured_constants(T, const named_unit<Symbol, U, Args...>&, measured_constant_contributions&,
                                          std::intmax_t, std::intmax_t);

template<typename T, symbol_text Symbol, Unit auto U, auto... Args>
consteval void collect_measured_constants(T, const named_constant<Symbol, U, Args...>&,
                                          measured_constant_contributions&, std::intmax_t, std::intmax_t);

template<typename T, typename F, int Num, int... Den>
consteval void collect_measured_constants(T, const power<F, Num, Den...>&, measured_constant_contributions&,
                                          std::intmax_t, std::intmax_t);

template<typename... Us>
consteval void collect_measured_constants(const type_list<Us...>&, measured_constant_contributions&, std::intmax_t,
                                          std::intmax_t);

template<typename T, typename... Expr>
consteval void collect_measured_constants(T, const derived_unit_impl<Expr...>&, measured_constant_contributions&,
                                          std::intmax_t, std::intmax_t);

template<typename T, auto M, typename U>
consteval void collect_measured_constants(T, const scaled_unit_impl<M, U>&, measured_constant_contributions&,
                                          std::intmax_t, std::intmax_t);

template<typename T, symbol_text Symbol, auto M, auto U>
consteval void collect_measured_constants(T, const prefixed_unit<Symbol, M, U>&, measured_constant_contributions&,
                                          std::intmax_t, std::intmax_t);

template<typename T, typename... Us>
consteval void collect_measured_constants(T, const common_unit<Us...>&, measured_constant_contributions&, std::intmax_t,
                                          std::intmax_t);

// base units are exact by construction
template<typename T, symbol_text Symbol, auto... Args>
consteval void collect_measured_constants(T, const named_unit<Symbol, Args...>&, measured_constant_contributions&,
                                          std::intmax_t, std::intmax_t)
{
}

template<typename T, symbol_text Symbol, Unit auto U, auto... Args>
consteval void collect_measured_constants(T, const named_unit<Symbol, U, Args...>&,
                                          measured_constant_contributions& out, std::intmax_t num, std::intmax_t den)
{
  mp_units::detail::collect_measured_constants(U, U, out, num, den);
}

template<typename T, symbol_text Symbol, Unit auto U, auto... Args>
consteval void collect_measured_constants(T, const named_constant<Symbol, U, Args...>&,
                                          measured_constant_contributions& out, std::intmax_t num, std::intmax_t den)
{
  if constexpr (MeasuredConstant<T>)
    // the declared uncertainty covers the constant's whole published value, so nested measured
    // constants (contributing only their central values to the magnitude) must not be added again;
    // the accessor also derives `u_r` for constants that declare the absolute form
    mp_units::detail::add_measured_constant_contribution(
      out, mp_units::detail::measured_constant_identity<T>(), num, den,
      get_value<long double>(mp_units::get_relative_standard_uncertainty(T{})));
  else
    // an unannotated constant may still be defined in terms of measured ones
    mp_units::detail::collect_measured_constants(U, U, out, num, den);
}

template<typename T, typename F, int Num, int... Den>
consteval void collect_measured_constants(T, const power<F, Num, Den...>&, measured_constant_contributions& out,
                                          std::intmax_t num, std::intmax_t den)
{
  constexpr std::intmax_t denominator = (1 * ... * Den);
  mp_units::detail::collect_measured_constants(F{}, F{}, out, num * Num, den * denominator);
}

template<typename... Us>
consteval void collect_measured_constants(const type_list<Us...>&,
                                          [[maybe_unused]] measured_constant_contributions& out,
                                          [[maybe_unused]] std::intmax_t num, [[maybe_unused]] std::intmax_t den)
{
  (mp_units::detail::collect_measured_constants(Us{}, Us{}, out, num, den), ...);
}

template<typename T, typename... Expr>
consteval void collect_measured_constants(T, const derived_unit_impl<Expr...>&, measured_constant_contributions& out,
                                          std::intmax_t num, std::intmax_t den)
{
  mp_units::detail::collect_measured_constants(typename derived_unit<Expr...>::_num_{}, out, num, den);
  mp_units::detail::collect_measured_constants(typename derived_unit<Expr...>::_den_{}, out, -num, den);
}

template<typename T, auto M, typename U>
consteval void collect_measured_constants(T, const scaled_unit_impl<M, U>&, measured_constant_contributions& out,
                                          std::intmax_t num, std::intmax_t den)
{
  mp_units::detail::collect_measured_constants(U{}, U{}, out, num, den);
}

template<typename T, symbol_text Symbol, auto M, auto U>
consteval void collect_measured_constants(T, const prefixed_unit<Symbol, M, U>&, measured_constant_contributions& out,
                                          std::intmax_t num, std::intmax_t den)
{
  mp_units::detail::collect_measured_constants(U, U, out, num, den);
}

template<typename T, typename... Us>
consteval void collect_measured_constants(T, const common_unit<Us...>& u, measured_constant_contributions& out,
                                          std::intmax_t num, std::intmax_t den)
{
  mp_units::detail::collect_measured_constants(u._common_unit_, u._common_unit_, out, num, den);
}

template<Unit U1, Unit U2>
[[nodiscard]] consteval long double conversion_relative_uncertainty(U1 u1, U2 u2)
{
  measured_constant_contributions contributions;
  mp_units::detail::collect_measured_constants(u1, u1, contributions, 1, 1);
  mp_units::detail::collect_measured_constants(u2, u2, contributions, -1, 1);
  long double sum = 0.0L;
  for (const measured_constant_term& contrib : contributions)
    if (contrib.exponent_num != 0) {
      const long double weighted = static_cast<long double>(contrib.exponent_num) /
                                   static_cast<long double>(contrib.exponent_den) * contrib.relative_uncertainty;
      sum += weighted * weighted;
    }
  // `std::sqrt` is not constexpr before C++26, so the library's own compile-time root is used
  return sum > 0.0L ? root(sum, 2).value_or(0.0L) : 0.0L;
}

// evaluated once per unit pair; the conversion engine consults it only for representation types
// that opted into uncertainty-aware scaling
template<Unit auto From, Unit auto To>
constexpr long double conversion_relative_uncertainty_result = conversion_relative_uncertainty(From, To);

// The same reduction, keeping the surviving constants apart, for a representation that tracks the
// sources of its uncertainty (`fold_conversion_uncertainty(value, terms)`)
template<Unit U1, Unit U2>
[[nodiscard]] consteval measured_constant_contributions conversion_measured_constants(U1 u1, U2 u2)
{
  measured_constant_contributions all;
  mp_units::detail::collect_measured_constants(u1, u1, all, 1, 1);
  mp_units::detail::collect_measured_constants(u2, u2, all, -1, 1);
  measured_constant_contributions surviving;
  for (const measured_constant_term& contrib : all)
    if (contrib.exponent_num != 0) surviving.push_back(contrib);
  return surviving;
}

// an array of exactly the surviving terms, so that the public interface names no internal container
template<Unit auto From, Unit auto To>
constexpr auto conversion_measured_constant_terms = [] {
  constexpr measured_constant_contributions surviving = conversion_measured_constants(From, To);
  std::array<measured_constant_term, surviving.size()> terms{};
  for (std::size_t i = 0; i < terms.size(); ++i) terms[i] = surviving.begin()[i];
  return terms;
}();

// The common unit (`find_common_unit`) of a set of units. The set is the inputs with every
// `common_unit` replaced by its members. Its minimal members are the units of the set that no other
// member strictly divides, without the less preferred of two equivalent units, in ascending order
// of canonical magnitude. Two or more anonymous scaled units among them are then replaced by their
// common scaled unit, and the members that unit strictly divides are dropped. One member left is
// the result, otherwise a `common_unit` of the members. The result does not depend on the order of
// the inputs, except among three or more magnitudes too close to compare exactly, which are ordered
// by symbol. It can depend on their grouping, because a nested call may already have replaced two
// anonymous scaled units by their common scaled unit.

// How the canonical magnitudes of two units relate, ignoring the sign: `lhs_divides` when `rhs / lhs`
// has only positive basis exponents, and at least one (for rational magnitudes, `rhs` is an integer
// multiple of `lhs`, so representable in `lhs` exactly). The values are the two low bits of
// `exponent_signs` of `lhs / rhs`.
enum class magnitude_relation : std::int8_t { equal, rhs_divides, lhs_divides, unrelated };

// One quotient answers both divisibility questions. A variable template, so that asking twice costs
// one evaluation.
template<Unit Lhs, Unit Rhs>
constexpr int unit_exponent_signs =
  exponent_signs(mp_units::detail::get_canonical_unit(Lhs{}).mag / mp_units::detail::get_canonical_unit(Rhs{}).mag);

template<Unit Lhs, Unit Rhs>
constexpr magnitude_relation relate_magnitudes = static_cast<magnitude_relation>(unit_exponent_signs<Lhs, Rhs> & 3);

// Ascending absolute magnitude. The numeric value of the quotient decides unless it is too close to
// one to trust, and then the comparison is exact while the quotient is rational and its numerator
// and denominator fit, and otherwise the order is zero. An order is an `int`, negative, zero or
// positive, where comparing a `std::strong_ordering` would pay for overload resolution among the
// comparison operators of the standard library.
template<UnitMagnitude auto Quotient>
[[nodiscard]] consteval int exact_magnitude_order()
{
  if constexpr (is_rational(Quotient)) {
    constexpr auto num = try_get_value<std::uintmax_t>(numerator(Quotient));
    constexpr auto den = try_get_value<std::uintmax_t>(denominator(Quotient));
    if constexpr (num.has_value() && den.has_value())
      return *num < *den ? -1 : *den < *num ? 1 : 0;
    else
      return 0;
  } else
    return 0;
}

template<UnitMagnitude auto Quotient>
[[nodiscard]] consteval int quotient_order()
{
  constexpr long double signed_value = get_value<long double>(Quotient);
  constexpr long double value = signed_value < 0 ? -signed_value : signed_value;
  if constexpr (value < 1.0L - 1e-9L)
    return -1;
  else if constexpr (value > 1.0L + 1e-9L)
    return 1;
  else
    return detail::exact_magnitude_order<abs_magnitude(Quotient)>();
}

template<UnitMagnitude auto Lhs, UnitMagnitude auto Rhs>
[[nodiscard]] consteval int magnitude_order()
{
  return detail::quotient_order<Lhs / Rhs>();
}

template<Unit Lhs, Unit Rhs>
constexpr int compare_magnitudes = detail::quotient_order<mp_units::detail::get_canonical_unit(Lhs{}).mag /
                                                          mp_units::detail::get_canonical_unit(Rhs{}).mag>();

// Two members of equal canonical magnitude that neither preference below separates are ordered by
// their symbols (`_symbol_`, which every named, prefixed or constant unit has). This is the one
// place where a text takes part in a decision. The text is the unit's own symbol. Two independent
// definitions of one unit under one symbol (`imperial::link` and `usc::link`, both "li"), or
// anonymous expressions, are told apart by their definitions: the scale first, then the scaled
// unit the same way. Only two units with the same symbol and the same definition, which a user
// can't tell apart either (the two `usc::us_survey_foot`), are ordered by their C++ type names,
// because otherwise the order of the arguments would decide.
template<Unit U1, Unit U2>
[[nodiscard]] consteval bool unit_symbol_less(U1, U2);

// Two factor lists of derived unit expressions, position by position: the base unit by
// `unit_symbol_less`, then the exponent. A proper prefix sorts first.
template<typename L1, typename L2>
[[nodiscard]] consteval int factor_list_order()
{
  if constexpr (type_list_size<L1> == 0 || type_list_size<L2> == 0)
    return type_list_size<L1> < type_list_size<L2> ? -1 : type_list_size<L2> < type_list_size<L1> ? 1 : 0;
  else {
    using lhs = type_list_front<L1>;
    using rhs = type_list_front<L2>;
    if constexpr (detail::unit_symbol_less(expr_type<lhs>{}, expr_type<rhs>{}))
      return -1;
    else if constexpr (detail::unit_symbol_less(expr_type<rhs>{}, expr_type<lhs>{}))
      return 1;
    else if constexpr (constexpr ratio lhs_exp = detail::get_exponent(lhs{}), rhs_exp = detail::get_exponent(rhs{});
                       lhs_exp < rhs_exp)
      return -1;
    else if constexpr (rhs_exp < lhs_exp)
      return 1;
    else
      return detail::factor_list_order<type_list_pop_front<L1>, type_list_pop_front<L2>>();
  }
}

template<typename U>
concept HasOwnSymbol = requires { U::_symbol_; };

// The definitions of two units without a deciding symbol: the scale first, then the scaled unit the
// same way, or factor by factor for two derived expressions.
template<Unit U1, Unit U2>
[[nodiscard]] consteval bool unit_definition_less()
{
  if constexpr (requires {
                  U1::_mag_;
                  U1::_reference_unit_;
                  U2::_mag_;
                  U2::_reference_unit_;
                }) {
    constexpr int order = detail::magnitude_order<abs_magnitude(U1::_mag_), abs_magnitude(U2::_mag_)>();
    if constexpr (order == 0)
      return detail::unit_symbol_less(U1::_reference_unit_, U2::_reference_unit_);
    else
      return order < 0;
  } else if constexpr (is_specialization_of<U1, derived_unit> && is_specialization_of<U2, derived_unit>) {
    constexpr int num = detail::factor_list_order<typename U1::_num_, typename U2::_num_>();
    if constexpr (num == 0)
      return detail::factor_list_order<typename U1::_den_, typename U2::_den_>() < 0;
    else
      return num < 0;
  } else if constexpr (requires { U1::_mag_; } != requires { U2::_mag_; }) {
    // a scaled unit against one that is not: the scale against one decides, and a scale is never one
    if constexpr (requires { U1::_mag_; })
      return detail::magnitude_order<abs_magnitude(U1::_mag_), mag<1>>() < 0;
    else
      return detail::magnitude_order<mag<1>, abs_magnitude(U2::_mag_)>() < 0;
  } else
    return false;
}

template<Unit U1, Unit U2>
[[nodiscard]] consteval bool definition_or_type_name_less()
{
  if constexpr (detail::unit_definition_less<U1, U2>())
    return true;
  else if constexpr (detail::unit_definition_less<U2, U1>())
    return false;
  else
    return type_name_less<U1, U2>::value;
}

// The order of `symbol_text`'s comparison, the UTF-8 text first, on views: comparing two `symbol_text`
// objects would instantiate its comparison operators once per pair of symbol lengths.
[[nodiscard]] consteval int symbol_order(std::basic_string_view<char8_t> lhs_utf8, std::string_view lhs_basic,
                                         std::basic_string_view<char8_t> rhs_utf8, std::string_view rhs_basic)
{
  if (const int cmp = lhs_utf8.compare(rhs_utf8); cmp != 0) return cmp;
  return lhs_basic.compare(rhs_basic);
}

template<Unit U1, Unit U2>
[[nodiscard]] consteval bool unit_symbol_less(U1, U2)
{
  if constexpr (HasOwnSymbol<U1> && HasOwnSymbol<U2>) {
    constexpr int order = detail::symbol_order(U1::_symbol_.utf8().view(), U1::_symbol_.basic().view(),
                                               U2::_symbol_.utf8().view(), U2::_symbol_.basic().view());
    if constexpr (order != 0)
      return order < 0;
    else
      return detail::definition_or_type_name_less<U1, U2>();
  } else
    return detail::definition_or_type_name_less<U1, U2>();
}

enum class equivalent_preference : std::int8_t { lhs, rhs, both };

// A unit without a name of its own: a scaled or a derived unit expression.
template<typename U>
constexpr bool is_anonymous_unit = is_specialization_of_scaled_unit<U> || is_specialization_of<U, derived_unit>;

// How many unit factors an expression spells out: `N m` has two, `kg m²/s²` three. A scale is not a
// factor, and a unit with a name of its own is one.
template<typename U>
[[nodiscard]] consteval std::size_t unit_factor_count()
{
  if constexpr (is_specialization_of<U, derived_unit>)
    return type_list_size<typename U::_num_> + type_list_size<typename U::_den_>;
  else if constexpr (is_specialization_of_scaled_unit<U>)
    return detail::unit_factor_count<MP_UNITS_NONCONST_TYPE(U::_reference_unit_)>();
  else
    return 1;
}

// Of two units of equal canonical magnitude at most one is a member: the positive one (the sign
// goes into the conversion factor), then the one defined in terms of the other, which is that unit
// given a name or a scale (`hertz` over `1 / s`, `kilogram` over `mag<1000> * gram`), then a unit
// with a name of its own over an anonymous expression (`joule` over `kg m²/s²`), then, of two
// anonymous expressions, the one spelled with fewer factors (`N m` over `kg m²/s²`), two with as
// many both kept, like two independent definitions of one named unit: neither is privileged.
template<Unit Lhs, Unit Rhs>
[[nodiscard]] consteval equivalent_preference prefer_equivalent()
{
  using enum equivalent_preference;
  // the two magnitudes are equal up to the sign, which their quotient carries
  if constexpr ((unit_exponent_signs<Lhs, Rhs> & 4) != 0)
    return is_positive_canonical_unit_mag<Lhs{}> ? lhs : rhs;
  else {
    constexpr bool lhs_derived = std::derived_from<Lhs, typename Rhs::_base_type_>;
    constexpr bool rhs_derived = std::derived_from<Rhs, typename Lhs::_base_type_>;
    if constexpr (lhs_derived != rhs_derived)
      return lhs_derived ? lhs : rhs;
    else if constexpr (is_anonymous_unit<Lhs> != is_anonymous_unit<Rhs>)
      return is_anonymous_unit<Lhs> ? rhs : lhs;
    else if constexpr (is_anonymous_unit<Lhs>) {
      constexpr std::size_t lhs_count = detail::unit_factor_count<Lhs>();
      constexpr std::size_t rhs_count = detail::unit_factor_count<Rhs>();
      if constexpr (lhs_count != rhs_count)
        return lhs_count < rhs_count ? lhs : rhs;
      else
        return both;
    } else
      return both;
  }
}

// Merges `U` into the sorted minimal member list `Todo`. `Before` collects the members that stay
// ahead of `U` and `After` those behind it once its slot is found. A member `U` strictly divides
// or outranks is dropped, and `U` is dropped as soon as a member strictly divides or outranks it.
// Anonymous scaled units are not replaced here: whether one of them survives depends on all the
// other units, so `collapse_scaled_members` replaces them once the set is minimal.
template<typename Before, typename After, bool SlotFound, typename Todo, Unit U>
[[nodiscard]] consteval auto merge_member()
{
  if constexpr (type_list_size<Todo> == 0)
    return type_list_join<Before, type_list<U>, After>{};
  else {
    using member = type_list_front<Todo>;
    using rest = type_list_pop_front<Todo>;
    using kept_before = conditional<SlotFound, Before, type_list_push_back<Before, member>>;
    using kept_after = conditional<SlotFound, type_list_push_back<After, member>, After>;
    if constexpr (std::is_same_v<member, U>)
      return type_list_join<Before, After, Todo>{};
    else if constexpr (constexpr magnitude_relation relation = relate_magnitudes<member, U>;
                       relation == magnitude_relation::lhs_divides)
      return type_list_join<Before, After, Todo>{};
    else if constexpr (relation == magnitude_relation::rhs_divides)
      return detail::merge_member<Before, After, SlotFound, rest, U>();
    else if constexpr (relation == magnitude_relation::equal) {
      constexpr equivalent_preference preference = detail::prefer_equivalent<member, U>();
      if constexpr (preference == equivalent_preference::lhs)
        return type_list_join<Before, After, Todo>{};
      else if constexpr (preference == equivalent_preference::rhs)
        return detail::merge_member<Before, After, SlotFound, rest, U>();
      else if constexpr (!SlotFound && detail::unit_symbol_less(U{}, member{}))
        return detail::merge_member<Before, type_list<member>, true, rest, U>();
      else
        return detail::merge_member<kept_before, kept_after, SlotFound, rest, U>();
    } else if constexpr (SlotFound)
      return detail::merge_member<kept_before, kept_after, true, rest, U>();
    else {
      constexpr int order = compare_magnitudes<U, member>;
      if constexpr (order < 0)
        return detail::merge_member<Before, type_list<member>, true, rest, U>();
      else if constexpr (order > 0)
        return detail::merge_member<kept_before, kept_after, false, rest, U>();
      // two units whose magnitudes are too close to order numerically are ordered by their symbols
      else if constexpr (detail::unit_symbol_less(U{}, member{}))
        return detail::merge_member<Before, type_list<member>, true, rest, U>();
      else
        return detail::merge_member<kept_before, kept_after, false, rest, U>();
    }
  }
}

template<Unit U>
[[nodiscard]] consteval auto unit_members(U)
{
  return type_list<U>{};
}

template<typename... Us>
[[nodiscard]] consteval auto unit_members(common_unit<Us...>)
{
  return type_list<Us...>{};
}

template<typename Members, typename Todo>
[[nodiscard]] consteval auto merge_members()
{
  if constexpr (type_list_size<Todo> == 0)
    return Members{};
  else
    return detail::merge_members<
      decltype(detail::merge_member<type_list<>, type_list<>, false, Members, type_list_front<Todo>>()),
      type_list_pop_front<Todo>>();
}

template<typename Scaled, typename Others, typename Todo>
struct split_scaled_members {
  using scaled = Scaled;
  using others = Others;
};

template<typename Scaled, typename Others, typename U, typename... Us>
struct split_scaled_members<Scaled, Others, type_list<U, Us...>> :
    split_scaled_members<conditional<is_specialization_of_scaled_unit<U>, type_list_push_back<Scaled, U>, Scaled>,
                         conditional<is_specialization_of_scaled_unit<U>, Others, type_list_push_back<Others, U>>,
                         type_list<Us...>> {};

template<typename... Us>
[[nodiscard]] consteval auto common_scaled_unit_of(type_list<Us...>)
{
  return detail::get_common_scaled_unit(Us{}...);
}

// Two or more anonymous scaled units of a minimal member list give way to their common scaled unit,
// all at once, so that which of them are replaced doesn't depend on the order they came in. That
// unit is merged into the other members afresh, because it may strictly divide some of them.
template<typename Members>
[[nodiscard]] consteval auto collapse_scaled_members()
{
  using split = split_scaled_members<type_list<>, type_list<>, Members>;
  if constexpr (type_list_size<typename split::scaled> < 2)
    return Members{};
  else
    return detail::merge_members<
      type_list<MP_UNITS_NONCONST_TYPE(detail::common_scaled_unit_of(typename split::scaled{}))>,
      typename split::others>();
}

// Two or more anonymous scaled units are replaced by their common scaled unit rather than kept side
// by side in a `common_unit`, and `quantity_point` relies on that for its origin displacements.
template<typename... Us>
[[nodiscard]] consteval Unit auto make_common_unit(type_list<Us...>)
{
  if constexpr (sizeof...(Us) == 1)
    return type_list_front<type_list<Us...>>{};
  else if constexpr ((... && is_specialization_of_scaled_unit<Us>))
    return detail::get_common_scaled_unit(Us{}...);
  else
    return common_unit<Us...>{};
}

// Two plain units, the case every addition starts from, need no member list: the rules reduce to one
// magnitude relation and, for equivalent or unrelated units, one order. A `common_unit` argument is
// flattened into the member list and merged.
template<Unit U1, Unit U2>
[[nodiscard]] consteval Unit auto common_unit_of()
{
  if constexpr (is_specialization_of<U1, common_unit> || is_specialization_of<U2, common_unit>)
    return detail::make_common_unit(
      detail::collapse_scaled_members<decltype(detail::merge_members<decltype(detail::unit_members(U1{})),
                                                                     decltype(detail::unit_members(U2{}))>())>());
  else if constexpr (std::is_same_v<U1, U2>)
    return U1{};
  else {
    constexpr magnitude_relation relation = relate_magnitudes<U1, U2>;
    if constexpr (relation == magnitude_relation::lhs_divides)
      return U1{};
    else if constexpr (relation == magnitude_relation::rhs_divides)
      return U2{};
    else if constexpr (relation == magnitude_relation::equal) {
      constexpr equivalent_preference preference = detail::prefer_equivalent<U1, U2>();
      if constexpr (preference == equivalent_preference::lhs)
        return U1{};
      else if constexpr (preference == equivalent_preference::rhs)
        return U2{};
      else if constexpr (detail::unit_symbol_less(U2{}, U1{}))
        return detail::make_common_unit(type_list<U2, U1>{});
      else
        return detail::make_common_unit(type_list<U1, U2>{});
    } else {
      constexpr int order = compare_magnitudes<U1, U2>;
      if constexpr (order > 0)
        return detail::make_common_unit(type_list<U2, U1>{});
      else if constexpr (order < 0)
        return detail::make_common_unit(type_list<U1, U2>{});
      // two units whose magnitudes are too close to order numerically are ordered by their symbols
      else if constexpr (detail::unit_symbol_less(U2{}, U1{}))
        return detail::make_common_unit(type_list<U2, U1>{});
      else
        return detail::make_common_unit(type_list<U1, U2>{});
    }
  }
}

template<Unit U1, Unit U2>
constexpr Unit auto common_unit_result = detail::common_unit_of<U1, U2>();

// The common unit of three or more units, from the set of all of them at once. Folding the binary
// result would replace two anonymous scaled units by their common scaled unit before a later unit
// could drop one of them: `km, 2 km, 3 m` and `2 km, 3 m, km` would differ.
template<Unit... Us>
constexpr Unit auto common_unit_of_set = detail::make_common_unit(
  detail::collapse_scaled_members<
    decltype(detail::merge_members<type_list<>, type_list_join<decltype(detail::unit_members(Us{}))...>>())>());

}  // namespace mp_units::detail
