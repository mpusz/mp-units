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
#include <mp-units/bits/quantity_spec_hierarchy.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/quantity_spec_definitions.h>
#include <mp-units/framework/symbolic_expression.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <type_traits>
#endif
#endif

// The half of the conversion engine that reads only the hierarchy: kind roots, the tree rule for
// two named quantity specifications, and the kind rules for a `kind_of<K>` whose `K` is named.
namespace mp_units::detail {

// The four outcomes a user sees. The public predicates are thresholds on this order.
enum class conversion_rank : std::int8_t { none, cast, explicit_only, implicit };

// What the source of a conversion is. A `kind_of<K>` source has not committed to a position below
// `K`, but as a quantity it stays a quantity of kind `K`. A quantity below a strict kind under `K` is of
// another kind and is reached only explicitly. The kind of a unit only asks whether the unit may
// measure a quantity in the tree of `K`, and there a strict kind is no boundary, so `one` measures
// `isq::angular_measure`. A kind boundary that ranks `none` applies to the kind of a unit as well.
enum kind_source : std::int8_t { not_a_kind, quantity_kind, unit_kind };

// The rank of a conversion is its weakest step.
[[nodiscard]] consteval conversion_rank weaker(conversion_rank lhs, conversion_rank rhs)
{
  return lhs < rhs ? lhs : rhs;
}

// strict kinds

template<typename T>
struct is_strict_kind_impl : std::false_type {};

#if MP_UNITS_API_NO_CRTP
template<auto... Args>
struct is_strict_kind_impl<quantity_spec<Args...>> :
    std::bool_constant<mp_units::contains<struct strict_kind, Args...>()> {};
#else
template<typename Self, auto... Args>
struct is_strict_kind_impl<quantity_spec<Self, Args...>> :
    std::bool_constant<mp_units::contains<struct strict_kind, Args...>()> {};
#endif

template<typename Q>
concept StrictKind = is_strict_kind_impl<typename Q::_base_type_>::value;

// kind roots

template<typename Q>
struct kind_root_impl {
  using type = Q;
};

template<HasParent Q>
  requires(!StrictKind<Q>)
struct kind_root_impl<Q> : kind_root_impl<parent_of<Q>> {};

// A kind factor wraps a kind root, and an open factor has the kind root of what it wraps.
template<typename N>
struct kind_root_impl<kind_of_<N>> {
  using type = N;
};

template<typename N>
struct kind_root_impl<open_factor<N>> : kind_root_impl<N> {};

// The nearest ancestor-or-self declared with `strict_kind`, else the root of the tree.
template<typename Q>
using kind_root = kind_root_impl<Q>::type;

template<QuantitySpec Q>
using to_kind_root = kind_root<Q>;

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto get_kind_tree_root(Q q)
{
  if constexpr (QuantityKindSpec<Q>)
    // `kind_of_` requires a kind tree root, so the wrapped specification is one
    return Q::_quantity_spec_;
  else if constexpr (DerivedQuantitySpec<Q>)
    // builds a derived specification because `get_kind` needs one
    return detail::expr_map<to_kind_root, derived_quantity_spec, struct dimensionless, type_list_of_quantity_spec_less>(
      q);
  else
    return kind_root<Q>{};
}

// opposite quantities

// A descendant takes part in a pair only while every quantity on its chain up to the quantity of
// the pair is a real scalar of the same kind. A vector or complex child has no single sign to
// flip, and a child declared a strict kind is a different kind, so they and their descendants
// follow the tree rule instead. The other side inherits the pair the same way
// (`inherits_opposite`), so a quantity that has an opposite is always such a descendant.
template<typename Of, typename Q>
[[nodiscard]] consteval bool real_scalar_chain()
{
  if constexpr (std::is_same_v<Of, Q>)
    return true;
  else if constexpr (HasParent<Q>)
    return detail::is_real_scalar(Q::_character_) && detail::real_scalar_chain<Of, parent_of<Q>>();
  else
    return false;
}

// `B` is below the outermost opposite of `A` along such a chain
template<typename A, typename B>
[[nodiscard]] consteval bool opposite_by_declaration_of()
{
  if constexpr (HasOpposite<A>) {
    using outermost = MP_UNITS_NONCONST_TYPE(A::_outermost_opposite_);
    return detail::real_scalar_chain<outermost, B>() && std::is_same_v<kind_root<outermost>, kind_root<B>>;
  } else
    return false;
}

template<typename A, typename B>
constexpr bool are_opposite = detail::opposite_by_declaration_of<A, B>() || detail::opposite_by_declaration_of<B, A>();

// The engine asks it of every pair of named quantities, so the conjunction keeps the pairs
// without any opposite free of instantiations
template<typename A, typename B>
concept OppositePair = (HasOpposite<A> || HasOpposite<B>) && are_opposite<A, B>;

// A more specific declaration narrows what a quantity converts to with `to_opposite`. It converts
// only to its nearest declared opposite, its descendants, and its ancestors that are still
// opposite. `aircraft_climb_rate`, declared opposite to `aircraft_sink_rate`, doesn't become an
// `air_sink_rate`.
template<typename A, typename B>
[[nodiscard]] consteval bool within_nearest_opposite_of()
{
  if constexpr (HasOpposite<A>) {
    using opposite = MP_UNITS_NONCONST_TYPE(A::_opposite_);
    return detail::is_ancestor_or_self<opposite, B>() || detail::is_ancestor_or_self<B, opposite>();
  } else
    return true;
}

// A non-negative target, such as an `isq::height` made from an `isq::depth`, would get a negative
// value, so it stays opposite but `to_opposite` doesn't produce it
template<typename From, typename To>
constexpr bool convertible_to_opposite = are_opposite<From, To> && detail::within_nearest_opposite_of<From, To>() &&
                                         detail::within_nearest_opposite_of<To, From>() && !To::_is_non_negative_;

// The tree rule asks it of every pair it gets, so a pair where neither side has an opposite or is
// an open factor doesn't instantiate `open_base`
template<typename From, typename To>
concept OppositeTreePair = (HasOpposite<From> || HasOpposite<To> || OpenFactor<From> || OpenFactor<To>) &&
                           OppositePair<open_base<From>, open_base<To>>;

// The tree rule: two named quantity specifications relate through their positions in the tree
// alone. Equations are never consulted here.

// A source `kind_of<K>` has not committed to a position below `K`, so a downcast from it is implicit
// as long as it stays within the kind. Leaving a strict kind on the way up stays explicit for any
// source.
template<typename From, typename To, kind_source SourceIsKind = not_a_kind>
[[nodiscard]] consteval conversion_rank convertible_named()
{
  using enum conversion_rank;
  if constexpr (std::is_same_v<From, To>)
    return implicit;
  else if constexpr (!std::is_same_v<hierarchy_root<From>, hierarchy_root<To>>)
    return none;
  else if constexpr (detail::OppositeTreePair<From, To>)
    // the value would keep its sign while its meaning flips; `to_opposite` negates it
    return none;
  else if constexpr (detail::is_ancestor_or_self<To, From>())
    return std::is_same_v<kind_root<From>, kind_root<To>> ? implicit : explicit_only;
  else if constexpr (detail::is_ancestor_or_self<From, To>())
    return SourceIsKind == unit_kind ||
               (SourceIsKind == quantity_kind && std::is_same_v<kind_root<From>, kind_root<To>>)
             ? implicit
             : explicit_only;
  else
    return std::is_same_v<kind_root<From>, kind_root<To>> ? cast : none;
}

// The kind rules for a named kind root `K`. `kind_of<K>` means "any quantity of the kind `K`,
// which one is not known yet". It has no fixed position in the tree and so no sibling. A
// conversion between a kind of a named root and a named quantity never ranks `cast`. (A kind of a
// derived root goes through the equation rules instead, where the factors its equations bring in pair
// as kinds of their kind roots too: `kind_of<acceleration * time>` meets `special_speed` as a kind of
// `speed`, not as the sibling `velocity`.)

// `kind_of<K> -> To` (and `kind_of<K> -> kind_of<To>`): the kind may be specialized freely within
// the kind `K`. Below a strict kind under `K` is another kind, which only the kind of a unit reaches
// implicitly. Above its root it leaves a strict kind.
template<typename K, typename To, kind_source Source>
[[nodiscard]] consteval conversion_rank convertible_from_kind()
{
  using enum conversion_rank;
  if constexpr (detail::is_ancestor_or_self<K, To>())
    return Source == unit_kind || std::is_same_v<kind_root<To>, K> ? implicit : explicit_only;
  else if constexpr (detail::is_ancestor_or_self<To, K>())
    return explicit_only;
  else
    return none;
}

// `From -> kind_of<K>` ranks as `From -> K` does.
template<typename From, typename K>
[[nodiscard]] consteval conversion_rank convertible_to_kind()
{
  using enum conversion_rank;
  if constexpr (detail::is_ancestor_or_self<K, From>())
    return std::is_same_v<kind_root<From>, K> ? implicit : explicit_only;
  else if constexpr (detail::is_ancestor_or_self<From, K>())
    return explicit_only;
  else
    return none;
}

}  // namespace mp_units::detail
