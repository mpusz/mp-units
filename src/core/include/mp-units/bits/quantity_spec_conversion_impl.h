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

#include <mp-units/bits/quantity_spec_equation_conversion.h>
#include <mp-units/bits/quantity_spec_hierarchy.h>
#include <mp-units/bits/quantity_spec_hierarchy_conversion.h>
#include <mp-units/bits/quantity_spec_sign.h>
#include <mp-units/bits/ratio.h>
#include <mp-units/bits/type_list.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/type_name.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/quantity_spec_definitions.h>
#include <mp-units/framework/symbolic_expression.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <type_traits>
#include <utility>
#endif
#endif

// The entry points of the conversion engine: `convertible` dispatches to the tree rule, the kind
// rules, or the equation rule, and the common quantity specification is derived from it.
namespace mp_units::detail {

template<QuantitySpec From, QuantitySpec To, kind_source Source = quantity_kind>
[[nodiscard]] consteval conversion_rank convertible(From, To)
{
  using enum conversion_rank;
  if constexpr (std::is_same_v<From, To>)
    return implicit;
  else if constexpr (detail::is_sign_tagged<From> || detail::is_sign_tagged<To>)
    // The sign tag is transparent to conversions. The domain is checked on a value.
    return detail::convertible<decltype(detail::strip_sign(From{})), decltype(detail::strip_sign(To{})), Source>(
      detail::strip_sign(From{}), detail::strip_sign(To{}));
  else if constexpr (!std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<From>),
                                     MP_UNITS_NONCONST_TYPE(dimension_of<To>)>)
    return none;
  else if constexpr (QuantityKindSpec<From> || QuantityKindSpec<To>) {
    // The kind rules with a `kind_of<>` on at least one side. A kind root `K` is a named quantity or a
    // derived specification of kind roots. When either side is derived the equation rule runs on `K`
    // itself, told that the source is a kind, so that each downcast step from it within its kind ranks
    // `implicit` (see the kind rules in `quantity_spec_hierarchy_conversion.h`). A target whose own
    // factors name a declared kind the source lacks is of another kind, which only the kind of a unit
    // reaches implicitly. They are inlined here rather than a function of their own, which would be
    // one more instantiation per conversion.
    using from_root = decltype(detail::remove_kind(From{}));
    using to_root = decltype(detail::remove_kind(To{}));
    if constexpr (NamedQuantitySpec<from_root> && NamedQuantitySpec<to_root>) {
      if constexpr (QuantityKindSpec<From>)
        return detail::with_kind_boundary<from_root, to_root,
                                          detail::convertible_from_kind<from_root, to_root, Source>(), Source>();
      else
        return detail::with_kind_boundary<from_root, to_root, detail::convertible_to_kind<from_root, to_root>()>();
    } else {
      constexpr conversion_rank rank =
        detail::convertible_by_equations<from_root, to_root, QuantityKindSpec<From> ? Source : not_a_kind,
                                         QuantityKindSpec<To>>();
      // nested, so that the written kinds are looked at only for an implicit conversion from a kind
      if constexpr (QuantityKindSpec<From> && Source == quantity_kind && rank == implicit) {
        if constexpr (detail::gains_written_kind_v<from_root, to_root>)
          return explicit_only;
        else
          return rank;
      } else
        return rank;
    }
  } else if constexpr (NamedQuantitySpec<From> && NamedQuantitySpec<To>)
    return detail::with_kind_boundary<From, To, detail::convertible_named<From, To>()>();
  else
    return detail::convertible_by_equations<From, To>();
}

[[nodiscard]] consteval bool explicitly_convertible_to_dimensionless(QuantitySpec auto qs)
{
  return detail::convertible(qs, dimensionless) >= conversion_rank::explicit_only;
}

// The common quantity specification (`find_common_quantity_spec`) is the most specific candidate that
// both operands reach (convert to implicitly). Interconvertible candidates are ordered by the
// representative preference below. The candidates are the operands, the proper ancestors of a named
// operand, the kind root of each operand, the factor-wise join of two forms sharing a factor and
// the committed form of operands that keep a kind for some of their factors.
// Whether an operand reaches a candidate is always asked of the engine, never inferred from where
// the candidate came from: the kind root of a derived operand can be out of reach when the operand
// carries a declared kind its root lacks.

struct no_common_quantity_spec {};

// One engine instantiation per ordered pair, whichever rule asks.
template<typename From, typename To>
constexpr bool reaches = detail::convertible(From{}, To{}) == conversion_rank::implicit;

template<typename T, typename... Ts>
[[nodiscard]] consteval bool list_contains(type_list<Ts...>)
{
  return (... || std::is_same_v<T, Ts>);
}

template<typename Acc, typename List>
[[nodiscard]] consteval auto append_unique()
{
  if constexpr (type_list_size<List> == 0)
    return Acc{};
  else if constexpr (detail::list_contains<type_list_front<List>>(Acc{}))
    return detail::append_unique<Acc, type_list_pop_front<List>>();
  else
    return detail::append_unique<type_list_push_back<Acc, type_list_front<List>>, type_list_pop_front<List>>();
}

template<template<typename> typename Pred, typename List>
[[nodiscard]] consteval auto filter()
{
  if constexpr (type_list_size<List> == 0)
    return type_list<>{};
  else if constexpr (Pred<type_list_front<List>>::value)
    return type_list_push_front<decltype(detail::filter<Pred, type_list_pop_front<List>>()), type_list_front<List>>{};
  else
    return detail::filter<Pred, type_list_pop_front<List>>();
}

// A product of factors as the specification `operator*` would build for it: a single factor with
// exponent one is the named specification itself and an empty product is `dimensionless`.
template<typename Num, typename Den>
using spec_of_factors = decltype(detail::expr_make_spec_impl<Num, Den, struct dimensionless, derived_quantity_spec>());

// The factors of a specification as it spells them. The conversion engine reads a kind factor as
// an open factor, one that any quantity of that kind matches. Here it stays `kind_of_<>`, because
// these lists are turned back into specifications.
template<typename Q>
struct spelled_factors {
  using num = type_list<Q>;
  using den = type_list<>;
};

template<DerivedQuantitySpec Q>
struct spelled_factors<Q> {
  using num = Q::_num_;
  using den = Q::_den_;
};

template<>
struct spelled_factors<struct dimensionless> {
  using num = type_list<>;
  using den = type_list<>;
};

// kind factors

// A derived operand that keeps a kind for some of its factors (`kind_of<length> * mass`) has not
// committed those factors to a quantity. Next to an operand that has, each of them commits to the
// factor of the other operand it is the kind of, as a kind does next to a quantity of its kind:
// `kind_of<length> * mass` and `width * kind_of<mass>` meet in `width * mass`.

// How many typed factors of `List` are quantities of the kind `K`.
template<typename K, typename... Ts>
[[nodiscard]] consteval std::size_t factors_of_kind(type_list<Ts...>)
{
  return (std::size_t{0} + ... +
          (!QuantityKindSpec<expr_type<Ts>> &&
           std::is_same_v<MP_UNITS_NONCONST_TYPE(detail::get_kind_tree_root(expr_type<Ts>{})), K>));
}

template<typename K, typename List>
struct factor_of_kind;

template<typename K, typename T, typename... Ts>
struct factor_of_kind<K, type_list<T, Ts...>> :
    std::conditional_t<!QuantityKindSpec<expr_type<T>> &&
                         std::is_same_v<MP_UNITS_NONCONST_TYPE(detail::get_kind_tree_root(expr_type<T>{})), K>,
                       std::type_identity<expr_type<T>>, factor_of_kind<K, type_list<Ts...>>> {};

// A factor as a specification. A kind factor becomes the one typed factor of `Other` that is a
// quantity of its kind, raised to the same power, and stays a kind when there is none or more than
// one.
template<typename E, typename Other>
[[nodiscard]] consteval auto committed_factor()
{
  if constexpr (QuantityKindSpec<expr_type<E>>) {
    using kind = MP_UNITS_NONCONST_TYPE(expr_type<E>::_quantity_spec_);
    if constexpr (detail::factors_of_kind<kind>(Other{}) == 1) {
      constexpr ratio exponent = detail::get_exponent(E{});
      return spec_of_factors<type_list<power_or_T<typename factor_of_kind<kind, Other>::type, exponent>>,
                             type_list<>>{};
    } else
      return spec_of_factors<type_list<E>, type_list<>>{};
  } else
    return spec_of_factors<type_list<E>, type_list<>>{};
}

template<typename Other, typename... Ts>
[[nodiscard]] consteval auto committed_product(type_list<Ts...>)
{
  return (dimensionless * ... * detail::committed_factor<Ts, Other>());
}

// `Q` with its kind factors committed toward the factors of `Other`.
template<typename Q, typename Other>
using committed_toward =
  decltype(detail::committed_product<typename spelled_factors<Other>::num>(typename spelled_factors<Q>::num{}) /
           detail::committed_product<typename spelled_factors<Other>::den>(typename spelled_factors<Q>::den{}));

template<typename Q>
[[nodiscard]] consteval auto proper_ancestors()
{
  if constexpr (HasParent<Q>)
    return type_list_push_front<decltype(detail::proper_ancestors<parent_of<Q>>()), parent_of<Q>>{};
  else
    return type_list<>{};
}

template<QuantitySpec Q1, QuantitySpec Q2>
[[nodiscard]] consteval auto common_quantity_spec_impl();

// the factor-wise join

// The factors two sorted lists share: each base present in both, at the smaller exponent.
template<typename Lhs, typename Rhs>
[[nodiscard]] consteval auto shared_factors()
{
  if constexpr (type_list_size<Lhs> == 0 || type_list_size<Rhs> == 0)
    return type_list<>{};
  else {
    using lhs = type_list_front<Lhs>;
    using rhs = type_list_front<Rhs>;
    if constexpr (std::is_same_v<expr_type<lhs>, expr_type<rhs>>) {
      constexpr ratio lhs_exp = detail::get_exponent(lhs{});
      constexpr ratio rhs_exp = detail::get_exponent(rhs{});
      constexpr ratio common = lhs_exp < rhs_exp ? lhs_exp : rhs_exp;
      // a fractional shared power is not canceled: the join would otherwise produce forms such as
      // `electron_density^½ * number_density^½`, which both operands reach, but which nobody writes as a quantity
      if constexpr (common.den != 1)
        return detail::shared_factors<type_list_pop_front<Lhs>, type_list_pop_front<Rhs>>();
      else
        return type_list_push_front<
          decltype(detail::shared_factors<type_list_pop_front<Lhs>, type_list_pop_front<Rhs>>()),
          power_or_T<expr_type<lhs>, common>>{};
    } else if constexpr (type_list_of_quantity_spec_less<lhs, rhs>::value)
      return detail::shared_factors<type_list_pop_front<Lhs>, Rhs>();
    else
      return detail::shared_factors<Lhs, type_list_pop_front<Rhs>>();
  }
}

// A factor present on both sides in the same part does not change how the sides relate, so
// `R1 * X` reaches `C * X` exactly when `R1` reaches `C`: the shared factors are canceled, the
// remainders' common specification is found, and the shared factors are multiplied back in.
template<typename Q1, typename Q2>
[[nodiscard]] consteval auto join_candidate()
{
  if constexpr (NamedQuantitySpec<Q1> && NamedQuantitySpec<Q2>)
    return type_list<>{};
  else {
    using lhs = spelled_factors<Q1>;
    using rhs = spelled_factors<Q2>;
    if constexpr (!share_a_base<typename lhs::num, typename rhs::num> &&
                  !share_a_base<typename lhs::den, typename rhs::den>)
      return type_list<>{};
    else {
      using shared_num = decltype(detail::shared_factors<typename lhs::num, typename rhs::num>());
      using shared_den = decltype(detail::shared_factors<typename lhs::den, typename rhs::den>());
      if constexpr (type_list_size<shared_num> + type_list_size<shared_den> == 0)
        // a shared base whose only shared power is fractional (`sqrt(n * p)` against `n`)
        return type_list<>{};
      else {
        using rest1 = spec_of_factors<typename simplify_quantity_spec_factors<typename lhs::num, shared_num>::num,
                                      typename simplify_quantity_spec_factors<typename lhs::den, shared_den>::num>;
        using rest2 = spec_of_factors<typename simplify_quantity_spec_factors<typename rhs::num, shared_num>::num,
                                      typename simplify_quantity_spec_factors<typename rhs::den, shared_den>::num>;
        using common = decltype(detail::common_quantity_spec_impl<rest1, rest2>());
        if constexpr (std::is_same_v<common, no_common_quantity_spec>)
          return type_list<>{};
        else
          return type_list<decltype(common{} * spec_of_factors<shared_num, shared_den>{})>{};
      }
    }
  }
}

// The common specification of the operands with their kind factors committed toward each other.
// A `kind_of<>` operand has committed nothing, so its factors commit no kind factor of the other.
template<typename Q1, typename Q2>
[[nodiscard]] consteval auto committed_candidate()
{
  if constexpr (QuantityKindSpec<Q1> || QuantityKindSpec<Q2>)
    return type_list<>{};
  else if constexpr (!KindFactorBearing<Q1> && !KindFactorBearing<Q2>)
    return type_list<>{};
  else {
    using lhs = committed_toward<Q1, Q2>;
    using rhs = committed_toward<Q2, Q1>;
    if constexpr (std::is_same_v<lhs, Q1> && std::is_same_v<rhs, Q2>)
      return type_list<>{};
    else {
      using common = decltype(detail::common_quantity_spec_impl<lhs, rhs>());
      if constexpr (std::is_same_v<common, no_common_quantity_spec>)
        return type_list<>{};
      else
        return type_list<common>{};
    }
  }
}

// What an operand contributes besides itself: its kind root as a plain specification and, for a
// named one, its proper ancestors. `Plain` is the operand with `kind_of<>` removed.
template<typename Plain>
[[nodiscard]] consteval auto operand_candidates()
{
  using root = MP_UNITS_NONCONST_TYPE(detail::get_kind_tree_root(Plain{}));
  if constexpr (NamedQuantitySpec<Plain>)
    return type_list_push_front<decltype(detail::proper_ancestors<Plain>()), root>{};
  else
    return type_list<root>{};
}

// The operands first, then the join, the committed form, the kind roots and the ancestors, each
// candidate once.
template<typename Q1, typename Q2, typename Plain1, typename Plain2>
using common_spec_candidates =
  decltype(detail::append_unique<type_list<>,
                                 type_list_join<type_list<Q1, Q2>, decltype(detail::join_candidate<Plain1, Plain2>()),
                                                decltype(detail::committed_candidate<Q1, Q2>()),
                                                decltype(detail::operand_candidates<Plain1>()),
                                                decltype(detail::operand_candidates<Plain2>())>>());

// the representative of interconvertible candidates

template<typename T>
struct is_committed_spec : std::bool_constant<!QuantityKindSpec<T>> {};

template<typename T>
struct has_kind_factor : std::bool_constant<KindFactorBearing<T>> {};

template<typename T>
struct is_named_form : std::bool_constant<NamedQuantitySpec<T>> {};

// a power of one named quantity (`speed²`, `1 / period_duration`) is named as well, but a named
// specification is preferred to it
template<typename T>
struct is_power_form : std::false_type {};

template<typename... Expr>
struct is_power_form<derived_quantity_spec<Expr...>> :
    std::bool_constant<type_list_size<typename derived_quantity_spec<Expr...>::_num_> +
                         type_list_size<typename derived_quantity_spec<Expr...>::_den_> ==
                       1> {};

template<typename E, typename... Ts>
[[nodiscard]] consteval bool has_factor_at_least(type_list<Ts...>)
{
  return (... ||
          (std::is_same_v<expr_type<Ts>, expr_type<E>> && !(detail::get_exponent(Ts{}) < detail::get_exponent(E{}))));
}

// Whether `List` contains `Sub` as a sub-multiset: every factor of `Sub` with at least its exponent.
template<typename List, typename... Ss>
[[nodiscard]] consteval bool contains_factors(type_list<Ss...>)
{
  return (... && detail::has_factor_at_least<Ss>(List{}));
}

// The exponent of the base of `E` in a factor list, zero when absent.
template<typename E, typename... Ts>
[[nodiscard]] consteval ratio exponent_of(type_list<Ts...>)
{
  ratio result{0};
  ((result = std::is_same_v<expr_type<Ts>, expr_type<E>> ? detail::get_exponent(Ts{}) : result), ...);
  return result;
}

template<typename Num, typename Den, bool Changed>
struct fold_result {
  using num = Num;
  using den = Den;
  static constexpr bool changed = Changed;
};

// Folds the side `ANum / ADen` toward the first factor of `Elems` (one part of the other side) that
// the other side holds to a higher power and whose equation, raised to the excess, the side
// contains: that sub-multiset is replaced by the factor. Only a factor that defines its equation is
// folded to, because expanding any other one is a downcast, and never a declared kind, which the
// fold would silently enter.
template<typename ANum, typename ADen, typename Elems, bool InNum>
[[nodiscard]] consteval auto fold_toward_elems()
{
  if constexpr (type_list_size<Elems> == 0)
    return fold_result<ANum, ADen, false>{};
  else {
    using element = type_list_front<Elems>;
    using factor = expr_type<element>;
    using rest = type_list_pop_front<Elems>;
    constexpr ratio exponent =
      detail::get_exponent(element{}) - detail::exponent_of<element>(std::conditional_t<InNum, ANum, ADen>{});
    if constexpr (!(ratio{0} < exponent))
      return detail::fold_toward_elems<ANum, ADen, rest, InNum>();
    else if constexpr (detail::defines_equation<factor>() && !DeclaredKind<factor>) {
      using eq = equation_of<factor>;
      // a factor in the denominator carries a negative exponent, which inverts its equation
      using sub_num = rational_power_list<std::conditional_t<InNum, typename eq::_num_, typename eq::_den_>, exponent>;
      using sub_den = rational_power_list<std::conditional_t<InNum, typename eq::_den_, typename eq::_num_>, exponent>;
      if constexpr (type_list_size<sub_num> + type_list_size<sub_den> == 0)
        return detail::fold_toward_elems<ANum, ADen, rest, InNum>();
      else if constexpr (detail::contains_factors<ANum>(sub_num{}) && detail::contains_factors<ADen>(sub_den{})) {
        using packed = type_list<power_or_T<factor, exponent>>;
        using num = simplify_quantity_spec_factors<
          merge_quantity_spec_factors<ANum, std::conditional_t<InNum, packed, type_list<>>>, sub_num>::num;
        using den = simplify_quantity_spec_factors<
          merge_quantity_spec_factors<ADen, std::conditional_t<InNum, type_list<>, packed>>, sub_den>::num;
        return fold_result<num, den, true>{};
      } else
        return detail::fold_toward_elems<ANum, ADen, rest, InNum>();
    } else
      return detail::fold_toward_elems<ANum, ADen, rest, InNum>();
  }
}

template<typename ANum, typename ADen, typename BNum, typename BDen>
[[nodiscard]] consteval auto fold_toward()
{
  using from_num = decltype(detail::fold_toward_elems<ANum, ADen, BNum, true>());
  if constexpr (from_num::changed)
    return from_num{};
  else
    return detail::fold_toward_elems<ANum, ADen, BDen, false>();
}

template<typename LhsNum, typename LhsDen, typename RhsNum, typename RhsDen>
struct folded_sides {
  using lhs_num = LhsNum;
  using lhs_den = LhsDen;
  using rhs_num = RhsNum;
  using rhs_den = RhsDen;
};

// Each side is folded toward the other until nothing folds. Every fold replaces factors by one of
// strictly greater depth, so the loop ends.
template<typename LhsNum, typename LhsDen, typename RhsNum, typename RhsDen>
[[nodiscard]] consteval auto fold_sides()
{
  using lhs = decltype(detail::fold_toward<LhsNum, LhsDen, RhsNum, RhsDen>());
  using rhs = decltype(detail::fold_toward<RhsNum, RhsDen, typename lhs::num, typename lhs::den>());
  if constexpr (!lhs::changed && !rhs::changed)
    return folded_sides<LhsNum, LhsDen, RhsNum, RhsDen>{};
  else
    return detail::fold_sides<typename lhs::num, typename lhs::den, typename rhs::num, typename rhs::den>();
}

template<typename... Ts>
[[nodiscard]] consteval int depth_sum(type_list<Ts...>)
{
  return (0 + ... + quantity_spec_depth<expr_type<Ts>>::value);
}

template<typename List, std::size_t I = 0>
[[nodiscard]] consteval std::size_t first_expandable()
{
  if constexpr (I == type_list_size<List>)
    return I;
  else {
    using factor = expr_type<type_list_element<List, I>>;
    if constexpr (HasEquation<factor> && !DeclaredKind<factor>)
      return I;
    else
      return detail::first_expandable<List, I + 1>();
  }
}

template<typename Num, typename Den>
struct factor_lists {
  using num = Num;
  using den = Den;
};

// Every factor with an equation replaced by it, recursively. A declared kind never expands.
template<typename Num, typename Den>
[[nodiscard]] consteval auto expand_all()
{
  constexpr std::size_t in_num = detail::first_expandable<Num>();
  if constexpr (in_num < type_list_size<Num>) {
    using side = substituted<Num, Den, in_num, true>;
    return detail::expand_all<typename side::num, typename side::den>();
  } else {
    constexpr std::size_t in_den = detail::first_expandable<Den>();
    if constexpr (in_den < type_list_size<Den>) {
      using side = substituted<Num, Den, in_den, false>;
      return detail::expand_all<typename side::num, typename side::den>();
    } else
      return factor_lists<Num, Den>{};
  }
}

// Two interconvertible derived forms: fold each toward the other, and when they end identical that
// form is the result. Otherwise the packagings are incompatible and the more composed operand wins
// (the greater sum of factor depths, then fewer factors). On a tie, the expansion is the result.
template<typename Lhs, typename Rhs>
[[nodiscard]] consteval auto fold_pair()
{
  using lhs = spelled_factors<Lhs>;
  using rhs = spelled_factors<Rhs>;
  using folded =
    decltype(detail::fold_sides<typename lhs::num, typename lhs::den, typename rhs::num, typename rhs::den>());
  if constexpr (std::is_same_v<typename folded::lhs_num, typename folded::rhs_num> &&
                std::is_same_v<typename folded::lhs_den, typename folded::rhs_den>)
    return spec_of_factors<typename folded::lhs_num, typename folded::lhs_den>{};
  else {
    constexpr int lhs_depth = detail::depth_sum(typename lhs::num{}) + detail::depth_sum(typename lhs::den{});
    constexpr int rhs_depth = detail::depth_sum(typename rhs::num{}) + detail::depth_sum(typename rhs::den{});
    constexpr std::size_t lhs_count = type_list_size<typename lhs::num> + type_list_size<typename lhs::den>;
    constexpr std::size_t rhs_count = type_list_size<typename rhs::num> + type_list_size<typename rhs::den>;
    if constexpr (lhs_depth > rhs_depth)
      return Lhs{};
    else if constexpr (rhs_depth > lhs_depth)
      return Rhs{};
    else if constexpr (lhs_count < rhs_count)
      return Lhs{};
    else if constexpr (rhs_count < lhs_count)
      return Rhs{};
    else {
      using expanded = decltype(detail::expand_all<typename lhs::num, typename lhs::den>());
      return spec_of_factors<typename expanded::num, typename expanded::den>{};
    }
  }
}

template<typename Acc, typename Rest>
[[nodiscard]] consteval auto fold_members()
{
  if constexpr (type_list_size<Rest> == 0)
    return Acc{};
  else
    return detail::fold_members<decltype(detail::fold_pair<Acc, type_list_front<Rest>>()), type_list_pop_front<Rest>>();
}

// The representative of interconvertible committed forms: a named specification over a derived
// one, a power of one named quantity next, then the fold of the derived forms.
template<typename Members>
[[nodiscard]] consteval auto plain_representative()
{
  using named = decltype(detail::filter<is_named_form, Members>());
  if constexpr (type_list_size<named> > 0)
    return type_list_front<named>{};
  else {
    using powers = decltype(detail::filter<is_power_form, Members>());
    if constexpr (type_list_size<powers> == 1)
      return type_list_front<powers>{};
    else
      return detail::fold_members<type_list_front<Members>, type_list_pop_front<Members>>();
  }
}

template<typename T>
struct is_kind_root : std::bool_constant<(detail::get_kind_tree_root(T{}) == T{})> {};

template<typename... Ts>
[[nodiscard]] consteval auto wrap_kinds(type_list<Ts...>)
{
  return type_list<kind_of_<Ts>...>{};
}

template<typename T>
struct unwrap_kind : std::type_identity<T> {};

template<typename K>
struct unwrap_kind<kind_of_<K>> : std::type_identity<K> {};

template<typename... Ts>
[[nodiscard]] consteval auto unwrap_kinds(type_list<Ts...>)
{
  return type_list<typename unwrap_kind<Ts>::type...>{};
}

// A representative that is not a member of the class is a new form, so that both operands reach it
// is verified. If they do not, the first member of the class is taken instead.
template<typename Op1, typename Op2, typename Class, typename Candidate>
[[nodiscard]] consteval auto verified_representative()
{
  if constexpr (detail::list_contains<Candidate>(Class{}))
    return Candidate{};
  else if constexpr (!reaches<Op1, Candidate>)
    return type_list_front<Class>{};
  else if constexpr (!reaches<Op2, Candidate>)
    return type_list_front<Class>{};
  else
    return Candidate{};
}

template<typename... Ts>
[[nodiscard]] consteval std::size_t kind_factor_count(type_list<Ts...>)
{
  return (std::size_t{0} + ... + QuantityKindSpec<expr_type<Ts>>);
}

// How many factors of an operand are kinds. A `kind_of<>` operand has committed none of its factors,
// which counts as more than any number.
template<typename Op>
[[nodiscard]] consteval std::size_t open_factor_count()
{
  if constexpr (QuantityKindSpec<Op>)
    return static_cast<std::size_t>(-1);
  else
    return detail::kind_factor_count(typename spelled_factors<Op>::num{}) +
           detail::kind_factor_count(typename spelled_factors<Op>::den{});
}

template<typename T>
struct has_no_kind_factor : std::bool_constant<!KindFactorBearing<T>> {};

template<typename... Cs, typename... Ts>
[[nodiscard]] consteval bool any_in(type_list<Cs...>, type_list<Ts...>)
{
  return (... || detail::list_contains<Cs>(type_list<Ts...>{}));
}

// A kind factor is interconvertible with every quantity of its kind, so a class with a member that
// keeps a kind factor also holds forms that say less than that member does, such as its kind root.
// The members to choose from are, in this order: the committed form, the join (a `kind_of<>`
// operand has committed none of its factors, so a join with it doesn't count), a named quantity,
// the only operand in the class or the one with fewer kind factors, the members with no kind
// factor, and finally all of them.
template<typename Op1, typename Op2, typename Committed>
[[nodiscard]] consteval auto committed_members()
{
  if constexpr (type_list_size<decltype(detail::filter<has_kind_factor, Committed>())> == 0)
    return Committed{};
  else {
    using plain1 = MP_UNITS_NONCONST_TYPE(detail::remove_kind(Op1{}));
    using plain2 = MP_UNITS_NONCONST_TYPE(detail::remove_kind(Op2{}));
    using committed_form = decltype(detail::committed_candidate<Op1, Op2>());
    using join = std::conditional_t<QuantityKindSpec<Op1> || QuantityKindSpec<Op2>, type_list<>,
                                    decltype(detail::join_candidate<plain1, plain2>())>;
    using named = decltype(detail::filter<is_named_form, Committed>());
    using closed = decltype(detail::filter<has_no_kind_factor, Committed>());
    constexpr bool has_op1 = detail::list_contains<Op1>(Committed{});
    constexpr bool has_op2 = detail::list_contains<Op2>(Committed{});
    constexpr std::size_t open1 = detail::open_factor_count<Op1>();
    constexpr std::size_t open2 = detail::open_factor_count<Op2>();
    if constexpr (detail::any_in(committed_form{}, Committed{}))
      return committed_form{};
    else if constexpr (detail::any_in(join{}, Committed{}))
      return join{};
    else if constexpr (type_list_size<named> > 0)
      return named{};
    else if constexpr (has_op1 && (!has_op2 || open1 < open2))
      return type_list<Op1>{};
    else if constexpr (has_op2 && (!has_op1 || open2 < open1))
      return type_list<Op2>{};
    else if constexpr (type_list_size<closed> > 0)
      return closed{};
    else
      return Committed{};
  }
}

// The representative of a class of interconvertible candidates, all reached by both operands: a
// committed specification over a kind, and among committed ones the plain representative. A class
// of kinds alone (two kind operands) is decided on the kind roots it wraps, and the result stays a
// kind.
template<typename Op1, typename Op2, typename Class>
[[nodiscard]] consteval auto representative()
{
  if constexpr (type_list_size<Class> == 0)
    return no_common_quantity_spec{};
  else if constexpr (type_list_size<Class> == 1)
    return type_list_front<Class>{};
  else {
    using committed =
      decltype(detail::committed_members<Op1, Op2, decltype(detail::filter<is_committed_spec, Class>())>());
    if constexpr (type_list_size<committed> == 1)
      return type_list_front<committed>{};
    else if constexpr (type_list_size<committed> > 1)
      return detail::verified_representative<Op1, Op2, Class, decltype(detail::plain_representative<committed>())>();
    else {
      using plain = decltype(detail::plain_representative<decltype(detail::unwrap_kinds(Class{}))>());
      if constexpr (is_kind_root<plain>::value)
        return detail::verified_representative<Op1, Op2, Class, kind_of_<plain>>();
      else
        return type_list_front<Class>{};
    }
  }
}

template<typename Kept, bool Dominated>
struct dominance_result {
  using kept = Kept;
  static constexpr bool dominated = Dominated;
};

// `Candidate` against the candidates kept so far: one that reaches it without being reached by it
// is more specific and dominates it, one it dominates is dropped, and one interconvertible with
// it or incomparable to it stays. A dominated candidate leaves the kept list as it was.
template<typename Candidate, typename Original, typename Todo>
[[nodiscard]] consteval auto prune_dominated()
{
  if constexpr (type_list_size<Todo> == 0)
    return dominance_result<type_list<>, false>{};
  else {
    using member = type_list_front<Todo>;
    using rest = type_list_pop_front<Todo>;
    if constexpr (reaches<member, Candidate>) {
      if constexpr (!reaches<Candidate, member>)
        return dominance_result<Original, true>{};
      else {
        using tail = decltype(detail::prune_dominated<Candidate, Original, rest>());
        if constexpr (tail::dominated)
          return tail{};
        else
          return dominance_result<type_list_push_front<typename tail::kept, member>, false>{};
      }
    } else if constexpr (reaches<Candidate, member>)
      return detail::prune_dominated<Candidate, Original, rest>();
    else {
      using tail = decltype(detail::prune_dominated<Candidate, Original, rest>());
      if constexpr (tail::dominated)
        return tail{};
      else
        return dominance_result<type_list_push_front<typename tail::kept, member>, false>{};
    }
  }
}

// What is left after the dominance pass may hold candidates incomparable to each other, which the
// engine's ranks allow (reaching is not transitive across a downcast). The preference among them
// is the representative preference read across classes: a committed specification over a kind, a
// named one over a power of one, over any other derived form. The first of equals wins.
template<typename T>
[[nodiscard]] consteval int candidate_category()
{
  using plain = unwrap_kind<T>::type;
  constexpr int form = NamedQuantitySpec<plain> ? 3 : is_power_form<plain>::value ? 2 : 1;
  return QuantityKindSpec<T> ? form : form + 3;
}

template<typename Best, typename Todo>
[[nodiscard]] consteval auto preferred_candidate()
{
  if constexpr (type_list_size<Todo> == 0)
    return Best{};
  else if constexpr (detail::candidate_category<type_list_front<Todo>>() > detail::candidate_category<Best>())
    return detail::preferred_candidate<type_list_front<Todo>, type_list_pop_front<Todo>>();
  else
    return detail::preferred_candidate<Best, type_list_pop_front<Todo>>();
}

template<typename Preferred, typename Todo>
[[nodiscard]] consteval auto interconvertible_with()
{
  if constexpr (type_list_size<Todo> == 0)
    return type_list<>{};
  else {
    using member = type_list_front<Todo>;
    using rest = decltype(detail::interconvertible_with<Preferred, type_list_pop_front<Todo>>());
    if constexpr (std::is_same_v<member, Preferred>)
      return rest{};
    else if constexpr (!reaches<member, Preferred>)
      return rest{};
    else if constexpr (!reaches<Preferred, member>)
      return rest{};
    else
      return type_list_push_front<rest, member>{};
  }
}

// The class of the preferred candidate among the kept ones, its representative the result.
template<typename Op1, typename Op2, typename Kept>
[[nodiscard]] consteval auto select_representative()
{
  if constexpr (type_list_size<Kept> == 0)
    return no_common_quantity_spec{};
  else if constexpr (type_list_size<Kept> == 1)
    return type_list_front<Kept>{};
  else {
    using preferred = decltype(detail::preferred_candidate<type_list_front<Kept>, type_list_pop_front<Kept>>());
    using equals = decltype(detail::interconvertible_with<preferred, Kept>());
    return detail::representative<Op1, Op2, type_list_push_front<equals, preferred>>();
  }
}

// One pass over the candidates: a candidate not reached by both operands is dropped, the others
// go through the dominance pass, so that what is kept does not depend on the order they came in.
template<typename Op1, typename Op2, typename Kept, typename Candidates>
[[nodiscard]] consteval auto most_specific()
{
  if constexpr (type_list_size<Candidates> == 0)
    return detail::select_representative<Op1, Op2, Kept>();
  else {
    using candidate = type_list_front<Candidates>;
    using rest = type_list_pop_front<Candidates>;
    if constexpr (!reaches<Op1, candidate>)
      return detail::most_specific<Op1, Op2, Kept, rest>();
    else if constexpr (!reaches<Op2, candidate>)
      return detail::most_specific<Op1, Op2, Kept, rest>();
    else {
      using pruned = decltype(detail::prune_dominated<candidate, Kept, Kept>());
      if constexpr (pruned::dominated)
        return detail::most_specific<Op1, Op2, Kept, rest>();
      else
        return detail::most_specific<Op1, Op2, type_list_push_back<typename pruned::kept, candidate>, rest>();
    }
  }
}

template<typename Q>
constexpr bool is_named_kind = false;

template<NamedQuantitySpec K>
constexpr bool is_named_kind<kind_of_<K>> = true;

// The kind of a named quantity `K` against a committed operand it reaches. Every candidate both
// reach is then the operand, a form the operand reaches without being reached by it, or `K` when
// `K` and the operand are interconvertible, and a named quantity wins that tie.
template<typename Kind, typename Other>
[[nodiscard]] consteval auto kind_and_reached_operand()
{
  using named = MP_UNITS_NONCONST_TYPE(Kind::_quantity_spec_);
  if constexpr (!reaches<Other, named>)
    return Other{};
  else if constexpr (!reaches<named, Other>)
    return Other{};
  else
    return named{};
}

// Whether a factor of one operand is opposite to a factor of the other. Their values are measured
// in opposite directions, so a common specification built from the common ancestor of the two
// factors, such as `speed * duration` for `climb_rate * duration` and `sink_rate * duration`,
// would hold values measured in opposite directions as one quantity. A named quantity is also read through its
// equation, as the equation rule reads it: `height_gained` defined as `climb_rate * duration`
// carries `climb_rate` as well.
template<typename Q>
[[nodiscard]] consteval auto factors_of()
{
  if constexpr (QuantityKindSpec<Q>)
    return detail::factors_of<MP_UNITS_NONCONST_TYPE(Q::_quantity_spec_)>();
  else if constexpr (DerivedQuantitySpec<Q>)
    return type_list_join<typename Q::_num_, typename Q::_den_>{};
  else
    return type_list<Q>{};
}

template<typename F, typename G>
[[nodiscard]] consteval bool opposite_factors();

template<typename F, typename... Gs>
[[nodiscard]] consteval bool opposite_to_any(type_list<Gs...>)
{
  return (... || detail::opposite_factors<open_base<expr_type<F>>, open_base<expr_type<Gs>>>());
}

template<typename... Fs, typename L2>
[[nodiscard]] consteval bool any_opposite_pair(type_list<Fs...>, L2 l2)
{
  return (... || detail::opposite_to_any<Fs>(l2));
}

// A side is expanded only when the pair can then be opposite: its equation contains a quantity
// that has an opposite, or the other side does (the side that doesn't declare a pair carries no
// mark, so `sink_rate` is found only from `climb_rate`). `reaches_opposite` is defined below.
template<typename Q, typename Other>
[[nodiscard]] consteval bool expands_to_opposite();

template<typename Q>
[[nodiscard]] consteval bool reaches_opposite_impl();

template<typename Q, typename Other>
[[nodiscard]] consteval bool equations_opposite_to();

template<typename F, typename G>
[[nodiscard]] consteval bool opposite_factors()
{
  if constexpr (detail::OppositePair<F, G>)
    return true;
  else
    return detail::equations_opposite_to<F, G>() || detail::equations_opposite_to<G, F>();
}

// Whether a quantity declares or inherits an opposite, or has a factor that does, directly, through
// its equation, or through the equation of an ancestor. Computed once per operand, so the pairwise search runs only
// when one of the two operands can contain an opposite.
template<typename Q>
constexpr bool reaches_opposite = detail::reaches_opposite_impl<Q>();

template<typename L>
constexpr bool list_reaches_opposite = false;

template<typename... Fs>
constexpr bool list_reaches_opposite<type_list<Fs...>> = (... || reaches_opposite<open_base<expr_type<Fs>>>);

template<typename Q>
[[nodiscard]] consteval bool reaches_opposite_impl()
{
  if constexpr (QuantityKindSpec<Q>)
    return reaches_opposite<MP_UNITS_NONCONST_TYPE(Q::_quantity_spec_)>;
  else if constexpr (DerivedQuantitySpec<Q>)
    return list_reaches_opposite<typename Q::_num_> || list_reaches_opposite<typename Q::_den_>;
  else if constexpr (HasOpposite<Q>)
    return true;
  else if constexpr (!HasEquation<Q>)
    // equations propagate down a branch, so no ancestor has one either
    return false;
  else if constexpr (!HasParent<Q>)
    return reaches_opposite<equation_of<Q>>;
  else if constexpr (!detail::defines_equation<Q>())
    // the equation is the parent's, and the parent also answers for the ancestors above it
    return reaches_opposite<parent_of<Q>>;
  else
    // an equation of its own may drop what the equations of the ancestors say
    return reaches_opposite<equation_of<Q>> || reaches_opposite<parent_of<Q>>;
}

template<typename Q, typename Other>
[[nodiscard]] consteval bool expands_to_opposite()
{
  if constexpr (HasEquation<Q>)
    return reaches_opposite<Other> || reaches_opposite<equation_of<Q>>;
  else
    return false;
}

// Whether a factor of the equation of `Q`, or of the equation of an ancestor of `Q`, is opposite to
// `Other`. A descendant is also what its ancestors are, so a child of `height_gained` that restates
// a more general equation is still a climbed height. Only the equations of the ancestors count, not
// the ancestors themselves: a vector or `subkind` descendant has left the pair of its ancestor. The
// search goes up only while an ancestor has an equation and either side can contain an opposite.
template<typename Q, typename Other>
[[nodiscard]] consteval bool equations_opposite_to()
{
  bool result = false;
  if constexpr (detail::defines_equation<Q>() && detail::expands_to_opposite<Q, Other>())
    result = detail::any_opposite_pair(detail::factors_of<equation_of<Q>>(), type_list<Other>{});
  if constexpr (NamedQuantitySpec<Q> && HasParent<Q>)
    if constexpr (HasEquation<parent_of<Q>> && (reaches_opposite<parent_of<Q>> || reaches_opposite<Other>))
      result = result || detail::equations_opposite_to<parent_of<Q>, Other>();
  return result;
}

template<typename Q1, typename Q2>
constexpr bool have_opposite_factors = detail::any_opposite_pair(detail::factors_of<Q1>(), detail::factors_of<Q2>());

// A concept, as only the conjunction of a concept leaves the search uninstantiated for the pairs
// that fail the check per operand
template<typename Q1, typename Q2>
concept OppositeFactors = (reaches_opposite<Q1> || reaches_opposite<Q2>) && have_opposite_factors<Q1, Q2>;

template<QuantitySpec Q1, QuantitySpec Q2>
[[nodiscard]] consteval auto common_quantity_spec_general()
{
  if constexpr (QuantityKindSpec<Q1> && QuantityKindSpec<Q2>) {
    using plain1 = MP_UNITS_NONCONST_TYPE(Q1::_quantity_spec_);
    using plain2 = MP_UNITS_NONCONST_TYPE(Q2::_quantity_spec_);
    using candidates = decltype(detail::wrap_kinds(
      detail::filter<is_kind_root, common_spec_candidates<plain1, plain2, plain1, plain2>>()));
    return detail::most_specific<Q1, Q2, type_list<>, candidates>();
  } else {
    using plain1 = MP_UNITS_NONCONST_TYPE(detail::remove_kind(Q1{}));
    using plain2 = MP_UNITS_NONCONST_TYPE(detail::remove_kind(Q2{}));
    return detail::most_specific<Q1, Q2, type_list<>, common_spec_candidates<Q1, Q2, plain1, plain2>>();
  }
}

// Two kinds have a kind in common: the candidates are built from the kind roots they wrap, and
// those that are kind roots themselves take part as kinds, so that reaching one and comparing two
// rank as the kinds do (`kind_of<dimensionless>` and `kind_of<duration * frequency>` are
// interconvertible, their committed forms are not).
template<QuantitySpec Q1, QuantitySpec Q2>
[[nodiscard]] consteval auto common_quantity_spec_impl()
{
  if constexpr (std::is_same_v<Q1, Q2>)
    return Q1{};
  else if constexpr (detail::is_sign_tagged<Q1> || detail::is_sign_tagged<Q2>) {
    // The common specification of the unflagged ones, flagged again
    using res = decltype(detail::common_quantity_spec_impl<decltype(detail::strip_sign(Q1{})),
                                                           decltype(detail::strip_sign(Q2{}))>());
    if constexpr (std::is_same_v<res, no_common_quantity_spec>)
      return res{};
    else
      return detail::attach_sign<detail::combine_add(detail::sign_of<Q1>(), detail::sign_of<Q2>())>(res{});
  } else if constexpr (!std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<Q1>),
                                       MP_UNITS_NONCONST_TYPE(dimension_of<Q2>)>)
    return no_common_quantity_spec{};
  else if constexpr (!(NamedQuantitySpec<Q1> && NamedQuantitySpec<Q2>) && OppositeFactors<Q1, Q2>)
    return no_common_quantity_spec{};
  else if constexpr (NamedQuantitySpec<Q1> && NamedQuantitySpec<Q2>) {
    // Two named quantities: every candidate lies on their parent chains, so the most specific one both
    // reach is the operand the other reaches, else the nearest common ancestor when both reach it (a
    // declared kind in between stops that), and two trees have nothing in common.
    if constexpr (reaches<Q1, Q2>)
      return Q2{};
    else if constexpr (reaches<Q2, Q1>)
      return Q1{};
    else if constexpr (!std::is_same_v<hierarchy_root<Q1>, hierarchy_root<Q2>>)
      return no_common_quantity_spec{};
    else if constexpr (detail::OppositePair<Q1, Q2> || OppositeFactors<Q1, Q2>)
      // the values are measured in opposite directions, directly or through the equations, so a
      // common ancestor would hold them as one quantity
      return no_common_quantity_spec{};
    else {
      using ancestor = std::remove_const_t<decltype(detail::nearest_common_ancestor<Q1, Q2>())>;
      if constexpr (reaches<Q1, ancestor> && reaches<Q2, ancestor>)
        return ancestor{};
      else
        return no_common_quantity_spec{};
    }
  } else if constexpr (NamedQuantitySpec<Q2> && reaches<Q1, Q2>) {
    // An operand that reaches a named operand: every candidate both reach then either reaches that
    // named operand without being reached by it (less specific) or is interconvertible with it, and a
    // committed named specification wins every such tie.
    return Q2{};
  } else if constexpr (NamedQuantitySpec<Q1> && reaches<Q2, Q1>) {
    return Q1{};
  } else if constexpr (is_named_kind<Q1> && !QuantityKindSpec<Q2>) {
    if constexpr (reaches<Q1, Q2>)
      return detail::kind_and_reached_operand<Q1, Q2>();
    else
      return detail::common_quantity_spec_general<Q1, Q2>();
  } else if constexpr (is_named_kind<Q2> && !QuantityKindSpec<Q1>) {
    if constexpr (reaches<Q2, Q1>)
      return detail::kind_and_reached_operand<Q2, Q1>();
    else
      return detail::common_quantity_spec_general<Q1, Q2>();
  } else
    return detail::common_quantity_spec_general<Q1, Q2>();
}

template<QuantitySpec Q1, QuantitySpec Q2>
constexpr auto get_common_quantity_spec_result = detail::common_quantity_spec_impl<Q1, Q2>();

template<QuantitySpec Q1, QuantitySpec Q2>
[[nodiscard]] consteval bool have_common_quantity_spec(Q1, Q2)
{
  return !std::is_same_v<std::remove_cvref_t<decltype(get_common_quantity_spec_result<Q1, Q2>)>,
                         no_common_quantity_spec>;
}

// The common quantity specification of two or more operands: the binary result folded from the left,
// which every operand has to reach. The result is `no_common_quantity_spec` when a step has no
// result or an operand doesn't reach the folded one. The common specification of `frequency` and
// `inverse(time)` is `inverse(time)`, whose common specification with `activity` is `activity`,
// which `frequency` doesn't convert to.
template<QuantitySpec Q1, QuantitySpec Q2, QuantitySpec... Rest>
[[nodiscard]] consteval auto fold_common_quantity_spec(Q1, Q2, Rest...)
{
  if constexpr (!detail::have_common_quantity_spec(Q1{}, Q2{}))
    return no_common_quantity_spec{};
  else if constexpr (sizeof...(Rest) == 0)
    return get_common_quantity_spec_result<Q1, Q2>;
  else {
    using folded = decltype(detail::fold_common_quantity_spec(get_common_quantity_spec_result<Q1, Q2>, Rest{}...));
    if constexpr (std::is_same_v<folded, no_common_quantity_spec>)
      return no_common_quantity_spec{};
    else if constexpr (reaches<Q1, folded> && reaches<Q2, folded> && (... && reaches<Rest, folded>))
      return folded{};
    else
      return no_common_quantity_spec{};
  }
}

}  // namespace mp_units::detail
