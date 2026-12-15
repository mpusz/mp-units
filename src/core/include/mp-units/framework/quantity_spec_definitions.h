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

// IWYU pragma: private, include <mp-units/framework/quantity_spec.h>
#include <mp-units/bits/config.h>
#include <mp-units/bits/diagnostics.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/quantity_spec_hierarchy.h>
#include <mp-units/bits/unsatisfied.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/algorithm.h>
#include <mp-units/ext/type_name.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/dimension.h>
#include <mp-units/framework/quantity_concepts.h>
#include <mp-units/framework/quantity_point_concepts.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/reference_concepts.h>
#include <mp-units/framework/representation_concepts.h>
#include <mp-units/framework/symbolic_expression.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstdint>
#include <string_view>
#include <type_traits>
#include <utility>
#endif
#endif

namespace mp_units {

MP_UNITS_EXPORT struct dimensionless;

MP_UNITS_EXPORT
#if MP_UNITS_API_NO_CRTP
template<auto... Args>
  requires detail::QuantitySpecArguments<Args...>
#else
template<typename Self, auto... Args>
  requires detail::QuantitySpecArguments<Args...>
#endif
struct quantity_spec;

template<detail::SymbolicTerm... Expr>
struct derived_quantity_spec;

namespace detail {

#if MP_UNITS_API_NO_CRTP
template<auto... Args>
void to_base_specialization_of_quantity_spec(const volatile quantity_spec<Args...>*);
#else
template<typename T, auto... Args>
void to_base_specialization_of_quantity_spec(const volatile quantity_spec<T, Args...>*);
#endif

template<typename T>
constexpr bool is_derived_from_specialization_of_quantity_spec =
  requires(T* type) { detail::to_base_specialization_of_quantity_spec(type); };

/**
 * Concept matching all named quantity specification types
 *
 * Satisfied by all types that derive from `quantity_spec`.
 */
template<typename T>
concept NamedQuantitySpec =
  QuantitySpec<T> && is_derived_from_specialization_of_quantity_spec<T> && !QuantityKindSpec<T>;

/**
 * Concept matching all derived quantity specification types
 *
 * Satisfied by all `derived_quantity_spec` specializations.
 *
 * @note Deriving a strong type from it is considered a logic error and thus is
 * explicitly not supported here.
 */
template<typename T>
concept DerivedQuantitySpec =
  QuantitySpec<T> &&
  (is_specialization_of<std::remove_const_t<T>, derived_quantity_spec> ||
   (QuantityKindSpec<T> && is_specialization_of<MP_UNITS_NONCONST_TYPE(T::_quantity_spec_), derived_quantity_spec>));


template<QuantitySpec QS, UnitOf<QS{}> U>
[[nodiscard]] consteval Reference auto make_reference(QS, U u)
{
  if constexpr (requires { requires(get_quantity_spec(U{}) == QS{}); })
    return u;
  else
    return reference<QS, U>{};
}

// The character of a quantity formed from other quantities: per axis, the highest order or field among
// the factors wins (`displacement / duration` is a vector because `displacement` is). A factor that
// leaves an axis open makes the result admit every order or field from the highest of the other
// factors up: `isq::velocity * kind_of<isq::time>` may be a vector or a tensor, but not a scalar.
// Such a factor is a kind factor of a mixed equation (`isq::speed * kind_of<isq::time>`) or a
// specification defined by an equation with a kind factor
// (`quantity_spec<kind_of<isq::length> / kind_of<isq::time>>`).
template<std::same_as<character_mask>... Ts>
[[nodiscard]] consteval character_mask common_quantity_character(Ts... args)
{
  quantity_tensor_order order = quantity_tensor_order::scalar;
  quantity_field field = quantity_field::real;
  bool order_open = false;
  bool field_open = false;
  for (const character_mask mask : {args...}) {
    order = detail::max(order, lowest_order(mask.order));
    order_open = order_open || !is_definite(mask.order);
    field = detail::max(field, lowest_field(mask.field));
    field_open = field_open || !is_definite(mask.field);
  }
  return character_mask{order_open ? orders_from(order) : to_flags(order),
                        field_open ? fields_from(field) : to_flags(field)};
}

template<typename... Qs1, typename... Qs2>
[[nodiscard]] consteval character_mask derived_quantity_character(const type_list<Qs1...>&, const type_list<Qs2...>&)
{
  constexpr character_mask num = detail::common_quantity_character(character_mask{}, expr_type<Qs1>::_character_...);
  constexpr character_mask den = detail::common_quantity_character(character_mask{}, expr_type<Qs2>::_character_...);
  return detail::common_quantity_character(num, den);
}

/**
 * Initializes quantity character
 *
 * If a quantity character value is present in template parameters, this value will be used.
 * Otherwise, an inherited/derived value provided through the function argument is returned.
 */
template<auto... Args>
[[nodiscard]] consteval character_mask quantity_character_init(character_mask inherited)
{
  quantity_character ch{};
  bool declared = false;
  // public compatibility spelling: `quantity_character::vector` etc. set both axes at once
  MP_UNITS_DIAGNOSTIC_PUSH
  MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
  if constexpr (mp_units::contains<quantity_character_legacy, Args...>()) {
    ch = mp_units::get<quantity_character_legacy, Args...>();
    declared = true;
  }
  MP_UNITS_DIAGNOSTIC_POP
  // two-axis spelling: each axis may be overridden independently, inheriting the other
  character_mask mask = declared ? to_mask(ch) : inherited;
  if constexpr (mp_units::contains<quantity_tensor_order, Args...>())
    mask.order = to_flags(mp_units::get<quantity_tensor_order, Args...>());
  if constexpr (mp_units::contains<quantity_field, Args...>())
    mask.field = to_flags(mp_units::get<quantity_field, Args...>());
  return mask;
}

// `clone_kind_of` and `close_kinds` take their operands as types because only the types are read, and a value of a
// class type as a template argument costs a constant evaluation for each call.
template<QuantitySpec... From, QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto clone_kind_of(Q q);

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto open_kinds(Q q);

template<QuantitySpec... Operands, QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto close_kinds(Q q);

template<typename List>
constexpr bool any_kind_factor = false;

template<typename... Ts>
constexpr bool any_kind_factor<type_list<Ts...>> = (... || QuantityKindSpec<expr_type<Ts>>);

// A derived quantity specification with a kind factor (one that mixes a kind with typed factors).
template<typename Q>
concept KindFactorBearing = is_specialization_of<Q, derived_quantity_spec> &&
                            (any_kind_factor<typename Q::_num_> || any_kind_factor<typename Q::_den_>);

// Whether an equation keeps a kind per factor: some operand is a kind or carries a kind factor, and
// not every operand is a kind. All kinds, or no kind at all, take the path products always took.
// A variable template rather than a concept, as it is only ever asked in an `if constexpr`.
template<typename... Qs>
constexpr bool kinds_per_factor =
  (... || (QuantityKindSpec<Qs> || KindFactorBearing<Qs>)) && !(... && QuantityKindSpec<Qs>);

template<QuantitySpec Q>
[[nodiscard]] consteval auto remove_kind(Q q);

// An expression may carry a leading sign tag. Operators strip it before computing and attach it
// again afterwards, so it never cancels and is never raised to a power. The specializations follow
// the definition of `quantity_spec`.
template<typename Q>
constexpr bool is_sign_tagged = false;

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto strip_sign(Q q);

// `unknown` is the sign of a quantity kind: it stands for a whole tree, so it says nothing, and an
// operation on it adds no sign tag
enum class sign_class : signed char { non_negative, neutral, possibly_negative, unknown };

template<QuantitySpec Q>
[[nodiscard]] consteval sign_class sign_of();

[[nodiscard]] consteval sign_class combine_mul(sign_class lhs, sign_class rhs);
[[nodiscard]] consteval sign_class combine_add(sign_class lhs, sign_class rhs);

template<std::intmax_t Num, std::intmax_t Den>
[[nodiscard]] consteval sign_class pow_sign(sign_class base);

template<sign_class S, QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto attach_sign(Q q);

// The number of factors of an untagged expression without kinds. A product or a quotient of such
// operands keeps every factor of both unless some of them merge or cancel. Only a factor that
// cancels can make the sign of the factors differ from what the operation says, so a result with
// as many factors as both operands together never needs a sign tag, and its sign is not computed.
template<typename Q>
constexpr std::size_t factor_count = 1;

template<>
inline constexpr std::size_t factor_count<struct dimensionless> = 0;

template<typename... Expr>
constexpr std::size_t factor_count<derived_quantity_spec<Expr...>> =
  type_list_size<typename derived_quantity_spec<Expr...>::_num_> +
  type_list_size<typename derived_quantity_spec<Expr...>::_den_>;

// An odd power keeps the sign of its base, so only an even one can need a sign tag
template<std::intmax_t Num, std::intmax_t Den>
constexpr bool even_power = ratio{Num, Den}.num % 2 == 0 || ratio{Num, Den}.den % 2 == 0;

// Whether `R`, a product or a quotient of untagged `Lhs` and `Rhs`, kept every factor of both
template<typename Lhs, typename Rhs, typename R>
constexpr bool keeps_all_factors = factor_count<R> == factor_count<decltype(detail::remove_kind(Lhs{}))> +
                                                        factor_count<decltype(detail::remove_kind(Rhs{}))>;

template<typename T>
[[nodiscard]] constexpr auto make_possibly_negative(const T& t);

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto make_non_negative_spec(Q q);

template<typename T>
[[nodiscard]] constexpr auto make_non_negative_number(const T& value);

template<typename Num, typename Den>
constexpr bool factors_are_non_negative = false;

// An equation is non-negative iff it has at least one factor and every factor is non-negative,
// raised to any power. The empty product (dimensionless) is signed, and an even power is not
// trusted, because `q1 * q2` of two independent values has the type of `pow<2>(q)`.
template<typename... Num, typename... Den>
constexpr bool factors_are_non_negative<type_list<Num...>, type_list<Den...>> =
  (... && expr_type<Num>::_is_non_negative_) && (... && expr_type<Den>::_is_non_negative_);

template<>
inline constexpr bool factors_are_non_negative<type_list<>, type_list<>> = false;

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto get_kind_tree_root(Q);

template<typename Q>
struct kind_root_impl;

// The names a named quantity specification sorts by, computed once per quantity specification: the
// root, then the kind root, then the quantity itself. The roots are read from the class templates
// behind `get_hierarchy_root` and `get_kind_tree_root`, so that no function is instantiated per
// quantity.
template<typename Q>
struct quantity_spec_sort_key;

template<NamedQuantitySpec Q>
struct quantity_spec_sort_key<Q> {
  static constexpr std::string_view root = detail::type_name<hierarchy_root<Q>>();
  static constexpr std::string_view kind_root = detail::type_name<typename kind_root_impl<Q>::type>();
  static constexpr std::string_view name = detail::type_name<Q>();
  static constexpr bool open = false;
};

// A kind factor sorts with the quantity it wraps, right after it, so that the two never merge and
// a list keeps one element per name and openness.
template<typename N>
struct quantity_spec_sort_key<kind_of_<N>> : quantity_spec_sort_key<N> {
  static constexpr bool open = true;
};

template<typename N>
struct quantity_spec_sort_key<open_factor<N>> : quantity_spec_sort_key<N> {
  static constexpr bool open = true;
};

// A variable template rather than a function: a function would be instantiated once per pair of
// factors compared, and the sort runs on every quantity-spec product.
template<typename Lhs, typename Rhs, typename L = quantity_spec_sort_key<Lhs>, typename R = quantity_spec_sort_key<Rhs>>
constexpr bool quantity_spec_less_value =
  L::root.compare(R::root) != 0             ? L::root.compare(R::root) < 0
  : L::kind_root.compare(R::kind_root) != 0 ? L::kind_root.compare(R::kind_root) < 0
  : L::name.compare(R::name) != 0           ? L::name.compare(R::name) < 0
                                            : (!L::open && R::open);

template<typename Lhs, typename Rhs>
struct quantity_spec_less : std::bool_constant<quantity_spec_less_value<Lhs, Rhs>> {};

template<typename T1, typename T2>
using type_list_of_quantity_spec_less = expr_less<T1, T2, quantity_spec_less>;

// The symbolic-expression operations evaluate the order of `quantity_spec_less` from one key per factor
template<>
struct expr_order<type_list_of_quantity_spec_less> {
  template<typename T>
  static constexpr expr_key key{quantity_spec_sort_key<T>::root, quantity_spec_sort_key<T>::kind_root,
                                quantity_spec_sort_key<T>::name, quantity_spec_sort_key<T>::open};
};

// The dimension of a quantity specification. Only a base quantity stores its dimension. Every other
// specification gets it here, from its parent, its equation or its factors. A derived specification has no
// member for it, so its dimension is computed only when something asks for it. A member would compute it for
// each intermediate result of a quantity equation, and most of those never need one.
template<typename Q>
constexpr auto dimension_of = Q::_dimension_;

template<typename Q>
  requires requires { Q::_parent_; }
constexpr auto dimension_of<Q> = dimension_of<std::remove_const_t<decltype(Q::_parent_)>>;

template<typename Q>
  requires(!requires { Q::_parent_; }) && requires { Q::_equation_; }
constexpr auto dimension_of<Q> = dimension_of<std::remove_const_t<decltype(Q::_equation_)>>;

template<typename Q>
constexpr auto dimension_of<kind_of_<Q>> = dimension_of<Q>;

template<typename N>
constexpr auto dimension_of<open_factor<N>> = dimension_of<N>;

template<QuantitySpec Q>
using to_dimension = MP_UNITS_NONCONST_TYPE(dimension_of<Q>);

template<typename... Expr>
constexpr auto dimension_of<derived_quantity_spec<Expr...>> =
  detail::expr_map<to_dimension, derived_dimension, struct dimension_one>(
    expr_fractions<struct dimensionless, Expr...>{});

// Every quantity specification is spelled in diagnostics as code names it, like the ones inside a
// quantity: `isq::speed`, `isq::length / isq::duration`
struct MP_UNITS_DISPLAY_AS_INHERITED(quantity_spec_pretty_name) quantity_spec_interface_base {
  /**
   * Returns the dimension of a quantity specification
   *
   * Quantities of different kinds may have the same dimension:
   *
   * @code{.cpp}
   * constexpr bool same_dimension = get_dimension(isq::energy) == get_dimension(isq::moment_of_force);  // true
   * constexpr bool same_kind = get_kind(isq::energy) == get_kind(isq::moment_of_force);                 // false
   * @endcode
   *
   * Generic code compares dimensions where it accepts quantities of several kinds:
   *
   * @code{.cpp}
   * // a level sensor reports a height, or a head of fluid, which is a kind of its own
   * template<QuantitySpec auto QS>
   *   requires(get_dimension(QS) == isq::dim_length)
   * struct level_sensor {
   *   quantity<QS[mm]> reading;
   * };
   * @endcode
   *
   * @param qs the quantity specification
   *
   * @tparam QS the type of the quantity specification
   *
   * @see @ref get_kind for the kind of a quantity specification
   * @see @ref dimension_symbol for the symbol of a dimension
   */
  template<QuantitySpec QS>
  [[nodiscard]] friend consteval Dimension auto get_dimension(QS)
  {
    return dimension_of<QS>;
  }

  template<QuantitySpec Lhs, QuantitySpec Rhs>
  [[nodiscard]] friend consteval QuantitySpec auto operator*(Lhs lhs, Rhs rhs)
  {
    if constexpr (detail::is_sign_tagged<Lhs> || detail::is_sign_tagged<Rhs>)
      return detail::attach_sign<detail::combine_mul(detail::sign_of<Lhs>(), detail::sign_of<Rhs>())>(
        detail::strip_sign(lhs) * detail::strip_sign(rhs));
    else if constexpr (detail::kinds_per_factor<Lhs, Rhs>)
      return detail::attach_sign<detail::combine_mul(detail::sign_of<Lhs>(), detail::sign_of<Rhs>())>(
        detail::close_kinds<Lhs, Rhs>(
          detail::expr_multiply<derived_quantity_spec, dimensionless, type_list_of_quantity_spec_less>(
            detail::open_kinds(lhs), detail::open_kinds(rhs))));
    else {
      constexpr auto result =
        detail::expr_multiply<derived_quantity_spec, dimensionless, type_list_of_quantity_spec_less>(
          detail::remove_kind(Lhs{}), detail::remove_kind(Rhs{}));
      if constexpr (detail::keeps_all_factors<Lhs, Rhs, MP_UNITS_NONCONST_TYPE(result)>)
        return detail::clone_kind_of<Lhs, Rhs>(result);
      else
        return detail::attach_sign<detail::combine_mul(detail::sign_of<Lhs>(), detail::sign_of<Rhs>())>(
          detail::clone_kind_of<Lhs, Rhs>(result));
    }
  }

  template<QuantitySpec Lhs, QuantitySpec Rhs>
  [[nodiscard]] friend consteval QuantitySpec auto operator/(Lhs lhs, Rhs rhs)
  {
    if constexpr (detail::is_sign_tagged<Lhs> || detail::is_sign_tagged<Rhs>)
      return detail::attach_sign<detail::combine_mul(detail::sign_of<Lhs>(), detail::sign_of<Rhs>())>(
        detail::strip_sign(lhs) / detail::strip_sign(rhs));
    else if constexpr (detail::kinds_per_factor<Lhs, Rhs>)
      return detail::attach_sign<detail::combine_mul(detail::sign_of<Lhs>(), detail::sign_of<Rhs>())>(
        detail::close_kinds<Lhs, Rhs>(
          detail::expr_divide<derived_quantity_spec, dimensionless, type_list_of_quantity_spec_less>(
            detail::open_kinds(lhs), detail::open_kinds(rhs))));
    else {
      constexpr auto result =
        detail::expr_divide<derived_quantity_spec, dimensionless, type_list_of_quantity_spec_less>(
          detail::remove_kind(Lhs{}), detail::remove_kind(Rhs{}));
      if constexpr (detail::keeps_all_factors<Lhs, Rhs, MP_UNITS_NONCONST_TYPE(result)>)
        return detail::clone_kind_of<Lhs, Rhs>(result);
      else
        return detail::attach_sign<detail::combine_mul(detail::sign_of<Lhs>(), detail::sign_of<Rhs>())>(
          detail::clone_kind_of<Lhs, Rhs>(result));
    }
  }

  template<QuantitySpec Lhs, QuantitySpec Rhs>
  [[nodiscard]] friend consteval bool operator==(Lhs, Rhs)
  {
    return std::is_same_v<Lhs, Rhs>;
  }

  // Clang <= 18 does not support default template arguments in friend function templates.
  // The two overloads below are a workaround. The intended library API (and the one that
  // should be proposed for ISO standardization) is a single function template:
  //
  //   template<std::intmax_t Num, std::intmax_t Den = 1, QuantitySpec Q>
  //     requires(Den != 0)
  //   [[nodiscard]] friend consteval QuantitySpec auto pow(Q q)
  //   {
  //     return detail::clone_kind_of<Q>(
  //       detail::expr_pow<Num, Den, derived_quantity_spec, struct dimensionless,
  //                        detail::type_list_of_quantity_spec_less>(detail::remove_kind(q)));
  //   }
  /**
   * Raises a quantity specification to the `Num/Den` power
   *
   * The equation that defines a quantity is written with this function, as the ISQ defines _area_
   * as `pow<2>(length)`. The result is a derived quantity specification, which converts
   * implicitly to a quantity defined by the same equation. A project defines its own quantities
   * the same way:
   *
   * @code{.cpp}
   * // the power spectral density of a noise voltage, in V²/Hz
   * inline constexpr struct power_spectral_density final :
   *   quantity_spec<pow<2>(isq::voltage) / isq::frequency> {} power_spectral_density;
   * @endcode
   *
   * @param q the base
   * @return `q` raised to the `Num/Den` power
   *
   * @tparam Num the numerator of the exponent
   * @tparam Den the denominator of the exponent, which can't be zero
   * @tparam Q the type of the quantity specification
   *
   * @see @ref sqrt for the square root
   * @see @ref cbrt for the cube root
   * @see @ref inverse for the power of -1
   */
  template<std::intmax_t Num, std::intmax_t Den, QuantitySpec Q>
    requires(Den != 0)
  [[nodiscard]] friend consteval QuantitySpec auto pow(Q q)
  {
    if constexpr (detail::is_sign_tagged<Q>)
      return detail::attach_sign<detail::pow_sign<Num, Den>(detail::sign_of<Q>())>(
        pow<Num, Den>(detail::strip_sign(q)));
    else if constexpr (detail::kinds_per_factor<Q>)
      return detail::attach_sign<detail::pow_sign<Num, Den>(detail::sign_of<Q>())>(
        detail::close_kinds<Q>(detail::expr_pow<Num, Den, derived_quantity_spec, struct dimensionless,
                                                detail::type_list_of_quantity_spec_less>(detail::open_kinds(q))));
    else if constexpr (Num == 0 || !detail::even_power<Num, Den>)
      return detail::clone_kind_of<Q>(
        detail::expr_pow<Num, Den, derived_quantity_spec, struct dimensionless,
                         detail::type_list_of_quantity_spec_less>(detail::remove_kind(q)));
    else
      return detail::attach_sign<detail::pow_sign<Num, Den>(detail::sign_of<Q>())>(
        detail::clone_kind_of<Q>(detail::expr_pow<Num, Den, derived_quantity_spec, struct dimensionless,
                                                  detail::type_list_of_quantity_spec_less>(detail::remove_kind(q))));
  }

  /**
   * Raises a quantity specification to the integral power `Num`
   *
   * @param q the base
   * @return `q` raised to the power `Num`
   *
   * @tparam Num the exponent
   * @tparam Q the type of the quantity specification
   */
  template<std::intmax_t Num, QuantitySpec Q>
  [[nodiscard]] friend consteval QuantitySpec auto pow(Q q)
  {
    if constexpr (detail::is_sign_tagged<Q>)
      return detail::attach_sign<detail::pow_sign<Num, 1>(detail::sign_of<Q>())>(pow<Num>(detail::strip_sign(q)));
    else if constexpr (detail::kinds_per_factor<Q>)
      return detail::attach_sign<detail::pow_sign<Num, 1>(detail::sign_of<Q>())>(detail::close_kinds<Q>(
        detail::expr_pow<Num, 1, derived_quantity_spec, struct dimensionless, detail::type_list_of_quantity_spec_less>(
          detail::open_kinds(q))));
    else if constexpr (Num % 2 != 0)
      return detail::clone_kind_of<Q>(
        detail::expr_pow<Num, 1, derived_quantity_spec, struct dimensionless, detail::type_list_of_quantity_spec_less>(
          detail::remove_kind(q)));
    else
      return detail::attach_sign<detail::pow_sign<Num, 1>(detail::sign_of<Q>())>(detail::clone_kind_of<Q>(
        detail::expr_pow<Num, 1, derived_quantity_spec, struct dimensionless, detail::type_list_of_quantity_spec_less>(
          detail::remove_kind(q))));
  }

  /**
   * Computes the square root of a quantity specification
   *
   * It is the quantity specification of the square root of a quantity, and it defines a quantity
   * whose equation has one:
   *
   * @code{.cpp}
   * // the noise of an op-amp, as its datasheet gives it in nV/√Hz
   * inline constexpr struct power_spectral_density final :
   *   quantity_spec<pow<2>(isq::voltage) / isq::frequency> {} power_spectral_density;
   * inline constexpr struct amplitude_spectral_density final :
   *   quantity_spec<sqrt(power_spectral_density)> {} amplitude_spectral_density;
   * @endcode
   *
   * @param q the radicand
   * @return The square root of `q`
   *
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval QuantitySpec auto sqrt(QuantitySpec auto q) { return pow<1, 2>(q); }
  /**
   * Computes the cube root of a quantity specification
   *
   * It is the quantity specification of the cube root of a quantity, and it defines a quantity
   * whose equation has one:
   *
   * @code{.cpp}
   * // the diameter of the sphere with a particle's volume, which a particle-size analyser reports
   * inline constexpr struct equivalent_spherical_diameter final :
   *   quantity_spec<isq::diameter, cbrt(isq::volume)> {} equivalent_spherical_diameter;
   * @endcode
   *
   * @param q the radicand
   * @return The cube root of `q`
   *
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval QuantitySpec auto cbrt(QuantitySpec auto q) { return pow<1, 3>(q); }
  // `dimensionless` is still incomplete here, so the identity is passed as a type; the kinds are kept
  // per factor as `operator/` keeps them
  /**
   * Computes the inverse of a quantity specification
   *
   * A quantity defined as the inverse of another one is written with this function, as the ISQ
   * defines _frequency_ as `inverse(period_duration)`. A project defines its own quantities the
   * same way:
   *
   * @code{.cpp}
   * // the sample rate of an audio stream, the inverse of the time between two samples
   * inline constexpr struct sampling_interval final : quantity_spec<isq::period_duration> {} sampling_interval;
   * inline constexpr struct sampling_rate final :
   *   quantity_spec<isq::frequency, inverse(sampling_interval)> {} sampling_rate;
   * @endcode
   *
   * @param q the quantity specification to invert
   * @return The inverse of `q`
   *
   * @tparam Q the type of the quantity specification
   *
   * @see @ref pow for any rational power
   */
  template<QuantitySpec Q>
  [[nodiscard]] friend consteval QuantitySpec auto inverse(Q q)
  {
    if constexpr (detail::is_sign_tagged<Q>)
      return detail::attach_sign<detail::sign_of<Q>()>(inverse(detail::strip_sign(q)));
    else if constexpr (detail::kinds_per_factor<Q>)
      return detail::attach_sign<detail::sign_of<Q>()>(
        detail::close_kinds<Q>(detail::expr_invert<derived_quantity_spec, dimensionless>(detail::open_kinds(q))));
    else
      // an inverse keeps every factor, and with them the sign its operand has
      return detail::clone_kind_of<Q>(
        detail::expr_invert<derived_quantity_spec, dimensionless>(detail::remove_kind(q)));
  }
};

[[nodiscard]] consteval bool explicitly_convertible_to_dimensionless(QuantitySpec auto qs);
template<QuantitySpec auto QS, typename FwdValue>
[[nodiscard]] constexpr Quantity auto make_quantity_of_one(FwdValue&& val);

#if !MP_UNITS_API_NO_CRTP
template<typename Self>
#endif
// NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility) - the direct derived class is `quantity_spec`, not `Self`
struct quantity_spec_interface : quantity_spec_interface_base {
#if MP_UNITS_API_NO_CRTP
  template<typename Self, UnitOf<Self{}> U>
  [[nodiscard]] consteval Reference auto operator[](this Self, U)
  {
    return detail::make_reference(Self{}, U{});
  }

  template<typename Self, typename FwdQ, Quantity Q = std::remove_cvref_t<FwdQ>>
    requires(mp_units::utility::explicitly_convertible(Q::quantity_spec, Self{}) ||
             detail::unsatisfied<"A quantity of '{}' is not convertible to '{}'">(detail::type_name(Q::quantity_spec),
                                                                                  detail::type_name(Self{}))) &&
            requires { typename quantity<make_reference(Self{}, Q::unit), typename Q::rep>; }
  [[nodiscard]] constexpr Quantity auto operator()(this Self, FwdQ && q)
  {
    return quantity{std::forward<FwdQ>(q).numerical_value_is_an_implementation_detail_,
                    detail::make_reference(Self{}, Q::unit)};
  }

  template<typename Self, typename FwdQP, QuantityPoint QP = std::remove_cvref_t<FwdQP>>
    requires(mp_units::utility::explicitly_convertible(QP::quantity_spec, Self{}) ||
             detail::unsatisfied<"A quantity of '{}' is not convertible to '{}'">(detail::type_name(QP::quantity_spec),
                                                                                  detail::type_name(Self{}))) &&
            requires { typename quantity_point<make_reference(Self{}, QP::unit), QP::point_origin, typename QP::rep>; }
  [[nodiscard]] constexpr QuantityPoint auto operator()(this Self self, FwdQP && qp)
  {
    return quantity_point{self(std::forward<FwdQP>(qp).quantity_from_origin_is_an_implementation_detail_),
                          // NOLINTNEXTLINE(bugprone-use-after-move)
                          qp.point_origin};
  }

  template<typename Self, typename FwdValue, RepresentationOf<Self{}> Value = std::remove_cvref_t<FwdValue>>
    requires(detail::explicitly_convertible_to_dimensionless(Self{}) ||
             detail::unsatisfied<"'{}' is not dimensionless, so it cannot be made from a raw number">(
               detail::type_name(Self{})))
  [[nodiscard]] constexpr Quantity auto operator()(this Self, FwdValue && val)
  {
    return make_quantity_of_one<Self{}>(std::forward<FwdValue>(val));
  }
#else
  template<typename Self_ = Self, UnitOf<Self_{}> U>
  [[nodiscard]] MP_UNITS_CONSTEVAL_HACK Reference auto operator[](U) const
  {
    return detail::make_reference(Self{}, U{});
  }

  template<typename FwdQ, Quantity Q = std::remove_cvref_t<FwdQ>, typename Self_ = Self>
    requires(mp_units::utility::explicitly_convertible(Q::quantity_spec, Self_{}) ||
             detail::unsatisfied<"A quantity of '{}' is not convertible to '{}'">(detail::type_name(Q::quantity_spec),
                                                                                  detail::type_name(Self_{}))) &&
            requires { typename quantity<make_reference(Self{}, Q::unit), typename Q::rep>; }
  [[nodiscard]] constexpr Quantity auto operator()(FwdQ && q) const
  {
    return quantity{std::forward<FwdQ>(q).numerical_value_is_an_implementation_detail_,
                    detail::make_reference(Self{}, Q::unit)};
  }

  template<typename FwdQP, QuantityPoint QP = std::remove_cvref_t<FwdQP>, typename Self_ = Self>
    requires(mp_units::utility::explicitly_convertible(QP::quantity_spec, Self_{}) ||
             detail::unsatisfied<"A quantity of '{}' is not convertible to '{}'">(detail::type_name(QP::quantity_spec),
                                                                                  detail::type_name(Self_{}))) &&
            requires { typename quantity_point<make_reference(Self{}, QP::unit), QP::point_origin, typename QP::rep>; }
  [[nodiscard]] constexpr QuantityPoint auto operator()(FwdQP && qp) const
  {
    return quantity_point{Self{}(std::forward<FwdQP>(qp).quantity_from_origin_is_an_implementation_detail_),
                          QP::point_origin};
  }

  template<typename FwdValue, typename Self_ = Self, RepresentationOf<Self_{}> Value = std::remove_cvref_t<FwdValue>>
    requires(detail::explicitly_convertible_to_dimensionless(Self_{}) ||
             detail::unsatisfied<"'{}' is not dimensionless, so it cannot be made from a raw number">(
               detail::type_name(Self_{})))
  [[nodiscard]] constexpr Quantity auto operator()(FwdValue && val) const
  {
    return make_quantity_of_one<Self{}>(std::forward<FwdValue>(val));
  }
#endif
};

template<typename T>
concept QSProperty = !QuantitySpec<T>;

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

/**
 * Makes a quantity a strict kind, a kind of its own that converts to and from its parent and its
 * equation only explicitly
 *
 * The quantity keeps the dimension and units of its parent or of its equation, but doesn't add to or
 * compare with a quantity of its parent's kind. It converts to and from its ancestors, the kind of
 * its parent, and its own equation only explicitly. A quantity defined by an equation alone, which is
 * already a kind, becomes strict as well. A product or a quotient that holds a strict kind carries
 * it, so unless the kind cancels, it doesn't become the plain result implicitly either. For example,
 * two counts measured in the same unit:
 *
 * @code{.cpp}
 * // both count pixels, but a horizontal count added to a vertical one is a bug
 * inline constexpr struct pixel_x : quantity_spec<dimensionless, strict_kind> {} pixel_x;
 * inline constexpr struct pixel_y : quantity_spec<dimensionless, strict_kind> {} pixel_y;
 *
 * quantity left = pixel_x(10 * one);
 * quantity top = pixel_y(20 * one);
 * // auto bad = left + top;  // ❌ different kinds
 * @endcode
 *
 * A quantity defined with it is a valid argument of @ref kind_of.
 *
 * @see [Strict kinds](docs:users_guide/framework_basics/systems_of_quantities#strict-kinds)
 * in the User's Guide
 */
inline constexpr struct strict_kind {
} strict_kind;

// the former name of `strict_kind`, of the same type, so a quantity declared with it is still a strict kind
/**
 * The former name of @ref strict_kind
 */
[[deprecated("2.6.0: Use `strict_kind` instead")]] inline constexpr struct strict_kind is_kind = strict_kind;

/**
 * Marks a quantity that is never negative
 *
 * A point measured from the @ref natural_point_origin of such a quantity is checked not to lie
 * below zero. A quantity equation is non-negative when each of its factors is. An even power of
 * one quantity is non-negative, so `pow<2>(isq::electric_current)` is, while
 * `isq::electric_current * isq::electric_current` multiplies two values that may differ in sign,
 * and is not. A quantity kind carries no sign unless it carries this mark, so an equation with an
 * unmarked kind among its factors is not non-negative. A quantity of real scalar character is
 * non-negative when all it is defined from is: its parent, its defining equation, or both. A
 * definition with this mark or with @ref possibly_negative states the sign instead. The mark is
 * stated where the factors or the parent are signed and the quantity is not:
 *
 * @code{.cpp}
 * // the charge on a capacitor and the voltage across it have the same sign
 * inline constexpr struct capacitance :
 *   quantity_spec<isq::electric_charge / isq::voltage, non_negative> {} capacitance;
 * @endcode
 *
 * The math functions mark the sign of their result. For a typed argument, `abs()` and `hypot()`
 * return a non-negative quantity, and so do `sqrt()` and `pow()` with an even numerator or an even
 * denominator; for a value of a quantity kind, none of them marks the result. `sin()`, `cos()`, and
 * `tan()` return a dimensionless quantity that may be negative, so a length multiplied by a cosine
 * is signed.
 *
 * @see [Systems of Quantities](docs:users_guide/framework_basics/systems_of_quantities#non-negative-quantities)
 * in the User's Guide
 */
inline constexpr struct non_negative {
  // States that an expression, a quantity, or a raw number is non-negative. A value is
  // checked once, here, and its quantity specification then says so.
  // A vector, tensor, or complex quantity has no sign, so it is rejected, as in a definition. A
  // quantity kind admits a real scalar, so it is marked here, though a definition with this mark
  // must be a real scalar.
  template<QuantitySpec T>
    requires(
      QuantitySpecOf<T, quantity_character{quantity_tensor_order::scalar, quantity_field::real}> ||
      detail::unsatisfied<"'{}' is not a real scalar quantity, so it has no sign to mark">(detail::type_name(T{})))
  [[nodiscard]] consteval QuantitySpec auto operator()(T) const
  {
    return detail::make_non_negative_spec(T{});
  }

  // GCC 16 position 6, see `MP_UNITS_PRE_DEFERRED`
  // Only a real scalar has a sign to state, as for a raw number below. The check reads the
  // value of the quantity: in a unit with a negative magnitude, a negative number is a positive value.
  template<Quantity Q>
    requires RepresentationOf<typename Q::rep,
                              quantity_character{quantity_tensor_order::scalar, quantity_field::real}> &&
             (QuantitySpecOf<MP_UNITS_NONCONST_TYPE(Q::quantity_spec),
                             quantity_character{quantity_tensor_order::scalar, quantity_field::real}> ||
              detail::unsatisfied<"'{}' is not a real scalar quantity, so it has no sign to mark">(
                detail::type_name(Q::quantity_spec)))
  [[nodiscard]] constexpr Quantity auto operator()(const Q & q) const
    MP_UNITS_PRE_DEFERRED(detail::value_is_non_negative(q))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(detail::value_is_non_negative(q));
    return detail::make_non_negative_spec(Q::quantity_spec)(q);
  }

  // GCC 16 position 6, see `MP_UNITS_PRE_DEFERRED`
  template<RepresentationOf<quantity_character{quantity_tensor_order::scalar, quantity_field::real}> T>
  [[nodiscard]] constexpr Quantity auto operator()(const T & value) const
    MP_UNITS_PRE_DEFERRED(detail::value_is_non_negative(value))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(detail::value_is_non_negative(value));
    return detail::make_non_negative_number(value);
  }
} non_negative;

// Cancels the `non_negative` a real-scalar child would otherwise inherit from its parent. Needed
// where a quantity shares its parent's kind (and therefore its units) but not its domain: ISO
// 80000-12 item 12-30 gives an effective mass that is negative near a band maximum, and it must
// still be expressed in kilograms, which only a quantity of the mass kind may do.
/**
 * Cancels the @ref non_negative mark a child quantity would inherit from its parent
 *
 * It is for a quantity that shares its parent's kind, and so its units, but not its domain:
 *
 * @code{.cpp}
 * // a signed vertical coordinate: negative below sea level, yet a length in metres
 * inline constexpr struct altitude : quantity_spec<length, possibly_negative> {} altitude;
 * @endcode
 *
 * @see [Systems of Quantities](docs:users_guide/framework_basics/systems_of_quantities#non-negative-quantities)
 * in the User's Guide
 */
inline constexpr struct possibly_negative {
  // Also marks an expression, a quantity, or a raw number as possibly negative
  template<typename T>
  [[nodiscard]] constexpr auto operator()(const T& t) const
  {
    return detail::make_possibly_negative(t);
  }
} possibly_negative;

template<detail::NamedQuantitySpec Q>
struct opposite_of_ {
  static constexpr Q _quantity_spec_{};
};

/**
 * Declares a quantity measured in the direction opposite to another one
 *
 * The two quantities are of one kind and measure the same thing with opposite signs, chosen by
 * convention. A climb rate is positive upwards and a sink rate downwards, so a climb of 2 m/s is
 * a sink of -2 m/s:
 *
 * @code{.cpp}
 * // snippet-template: scoped
 * inline constexpr struct sink_rate : quantity_spec<speed, possibly_negative> {} sink_rate;
 * inline constexpr struct climb_rate : quantity_spec<speed, possibly_negative, opposite_of<sink_rate>> {} climb_rate;
 * @endcode
 *
 * The relation is symmetric and holds for every descendant of either quantity that stays a real
 * scalar of the same kind. A descendant that isn't a real scalar, or one declared with
 * @ref strict_kind, leaves the pair together with its own descendants. A cast, an explicit
 * conversion, addition, subtraction, and comparison between quantities in the pair are ill-formed,
 * because each of them would keep the sign while the meaning flips. @ref to_opposite converts
 * between them.
 *
 * The same holds for unnamed quantities built from a pair, such as `climb_rate * isq::duration`
 * and `sink_rate * isq::duration`, or `pow<2>(climb_rate)` and `pow<2>(sink_rate)`. A named
 * quantity is read through its equation and the equations of its ancestors, so `height_gained` defined as
 * `climb_rate * isq::duration` and `height_lost` defined as `sink_rate * isq::duration` can't be
 * added or compared either.
 *
 * A conversion through a common ancestor keeps the value: `sink_rate(isq::speed(climb))` is
 * well-formed.
 *
 * The definition checks that the two quantities are of one kind, that neither is an ancestor of
 * the other, that both are real scalars, and that neither is non-negative, because the opposite of
 * a non-negative quantity would be non-positive. A quantity declares at most one opposite. A
 * non-negative descendant, such as `isq::height` below `isq::altitude`, stays in the pair, but
 * @ref to_opposite doesn't produce one, because its value would be negative.
 *
 * A descendant may declare a more specific pair, whose opposite is a descendant of the inherited
 * one. @ref to_opposite then follows the most specific pair:
 *
 * @code{.cpp}
 * // snippet-template: scoped
 * QUANTITY_SPEC(sink_rate, speed, possibly_negative);
 * QUANTITY_SPEC(climb_rate, speed, possibly_negative, opposite_of<sink_rate>);
 * QUANTITY_SPEC(aircraft_sink_rate, sink_rate);
 * QUANTITY_SPEC(aircraft_climb_rate, climb_rate, opposite_of<aircraft_sink_rate>);
 * QUANTITY_SPEC(air_sink_rate, sink_rate);
 * QUANTITY_SPEC(balloon_climb_rate, climb_rate);
 * QUANTITY_SPEC(balloon_sink_rate, sink_rate, opposite_of<balloon_climb_rate>);
 * @endcode
 *
 * An `aircraft_climb_rate` converts to an `aircraft_sink_rate` and to a `sink_rate`, but not to an
 * `air_sink_rate`: the air around the aircraft is another entity, so that takes two steps,
 * `to_opposite<sink_rate>` and then `air_sink_rate(...)`. Restating a pair one level down, such as
 * an `aircraft_climb_rate` declared opposite to `sink_rate`, is ill-formed.
 *
 * A more specific pair narrows @ref to_opposite to and from the quantity that declares it, so a
 * `balloon_sink_rate` converts to a `balloon_climb_rate` or a `climb_rate`, but not to another child
 * of `climb_rate`. A `balloon_climb_rate` declares nothing, and C++ can't see from it that
 * `balloon_sink_rate` narrowed the pair, so it keeps the general one: it converts to an
 * `aircraft_sink_rate` in one step, and back.
 *
 * Two quantities on the same side declared opposite to each other, such as two children of
 * `sink_rate`, are not diagnosed: only `climb_rate` records that both are sink rates, and C++ can't
 * enumerate the quantities that declare `sink_rate` their opposite.
 *
 * @tparam Q the quantity specification of the opposite quantity
 *
 * @see @ref to_opposite for converting between the two quantities
 * @see [Opposite quantities](docs:users_guide/framework_basics/systems_of_quantities#opposite-quantities)
 * in the User's Guide
 */
template<
#if MP_UNITS_CONSTRAINED_AUTO_NTTP_HACK
  auto Q>
  requires detail::NamedQuantitySpec<MP_UNITS_NONCONST_TYPE(Q)>
#else
  detail::NamedQuantitySpec auto Q>
#endif
constexpr opposite_of_<MP_UNITS_NONCONST_TYPE(Q)> opposite_of;

/**
 * Quantity Specification
 *
 * This type specifies all the properties of a quantity and allow modeling most of the quantities in the ISO 80000.
 * It serves to define base and derived quantities as well as quantity kinds. Each quantity specification
 * provides an information on how this quantity relates to other quantities, specifies its dimension, and character.
 *
 * Quantity character can be derived from other quantities or explicitly overriden through a template parameter.
 *
 * Binding a proper unit to a quantity specification via an indexing operator (`operator[]`) results
 * in a quantity reference.
 *
 * Call operator may be used to change the type of a provided quantity.
 *
 * Two quantity specifications are deemed equal when they are of the same type. With that, both strong
 * types `speed` and `velocity` are considered not equal to `derived_dimension<length, per<time>>` or
 * to each other.
 */
#if MP_UNITS_API_NO_CRTP
template<auto... Args>
  requires detail::QuantitySpecArguments<Args...>
#else
template<typename Self, auto... Args>
  requires detail::QuantitySpecArguments<Args...>
#endif
struct quantity_spec;

MP_UNITS_EXPORT_END

namespace detail {

template<typename... E>
constexpr bool is_sign_tagged<derived_quantity_spec<struct mp_units::non_negative, E...>> = true;
template<typename... E>
constexpr bool is_sign_tagged<derived_quantity_spec<struct mp_units::possibly_negative, E...>> = true;
// a kind keeps the sign tag of its expression inside: `kind_of<derived_quantity_spec<non_negative>>`
template<typename Q>
constexpr bool is_sign_tagged<kind_of_<Q>> = is_sign_tagged<Q>;

template<typename Q>
struct untagged_derived;

// A named quantity keeps its equation without the sign tag
template<auto Eq>
constexpr auto untagged_equation = Eq;
template<auto Eq>
  requires is_sign_tagged<MP_UNITS_NONCONST_TYPE(Eq)>
constexpr auto untagged_equation<Eq> = strip_sign(Eq);

template<typename... Expr>
constexpr auto dimension_of<derived_quantity_spec<struct mp_units::non_negative, Expr...>> =
  dimension_of<derived_quantity_spec<Expr...>>;

template<typename... Expr>
constexpr auto dimension_of<derived_quantity_spec<struct mp_units::possibly_negative, Expr...>> =
  dimension_of<derived_quantity_spec<Expr...>>;

// opposite quantities

template<typename T>
constexpr bool is_opposite_of_tag = false;
template<typename Q>
constexpr bool is_opposite_of_tag<opposite_of_<Q>> = true;

template<auto... Args>
[[nodiscard]] consteval std::size_t opposite_of_count()
{
  return (std::size_t{0} + ... + std::size_t{is_opposite_of_tag<MP_UNITS_NONCONST_TYPE(Args)>});
}

template<auto Arg, auto... Rest>
[[nodiscard]] consteval QuantitySpec auto declared_opposite()
{
  if constexpr (is_opposite_of_tag<MP_UNITS_NONCONST_TYPE(Arg)>)
    return Arg._quantity_spec_;
  else
    return detail::declared_opposite<Rest...>();
}

// A quantity whose parent doesn't carry the same opposite declares its opposite itself
template<typename P>
[[nodiscard]] consteval bool declares_opposite_itself()
{
  if constexpr (!HasOpposite<MP_UNITS_NONCONST_TYPE(P::_parent_)>)
    return true;
  else
    return !std::is_same_v<MP_UNITS_NONCONST_TYPE(P::_opposite_), MP_UNITS_NONCONST_TYPE(P::_parent_._opposite_)>;
}

// `_opposite_` is the quantity declared opposite by this quantity or by its nearest ancestor that
// declares one, and `_outermost_opposite_` the one declared by its farthest such ancestor. The
// other side of a pair doesn't know about the declaration, so `are_opposite` asks from both
// sides. A quantity without such an ancestor has neither.
//
// A child that declares nothing gets the members of its parent. The base depends on the parent
// alone, so siblings share one instantiation, and a quantity outside every pair gets an empty
// base shared by all of them.
template<typename Parent>
struct inherited_opposite {
  static constexpr decltype(Parent::_opposite_) _opposite_{};
  static constexpr decltype(Parent::_outermost_opposite_) _outermost_opposite_{};
};

template<typename Parent, typename Opposite>
struct outermost_opposite {
  static constexpr Opposite _outermost_opposite_{};
};

template<HasOpposite Parent, typename Opposite>
struct outermost_opposite<Parent, Opposite> {
  static constexpr decltype(Parent::_outermost_opposite_) _outermost_opposite_{};
};

// A quantity that declares an opposite. The checks that need the parent live here. They see only
// the chains of the two quantities, so two quantities on the side of a pair that doesn't declare
// it, such as two children of `sink_rate`, can still be declared opposite to each other.
template<typename Parent, typename Opposite, bool NewKind, std::size_t Count, character_mask Character,
         bool NonNegative>
struct declared_opposite_base : outermost_opposite<Parent, Opposite> {
  static constexpr Opposite _opposite_{};

  // The checks on the declaring quantity live here too, so that a quantity that declares no
  // opposite doesn't evaluate them
  static_assert(Count <= 1, "a quantity can declare only one opposite");
  static_assert(detail::is_real_scalar(Character), "only real scalar quantities can have an opposite");
  static_assert(!NonNegative,
                "a non-negative quantity can't declare an opposite or be declared one, because the opposite "
                "would be non-positive; use `possibly_negative`");

  static_assert(detail::is_real_scalar(Opposite::_character_), "only real scalar quantities can have an opposite");
  static_assert(!Opposite::_is_non_negative_,
                "a non-negative quantity can't declare an opposite or be declared one, because the opposite would be "
                "non-positive; use `possibly_negative`");

  static_assert(!NewKind &&
                  std::is_same_v<decltype(detail::get_kind_tree_root(Opposite{})),
                                 decltype(detail::get_kind_tree_root(Parent{}))> &&
                  !detail::is_ancestor_or_self<Opposite, Parent>(),
                "an opposite is a quantity of the same kind that is not an ancestor");

  // A declaration may refine the one inherited from an ancestor. The new opposite is then a
  // descendant of the inherited one (`aircraft_climb_rate` opposite to `aircraft_sink_rate` below
  // `climb_rate` opposite to `sink_rate`).
  static_assert(
    [] {
      if constexpr (HasOpposite<Parent>) {
        using inherited = MP_UNITS_NONCONST_TYPE(Parent::_opposite_);
        return !std::is_same_v<inherited, Opposite> && detail::is_ancestor_or_self<inherited, Opposite>();
      } else
        return true;
    }(),
    "an opposite declared below another one is a descendant of the inherited opposite");

  // A declaration may also refine one made from the other side. The opposite then inherits its own
  // opposite from an ancestor, so the new quantity lies below that inherited opposite, and the
  // pair is more specific on both sides. Restating a pair one level down on either side would
  // leave two declarations of one relation.
  static_assert(
    [] {
      if constexpr (HasOpposite<Opposite>)
        return detail::is_ancestor_or_self<MP_UNITS_NONCONST_TYPE(Opposite::_opposite_), Parent>() &&
               !detail::declares_opposite_itself<Opposite>();
      else
        return true;
    }(),
    "the opposite already has an opposite, and this quantity doesn't refine that pair: it lies outside the "
    "inherited opposite of the opposite, or the opposite declares that pair itself");
};

struct no_opposite {};

// Alias templates choose the base without a class template specialization per quantity: 0 for a
// quantity whose parent is outside every pair, 1 for one whose parent is in a pair, 2 for one that
// declares a pair. Only the second asks whether the quantity stays in the pair of its parent.
template<int Kind>
struct opposite_base_selector {
  template<auto QS, auto CharacterSource, auto... Args>
  using type = no_opposite;
};

// A child inherits the pair of its parent only while it stays a real scalar of the same kind. A
// vector or complex child, or one declared a strict kind, leaves the pair, and so do its descendants.
// A child defined with an equation takes its character from the equation, so `CharacterSource` is
// the equation then, and the parent otherwise.
template<>
struct opposite_base_selector<1> {
  template<auto QS, auto CharacterSource, auto... Args>
  using type =
    std::conditional_t<!mp_units::contains<struct mp_units::strict_kind, Args...>() &&
                         detail::is_real_scalar(detail::quantity_character_init<Args...>(CharacterSource._character_)),
                       inherited_opposite<MP_UNITS_NONCONST_TYPE(QS)>, no_opposite>;
};

template<>
struct opposite_base_selector<2> {
  template<auto QS, auto CharacterSource, auto... Args>
  using type = declared_opposite_base<
    MP_UNITS_NONCONST_TYPE(QS), decltype(detail::declared_opposite<Args...>()),
    mp_units::contains<struct mp_units::strict_kind, Args...>(), detail::opposite_of_count<Args...>(),
    detail::quantity_character_init<Args...>(CharacterSource._character_),
    mp_units::contains<struct mp_units::non_negative, Args...>() ||
      (!mp_units::contains<struct mp_units::possibly_negative, Args...>() &&
       detail::is_real_scalar(detail::quantity_character_init<Args...>(CharacterSource._character_)) &&
       QS._is_non_negative_ && CharacterSource._is_non_negative_)>;
};

template<auto QS, auto CharacterSource, auto... Args>
using opposite_base =
  opposite_base_selector<(... || is_opposite_of_tag<MP_UNITS_NONCONST_TYPE(Args)>)
                           ? 2
                           : (HasOpposite<MP_UNITS_NONCONST_TYPE(QS)> ? 1 : 0)>::template type<QS, CharacterSource,
                                                                                               Args...>;

}  // namespace detail

/**
 * Specialization defining a base quantity
 *
 * Base quantity is a quantity in a conventionally chosen subset of a given system of quantities, where no quantity
 * in the subset can be expressed in terms of the other quantities within that subset. They are referred to as
 * being mutually independent since a base quantity cannot be expressed as a product of powers of the other base
 * quantities.
 *
 * This quantity serves as a root/kind for a new hierarchy of quantities of the same kind.
 *
 * Base quantities have real scalar character by default.
 *
 * User should derive a strong type from this class template rather than use it directly in the source code.
 * For example:
 *
 * @code{.cpp}
 * // snippet-template: scoped
 * inline constexpr struct dim_length : base_dimension<"L"> {} dim_length;
 * inline constexpr struct dim_mass : base_dimension<"M"> {} dim_mass;
 * inline constexpr struct dim_time : base_dimension<"T"> {} dim_time;
 *
 * inline constexpr struct length : quantity_spec<dim_length> {} length;
 * inline constexpr struct mass : quantity_spec<dim_mass> {} mass;
 * inline constexpr struct time : quantity_spec<dim_time> {} time;
 * @endcode
 *
 * @note A common convention in this library is to assign the same name for a type and an object of this type.
 *       Besides defining them user never works with the types in the source code. All operations
 *       are done on the objects. Contrarily, the types are the only one visible in the compilation
 *       errors. Having them of the same names improves user experience and somehow blurs those separate domains.
 *
 * @tparam BaseDimension base dimension for which a base quantity is being defined
 * @tparam Args optionally a value of a `quantity_character` in case the base quantity should not be real scalar
 */
#if MP_UNITS_API_NO_CRTP
template<detail::BaseDimension auto Dim, detail::QSProperty auto... Args>
struct quantity_spec<Dim, Args...> : detail::quantity_spec_interface {
#else
template<typename Self, detail::BaseDimension auto Dim, detail::QSProperty auto... Args>
struct quantity_spec<Self, Dim, Args...> : detail::quantity_spec_interface<Self> {
#endif
  using _base_type_ = quantity_spec;
  static constexpr decltype(Dim) _dimension_ = Dim;
  static constexpr detail::character_mask _character_ =
    detail::quantity_character_init<Args...>(detail::character_mask{});
  static_assert(!mp_units::contains<struct non_negative, Args...>() || detail::is_real_scalar(_character_),
                "non_negative can only be applied to real scalar quantities");
  static_assert(!(mp_units::contains<struct non_negative, Args...>() &&
                  mp_units::contains<struct possibly_negative, Args...>()),
                "non_negative and possibly_negative are mutually exclusive");
  static constexpr bool _is_non_negative_ = mp_units::contains<struct non_negative, Args...>();
  static_assert(!(... || detail::is_opposite_of_tag<MP_UNITS_NONCONST_TYPE(Args)>),
                "the root of a quantity tree has no quantity of its kind that isn't its descendant, so it can't "
                "have an opposite");

  [[deprecated("2.6.0: use `get_dimension(qs)` instead")]] static constexpr detail::BaseDimension auto dimension =
    _dimension_;
#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  [[deprecated(
    "2.6.0: character is no longer part of the public interface; ask the named quantity concepts "
    "instead")]] static constexpr quantity_character character = detail::definite_character<_character_>();
#endif
};

/**
 * Specialization defining a named quantity being the result of a quantity calculus
 *
 * Derived quantity is a quantity, in a system of quantities, defined in terms of other quantities
 * of that system.
 *
 * This quantity serves as a root/kind for a new hierarchy of quantities of the same kind.
 *
 * Such quantities obtain the character from the derived quantity equation.
 *
 * User should derive a strong type from this class template rather than use it directly in the source code.
 * For example:
 *
 * @code{.cpp}
 * inline constexpr struct area : quantity_spec<pow<2>(length)> {} area;
 * inline constexpr struct volume : quantity_spec<pow<3>(length)> {} volume;
 * inline constexpr struct velocity : quantity_spec<displacement / duration> {} velocity;  // vector
 * inline constexpr struct force : quantity_spec<mass * acceleration> {} force;            // vector
 * @endcode
 *
 * @note A common convention in this library is to assign the same name for a type and an object of this type.
 *       Besides defining them user never works with the types in the source code. All operations
 *       are done on the objects. Contrarily, the types are the only one visible in the compilation
 *       errors. Having them of the same names improves user experience and somehow blurs those separate domains.
 *
 * @tparam Eq quantity equation specification of a derived quantity
 * @tparam Args optionally a value of a `quantity_character` in case the base quantity should not be real scalar
 *              or `strict_kind` in case the quantity is a strict kind
 */
#if MP_UNITS_API_NO_CRTP
template<detail::DerivedQuantitySpec auto Eq, detail::QSProperty auto... Args>
  requires(!detail::is_sign_tagged<MP_UNITS_NONCONST_TYPE(Eq)>)
struct quantity_spec<Eq, Args...> : detail::quantity_spec_interface {
#else
template<typename Self, detail::DerivedQuantitySpec auto Eq, detail::QSProperty auto... Args>
  requires(!detail::is_sign_tagged<MP_UNITS_NONCONST_TYPE(Eq)>)
struct quantity_spec<Self, Eq, Args...> : detail::quantity_spec_interface<Self> {
#endif
  using _base_type_ = quantity_spec;
  // The equation is kept without a sign tag. The tag is read from `Eq` itself.
  static constexpr decltype(detail::untagged_equation<Eq>) _equation_ = detail::untagged_equation<Eq>;

  static constexpr detail::character_mask _character_ = detail::quantity_character_init<Args...>(Eq._character_);
  static_assert(!mp_units::contains<struct non_negative, Args...>() || detail::is_real_scalar(_character_),
                "non_negative can only be applied to real scalar quantities");
  static_assert(!(mp_units::contains<struct non_negative, Args...>() &&
                  mp_units::contains<struct possibly_negative, Args...>()),
                "non_negative and possibly_negative are mutually exclusive");
  static constexpr bool _is_non_negative_ =
    mp_units::contains<struct non_negative, Args...>() || (!mp_units::contains<struct possibly_negative, Args...>() &&
                                                           detail::is_real_scalar(_character_) && Eq._is_non_negative_);
  static_assert(!(... || detail::is_opposite_of_tag<MP_UNITS_NONCONST_TYPE(Args)>),
                "the root of a quantity tree has no quantity of its kind that isn't its descendant, so it can't "
                "have an opposite");

  [[deprecated("2.6.0: use `get_dimension(qs)` instead")]] static constexpr Dimension auto dimension =
    detail::dimension_of<MP_UNITS_NONCONST_TYPE(Eq)>;
#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  [[deprecated(
    "2.6.0: character is no longer part of the public interface; ask the named quantity concepts "
    "instead")]] static constexpr quantity_character character = detail::definite_character<_character_>();
#endif
};

// An equation with a sign tag defines the same quantity as the equation without it, with
// the tag as a property of the same name, unless the definition states one itself. So the tag never
// changes which kind of definition is selected: `pressure / pressure` stays a child of dimensionless.
namespace detail {

template<auto Eq, auto... Args>
constexpr bool forward_sign_tag = !mp_units::contains<struct mp_units::non_negative, Args...>() &&
                                  !mp_units::contains<struct mp_units::possibly_negative, Args...>();

template<auto Eq>
constexpr bool tagged_non_negative =
  std::is_same_v<typename untagged_derived<MP_UNITS_NONCONST_TYPE(Eq)>::tag, struct mp_units::non_negative>;

}  // namespace detail

namespace detail {

template<auto Eq, auto... Args>
constexpr int sign_forward_mode = !forward_sign_tag<Eq, Args...> ? 0 : (tagged_non_negative<Eq> ? 1 : 2);

// chosen lazily, so that only the selected base is ever named
template<int Mode, typename Self, auto Eq, auto... Args>
struct sign_forward_base;

#if MP_UNITS_API_NO_CRTP
template<typename Self, auto Eq, auto... Args>
struct sign_forward_base<0, Self, Eq, Args...> {
  using type = quantity_spec<untagged_equation<Eq>, Args...>;
};
template<typename Self, auto Eq, auto... Args>
struct sign_forward_base<1, Self, Eq, Args...> {
  using type = quantity_spec<untagged_equation<Eq>, Args..., mp_units::non_negative>;
};
template<typename Self, auto Eq, auto... Args>
struct sign_forward_base<2, Self, Eq, Args...> {
  using type = quantity_spec<untagged_equation<Eq>, Args..., mp_units::possibly_negative>;
};
#else
template<typename Self, auto Eq, auto... Args>
struct sign_forward_base<0, Self, Eq, Args...> {
  using type = quantity_spec<Self, untagged_equation<Eq>, Args...>;
};
template<typename Self, auto Eq, auto... Args>
struct sign_forward_base<1, Self, Eq, Args...> {
  using type = quantity_spec<Self, untagged_equation<Eq>, Args..., mp_units::non_negative>;
};
template<typename Self, auto Eq, auto... Args>
struct sign_forward_base<2, Self, Eq, Args...> {
  using type = quantity_spec<Self, untagged_equation<Eq>, Args..., mp_units::possibly_negative>;
};
#endif

}  // namespace detail

#if MP_UNITS_API_NO_CRTP
template<detail::DerivedQuantitySpec auto Eq, detail::QSProperty auto... Args>
  requires detail::is_sign_tagged<MP_UNITS_NONCONST_TYPE(Eq)>
struct quantity_spec<Eq, Args...> :
    detail::sign_forward_base<detail::sign_forward_mode<Eq, Args...>, void, Eq, Args...>::type {};
#else
template<typename Self, detail::DerivedQuantitySpec auto Eq, detail::QSProperty auto... Args>
  requires detail::is_sign_tagged<MP_UNITS_NONCONST_TYPE(Eq)>
struct quantity_spec<Self, Eq, Args...> :
    detail::sign_forward_base<detail::sign_forward_mode<Eq, Args...>, Self, Eq, Args...>::type {};
#endif

namespace detail {

template<QuantitySpec auto Q, bool = requires { Q._equation_; }>
struct propagate_equation {};

template<QuantitySpec auto Q>
struct propagate_equation<Q, true> {
  static constexpr decltype(Q._equation_) _equation_ = Q._equation_;
};

#if !MP_UNITS_API_NO_CRTP
// One base for a quantity defined by its parent alone, a class template so that quantities with
// the same parent and arguments share one instantiation: in CRTP mode each quantity instantiates its
// own `quantity_spec` base, and an alias would make each of them choose the opposite base again.
// Without CRTP the `quantity_spec` specialization is itself shared, so it names both bases directly.
template<auto QS, auto... Args>
struct child_quantity_spec_base : propagate_equation<QS>, opposite_base<QS, QS, Args...> {};
#endif

}  // namespace detail

/**
 * Specialization defining a leaf quantity in the hierarchy
 *
 * Quantities of the same kind form a hierarchy. This specialization adds new leaf to such a tree which
 * can later be used as a parent by other quantities.
 *
 * The character of those quantities by default is derived from the parent quantity but can be overriden
 * by explicitly passing a property.
 *
 * User should derive a strong type from this class template rather than use it directly in the source code.
 * For example:
 *
 * @code{.cpp}
 * // snippet-template: scoped
 * inline constexpr struct width : quantity_spec<length> {} width;
 * inline constexpr struct height : quantity_spec<length> {} height;
 * inline constexpr struct diameter : quantity_spec<width> {} diameter;
 * inline constexpr struct displacement : quantity_spec<length, quantity_tensor_order::vector> {} displacement;
 * inline constexpr struct voltage_phasor : quantity_spec<voltage, quantity_field::complex> {} voltage_phasor;
 * @endcode
 *
 * @note A common convention in this library is to assign the same name for a type and an object of this type.
 *       Besides defining them user never works with the types in the source code. All operations
 *       are done on the objects. Contrarily, the types are the only one visible in the compilation
 *       errors. Having them of the same names improves user experience and somehow blurs those separate domains.
 *
 * @tparam Q quantity specification of a parent quantity
 * @tparam Args optionally a value of a `quantity_character` in case the base quantity should not be real scalar
 *              or `strict_kind` in case the quantity is a strict kind
 */
#if MP_UNITS_API_NO_CRTP
template<detail::NamedQuantitySpec auto QS, detail::QSProperty auto... Args>
struct quantity_spec<QS, Args...> :
    detail::propagate_equation<QS>,
    detail::opposite_base<QS, QS, Args...>,
    detail::quantity_spec_interface {
#else
template<typename Self, detail::NamedQuantitySpec auto QS, detail::QSProperty auto... Args>
struct quantity_spec<Self, QS, Args...> :
    detail::child_quantity_spec_base<QS, Args...>,
    detail::quantity_spec_interface<Self> {
#endif
  using _base_type_ = quantity_spec;
  static constexpr decltype(QS) _parent_ = QS;
  static constexpr detail::character_mask _character_ = detail::quantity_character_init<Args...>(QS._character_);
  static_assert(!mp_units::contains<struct non_negative, Args...>() || detail::is_real_scalar(_character_),
                "non_negative can only be applied to real scalar quantities");
  static_assert(!(mp_units::contains<struct non_negative, Args...>() &&
                  mp_units::contains<struct possibly_negative, Args...>()),
                "non_negative and possibly_negative are mutually exclusive");
  static constexpr bool _is_non_negative_ =
    mp_units::contains<struct non_negative, Args...>() || (!mp_units::contains<struct possibly_negative, Args...>() &&
                                                           detail::is_real_scalar(_character_) && QS._is_non_negative_);

  [[deprecated("2.6.0: use `get_dimension(qs)` instead")]] static constexpr Dimension auto dimension =
    detail::dimension_of<MP_UNITS_NONCONST_TYPE(QS)>;
#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  [[deprecated(
    "2.6.0: character is no longer part of the public interface; ask the named quantity concepts "
    "instead")]] static constexpr quantity_character character = detail::definite_character<_character_>();
#endif
};

// clang-format off
/**
 * Specialization defining a leaf derived quantity in the hierarchy and refining paren't equation
 *
 * Quantities of the same kind form a hierarchy. This specialization adds new leaf to such a tree which
 * can later be used as a parent by other quantities. Additionally, this definition adds additional
 * constraints on the derived quantity's equation.
 *
 * Such quantities obtain the character from the derived quantity equation.
 *
 * User should derive a strong type from this class template rather than use it directly in the source code.
 * For example:
 *
 * @code{.cpp}
 * inline constexpr struct angular_measure : quantity_spec<dimensionless, arc_length / radius, strict_kind> {} angular_measure;
 * inline constexpr struct velocity : quantity_spec<speed, displacement / duration> {} velocity;
 * inline constexpr struct weight : quantity_spec<force, mass * acceleration_of_free_fall> {} weight;
 * inline constexpr struct kinetic_energy : quantity_spec<mechanical_energy, mass * pow<2>(speed)> {} kinetic_energy;
 * @endcode
 *
 * @note A common convention in this library is to assign the same name for a type and an object of this type.
 *       Besides defining them user never works with the types in the source code. All operations
 *       are done on the objects. Contrarily, the types are the only one visible in the compilation
 *       errors. Having them of the same names improves user experience and somehow blurs those separate domains.
 *
 * @tparam Q quantity specification of a parent quantity
 * @tparam Args optionally a value of `quantity_character` in case the base quantity should not
 *              be real scalar or `strict_kind` in case the quantity is a strict kind
 */
// clang-format on
#if MP_UNITS_API_NO_CRTP
template<detail::NamedQuantitySpec auto QS, detail::DerivedQuantitySpec auto Eq, detail::QSProperty auto... Args>
  requires(mp_units::utility::explicitly_convertible(Eq, QS))
struct quantity_spec<QS, Eq, Args...> : detail::opposite_base<QS, Eq, Args...>, detail::quantity_spec_interface {
#else
template<typename Self, detail::NamedQuantitySpec auto QS, detail::DerivedQuantitySpec auto Eq,
         detail::QSProperty auto... Args>
  requires(mp_units::utility::explicitly_convertible(Eq, QS))
struct quantity_spec<Self, QS, Eq, Args...> :
    detail::opposite_base<QS, Eq, Args...>,
    detail::quantity_spec_interface<Self> {
#endif
  using _base_type_ = quantity_spec;
  static constexpr decltype(QS) _parent_ = QS;
  // The equation is kept without a sign tag. The tag is read from `Eq` itself.
  static constexpr decltype(detail::untagged_equation<Eq>) _equation_ = detail::untagged_equation<Eq>;

  static constexpr detail::character_mask _character_ = detail::quantity_character_init<Args...>(Eq._character_);
  static_assert(!mp_units::contains<struct non_negative, Args...>() || detail::is_real_scalar(_character_),
                "non_negative can only be applied to real scalar quantities");
  static_assert(!(mp_units::contains<struct non_negative, Args...>() &&
                  mp_units::contains<struct possibly_negative, Args...>()),
                "non_negative and possibly_negative are mutually exclusive");
  static constexpr bool _is_non_negative_ =
    mp_units::contains<struct non_negative, Args...>() ||
    (!mp_units::contains<struct possibly_negative, Args...>() && detail::is_real_scalar(_character_) &&
     (QS._is_non_negative_ && Eq._is_non_negative_));

  [[deprecated("2.6.0: use `get_dimension(qs)` instead")]] static constexpr Dimension auto dimension =
    detail::dimension_of<MP_UNITS_NONCONST_TYPE(QS)>;
#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  [[deprecated(
    "2.6.0: character is no longer part of the public interface; ask the named quantity concepts "
    "instead")]] static constexpr quantity_character character = detail::definite_character<_character_>();
#endif
};

namespace detail {

// The members of a derived specification whose arguments are led by the sign tag `Tag`
template<typename Self, typename Tag, typename... Expr>
// NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility) - the direct derived class is `derived_quantity_spec_impl`, not `Self`
struct derived_quantity_spec_core :
#if MP_UNITS_API_NO_CRTP
    quantity_spec_interface,
#else
    quantity_spec_interface<Self>,
#endif
    expr_fractions<dimensionless, Expr...> {
  using _base_ = expr_fractions<dimensionless, Expr...>;

  static constexpr detail::character_mask _character_ =
    detail::derived_quantity_character(typename _base_::_num_{}, typename _base_::_den_{});
  static constexpr bool _is_non_negative_ = std::is_same_v<Tag, struct mp_units::non_negative>;

  // A specification with a kind factor admits several characters, like a quantity kind, so its
  // member is ill-formed on use like a kind's, and the MSVC hack omits it for the same reason
#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  [[deprecated(
    "2.6.0: character is no longer part of the public interface; ask the named quantity concepts "
    "instead")]] static constexpr quantity_character character = detail::definite_character<_character_>();
#endif
};

// Without a sign tag, which is nearly every derived specification, the members are spelled out
// here rather than inherited from `derived_quantity_spec_core`, which saves one class instantiation
// per derived specification.
template<typename... Expr>
struct derived_quantity_spec_impl :
#if MP_UNITS_API_NO_CRTP
    quantity_spec_interface,
#else
    quantity_spec_interface<derived_quantity_spec<Expr...>>,
#endif
    expr_fractions<dimensionless, Expr...> {
  using _base_type_ = derived_quantity_spec_impl;
  using _base_ = expr_fractions<dimensionless, Expr...>;

  static constexpr detail::character_mask _character_ =
    detail::derived_quantity_character(typename _base_::_num_{}, typename _base_::_den_{});
  static constexpr bool _is_non_negative_ =
    detail::factors_are_non_negative<typename _base_::_num_, typename _base_::_den_>;

#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  [[deprecated(
    "2.6.0: character is no longer part of the public interface; ask the named quantity concepts "
    "instead")]] static constexpr quantity_character character = detail::definite_character<_character_>();
#endif
};

template<typename... Expr>
struct derived_quantity_spec_impl<struct mp_units::non_negative, Expr...> :
    derived_quantity_spec_core<derived_quantity_spec<struct mp_units::non_negative, Expr...>,
                               struct mp_units::non_negative, Expr...> {
  using _base_type_ = derived_quantity_spec_impl;
};

template<typename... Expr>
struct derived_quantity_spec_impl<struct mp_units::possibly_negative, Expr...> :
    derived_quantity_spec_core<derived_quantity_spec<struct mp_units::possibly_negative, Expr...>,
                               struct mp_units::possibly_negative, Expr...> {
  using _base_type_ = derived_quantity_spec_impl;
};

}  // namespace detail

/**
 * A specification of a derived quantity
 *
 * Derived quantity is a quantity, in a system of quantities, defined in terms of other quantities of that system.
 * Its dimension is an expression of the dependence of a quantity on the base quantities of a system of
 * quantities as a product of powers of factors corresponding to the base quantities, omitting any numerical factors.
 *
 * Instead of using a raw list of exponents this library decided to use symbolic expression syntax to make types
 * more digestable for the user both for quantity specification and its dimension. The positive exponents are ordered
 * first and all negative exponents are put as a list into the `per<...>` class template. If a power of exponent
 * is different than `1` the quantity type is enclosed in `power<Q, Num, Den>` class template. Otherwise, it is
 * just put directly in the list without any wrapper. In case all of the exponents are negative than the
 * `dimensionless`/`dimension_one` is put in the front to increase the readability.
 *
 * The character of those quantities is derived from ingredients or overriden with a template parameter.
 *
 * For example:
 *
 * @code{.cpp}
 * constexpr auto frequency = inverse(period_duration);
 * constexpr auto area = pow<2>(length);
 * constexpr auto speed = distance / duration;
 * constexpr auto velocity = displacement / duration;
 * constexpr auto acceleration = velocity / duration;
 * @endcode
 *
 * - the type of `frequency` is `derived_quantity_spec<dimensionless, per<period_duration>>`
 * - the dimension type of `frequency` is `derived_dimension<dimension_one, per<dim_time>>`
 * - the type of `area` is `derived_quantity_spec<power<length, 2>>`
 * - the dimension type of `area` is `derived_dimension<power<dim_length, 2>>`
 * - the type of `speed` is `derived_quantity_spec<distance, per<duration>>`
 * - the dimension type of `speed` is `derived_dimension<dim_length, per<dim_time>>`
 * - the type of `velocity` is `derived_quantity_spec<displacement, per<duration>>`
 * - the dimension type of `velocity` is `derived_dimension<dim_length, per<dim_time>>`
 * - the type of `acceleration` is `derived_quantity_spec<velocity, per<duration>>`
 * - the dimension type of `acceleration` is `derived_dimension<dim_length, per<power<dim_time, 2>>>`
 *
 * @tparam Expr a parameter pack consisting tokens allowed in the quantity specification
 *         (named quantity specification, `dimensionless`, `power<Q, Num, Den>`, `per<...>`)
 *
 * @note User should not instantiate this type! It is not exported from the C++ module. The library will
 *       instantiate this type automatically based on the dimensional arithmetic equation provided by the user.
 */
template<detail::SymbolicTerm... Expr>
// TODO Restore `final` in V3
struct derived_quantity_spec : detail::derived_quantity_spec_impl<Expr...> {};

/**
 * The quantity of dimension one
 *
 * A count, such as `3 * one`, is of this kind, and a ratio of two quantities of the same kind
 * converts to it. Most quantities of dimension one are its children, such as _refractive index_ or
 * _relative permittivity_, and they add to each other and to it. With the unit @ref one, they also
 * take a raw number wherever a quantity is expected.
 *
 * A few are strict kinds instead, such as _angular measure_, _solid angular measure_, _number of
 * entities_, and _storage capacity_. They have dimension one too, but each is a kind of its own,
 * so it doesn't add to or implicitly convert to `dimensionless` or its children, and it doesn't
 * take a raw number. The unit @ref one measures them too, but `3 * one` is a quantity of the kind of
 * `dimensionless`, so it converts to them only explicitly, as in
 * `isq::angular_measure(3 * one)`:
 *
 * @code{.cpp}
 * // the gain of an amplifier, a ratio of two powers
 * inline constexpr struct power_gain : quantity_spec<dimensionless> {} power_gain;
 *
 * quantity gain = power_gain(2. * kW / (1. * kW));  // 2
 * quantity total = gain + 0.5;                      // 2.5, a raw number needs no `* one`
 * // auto bad = gain + 0.5 * rad;                   // ❌ an angle is a strict kind
 * @endcode
 *
 * @see [Dimensionless Quantities](docs:users_guide/framework_basics/dimensionless_quantities) in the
 * User's Guide
 * @see [dimensionless Hierarchy](docs:reference/systems_reference/hierarchies/dimensionless) in the
 * Systems Reference
 */
MP_UNITS_EXPORT QUANTITY_SPEC(dimensionless, derived_quantity_spec<>{});

template<QuantitySpec Q>
  requires detail::SymbolicArg<Q> && (!detail::QuantityKindSpec<Q>) &&
           (detail::get_kind_tree_root(detail::strip_sign(Q{})) == detail::strip_sign(Q{}))
#if MP_UNITS_API_NO_CRTP
// TODO Restore `final` in V3
struct kind_of_<Q> : Q::_base_type_ {
#else
struct kind_of_<Q> : quantity_spec<kind_of_<Q>, Q{}>::_base_type_ {
#endif
  using _base_type_ = kind_of_;
  static constexpr Q _quantity_spec_{};
  // A kind stands for its whole tree, and a signed member of the tree converts to it implicitly, so a
  // kind is non-negative only when the user marked a value so, as `non_negative(2. * A)` does.
  static constexpr bool _is_non_negative_ = detail::is_sign_tagged<Q> && Q::_is_non_negative_;
  // The tree can't tell which orders a kind's quantities hold, as a simple quantity of a kind may store
  // any representation. A kind admits every flag on both axes, and only the representation can restrict it.
  static constexpr detail::character_mask _character_{detail::any_order, detail::any_field};
#if !MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
  // Redeclared so that the one inherited from the tree root, built from the root's character, doesn't
  // answer for the kind. Ill-formed on use, as a kind admits every character. The mask is read through
  // `kind_of_<Q>{}` to keep the call dependent: `_character_` alone is a constant, and Clang would
  // evaluate the call while parsing the template.
  [[deprecated(
    "2.6.0: character is no longer part of the public interface; ask the named quantity concepts "
    "instead")]] static constexpr quantity_character character =
    detail::definite_character<detail::admitted_character(kind_of_<Q>{})>();
#endif
};

/**
 * Every quantity of the kind of `Q`
 *
 * `Q` is the root of a quantity tree or a quantity defined with @ref strict_kind. A unit defined
 * with it measures any quantity of that kind, and a quantity created with that unit alone converts
 * implicitly to every quantity of the kind:
 *
 * @code{.cpp}
 * inline constexpr struct metre final : named_unit<"m", kind_of<isq::length>> {} metre;
 *
 * quantity<isq::height[m]> height = 42 * m;  // `42 * m` may be any length, so it may be a height
 * @endcode
 *
 * @tparam Q the quantity specification whose kind is meant
 *
 * @see [Systems of Quantities](docs:users_guide/framework_basics/systems_of_quantities#modeling-a-quantity-kind)
 * in the User's Guide
 */
MP_UNITS_EXPORT template<
#if MP_UNITS_CONSTRAINED_AUTO_NTTP_HACK
  auto Q>
  requires QuantitySpec<decltype(Q)> && requires { typename kind_of_<decltype(Q)>; }
#else
  QuantitySpec auto Q>
  requires requires { typename kind_of_<MP_UNITS_NONCONST_TYPE(Q)>; }
#endif
constexpr kind_of_<MP_UNITS_NTTP_HACK(decltype(Q))> kind_of;

namespace detail {

// Kinds in a quantity equation are kept per factor. `open_kinds` turns an operand `kind_of<K>` into
// the factors of `K`, each a `kind_of_<N>` (a kind factor), so that a product keeps what it knows
// about every factor: a typed operand stays typed and a kind operand stays open. The kind of
// `dimensionless` is the identity of the algebra, like `dimensionless` itself.
template<NamedQuantitySpec Q>
using to_kind_factor = kind_of_<Q>;

template<typename Q>
struct from_kind_factor_impl {
  using type = Q;
};

template<typename N>
struct from_kind_factor_impl<kind_of_<N>> {
  using type = N;
};

template<typename Q>
using from_kind_factor = from_kind_factor_impl<Q>::type;

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto open_kinds(Q q)
{
  if constexpr (!QuantityKindSpec<Q>)
    return q;
  else {
    using kind = MP_UNITS_NONCONST_TYPE(Q::_quantity_spec_);
    if constexpr (std::is_same_v<kind, struct dimensionless>)
      return dimensionless;
    else if constexpr (NamedQuantitySpec<kind>)
      return q;
    else
      return detail::expr_map<to_kind_factor, derived_quantity_spec, struct dimensionless,
                              type_list_of_quantity_spec_less>(kind{});
  }
}

template<typename List>
constexpr bool all_kind_factors = false;

template<typename... Ts>
constexpr bool all_kind_factors<type_list<Ts...>> = (... && QuantityKindSpec<expr_type<Ts>>);

// A result of operands that are all kinds is a kind; any other result is what the product gave.
template<QuantitySpec... From, QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto clone_kind_of(Q q)
{
  if constexpr ((... && QuantityKindSpec<From>))
    return kind_of<Q{}>;
  else
    return q;
}

// The canonical form of a result that kept a kind per factor: all factors open is the kind of the
// product of what they wrap, which is what two kinds multiplied have always produced. A result with
// at least one typed factor keeps its kind factors as they are: a kind factor and a typed factor of
// one tree are different factors, like `width` and `length`, and only the conversion engine relates
// them.
template<QuantitySpec... Operands, QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto close_kinds(Q q)
{
  if constexpr (QuantityKindSpec<Q>)
    return q;
  else if constexpr (std::is_same_v<Q, struct dimensionless>) {
    // everything canceled: a kind only when every operand was one
    if constexpr ((... && QuantityKindSpec<Operands>))
      return kind_of<Q{}>;
    else
      return q;
  } else if constexpr (is_specialization_of<Q, derived_quantity_spec>) {
    if constexpr (all_kind_factors<typename Q::_num_> && all_kind_factors<typename Q::_den_>)
      return kind_of<detail::expr_map<from_kind_factor, derived_quantity_spec, struct dimensionless,
                                      type_list_of_quantity_spec_less>(Q{})>;
    else
      return q;
  } else
    return q;
}

template<QuantitySpec Q>
[[nodiscard]] consteval auto remove_kind(Q q)
{
  if constexpr (QuantityKindSpec<Q>)
    return Q::_quantity_spec_;
  else
    return q;
}

}  // namespace detail

#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS

// The pretty name of a quantity specification, as a user writes it in code: `isq::speed`,
// `isq::length / isq::duration`, or `kind_of<isq::length>`. Empty for a class that only helps to
// define quantity specifications.
template<typename T>
consteval std::string detail::quantity_spec_pretty_name()
{
  if constexpr (!QuantitySpec<T>)
    return {};
  else if constexpr (is_specialization_of<T, derived_quantity_spec>) {
    std::string text = fraction_pretty_name(typename T::_base_::_num_{}, typename T::_base_::_den_{},
                                            []<typename F>() { return quantity_spec_pretty_name<F>(); });
    if constexpr (is_sign_tagged<T>)
      text = (T::_is_non_negative_ ? "non_negative(" : "possibly_negative(") + text + ")";
    return text;
  } else if constexpr (is_specialization_of<T, kind_of_>)
    return "kind_of<" + quantity_spec_pretty_name<MP_UNITS_NONCONST_TYPE(T::_quantity_spec_)>() + ">";
  else if constexpr (std::meta::has_template_arguments(^^T)) {
    // A specialization of a class template `luminous_flux_` is named in code by the variable
    // `luminous_flux` or through the variable template `luminous_flux_of`.
    const specialization_name code = specialization_code_name(^^T);
    if (code.complete) return code.name;
    if (code.name.empty()) return type_pretty_name<T>();
    std::string args;
    for (std::meta::info arg : std::meta::template_arguments_of(^^T))
      args += (args.empty() ? "" : ", ") +
              type_pretty_name(std::meta::is_type(arg) ? arg : std::meta::remove_cv(std::meta::type_of(arg)));
    return code.name + "<" + args + ">";
  } else
    return type_pretty_name<T>();
}

#endif

}  // namespace mp_units
