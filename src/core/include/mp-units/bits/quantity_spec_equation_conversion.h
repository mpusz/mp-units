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

#include <mp-units/bits/quantity_spec_hierarchy.h>
#include <mp-units/bits/quantity_spec_hierarchy_conversion.h>
#include <mp-units/bits/ratio.h>
#include <mp-units/bits/type_list.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/algorithm.h>
#include <mp-units/ext/type_name.h>
#include <mp-units/framework/quantity_spec_definitions.h>
#include <mp-units/framework/symbolic_expression.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <type_traits>
#endif
#endif

// The equation rule: at least one side is a derived quantity specification. The rules named below
// ("different roots stay apart", "expanding instead of pairing", "pairing",
// "self-cancel only against an empty side", "reduce the deepest factor") are the ones the user's
// guide page on quantity specification conversions describes, and the cap on the rank is the kind
// boundary described there.
//
// Each side is a signed multiset of factors kept as two sorted `type_list`s (numerator and
// denominator) of `T` or `power<T, Num, Den>` elements, as `derived_quantity_spec` stores them, and
// the two sides stay apart (a From factor never merges with a To factor). The question "is From
// convertible to To" is answered by reducing From * To^-1 to a plain number with three operations, each
// with a rank:
//  - pair:        a From factor against a To factor of the same tree and sign (the tree rule),
//  - self-cancel: a numerator against a denominator factor of one side and one dimension,
//  - expand:      a factor replaced by its equation (`implicit` on the From side, the target expansion
//                 rank on the To side).
// The rank of the conversion is the weakest operation taken, capped by the kind boundary: a declared
// kind that one side carries in excess of the other lowers the rank regardless of the operations. Lists
// are never turned back into a `derived_quantity_spec`.
namespace mp_units::detail {

// The numerator and the denominator factors of a quantity specification: a derived one lists its
// own, `dimensionless` is the empty product, and any other is a single factor.
template<typename Q>
struct quantity_spec_factors {
  using num = type_list<Q>;
  using den = type_list<>;
};

// A kind factor of the specification enters the engine as an open factor.
template<typename E>
struct open_kind_element {
  using type = E;
};

template<typename N>
struct open_kind_element<kind_of_<N>> {
  using type = open_factor<N>;
};

template<typename N, int... Ints>
struct open_kind_element<power<kind_of_<N>, Ints...>> {
  using type = power<open_factor<N>, Ints...>;
};

template<typename List>
struct open_kind_elements;

template<typename... Ts>
struct open_kind_elements<type_list<Ts...>> {
  using type = type_list<typename open_kind_element<Ts>::type...>;
};

template<DerivedQuantitySpec Q>
struct quantity_spec_factors<Q> {
  using num = Q::_num_;
  using den = Q::_den_;
};

template<DerivedQuantitySpec Q>
  requires KindFactorBearing<Q>
struct quantity_spec_factors<Q> {
  using num = open_kind_elements<typename Q::_num_>::type;
  using den = open_kind_elements<typename Q::_den_>::type;
};

template<typename List>
constexpr bool any_open = false;

template<typename... Ts>
constexpr bool any_open<type_list<Ts...>> = (... || OpenFactor<expr_type<Ts>>);

template<>
struct quantity_spec_factors<struct dimensionless> {
  using num = type_list<>;
  using den = type_list<>;
};

// Both inputs are sorted by `quantity_spec_less` with one element per base, and so is the result,
// which the pairing walk of the equation rule relies on.
template<typename Lhs, typename Rhs>
using merge_quantity_spec_factors = expr_merge_impl<type_list_of_quantity_spec_less, Lhs, Rhs>::type;

// A factor present in the numerator and the denominator of one side is the same quantity twice,
// so the exponents just subtract.
template<typename Num, typename Den>
using simplify_quantity_spec_factors = expr_simplify_impl<type_list_of_quantity_spec_less, Num, Den>;

// the kind boundary

template<typename Num, typename Den>
struct carried_kinds_result {
  using num = Num;
  using den = Den;
};

// Every strict kind among the ancestors-or-self of a quantity, as a sorted factor list. The nearest one is the
// kind root, so the walk jumps straight to it, and a quantity whose kind root is the undeclared root
// of its tree has none.
template<typename Q>
[[nodiscard]] consteval auto strict_kinds_of()
{
  using nearest = kind_root<Q>;
  if constexpr (!StrictKind<nearest>)
    return type_list<>{};
  else if constexpr (!HasParent<nearest>)
    return type_list<nearest>{};
  else
    return merge_quantity_spec_factors<type_list<nearest>, decltype(detail::strict_kinds_of<parent_of<nearest>>())>{};
}

template<typename Q>
struct carried_kinds;

// The strict kinds a factor list carries, exponents multiplied in.
template<typename List>
[[nodiscard]] consteval auto list_carried_kinds()
{
  if constexpr (type_list_size<List> == 0)
    return carried_kinds_result<type_list<>, type_list<>>{};
  else {
    using element = type_list_front<List>;
    using carried = carried_kinds<expr_type<element>>;
    constexpr ratio exponent = detail::get_exponent(element{});
    using rest = decltype(detail::list_carried_kinds<type_list_pop_front<List>>());
    return carried_kinds_result<
      merge_quantity_spec_factors<rational_power_list<typename carried::num, exponent>, typename rest::num>,
      merge_quantity_spec_factors<rational_power_list<typename carried::den, exponent>, typename rest::den>>{};
  }
}

// Whether any factor of a list carries a strict kind. Most factors carry none, and a side made
// only of such factors carries none either, so its merge walk is skipped.
template<typename... Ts>
[[nodiscard]] consteval bool any_carries_kinds(type_list<Ts...>)
{
  return (... || (type_list_size<typename carried_kinds<expr_type<Ts>>::num> +
                    type_list_size<typename carried_kinds<expr_type<Ts>>::den> >
                  0));
}

// The strict kinds a side `Num / Den` carries, with what appears in both parts canceled.
template<typename Num, typename Den,
         bool Carries = detail::any_carries_kinds(Num{}) || detail::any_carries_kinds(Den{})>
struct side_carried_kinds {
  using normalised = carried_kinds_result<type_list<>, type_list<>>;
  using num = type_list<>;
  using den = type_list<>;
  using positive = type_list<>;
  using num_part = carried_kinds_result<type_list<>, type_list<>>;
  using den_part = carried_kinds_result<type_list<>, type_list<>>;
};

template<typename Num, typename Den>
struct side_carried_kinds<Num, Den, true> {
  using num_part = decltype(detail::list_carried_kinds<Num>());
  using den_part = decltype(detail::list_carried_kinds<Den>());
  using positive = merge_quantity_spec_factors<typename num_part::num, typename den_part::den>;
  using normalised =
    simplify_quantity_spec_factors<positive,
                                   merge_quantity_spec_factors<typename num_part::den, typename den_part::num>>;
  using num = normalised::num;
  using den = normalised::den;
};

// The same side as the target of a kind source. ISQ takes the radian for one, so an ISQ definition
// may carry an angle that its coherent unit does not show: `moment_of_inertia` is `kg m²`, defined
// as `angular_momentum / angular_velocity`. The library tracks the radian as a kind, so for a unit's
// kind only the angles written in the unit and in the user's expression may count. What the user
// divides by nets against the positive part as above, but what the equation of a numerator factor
// takes away stays apart, as a gain the kind source is exempt from (the exemption that already lets
// `kg m²` be a unit of `moment_of_inertia`), rather than canceling the angle another factor carries
// into a loss of the source's. A separate template, so that a conversion from a typed source never
// instantiates it.
template<typename Num, typename Den>
struct kind_target_carried_kinds {
  using side = side_carried_kinds<Num, Den>;
  using explicit_netted = simplify_quantity_spec_factors<typename side::positive, typename side::den_part::num>;
  using num = explicit_netted::num;
  using den = merge_quantity_spec_factors<typename explicit_netted::den, typename side::num_part::den>;
};

// What a named quantity carries: whatever its equation carries, recursively, and the kinds of its
// chain of strict kinds (every strict ancestor-or-self) that the equation doesn't carry already. A child
// of `angular_measure` defined as `angular_measure * length / width` is one angle, not two. A base
// quantity not declared `strict_kind` carries nothing. It is a class template, so the compiler computes
// it once per quantity.
template<typename Q>
struct carried_kinds : carried_kinds_result<decltype(detail::strict_kinds_of<Q>()), type_list<>> {};

template<HasEquation Q>
struct carried_kinds<Q> :
    carried_kinds_result<
      merge_quantity_spec_factors<
        typename side_carried_kinds<typename equation_of<Q>::_num_, typename equation_of<Q>::_den_>::normalised::num,
        // the chain's kinds that the equation doesn't carry already
        typename simplify_quantity_spec_factors<
          decltype(detail::strict_kinds_of<Q>()),
          typename side_carried_kinds<typename equation_of<Q>::_num_,
                                      typename equation_of<Q>::_den_>::normalised::num>::num>,
      typename side_carried_kinds<typename equation_of<Q>::_num_, typename equation_of<Q>::_den_>::normalised::den> {};

template<typename N>
struct carried_kinds<open_factor<N>> : carried_kinds<N> {};

// The quantities the open factors of a side may still become: a kind gained below one of them is
// not created by the conversion, the open factor commits to it.
template<typename... Ts>
[[nodiscard]] consteval auto open_bases(type_list<Ts...>)
{
  return type_list_join<type_list<>,
                        conditional<OpenFactor<expr_type<Ts>>, type_list<open_base<expr_type<Ts>>>, type_list<>>...>{};
}

template<typename G, typename... Bs>
[[nodiscard]] consteval bool gained_below_open(type_list<Bs...>)
{
  return (... || detail::is_ancestor_or_self<Bs, G>());
}

template<typename OpenBases, typename... Gs>
[[nodiscard]] consteval bool all_gained_below_open(type_list<Gs...>)
{
  return (... && detail::gained_below_open<expr_type<Gs>>(OpenBases{}));
}

// Whether the equation of `Q` mentions the tree `Root`, also through the equations of the factors it
// mentions: `angular_acceleration` mentions `angular_velocity`, which mentions the dimensionless tree
// through `angular_displacement`. Variable templates, here and below, so that the answer is computed
// once per arguments and no function is instantiated for it.
template<typename Root, typename List>
constexpr bool list_mentions_transitively = false;

template<typename Root, typename Q>
constexpr bool mentions_transitively = false;

template<typename Root, HasEquation Q>
constexpr bool mentions_transitively<Root, Q> =
  list_mentions_transitively<Root, type_list_join<typename equation_of<Q>::_num_, typename equation_of<Q>::_den_>>;

template<typename Root, typename... Ts>
constexpr bool list_mentions_transitively<Root, type_list<Ts...>> =
  (... || (std::is_same_v<hierarchy_root<expr_type<Ts>>, Root> || mentions_transitively<Root, expr_type<Ts>>));

// Whether a factor of `List` is of the tree `Root`, or has an equation that reaches it.
template<typename Root, typename List>
constexpr bool tree_reached = false;

template<typename Root, typename... Ts>
constexpr bool tree_reached<Root, type_list<Ts...>> =
  (... || (std::is_same_v<hierarchy_root<expr_type<Ts>>, Root> || mentions_transitively<Root, expr_type<Ts>>));

// Whether the tree of a factor of `List`, the source, is out of reach of `Other`, the target, as the
// tree of `frequency` is for `angular_measure / time`.
template<typename Other, typename List>
constexpr bool any_tree_lost = false;

template<typename Other, typename... Ts>
constexpr bool any_tree_lost<Other, type_list<Ts...>> = (... || !tree_reached<hierarchy_root<expr_type<Ts>>, Other>);

// Whether a strict kind of `List` is of dimension one. Only a factor of dimension one can be added
// to a quantity without changing its dimension, so only such a kind can appear beside the factors
// that replace a tree the source leaves: the angle of `angular_measure / time` for a kind of
// `frequency`. A gained kind of another dimension replaces factors of its own dimension, as a strict
// kind does when it converts from its parent.
template<typename List>
constexpr bool any_of_dimension_one = false;

template<typename... Ts>
constexpr bool any_of_dimension_one<type_list<Ts...>> =
  (... || std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<expr_type<Ts>>), struct dimension_one>);

// Whether a strict kind is among the kinds of `List`.
template<typename Kind, typename... Ts>
[[nodiscard]] consteval bool holds_kind(type_list<Ts...>)
{
  return (... || std::is_same_v<expr_type<Ts>, Kind>);
}

// Whether the quantity of the strict kind `Below` lies below a quantity that carries `Carried`, in
// the numerator (`InNum`) or the denominator of what that quantity carries.
template<typename Below, typename Carried, bool InNum>
[[nodiscard]] consteval bool ancestor_carries()
{
  if constexpr (!HasParent<Below>)
    return false;
  else {
    using parent = parent_of<Below>;
    using carried = conditional<InNum, typename carried_kinds<parent>::num, typename carried_kinds<parent>::den>;
    return detail::holds_kind<Carried>(carried{}) || detail::ancestor_carries<parent, Carried, InNum>();
  }
}

// `SamePart`: the two kinds sit in the same part of their sides, so the ancestor carries the other
// one in its numerator; otherwise in its denominator.
template<typename Kind, bool SamePart, typename... Others>
[[nodiscard]] consteval bool related_to_any(type_list<Others...>)
{
  return (... || (detail::ancestor_carries<Kind, expr_type<Others>, SamePart>() ||
                  detail::ancestor_carries<expr_type<Others>, Kind, SamePart>()));
}

template<typename SameOthers, typename OtherOthers, typename... Kinds>
[[nodiscard]] consteval bool all_related(type_list<Kinds...>)
{
  return (... && (detail::related_to_any<expr_type<Kinds>, true>(SameOthers{}) ||
                  detail::related_to_any<expr_type<Kinds>, false>(OtherOthers{})));
}

// A kind lost together with one gained is a trade. Two unrelated kinds traded are not a conversion
// (`angular_measure` to `solid_angular_measure`). Two kinds are related when the quantity of one lies
// below a quantity that carries the other: a strict-kind child of `angular_velocity` defined
// without the angle gains its own kind and lacks the angle its parent carries. Such a child and its
// parent convert explicitly, and the check looks only at the kinds, so their squares and their
// products with other factors do as well. The parent carries the angle in its numerator, so the child
// is related only to an angle on the same side of the fraction as its own kind (`turn_rate_kind`
// doesn't convert to `inverse(duration * angular_measure)`).
template<typename LostNum, typename LostDen, typename GainedNum, typename GainedDen>
[[nodiscard]] consteval bool related_trade()
{
  return detail::all_related<GainedNum, GainedDen>(LostNum{}) && detail::all_related<GainedDen, GainedNum>(LostDen{}) &&
         detail::all_related<LostNum, LostDen>(GainedNum{}) && detail::all_related<LostDen, LostNum>(GainedDen{});
}

template<typename FromNum, typename FromDen, typename ToNum, typename ToDen, kind_source SourceIsKind,
         bool TargetIsKind>
[[nodiscard]] consteval conversion_rank convertible_factors();

// The dimension of the product of a factor list, before anything in it cancels.
template<typename... Ts>
[[nodiscard]] consteval Dimension auto list_dimension(type_list<Ts...>)
{
  return (dimension_one * ... *
          // a hidden friend of the dimension, so found by ADL only
          pow<detail::get_exponent(Ts{}).num, detail::get_exponent(Ts{}).den>(dimension_of<expr_type<Ts>>));
}

// Two strict kinds traded one for the other, each with its exponent and in the same part, are
// related through their definitions when the equation of one, raised to its exponent, converts
// implicitly to that of the other: `pow<2>(angular_measure)` and `solid_angular_measure`
// (`pow<2>(arc_length / radius)` against `area / pow<2>(radius)`). `angular_measure` alone reaches
// `area / pow<2>(radius)` only explicitly, so the bare pair is not related. The result is `implicit`
// when the lost kind's equation converts implicitly to the gained one's, `explicit_only` when only the
// other way round does, and `none` when the two are not related. A kind whose equation is only
// inherited (a count, with the empty equation of `dimensionless`) has no definition of its own to
// relate.
template<typename Lost, typename Gained>
[[nodiscard]] consteval conversion_rank equation_related_trade()
{
  using enum conversion_rank;
  using lk = expr_type<Lost>;
  using gk = expr_type<Gained>;
  if constexpr (!detail::defines_equation<lk>() || !detail::defines_equation<gk>())
    return none;
  else {
    constexpr ratio le = detail::get_exponent(Lost{});
    constexpr ratio ge = detail::get_exponent(Gained{});
    using lnum = rational_power_list<typename equation_of<lk>::_num_, le>;
    using lden = rational_power_list<typename equation_of<lk>::_den_, le>;
    using gnum = rational_power_list<typename equation_of<gk>::_num_, ge>;
    using gden = rational_power_list<typename equation_of<gk>::_den_, ge>;
    // the powers must match as well: `pow<3>(arc_length / radius)` is a number too, but it is L³/L³
    // against the L²/L² of `area / pow<2>(radius)`, so `rad * rad * rad` doesn't measure a solid angle
    if constexpr (!std::is_same_v<decltype(detail::list_dimension(lnum{})), decltype(detail::list_dimension(gnum{}))> ||
                  !std::is_same_v<decltype(detail::list_dimension(lden{})), decltype(detail::list_dimension(gden{}))>)
      return none;
    else {
      constexpr conversion_rank forward = detail::convertible_factors<lnum, lden, gnum, gden, not_a_kind, false>();
      if constexpr (forward == implicit)
        return implicit;
      else if constexpr (detail::convertible_factors<gnum, gden, lnum, lden, not_a_kind, false>() == implicit)
        return explicit_only;
      else
        return none;
    }
  }
}

// One kind lost and one gained, both in the numerator or both in the denominator.
template<typename LostNum, typename LostDen, typename GainedNum, typename GainedDen>
[[nodiscard]] consteval conversion_rank single_trade_relation()
{
  if constexpr (type_list_size<LostNum> == 1 && type_list_size<GainedNum> == 1 && type_list_size<LostDen> == 0 &&
                type_list_size<GainedDen> == 0)
    return detail::equation_related_trade<type_list_front<LostNum>, type_list_front<GainedNum>>();
  else if constexpr (type_list_size<LostDen> == 1 && type_list_size<GainedDen> == 1 && type_list_size<LostNum> == 0 &&
                     type_list_size<GainedNum> == 0)
    return detail::equation_related_trade<type_list_front<LostDen>, type_list_front<GainedDen>>();
  else
    return conversion_rank::none;
}

// How a trade unrelated through the hierarchy relates through the equations; instantiated only for
// such a trade.
template<bool Unrelated, typename LostNum, typename LostDen, typename GainedNum, typename GainedDen>
[[nodiscard]] consteval conversion_rank equation_trade_rank()
{
  if constexpr (Unrelated)
    return detail::single_trade_relation<LostNum, LostDen, GainedNum, GainedDen>();
  else
    return conversion_rank::none;
}

// `lost` holds the strict kinds that From carries in excess of To, and `gained` those that To
// carries in excess of From. The positive and the negative parts are compared separately, so an
// angle in a denominator that the target lacks counts as lost. A source `kind_of<K>` is exempt from
// the cap on gained kinds. A kind lost together with one gained is `none` unless the two are related
// (see `related_trade`), and that includes the same kind lost in one part and gained in the other
// (`angular_measure` to `inverse(angular_measure)`). A
// kind source that gains a kind of dimension one while it leaves the tree of one of its factors behind
// is `none` too:
// `kind_of<frequency>` to `angular_measure / time` would read a frequency as an angular frequency with
// the number kept, which is off by 2π. This holds for the kind of a unit as well, so `Hz` doesn't
// measure an angular frequency. The kind factors of a mixed source are held to it as well, so
// `kind_of<frequency> * mass` doesn't convert to `angular_measure / time * mass`. A gained kind of
// another dimension converts explicitly, as from a typed source: `energy / kind_of<force>` becomes a
// strict kind below `length`. A typed source isn't held to it: `photon_number` is defined as
// `radiant_energy / photon_energy` below `number_of_entities`, which gains a strict kind and leaves
// the energy tree. A kind source is also held to the mirror case when the target is a kind too: one
// that loses a kind while the tree of a target factor is out of its reach is `none`, so `rad/s`
// doesn't convert to `Hz`. A typed target names the quantity it wants, so `kg m² rad/s` still
// converts to `angular_momentum` explicitly, and `N m/rad` to `torque`.
// `FromFactors` and `ToFactors` are the factors of the two sides. Empty lists skip those checks.
template<typename FromNum, typename FromDen, typename ToNum, typename ToDen, kind_source SourceIsKind,
         typename OpenBases, typename FromFactors = type_list<>, typename ToFactors = type_list<>,
         bool TargetIsKind = false>
[[nodiscard]] consteval conversion_rank kind_boundary_rank()
{
  using enum conversion_rank;
  using from = carried_kinds_result<FromNum, FromDen>;
  using to = carried_kinds_result<ToNum, ToDen>;
  using num_diff = simplify_quantity_spec_factors<typename from::num, typename to::num>;
  using den_diff = simplify_quantity_spec_factors<typename from::den, typename to::den>;
  using lost = type_list_join<typename num_diff::num, typename den_diff::num>;
  using gained = type_list_join<typename num_diff::den, typename den_diff::den>;
  constexpr bool dissolved = type_list_size<lost> > 0;
  constexpr bool created = type_list_size<gained> > 0;
  // nested so that the kinds are compared only when one is lost and one gained
  constexpr bool unrelated_trade = [] {
    if constexpr (type_list_size<lost> > 0 && type_list_size<gained> > 0)
      return !detail::related_trade<typename num_diff::num, typename den_diff::num, typename num_diff::den,
                                    typename den_diff::den>();
    else
      return false;
  }();
  // a function rather than a second lambda: MSVC 14.5 gives two lambdas in one function template the
  // same closure type (C2011)
  constexpr conversion_rank by_equations =
    detail::equation_trade_rank<unrelated_trade, typename num_diff::num, typename den_diff::num, typename num_diff::den,
                                typename den_diff::den>();
  if constexpr (unrelated_trade && by_equations == none)
    // one strict kind traded for an unrelated one, like
    // `isq::angular_measure * isq::length -> isq::solid_angular_measure * isq::length`
    return none;
  else if constexpr (SourceIsKind != not_a_kind && created && any_of_dimension_one<gained> &&
                     any_tree_lost<ToFactors, FromFactors>)
    return none;
  else if constexpr (SourceIsKind == not_a_kind && created && type_list_size<OpenBases> > 0 &&
                     any_of_dimension_one<gained> && any_tree_lost<ToFactors, OpenBases>)
    return none;
  else if constexpr (SourceIsKind != not_a_kind && TargetIsKind && dissolved && any_tree_lost<FromFactors, ToFactors>)
    return none;
  else if constexpr (dissolved)
    // a kind traded for one its definition reaches stays explicit as well, except that the kind of a
    // unit measures it: `rad * rad` measures a solid angle
    return SourceIsKind == unit_kind && by_equations == implicit ? implicit : explicit_only;
  else if constexpr (SourceIsKind == not_a_kind && created && !detail::all_gained_below_open<OpenBases>(gained{}))
    return explicit_only;
  else
    return implicit;
}

// The kind boundary of a conversion from the side `FromNum / FromDen` to the side `ToNum / ToDen`.
// Both sides most often carry the same strict kinds, usually none, and then nothing is lost or
// gained. A source `kind_of<K>` is exempt from the cap on gained kinds (ISQ's definitions may hide an
// angle its units do not show, see `kind_target_carried_kinds`), and that exemption has to
// survive the target netting a gained kind against a matching one: `kind_of<angular_measure * mass *
// length² / time>`, the kind of `kg m² rad/s`, converts to `angular_velocity * moment_of_inertia`,
// where the angle the velocity carries is what the source has and the inverse angle the moment of
// inertia carries (it is defined over `angular_velocity`) is a creation. Netted, the target carries
// no angle and the source would seem to lose one, so for a kind source what a numerator factor's
// equation takes away is kept apart from what the other factors carry. What the user divides by
// still nets it out: `rad/s` is not a unit of `angular_velocity / angular_measure`. A strict kind
// written in the target itself is not hidden by a definition, and `gains_written_kind` caps it.
template<typename FromNum, typename FromDen, typename ToNum, typename ToDen, kind_source SourceIsKind,
         bool TargetIsKind = false>
[[nodiscard]] consteval conversion_rank kind_boundary()
{
  using enum conversion_rank;
  using from = side_carried_kinds<FromNum, FromDen>;
  using to = side_carried_kinds<ToNum, ToDen>;
  if constexpr (std::is_same_v<typename from::num, typename to::num> &&
                std::is_same_v<typename from::den, typename to::den>)
    // both sides carry the same strict kinds (most often none)
    return implicit;
  else if constexpr (any_open<FromNum> || any_open<FromDen>)
    return detail::kind_boundary_rank<typename from::num, typename from::den, typename to::num, typename to::den,
                                      SourceIsKind, decltype(detail::open_bases(type_list_join<FromNum, FromDen>{})),
                                      type_list_join<FromNum, FromDen>, type_list_join<ToNum, ToDen>, TargetIsKind>();
  else if constexpr (SourceIsKind != not_a_kind) {
    using kind_to = kind_target_carried_kinds<ToNum, ToDen>;
    return detail::kind_boundary_rank<typename from::num, typename from::den, typename kind_to::num,
                                      typename kind_to::den, SourceIsKind, type_list<>,
                                      type_list_join<FromNum, FromDen>, type_list_join<ToNum, ToDen>, TargetIsKind>();
  } else
    return detail::kind_boundary_rank<typename from::num, typename from::den, typename to::num, typename to::den,
                                      SourceIsKind, type_list<>, type_list_join<FromNum, FromDen>,
                                      type_list_join<ToNum, ToDen>, TargetIsKind>();
}

// The tree rule looks only at positions in a hierarchy, so on its own it would let a conversion drop
// a strict kind that only the source's equation carries: `isq::phase_coefficient`, defined as
// `phase_angle / path_length`, below `isq::propagation_coefficient`, which carries no angle. The kind
// boundary of the two quantities lowers every answer of the tree rule, so a pair and its square rank
// alike wherever a kind is only lost or only gained, and a kind source keeps its exemption for a
// gained kind.
// Between two single quantities the boundary needs no merge: if the target carries no strict kind,
// the source can only lose one, and if the source carries none, it can only gain one. Only when both
// carry kinds that differ is the comparison by parts needed. An ancestor and its descendant convert
// at least explicitly also when the kinds they trade are unrelated: a definition is checked against
// its parent only, so a grandchild whose own equation carries a kind may trade it for one that only
// its grandparent carries.
template<typename From, typename To, conversion_rank TreeRank, kind_source SourceIsKind = not_a_kind>
[[nodiscard]] consteval conversion_rank with_kind_boundary()
{
  using enum conversion_rank;
  if constexpr (TreeRank == none || std::is_same_v<From, To>)
    // nothing left to lower, or a quantity and itself, which carry the same kinds. Decided before
    // the carried kinds are looked up, so that neither case instantiates them.
    return TreeRank;
  else {
    using from = carried_kinds<From>;
    using to = carried_kinds<To>;
    constexpr bool from_carries = type_list_size<typename from::num> + type_list_size<typename from::den> > 0;
    constexpr bool to_carries = type_list_size<typename to::num> + type_list_size<typename to::den> > 0;
    if constexpr (std::is_same_v<typename from::num, typename to::num> &&
                  std::is_same_v<typename from::den, typename to::den>)
      return TreeRank;
    else if constexpr (!to_carries)
      return detail::weaker(TreeRank, explicit_only);
    else if constexpr (!from_carries)
      return SourceIsKind != not_a_kind ? TreeRank : detail::weaker(TreeRank, explicit_only);
    else {
      // two named quantities: no open factor on the source side
      constexpr conversion_rank boundary =
        detail::kind_boundary_rank<typename from::num, typename from::den, typename to::num, typename to::den,
                                   SourceIsKind, type_list<>>();
      if constexpr (boundary == none && TreeRank >= explicit_only)
        return explicit_only;
      else
        return detail::weaker(TreeRank, boundary);
    }
  }
}

// the kinds written in a target

// The strict kinds among the factors of a list, with their exponents.
template<typename... Ts>
[[nodiscard]] consteval auto strict_kind_factors(type_list<Ts...>)
{
  return type_list_join<type_list<>, conditional<StrictKind<expr_type<Ts>>, type_list<Ts>, type_list<>>...>{};
}

// Whether the kind roots of `To` name a strict kind that the kind root `K` of a source doesn't carry.
// Such a target is of another kind than `K`. `kind_of<inverse(time)>` is not a kind of
// `angular_measure / time`, and `kind_of<mass / pow<3>(length)>` is not a kind of
// `mass_concentration_of_water`. Only the factors written in the target count, so an angle that only an
// ISQ definition brings in (`isq::angular_velocity` is defined over `angular_displacement`) doesn't. The
// source counts what it carries, its equations included, so `kind_of<luminous_flux>` reaches
// `luminous_intensity * solid_angular_measure`.
template<typename K, typename To>
[[nodiscard]] consteval bool gains_written_kind()
{
  using from_factors = quantity_spec_factors<K>;
  using from = side_carried_kinds<typename from_factors::num, typename from_factors::den>;
  using to = quantity_spec_factors<MP_UNITS_NONCONST_TYPE(detail::get_kind_tree_root(To{}))>;
  using written_num = decltype(detail::strict_kind_factors(typename to::num{}));
  using written_den = decltype(detail::strict_kind_factors(typename to::den{}));
  using num_diff = simplify_quantity_spec_factors<typename from::num, written_num>;
  using den_diff = simplify_quantity_spec_factors<typename from::den, written_den>;
  return type_list_size<typename num_diff::den> + type_list_size<typename den_diff::den> > 0;
}

// The same, asked only when some factor of `To` has a strict kind as its kind root: otherwise the
// target writes no strict kind and gains none this way. Variable templates, so that the common
// case, a target without one, instantiates no function.
template<typename List>
constexpr bool any_factor_of_strict_kind = false;

template<typename... Ts>
constexpr bool any_factor_of_strict_kind<type_list<Ts...>> = (... || StrictKind<kind_root<expr_type<Ts>>>);

template<typename K, typename To, bool ToWritesKind>
constexpr bool gains_written_kind_when = false;

template<typename K, typename To>
constexpr bool gains_written_kind_when<K, To, true> = detail::gains_written_kind<K, To>();

template<typename K, typename To>
constexpr bool gains_written_kind_v =
  gains_written_kind_when<K, To,
                          any_factor_of_strict_kind<typename quantity_spec_factors<To>::num> ||
                            any_factor_of_strict_kind<typename quantity_spec_factors<To>::den>>;

// operation ranks

// Expanding a To factor `M` is the tree rule `A(M) -> M`: `implicit` when `M` defines its equation,
// else a downcast, which a source `kind_of<K>` takes implicitly.
template<typename M, kind_source SourceIsKind>
[[nodiscard]] consteval conversion_rank target_expansion_rank()
{
  return detail::defines_equation<M>() || SourceIsKind != not_a_kind ? conversion_rank::implicit
                                                                     : conversion_rank::explicit_only;
}

// pair

// `has_deferrable` records whether a tree ranked `cast` or `none`, the only cases in which `pair_lists`
// reads `All`.
template<conversion_rank Rank, typename FromRest, typename ToRest, bool Paired, bool HasDeferrable = false>
struct pairing_result {
  static constexpr conversion_rank rank = Rank;
  using from_rest = FromRest;
  using to_rest = ToRest;
  static constexpr bool paired = Paired;
  static constexpr bool has_deferrable = HasDeferrable;
};

template<typename FromFactors, typename ToFactors, kind_source SourceIsKind>
[[nodiscard]] consteval auto pair_tree_factors();

// Pairs `F` with every candidate of `ToPost` in turn and keeps the best complete pairing of the
// tree's factors. A partially consumed source factor goes back to the front of the source factors,
// so it pairs again with the next candidate, and the leftovers keep their sorted order.
template<typename F, typename FromRest, typename ToPre, typename ToPost, kind_source SourceIsKind>
[[nodiscard]] consteval auto best_match()
{
  using enum conversion_rank;
  if constexpr (type_list_size<ToPost> == 0)
    // the sentinel every real pairing beats or ties, so it is never the one returned
    return pairing_result<none, type_list<>, type_list<>, true>{};
  else {
    using T = type_list_front<ToPost>;
    using from_base = expr_type<F>;
    using to_base = expr_type<T>;
    constexpr ratio from_exp = detail::get_exponent(F{});
    constexpr ratio to_exp = detail::get_exponent(T{});
    constexpr ratio common = from_exp < to_exp ? from_exp : to_exp;
    using from_after = type_list_join<power_or_T_list<from_base, from_exp - common>, FromRest>;
    using to_after = type_list_join<ToPre, power_or_T_list<to_base, to_exp - common>, type_list_pop_front<ToPost>>;
    using continued = decltype(detail::pair_tree_factors<from_after, to_after, SourceIsKind>());
    // an open source factor pairs as a kind does; an open target factor as the quantity it wraps. A
    // factor of a kind source, or an open one, that an expansion brought in is a kind too, of its kind
    // root, except a plain number: `ionizing_radiation_quality_factor` inside `dose_equivalent` would
    // otherwise pair with any dimensionless quantity, and `Sv` measure an absorbed dose times a strain
    constexpr conversion_rank pair = [] {
      if constexpr (OpenFactor<from_base> || OpenFactor<to_base>)
        return detail::convertible_named<
          conditional<OpenFactor<from_base> && !std::is_same_v<kind_root<from_base>, struct dimensionless>,
                      kind_root<from_base>, open_base<from_base>>,
          open_base<to_base>, OpenFactor<from_base> && SourceIsKind == not_a_kind ? quantity_kind : SourceIsKind>();
      else if constexpr (SourceIsKind != not_a_kind && !std::is_same_v<kind_root<from_base>, struct dimensionless>)
        return detail::convertible_named<kind_root<from_base>, to_base, SourceIsKind>();
      else
        return detail::convertible_named<from_base, to_base, SourceIsKind>();
    }();
    constexpr conversion_rank rank = detail::weaker(pair, continued::rank);
    if constexpr (rank == implicit)
      return pairing_result<implicit, typename continued::from_rest, typename continued::to_rest, true>{};
    else {
      using alternative = decltype(detail::best_match<F, FromRest, type_list_push_back<ToPre, T>,
                                                      type_list_pop_front<ToPost>, SourceIsKind>());
      if constexpr (alternative::rank > rank)
        return alternative{};
      else
        return pairing_result<rank, typename continued::from_rest, typename continued::to_rest, true>{};
    }
  }
}

// The sum of the exponents of a factor list.
template<typename... Ts>
[[nodiscard]] consteval ratio total_exponent(type_list<Ts...>)
{
  ratio sum{0};
  ((sum = sum + detail::get_exponent(Ts{})), ...);
  return sum;
}

// Pairs the source and the target factors of one tree. Pairing is maximal (the whole exponent of the
// smaller side is matched), but which factors of the larger side take part is a choice: a source
// factor may stay unpaired, for a later self-cancel, as long as the remaining source factors still
// outweigh the target factors. Ties go to pairing the factor.
template<typename FromFactors, typename ToFactors, kind_source SourceIsKind>
[[nodiscard]] consteval auto pair_tree_factors()
{
  using enum conversion_rank;
  if constexpr (type_list_size<FromFactors> == 0 || type_list_size<ToFactors> == 0)
    return pairing_result<implicit, FromFactors, ToFactors, false>{};
  else {
    using F = type_list_front<FromFactors>;
    using rest = type_list_pop_front<FromFactors>;
    using paired = decltype(detail::best_match<F, rest, type_list<>, ToFactors, SourceIsKind>());
    if constexpr (paired::rank == implicit)
      return paired{};
    else if constexpr (detail::total_exponent(rest{}) >= detail::total_exponent(ToFactors{})) {
      using skipped = decltype(detail::pair_tree_factors<rest, ToFactors, SourceIsKind>());
      if constexpr (skipped::rank > paired::rank)
        return pairing_result<skipped::rank, type_list_push_front<typename skipped::from_rest, F>,
                              typename skipped::to_rest, true>{};
      else
        return paired{};
    } else
      return paired{};
  }
}

template<typename Factors, typename Rest>
struct tree_factors_split {
  using factors = Factors;
  using rest = Rest;
};

// The leading factors of `List` whose tree is `Root`, and what follows them.
template<typename Root, typename List>
[[nodiscard]] consteval auto split_tree_factors()
{
  if constexpr (type_list_size<List> == 0)
    return tree_factors_split<type_list<>, type_list<>>{};
  else {
    using head = type_list_front<List>;
    if constexpr (std::is_same_v<hierarchy_root<expr_type<head>>, Root>) {
      using tail = decltype(detail::split_tree_factors<Root, type_list_pop_front<List>>());
      return tree_factors_split<type_list_push_front<typename tail::factors, head>, typename tail::rest>{};
    } else
      return tree_factors_split<type_list<>, List>{};
  }
}

template<typename Root, typename Q>
[[nodiscard]] consteval bool equation_mentions()
{
  if constexpr (!HasEquation<Q>)
    return false;
  else
    return []<typename... Ts>(type_list<Ts...>) {
      return (... || std::is_same_v<hierarchy_root<expr_type<Ts>>, Root>);
    }(type_list_join<typename equation_of<Q>::_num_, typename equation_of<Q>::_den_>{});
}

// Whether a factor outside the tree `Root` has an equation that mentions that tree. The factors of
// the tree itself are the ones being paired, so they are not "remaining" and do not count. A pair
// that would rank `none` is deferred on a mention anywhere down the equations, since for it the whole
// conversion is at stake and not only the rank: the angle of `rad/s` must wait for the
// `angular_displacement` inside `angular_acceleration`, two equations down, rather than die against
// a `rotation` in `rotation * angular_acceleration`.
template<typename Root, bool Transitive, typename... Ts>
[[nodiscard]] consteval bool any_remaining_equation_mentions(type_list<Ts...>)
{
  if constexpr (Transitive)
    return (... ||
            (!std::is_same_v<hierarchy_root<expr_type<Ts>>, Root> && mentions_transitively<Root, expr_type<Ts>>));
  else
    return (... ||
            (!std::is_same_v<hierarchy_root<expr_type<Ts>>, Root> && detail::equation_mentions<Root, expr_type<Ts>>()));
}

template<typename E, typename List>
constexpr bool names_base = false;

template<typename E, typename... Fs>
constexpr bool names_base<E, type_list<Fs...>> =
  (... || std::is_same_v<open_base<expr_type<Fs>>, open_base<expr_type<E>>>);

// Whether the equation of `Q` names one of `Factors` itself, not only a quantity of its tree.
template<typename Factors, typename Q>
[[nodiscard]] consteval bool equation_names_any()
{
  if constexpr (!HasEquation<Q>)
    return false;
  else
    return []<typename... Ts>(type_list<Ts...>) {
      return (... || names_base<Ts, Factors>);
    }(type_list_join<typename equation_of<Q>::_num_, typename equation_of<Q>::_den_>{});
}

// Whether a factor outside the tree `Root` has an equation that names one of the tree's `Factors`
// (source or target) itself. Two named siblings of different kind roots pair as `none`, and for a
// typed source that refusal is final unless such an equation is the bridge between them:
// `coordinate_time / lorentz_factor -> proper_time`, where `lorentz_factor` is defined as
// `coordinate_time / proper_time`. A mention of the tree alone is not enough to defer the pair
// (see P1): `rotation * angular_velocity -> angular_measure / time` doesn't wait for the angle inside
// `angular_velocity`, which is reached only because `angular_velocity` pairs with nothing and is
// expanded instead (see `expands_instead_of_pairing`).
template<typename Root, typename Factors, typename... Ts>
[[nodiscard]] consteval bool any_remaining_equation_names(type_list<Ts...>)
{
  return (... || (!std::is_same_v<hierarchy_root<expr_type<Ts>>, Root> &&
                  detail::equation_names_any<Factors, expr_type<Ts>>()));
}

// Pairing: one merge walk over two lists of the same sign pairs every tree that appears on both
// sides. Both lists are sorted by the root name first, so the factors of one tree are adjacent and
// aligned across the lists. `All` holds every factor of both sides: a tree that would rank `cast`, or
// `none` from a kind source, is deferred while a remaining factor (one of another tree) has an
// equation that mentions this tree, so that the decision between siblings is made with every factor
// of the tree present. A kind pairs with a sibling branch as `none` (its named root would), so a
// kind source defers a `none` on the same mention: the angle of `rad/s` must not die against a
// `rotation` before the `angular_displacement` inside `angular_velocity` is on the table. Two named
// siblings of different kind roots also pair as `none`, and they are deferred only while a remaining
// equation names one of them itself (see `any_remaining_equation_names`).
// Quantities of one tree whose kind roots are strict kinds defining their own equations
// (`angular_measure`, so also `phase_angle`, against `solid_angular_measure`) are not decided by their
// positions when those rank `none`. They are left unpaired, so that their equations are expanded,
// and the kind boundary relates the two kinds through those equations.
template<typename List>
constexpr bool all_defining_kinds = false;

template<typename... Ts>
constexpr bool all_defining_kinds<type_list<Ts...>> =
  (... && (StrictKind<kind_root<expr_type<Ts>>> && detail::defines_equation<kind_root<expr_type<Ts>>>()));

// Whether a pairing that ranked `none` is left to the equations; computed only for such a pairing.
template<bool PairedNone, typename FromFactors, typename ToFactors>
constexpr bool left_to_definitions = false;

template<typename FromFactors, typename ToFactors>
constexpr bool left_to_definitions<true, FromFactors, ToFactors> =
  all_defining_kinds<FromFactors> && all_defining_kinds<ToFactors>;

template<typename From, typename To, typename All, kind_source SourceIsKind>
[[nodiscard]] consteval auto pair_lists()
{
  using enum conversion_rank;
  if constexpr (type_list_size<From> == 0 || type_list_size<To> == 0)
    return pairing_result<implicit, From, To, false>{};
  else {
    using from_root = hierarchy_root<expr_type<type_list_front<From>>>;
    using to_root = hierarchy_root<expr_type<type_list_front<To>>>;
    if constexpr (std::is_same_v<from_root, to_root>) {
      using from_split = decltype(detail::split_tree_factors<from_root, From>());
      using to_split = decltype(detail::split_tree_factors<to_root, To>());
      using matched =
        decltype(detail::pair_tree_factors<typename from_split::factors, typename to_split::factors, SourceIsKind>());
      using tail =
        decltype(detail::pair_lists<typename from_split::rest, typename to_split::rest, All, SourceIsKind>());
      // a variable template rather than a second lambda beside `defers` (MSVC 14.5, C2011)
      constexpr bool by_definition =
        detail::left_to_definitions<matched::rank == none, typename from_split::factors, typename to_split::factors>;
      constexpr bool deferrable = matched::rank == cast || matched::rank == none;
      using paired = pairing_result<detail::weaker(matched::rank, tail::rank),
                                    type_list_join<typename matched::from_rest, typename tail::from_rest>,
                                    type_list_join<typename matched::to_rest, typename tail::to_rest>, true,
                                    deferrable || tail::has_deferrable>;
      if constexpr (by_definition)
        return pairing_result<tail::rank, type_list_join<typename from_split::factors, typename tail::from_rest>,
                              type_list_join<typename to_split::factors, typename tail::to_rest>, tail::paired,
                              tail::has_deferrable>{};
      // nested so that the scan of `All` is instantiated only for a tree that may actually be deferred
      else if constexpr (deferrable) {
        constexpr bool defers = [] {
          if constexpr (matched::rank == cast || SourceIsKind != not_a_kind)
            return detail::any_remaining_equation_mentions<from_root, matched::rank == none>(All{});
          else
            return detail::any_remaining_equation_names<
              from_root, type_list_join<typename from_split::factors, typename to_split::factors>>(All{});
        }();
        if constexpr (defers)
          return pairing_result<tail::rank, type_list_join<typename from_split::factors, typename tail::from_rest>,
                                type_list_join<typename to_split::factors, typename tail::to_rest>, tail::paired,
                                true>{};
        else
          return paired{};
      } else
        return paired{};
    } else if constexpr (quantity_spec_sort_key<from_root>::name.compare(quantity_spec_sort_key<to_root>::name) < 0) {
      using tail = decltype(detail::pair_lists<type_list_pop_front<From>, To, All, SourceIsKind>());
      return pairing_result<tail::rank, type_list_push_front<typename tail::from_rest, type_list_front<From>>,
                            typename tail::to_rest, tail::paired, tail::has_deferrable>{};
    } else {
      using tail = decltype(detail::pair_lists<From, type_list_pop_front<To>, All, SourceIsKind>());
      return pairing_result<tail::rank, typename tail::from_rest,
                            type_list_push_front<typename tail::to_rest, type_list_front<To>>, tail::paired,
                            tail::has_deferrable>{};
    }
  }
}

template<bool HasDeferrable, typename NumAlone, typename DenAlone, typename FromNum, typename FromDen, typename ToNum,
         typename ToDen, kind_source SourceIsKind>
struct paired_sides {
  using num = NumAlone;
  using den = DenAlone;
};

template<typename NumAlone, typename DenAlone, typename FromNum, typename FromDen, typename ToNum, typename ToDen,
         kind_source SourceIsKind>
struct paired_sides<true, NumAlone, DenAlone, FromNum, FromDen, ToNum, ToDen, SourceIsKind> {
  using all = type_list_join<FromNum, FromDen, ToNum, ToDen>;
  using num = decltype(detail::pair_lists<FromNum, ToNum, all, SourceIsKind>());
  using den = decltype(detail::pair_lists<FromDen, ToDen, all, SourceIsKind>());
};

// Different roots stay apart: two named factors of one sign and one dimension from different trees,
// left over after pairing, block the conversion with `none` (`frequency * width -> activity * length`).
// The exception is a pair whose equations connect them, where the equation of either factor has a
// factor in the other's tree (`radiant_intensity = radiant_flux / solid_angular_measure` against
// `radiant_flux`): such factors don't block and the equations decide. The check itself looks only
// at the two quantities, so the order of the operations doesn't change its result.
//
// Twins are an exception to the rule above that an equation mentioning the other tree lets the
// equations decide. A twin is a quantity defined as a quantity of another tree, of the same
// dimension, times or over a dimensionless remainder: `angular_frequency = phase_angle * frequency`,
// `luminous_flux = luminous_intensity * solid_angular_measure`. Its equation differs from a quantity
// of the other tree only by the remainder. When a strict kind of the remainder is still carried on
// the twin's side and the other side doesn't carry it, the pair blocks: `Hz / m` doesn't convert to
// `angular_frequency / width`, as the number of a frequency would be read as that of an angular
// frequency, off by 2π. The pair doesn't block where the other side brings the angle
// (`angular_measure * frequency -> angular_frequency`) or the twin's own side cancels it
// (`phase_speed = angular_frequency / angular_repetency`). This is checked once the common factors
// cancel and after each expansion, which catches a named target defined over a twin
// (`density_of_vibrational_states`, defined over `angular_frequency`), and in both directions.

// Whether `A` is a twin of a quantity of the tree of `B` (the two are known to be of one dimension
// and of different trees).
template<typename A, typename B>
[[nodiscard]] consteval bool is_kind_twin()
{
  if constexpr (!HasEquation<open_base<A>>)
    return false;
  else
    return []<typename... Ts>(type_list<Ts...>) {
      return (... || (!is_specialization_of_power<Ts> && std::is_same_v<hierarchy_root<Ts>, hierarchy_root<B>>));
    }(typename equation_of<open_base<A>>::_num_{});
}

// The factor of the tree `Root` in the numerator of a twin's equation.
template<typename Root, typename T, typename... Ts>
[[nodiscard]] consteval auto twin_base_factor(type_list<T, Ts...>)
{
  if constexpr (!is_specialization_of_power<T> && std::is_same_v<hierarchy_root<T>, Root>)
    return std::type_identity<T>{};
  else
    return detail::twin_base_factor<Root>(type_list<Ts...>{});
}

// What the remainder of the equation of the twin `A` carries: the kinds of that equation less those
// of its factor of the tree of `B`, netted. A twin defined over a strict kind under `frequency`
// carries that strict kind, which isn't part of the remainder. Neither is the kind of a twin declared
// a strict kind, as the kind boundary decides how the twin converts to and from its own equation.
// When the base carries an inverse kind, as `price = currency / market_quantity` does, the remainder
// of `price * market_quantity` holds `market_quantity`.
template<typename A, typename B>
struct twin_remainder_kinds {
  using base = decltype(detail::twin_base_factor<hierarchy_root<B>>(typename equation_of<open_base<A>>::_num_{}))::type;
  using equation =
    side_carried_kinds<typename equation_of<open_base<A>>::_num_, typename equation_of<open_base<A>>::_den_>;
  using netted = simplify_quantity_spec_factors<
    merge_quantity_spec_factors<typename equation::num, typename carried_kinds<base>::den>,
    merge_quantity_spec_factors<typename equation::den, typename carried_kinds<base>::num>>;
  using num = netted::num;
  using den = netted::den;
};

// Whether a strict kind of the remainder of the twin `A` survives on the twin's side `ANum / ADen`
// and is missing from the other side `BNum / BDen` (both oriented so that `A` sits in `ANum`).
template<typename A, typename B, typename ANum, typename ADen, typename BNum, typename BDen>
[[nodiscard]] consteval bool twin_kind_unsupplied()
{
  using remainder = twin_remainder_kinds<A, B>;
  using a_side = side_carried_kinds<ANum, ADen>;
  using b_side = side_carried_kinds<BNum, BDen>;
  // what the twin's side carries beyond the other side, netted as the remainder is
  using excess =
    simplify_quantity_spec_factors<merge_quantity_spec_factors<typename a_side::num, typename b_side::den>,
                                   merge_quantity_spec_factors<typename a_side::den, typename b_side::num>>;
  using num_excess = excess::num;
  using den_excess = excess::den;
  return []<typename... Ns, typename... Ds>(type_list<Ns...>, type_list<Ds...>) {
    return (... || detail::holds_kind<expr_type<Ns>>(typename remainder::num{})) ||
           (... || detail::holds_kind<expr_type<Ds>>(typename remainder::den{}));
  }(num_excess{}, den_excess{});
}

// Whether a twin `A` faces a quantity of the tree of `B` (`rhs` when the To factor is the twin, `lhs`
// when the From factor is). Computed once per pair of quantities.
enum class twin_relation : std::int8_t { none, rhs, lhs };

template<typename Lhs, typename Rhs>
[[nodiscard]] consteval twin_relation relate_twins()
{
  using enum twin_relation;
  if constexpr (std::is_same_v<hierarchy_root<Lhs>, hierarchy_root<Rhs>> ||
                !std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<Lhs>), MP_UNITS_NONCONST_TYPE(dimension_of<Rhs>)>)
    return none;
  else if constexpr (detail::is_kind_twin<Rhs, Lhs>())
    return rhs;
  else if constexpr (detail::is_kind_twin<Lhs, Rhs>())
    return lhs;
  else
    return none;
}

template<typename Lhs, typename Rhs>
constexpr twin_relation twin_relation_of = detail::relate_twins<Lhs, Rhs>();

// Whether the factor `Lhs` and some factor of the list form a twin pair that blocks. `FromNum / FromDen`
// and `ToNum / ToDen` are the two sides, oriented so that `Lhs` and the factors of the list sit in the
// numerators.
template<typename Lhs, typename FromNum, typename FromDen, typename ToNum, typename ToDen, typename... Ts>
[[nodiscard]] consteval bool twin_blocks_factor(type_list<Ts...>)
{
  return (... || [] {
    // nested so that the carried kinds are computed only for a twin pair
    using lhs = expr_type<Lhs>;
    using rhs = expr_type<Ts>;
    if constexpr (twin_relation_of<lhs, rhs> == twin_relation::rhs)
      return detail::twin_kind_unsupplied<rhs, lhs, ToNum, ToDen, FromNum, FromDen>();
    else if constexpr (twin_relation_of<lhs, rhs> == twin_relation::lhs)
      return detail::twin_kind_unsupplied<lhs, rhs, FromNum, FromDen, ToNum, ToDen>();
    else
      return false;
  }());
}

// Whether some factor of the list and some factor of `To` form a twin pair that blocks.
template<typename To, typename FromNum, typename FromDen, typename ToNum, typename ToDen, typename... Fs>
[[nodiscard]] consteval bool twin_blocks_list(type_list<Fs...>)
{
  return (... || detail::twin_blocks_factor<Fs, FromNum, FromDen, ToNum, ToDen>(To{}));
}

// Whether `Q` is a twin of some quantity: its equation has, in the numerator and to the first power, a
// factor of another tree of the same dimension. Computed once per quantity, so that sides without a
// twin, nearly all of them, skip the check.
template<typename Base, typename Num>
constexpr bool has_twin_factor = false;

template<typename Base, typename... Ts>
constexpr bool has_twin_factor<Base, type_list<Ts...>> =
  (... ||
   (!is_specialization_of_power<Ts> && !std::is_same_v<hierarchy_root<expr_type<Ts>>, hierarchy_root<Base>> &&
    std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<expr_type<Ts>>), MP_UNITS_NONCONST_TYPE(dimension_of<Base>)>));

template<typename Q>
constexpr bool is_twin_quantity = false;

template<HasEquation Q>
  requires(!OpenFactor<Q>)
constexpr bool is_twin_quantity<Q> = has_twin_factor<Q, typename equation_of<Q>::_num_>;

// an open factor is a twin when the quantity it wraps is
template<typename N>
constexpr bool is_twin_quantity<open_factor<N>> = is_twin_quantity<N>;

template<typename List>
constexpr bool any_twin_quantity = false;

template<typename... Ts>
constexpr bool any_twin_quantity<type_list<Ts...>> = (... || is_twin_quantity<expr_type<Ts>>);

// Whether a twin pair blocks on the two sides as they stand. Checked where factors enter, once the
// common factors cancel and after each expansion, rather than at every step: pairing removes factors
// of one tree from both sides, and a self-cancel runs only against an empty side, where no pair is
// left.
template<typename FromNum, typename FromDen, typename ToNum, typename ToDen>
[[nodiscard]] consteval bool twin_blocks()
{
  return detail::twin_blocks_list<ToNum, FromNum, FromDen, ToNum, ToDen>(FromNum{}) ||
         detail::twin_blocks_list<ToDen, FromDen, FromNum, ToDen, ToNum>(FromDen{});
}

// The check above, asked only when some factor of either side is a twin. A variable template, so that
// the sides without a twin, nearly all of them, instantiate no function for it.
template<bool AnyTwin, typename FromNum, typename FromDen, typename ToNum, typename ToDen>
constexpr bool twin_blocks_when = false;

template<typename FromNum, typename FromDen, typename ToNum, typename ToDen>
constexpr bool twin_blocks_when<true, FromNum, FromDen, ToNum, ToDen> =
  detail::twin_blocks<FromNum, FromDen, ToNum, ToDen>();

template<typename FromNum, typename FromDen, typename ToNum, typename ToDen>
constexpr bool twin_blocks_v = twin_blocks_when<any_twin_quantity<FromNum> || any_twin_quantity<FromDen> ||
                                                  any_twin_quantity<ToNum> || any_twin_quantity<ToDen>,
                                                FromNum, FromDen, ToNum, ToDen>;

template<typename Lhs, typename Rhs>
[[nodiscard]] consteval bool is_blocking_pair()
{
  if constexpr (std::is_same_v<hierarchy_root<Lhs>, hierarchy_root<Rhs>>)
    return false;
  else if constexpr (!std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<Lhs>),
                                     MP_UNITS_NONCONST_TYPE(dimension_of<Rhs>)>)
    return false;
  else
    return !detail::equation_mentions<hierarchy_root<Rhs>, Lhs>() &&
           !detail::equation_mentions<hierarchy_root<Lhs>, Rhs>();
}

template<typename F, typename... Ts>
[[nodiscard]] consteval bool blocks_any(type_list<Ts...>)
{
  return (... || detail::is_blocking_pair<expr_type<F>, expr_type<Ts>>());
}

template<typename To, typename... Fs>
[[nodiscard]] consteval bool any_blocking_pair(type_list<Fs...>)
{
  return (... || detail::blocks_any<Fs>(To{}));
}

// Whether `Q` is of dimension one and of a strict kind that defines its own equation
// (`angular_measure`, so also `phase_angle`, or `solid_angular_measure`).
template<typename Q>
[[nodiscard]] consteval bool is_defining_kind_of_dimension_one()
{
  if constexpr (std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<Q>), struct dimension_one>)
    return StrictKind<kind_root<Q>> && detail::defines_equation<kind_root<Q>>();
  else
    return false;
}

template<typename... Ts>
[[nodiscard]] consteval bool any_defining_kind_of_dimension_one(type_list<Ts...>)
{
  return (... || detail::is_defining_kind_of_dimension_one<expr_type<Ts>>());
}

// self-cancel

template<bool Found, typename Num, typename Den>
struct cancel_result {
  static constexpr bool found = Found;
  using num = Num;
  using den = Den;
};

// The first denominator factor of the same dimension as `N`.
template<typename N, typename DenPre, typename DenPost>
[[nodiscard]] consteval auto cancel_against()
{
  if constexpr (type_list_size<DenPost> == 0)
    return cancel_result<false, type_list<N>, DenPre>{};
  else {
    using D = type_list_front<DenPost>;
    if constexpr (std::is_same_v<MP_UNITS_NONCONST_TYPE(dimension_of<expr_type<N>>),
                                 MP_UNITS_NONCONST_TYPE(dimension_of<expr_type<D>>)>) {
      constexpr ratio num_exp = detail::get_exponent(N{});
      constexpr ratio den_exp = detail::get_exponent(D{});
      constexpr ratio common = num_exp < den_exp ? num_exp : den_exp;
      return cancel_result<
        true, power_or_T_list<expr_type<N>, num_exp - common>,
        type_list_join<DenPre, power_or_T_list<expr_type<D>, den_exp - common>, type_list_pop_front<DenPost>>>{};
    } else
      return detail::cancel_against<N, type_list_push_back<DenPre, D>, type_list_pop_front<DenPost>>();
  }
}

// One self-cancel on one side, the first available in list order (every self-cancel on a side has
// the same rank, so which one goes first doesn't change the result).
template<typename NumPre, typename Num, typename Den>
[[nodiscard]] consteval auto self_cancel()
{
  if constexpr (type_list_size<Num> == 0 || type_list_size<Den> == 0)
    return cancel_result<false, type_list_join<NumPre, Num>, Den>{};
  else {
    using N = type_list_front<Num>;
    using attempt = decltype(detail::cancel_against<N, type_list<>, Den>());
    if constexpr (attempt::found)
      return cancel_result<true, type_list_join<NumPre, typename attempt::num, type_list_pop_front<Num>>,
                           typename attempt::den>{};
    else
      return detail::self_cancel<type_list_push_back<NumPre, N>, type_list_pop_front<Num>, Den>();
  }
}

// expand

// Replaces the factor at `I` of `This` with its equation: the equation's numerator joins `This`
// and its denominator joins `Other` (the opposite list of the same side), both raised to the
// factor's exponent, and then the two lists of the side are normalised against each other.
// The factor and the rest come from one `type_list_extract`.
template<typename This, typename Other, std::size_t I>
struct substituted_side {
  using extracted = type_list_extract<This, I>;
  using element = extracted::element;
  using factor = expr_type<element>;
  static constexpr ratio exponent = detail::get_exponent(element{});
  using eq = equation_of<factor>;
  using merged_this =
    merge_quantity_spec_factors<typename extracted::rest, rational_power_list<typename eq::_num_, exponent>>;
  using merged_other = merge_quantity_spec_factors<Other, rational_power_list<typename eq::_den_, exponent>>;
  using normalised = simplify_quantity_spec_factors<merged_this, merged_other>;
  using this_list = normalised::num;
  using other_list = normalised::den;
};

// A side `Num / Den` after the factor at `I` of its numerator (`InNum`) or of its denominator is
// replaced by its equation. Expanding a From factor and expanding a To factor are this one
// substitution. They differ only in rank.
template<typename Num, typename Den, std::size_t I, bool InNum>
struct substituted : substituted_side<Num, Den, I> {
  using num = substituted_side<Num, Den, I>::this_list;
  using den = substituted_side<Num, Den, I>::other_list;
};

template<typename Num, typename Den, std::size_t I>
struct substituted<Num, Den, I, false> : substituted_side<Den, Num, I> {
  using num = substituted_side<Den, Num, I>::other_list;
  using den = substituted_side<Den, Num, I>::this_list;
};

// a kind beside a kind of a derived root
//
// A kind of a quantity whose tree is rooted at a quantity with an equation (`frequency`, `activity`,
// `absorbed_dose`, but not `time`, `luminous_intensity` or `dimensionless`) is that quantity and
// doesn't take a strict kind beside it. When the other side has a factor of its tree, and a
// factor of another tree with a strict kind of its own that the conversion gains, the conversion
// is `none`: `phase_angle * frequency` is how `angular_frequency` is defined, and `Hz` doesn't
// measure `angular_frequency`, so it doesn't measure `phase_angle * frequency` either. The check
// comes before common factors cancel, which would reduce `Hz -> phase_angle * frequency` to `one ->
// phase_angle`, and again after each expansion of a target factor, which is the only operation that
// brings new target factors, for a source with a kind factor. The mirrored check, where the factor
// belongs to a kind target and the conversion loses a kind the source writes beside it, comes only
// before common factors cancel. A kind in the kind's own tree (a strict kind under `frequency`) isn't
// beside it, and a strict kind that only comes from an equation doesn't count
// (`Hz / s -> frequency * angular_frequency`, where the angle comes from the equation of
// `angular_frequency`).

template<typename X, typename... Ts>
[[nodiscard]] consteval bool tree_named_in(type_list<Ts...>)
{
  return (... || std::is_same_v<hierarchy_root<expr_type<Ts>>, hierarchy_root<expr_type<X>>>);
}

// Whether `F` is a kind factor (every factor is one when `AllKind`) of a tree rooted at a quantity
// with an equation, and `Other` has a factor of its tree.
template<bool AllKind, typename F, typename Other>
[[nodiscard]] consteval bool derived_root_faced()
{
  using root = hierarchy_root<expr_type<F>>;
  if constexpr (!(AllKind || OpenFactor<expr_type<F>>) || !HasEquation<root> ||
                std::is_same_v<root, struct dimensionless>)
    return false;
  else
    return detail::tree_named_in<F>(Other{});
}

// The strict kinds written in the factors of `List` that are not of the tree `Root`.
template<typename Root, typename... Ts>
[[nodiscard]] consteval auto written_kinds_beside(type_list<Ts...>)
{
  return type_list_join<type_list<>, conditional<std::is_same_v<hierarchy_root<expr_type<Ts>>, Root>, type_list<>,
                                                 decltype(detail::strict_kinds_of<open_base<expr_type<Ts>>>())>...>{};
}

template<typename... Ks, typename Written>
[[nodiscard]] consteval bool any_written(type_list<Ks...>, Written)
{
  return (... || detail::holds_kind<expr_type<Ks>>(Written{}));
}

// Whether `ToNum / ToDen` carries a strict kind in excess of `FromNum / FromDen` that it also writes
// in a factor of another tree than `Root`.
template<typename Root, typename FromNum, typename FromDen, typename ToNum, typename ToDen>
[[nodiscard]] consteval bool gains_written_kind_beside()
{
  using from = side_carried_kinds<FromNum, FromDen>;
  using to = side_carried_kinds<ToNum, ToDen>;
  using num_gain = simplify_quantity_spec_factors<typename to::num, typename from::num>::num;
  using den_gain = simplify_quantity_spec_factors<typename to::den, typename from::den>::num;
  return detail::any_written(num_gain{}, decltype(detail::written_kinds_beside<Root>(ToNum{})){}) ||
         detail::any_written(den_gain{}, decltype(detail::written_kinds_beside<Root>(ToDen{})){});
}

// The factors of `List`, one part of the side `FromNum / FromDen`, against `Other`, the same part of
// `ToNum / ToDen`.
template<bool AllKind, typename Other, typename FromNum, typename FromDen, typename ToNum, typename ToDen,
         typename... Fs>
[[nodiscard]] consteval bool any_kind_beside(type_list<Fs...>)
{
  return (... || [] {
    // nested so that the carried kinds are computed only for a faced factor of a derived root
    if constexpr (detail::derived_root_faced<AllKind, Fs, Other>())
      return detail::gains_written_kind_beside<hierarchy_root<expr_type<Fs>>, FromNum, FromDen, ToNum, ToDen>();
    else
      return false;
  }());
}

// Whether a factor is of a tree rooted at a quantity with an equation, computed once per quantity.
template<typename Q>
constexpr bool of_derived_root = [] {
  using root = hierarchy_root<Q>;
  return HasEquation<root> && !std::is_same_v<root, struct dimensionless>;
}();

template<typename List>
constexpr bool any_of_derived_root = false;

template<typename... Ts>
constexpr bool any_of_derived_root<type_list<Ts...>> = (... || of_derived_root<expr_type<Ts>>);

template<typename FromNum, typename FromDen, typename ToNum, typename ToDen, bool SourceAllKind, bool TargetAllKind>
[[nodiscard]] consteval bool kind_beside_derived_root()
{
  if constexpr (detail::any_kind_beside<SourceAllKind, ToNum, FromNum, FromDen, ToNum, ToDen>(FromNum{}) ||
                detail::any_kind_beside<SourceAllKind, ToDen, FromNum, FromDen, ToNum, ToDen>(FromDen{}))
    return true;
  else if constexpr (TargetAllKind)
    return detail::any_kind_beside<true, FromNum, ToNum, ToDen, FromNum, FromDen>(ToNum{}) ||
           detail::any_kind_beside<true, FromDen, ToNum, ToDen, FromNum, FromDen>(ToDen{});
  else
    return false;
}

template<conversion_rank Rank, typename FromNum, typename FromDen, typename ToNum, typename ToDen,
         kind_source SourceIsKind, bool Unblocked = false>
[[nodiscard]] consteval conversion_rank reduce();

// Expands the From factor at `I` of the numerator (`InNum`) or the denominator, always `implicit`.
template<conversion_rank Rank, typename FromNum, typename FromDen, typename ToNum, typename ToDen, bool InNum,
         std::size_t I, kind_source SourceIsKind>
[[nodiscard]] consteval conversion_rank expand_source()
{
  using side = substituted<FromNum, FromDen, I, InNum>;
  if constexpr (detail::twin_blocks_v<typename side::num, typename side::den, ToNum, ToDen>)
    return conversion_rank::none;
  else
    return detail::reduce<Rank, typename side::num, typename side::den, ToNum, ToDen, SourceIsKind>();
}

// Expands the To factor at `I` of the numerator (`InNum`) or the denominator, at the target expansion
// rank.
template<conversion_rank Rank, typename FromNum, typename FromDen, typename ToNum, typename ToDen, bool InNum,
         std::size_t I, kind_source SourceIsKind>
[[nodiscard]] consteval conversion_rank expand_target()
{
  using side = substituted<ToNum, ToDen, I, InNum>;
  // a kind beside a kind of a derived root, which a named target may show only once expanded; nested so
  // that an expansion without a kind factor of a derived root on the source instantiates nothing for it
  if constexpr ((SourceIsKind != not_a_kind || any_open<FromNum> || any_open<FromDen>) &&
                (any_of_derived_root<FromNum> || any_of_derived_root<FromDen>)) {
    if constexpr (detail::kind_beside_derived_root<FromNum, FromDen, typename side::num, typename side::den,
                                                   SourceIsKind != not_a_kind, false>())
      return conversion_rank::none;
  }
  if constexpr (detail::twin_blocks_v<FromNum, FromDen, typename side::num, typename side::den>)
    return conversion_rank::none;
  else
    return detail::reduce<detail::weaker(Rank, detail::target_expansion_rank<typename side::factor, SourceIsKind>()),
                          FromNum, FromDen, typename side::num, typename side::den, SourceIsKind>();
}

// Every factor of depth `Depth` in one list, from position `I` on, is expanded in turn and the best
// rank is kept. Which of equally deep factors comes first in a list follows their names, so trying
// only the first would let a name decide the verdict. The search stops at the first `implicit`.
template<int Depth, bool Source, bool InNum, std::size_t I, conversion_rank Rank, typename FromNum, typename FromDen,
         typename ToNum, typename ToDen, kind_source SourceIsKind>
[[nodiscard]] consteval conversion_rank best_expansion()
{
  using list = conditional<Source, conditional<InNum, FromNum, FromDen>, conditional<InNum, ToNum, ToDen>>;
  if constexpr (I == type_list_size<list>)
    return conversion_rank::none;
  else {
    constexpr conversion_rank here = [] {
      if constexpr (quantity_spec_depth<expr_type<type_list_element<list, I>>>::value != Depth)
        return conversion_rank::none;
      else if constexpr (Source)
        return detail::expand_source<Rank, FromNum, FromDen, ToNum, ToDen, InNum, I, SourceIsKind>();
      else
        return detail::expand_target<Rank, FromNum, FromDen, ToNum, ToDen, InNum, I, SourceIsKind>();
    }();
    if constexpr (here == conversion_rank::implicit)
      return here;
    else {
      constexpr conversion_rank rest =
        detail::best_expansion<Depth, Source, InNum, I + 1, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind>();
      return here > rest ? here : rest;
    }
  }
}

// The depth of the shallowest factor of a list that has an equation, or `no_depth` when none has.
inline constexpr int no_depth = 1 << 20;

template<typename... Ts>
[[nodiscard]] consteval int shallowest_depth(type_list<Ts...>)
{
  int result = no_depth;
  ((result = (quantity_spec_depth<expr_type<Ts>>::value > 0 && quantity_spec_depth<expr_type<Ts>>::value < result)
               ? quantity_spec_depth<expr_type<Ts>>::value
               : result),
   ...);
  return result;
}

// Reduce the deepest factor: nothing pairs and nothing self-cancels, so a factor of greatest depth is
// expanded. The list it comes from is the first one holding that depth, in the order From numerator,
// From denominator, To numerator, To denominator; within that list every factor of that depth is tried
// (see `best_expansion`). The deepest factor is reduced first, so the two sides meet at the most
// specific common equation. Flattening both sides to base quantities would rank
// `inverse(repetency) -> height` `explicit_only` instead of `cast`.
template<conversion_rank Rank, typename FromNum, typename FromDen, typename ToNum, typename ToDen,
         kind_source SourceIsKind, bool Deferred>
[[nodiscard]] consteval conversion_rank reduce_deepest()
{
  constexpr int from_num_depth = detail::max_factor_depth(FromNum{});
  constexpr int from_den_depth = detail::max_factor_depth(FromDen{});
  constexpr int to_num_depth = detail::max_factor_depth(ToNum{});
  constexpr int to_den_depth = detail::max_factor_depth(ToDen{});
  constexpr int deepest = detail::max({from_num_depth, from_den_depth, to_num_depth, to_den_depth});
  // After a sibling pairing was deferred (see `pair_lists`), the shallowest target factor is expanded
  // before the deepest one: `angular_velocity` brings the angle the source carries, and the deeper
  // `moment_of_inertia`, defined over `angular_velocity`, would cancel it, so that the source's angle
  // would meet the `rotation` beside it instead of the factor that carries it.
  constexpr int bring_num = Deferred ? detail::shallowest_depth(ToNum{}) : detail::no_depth;
  constexpr int bring_den = Deferred ? detail::shallowest_depth(ToDen{}) : detail::no_depth;
  constexpr int bring = bring_num < bring_den ? bring_num : bring_den;
  if constexpr (deepest == 0)
    // nothing left has an equation and nothing pairs or self-cancels
    return conversion_rank::none;
  else if constexpr (bring < deepest)
    return detail::best_expansion<bring, false, bring_num == bring, 0, Rank, FromNum, FromDen, ToNum, ToDen,
                                  SourceIsKind>();
  else if constexpr (from_num_depth == deepest)
    return detail::best_expansion<deepest, true, true, 0, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind>();
  else if constexpr (from_den_depth == deepest)
    return detail::best_expansion<deepest, true, false, 0, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind>();
  else if constexpr (to_num_depth == deepest)
    return detail::best_expansion<deepest, false, true, 0, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind>();
  else
    return detail::best_expansion<deepest, false, false, 0, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind>();
}

// Whether the equation of `Q` has a factor of its own tree: a sibling branch (`notional = price *
// count`, with `price` a sibling of `notional`), an ancestor (`modulus_of_elasticity = normal_stress /
// relative_linear_strain`, below `normal_stress`), or every factor of the equation
// (`intrinsic_carrier_density = sqrt(electron_density * hole_density)`).
template<typename Q>
[[nodiscard]] consteval bool equation_names_own_branch()
{
  if constexpr (!HasEquation<Q>)
    return false;
  else
    return []<typename... Ts>(type_list<Ts...>) {
      return (... || std::is_same_v<hierarchy_root<expr_type<Ts>>, hierarchy_root<Q>>);
    }(type_list_join<typename equation_of<Q>::_num_, typename equation_of<Q>::_den_>{});
}

// Whether the equation of `Q`, or that of a factor it mentions, recursively, has a factor of the tree
// of some factor of `List`.
template<typename Q, typename List>
constexpr bool equation_reaches_tree_in = false;

template<typename Q, typename... Ts>
constexpr bool equation_reaches_tree_in<Q, type_list<Ts...>> =
  (... || mentions_transitively<hierarchy_root<expr_type<Ts>>, Q>);

// Whether `Q` is expanded instead of paired: its equation has a factor of its own tree, or `Q` is
// left without a partner, in whole or in part (it is among the `Unpaired` factors), and its equation
// reaches the tree of a factor of the other side (`Other`). Such a factor relates to nothing by position, so only its
// equation can bring the partner another factor needs: in `sink_rate * (length / speed) -> height`, the `height` of
// `sink_rate = height / duration`, which is a better partner for the target than the `length` that would otherwise pair
// with it as a downcast.
template<typename Q, typename Other, typename Unpaired>
constexpr bool expands_instead_of_pairing =
  detail::equation_names_own_branch<Q>() || (names_base<Q, Unpaired> && equation_reaches_tree_in<Q, Other>);

template<typename Other, typename Unpaired, typename List>
constexpr bool any_expands_instead_of_pairing = false;

template<typename Other, typename Unpaired, typename... Ts>
constexpr bool any_expands_instead_of_pairing<Other, Unpaired, type_list<Ts...>> =
  (... || expands_instead_of_pairing<expr_type<Ts>, Other, Unpaired>);

// Every factor of one list, from position `I` on, that is expanded instead of paired is expanded in
// turn and the best rank is kept. The search stops at the first `implicit`.
template<bool Source, bool InNum, std::size_t I, conversion_rank Rank, typename FromNum, typename FromDen,
         typename ToNum, typename ToDen, kind_source SourceIsKind, typename Unpaired>
[[nodiscard]] consteval conversion_rank best_own_tree_expansion()
{
  using list = conditional<Source, conditional<InNum, FromNum, FromDen>, conditional<InNum, ToNum, ToDen>>;
  if constexpr (I == type_list_size<list>)
    return conversion_rank::none;
  else {
    using factor = expr_type<type_list_element<list, I>>;
    constexpr conversion_rank here = [] {
      if constexpr (!expands_instead_of_pairing<
                      factor, conditional<Source, type_list_join<ToNum, ToDen>, type_list_join<FromNum, FromDen>>,
                      Unpaired>)
        return conversion_rank::none;
      else if constexpr (Source)
        return detail::expand_source<Rank, FromNum, FromDen, ToNum, ToDen, InNum, I, SourceIsKind>();
      else
        return detail::expand_target<Rank, FromNum, FromDen, ToNum, ToDen, InNum, I, SourceIsKind>();
    }();
    if constexpr (here == conversion_rank::implicit)
      return here;
    else {
      constexpr conversion_rank rest = detail::best_own_tree_expansion<Source, InNum, I + 1, Rank, FromNum, FromDen,
                                                                       ToNum, ToDen, SourceIsKind, Unpaired>();
      return here > rest ? here : rest;
    }
  }
}

// A factor whose equation has a factor of its own tree may be expanded instead of paired. Pairing
// matches it with a quantity of its tree by position, which can hide a better partner:
// `notional / count -> price` pairs `notional` with `price` as siblings, while `notional` is defined
// as `price * count`, and `modulus_of_elasticity -> normal_stress / relative_linear_strain` would pair
// the modulus with its parent and leave the strain unpaired. Whenever the paired path ranks below the
// running rank (`none` included), expanding each such factor is tried as well and the best rank is
// kept, so that a quantity and its own equation convert to each other implicitly. The paired result
// is kept as one of the alternatives: `notional / count -> fee` remains `cast`, as `price -> fee` is.
// A factor left without a partner (`Unpaired`) is tried as well when its equation reaches the tree
// of a factor on the other side (see `expands_instead_of_pairing`). A factor that paired is not, so that
// `energy * time / period_duration -> kinetic_energy` stays `explicit_only`, as `energy ->
// kinetic_energy` is.
template<conversion_rank Rank, typename FromNum, typename FromDen, typename ToNum, typename ToDen,
         kind_source SourceIsKind, typename Unpaired>
[[nodiscard]] consteval conversion_rank own_tree_expansion()
{
  using enum conversion_rank;
  constexpr conversion_rank from_num =
    detail::best_own_tree_expansion<true, true, 0, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, Unpaired>();
  if constexpr (from_num == implicit)
    return from_num;
  else {
    constexpr conversion_rank from_den =
      detail::best_own_tree_expansion<true, false, 0, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, Unpaired>();
    if constexpr (from_den == implicit)
      return from_den;
    else {
      constexpr conversion_rank to_num =
        detail::best_own_tree_expansion<false, true, 0, Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, Unpaired>();
      constexpr conversion_rank to_den = detail::best_own_tree_expansion<false, false, 0, Rank, FromNum, FromDen, ToNum,
                                                                         ToDen, SourceIsKind, Unpaired>();
      return detail::max({from_num, from_den, to_num, to_den});
    }
  }
}

// One step of the procedure: done, pair (a cross-tree pair ends it with `none`), retry a factor of its own
// tree when pairing lost rank,
// self-cancel against an empty counterpart, reduce the deepest. Every step removes a factor or
// replaces one by factors of strictly smaller depth, so it terminates.
template<conversion_rank Rank, typename FromNum, typename FromDen, typename ToNum, typename ToDen,
         kind_source SourceIsKind, bool Unblocked>
[[nodiscard]] consteval conversion_rank reduce()
{
  using enum conversion_rank;
  if constexpr (std::is_same_v<FromNum, ToNum> && std::is_same_v<FromDen, ToDen>)
    // both sides are empty, or the same product
    return Rank;
  else {
    constexpr std::size_t from_size = type_list_size<FromNum> + type_list_size<FromDen>;
    constexpr std::size_t to_size = type_list_size<ToNum> + type_list_size<ToDen>;
    // Paired first without `All`, which keeps the pairing of one list pair the same instantiation in
    // every step that meets it. Only a tree that may be deferred needs every factor.
    using num_alone = decltype(detail::pair_lists<FromNum, ToNum, type_list<>, SourceIsKind>());
    using den_alone = decltype(detail::pair_lists<FromDen, ToDen, type_list<>, SourceIsKind>());
    using sides = paired_sides<num_alone::has_deferrable || den_alone::has_deferrable, num_alone, den_alone, FromNum,
                               FromDen, ToNum, ToDen, SourceIsKind>;
    using num = sides::num;
    using den = sides::den;
    constexpr bool deferred = SourceIsKind != not_a_kind && (num_alone::has_deferrable || den_alone::has_deferrable);
    // same-tree factors pair first (the best pairing), so only what they leave can pair across trees
    if constexpr (!Unblocked && (detail::any_blocking_pair<typename num::to_rest>(typename num::from_rest{}) ||
                                 detail::any_blocking_pair<typename den::to_rest>(typename den::from_rest{}))) {
      // a strict kind of dimension one defining its own equation, left over as well, may be what
      // relates the two (`torque * angular_measure -> energy`); the equations decide, at most explicitly
      if constexpr (detail::any_defining_kind_of_dimension_one(
                      type_list_join<typename num::from_rest, typename den::from_rest, typename num::to_rest,
                                     typename den::to_rest>{}))
        return detail::weaker(explicit_only,
                              detail::reduce<Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, true>());
      else
        return none;
    } else if constexpr (num::paired || den::paired) {
      constexpr conversion_rank rank = detail::weaker(Rank, detail::weaker(num::rank, den::rank));
      constexpr conversion_rank paired = [] {
        if constexpr (rank == none)
          return none;
        else
          return detail::reduce<rank, typename num::from_rest, typename den::from_rest, typename num::to_rest,
                                typename den::to_rest, SourceIsKind>();
      }();
      // nested so that the factors are scanned only when the paired path lost rank
      if constexpr (paired < Rank) {
        using from = type_list_join<FromNum, FromDen>;
        using to = type_list_join<ToNum, ToDen>;
        using unpaired = type_list_join<typename num::from_rest, typename den::from_rest, typename num::to_rest,
                                        typename den::to_rest>;
        if constexpr (any_expands_instead_of_pairing<to, unpaired, from> ||
                      any_expands_instead_of_pairing<from, unpaired, to>) {
          constexpr conversion_rank expanded =
            detail::own_tree_expansion<Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, unpaired>();
          return expanded > paired ? expanded : paired;
        } else
          return paired;
      } else
        return paired;
    } else if constexpr (to_size == 0) {
      // a ratio of two quantities of one dimension is a plain number
      using cancel = decltype(detail::self_cancel<type_list<>, FromNum, FromDen>());
      if constexpr (cancel::found)
        return detail::reduce<Rank, typename cancel::num, typename cancel::den, ToNum, ToDen, SourceIsKind>();
      else
        return detail::reduce_deepest<Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, deferred>();
    } else if constexpr (from_size == 0) {
      // the user asserts that a number is such a ratio
      using cancel = decltype(detail::self_cancel<type_list<>, ToNum, ToDen>());
      if constexpr (cancel::found)
        return detail::reduce<SourceIsKind != not_a_kind ? Rank : detail::weaker(Rank, explicit_only), FromNum, FromDen,
                              typename cancel::num, typename cancel::den, SourceIsKind>();
      else
        return detail::reduce_deepest<Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, deferred>();
    } else
      return detail::reduce_deepest<Rank, FromNum, FromDen, ToNum, ToDen, SourceIsKind, deferred>();
  }
}

// Neither side is a kind here. `convertible_kinds` strips `kind_of<>` and passes `SourceIsKind`,
// which exempts a source kind from the kind boundary's cap on gained kinds.
// Whether a side is a single named quantity with exponent one.
template<typename Num, typename Den>
inline constexpr bool is_single_named = false;

template<typename Q>
  requires(!is_specialization_of_power<Q>)
inline constexpr bool is_single_named<type_list<Q>, type_list<>> = true;

template<typename FromNum, typename FromDen, typename ToNum, typename ToDen, kind_source SourceIsKind,
         bool TargetIsKind>
[[nodiscard]] consteval conversion_rank convertible_factors()
{
  if constexpr (is_single_named<FromNum, FromDen> && is_single_named<ToNum, ToDen>) {
    // what is left are two named quantities: they relate as the bare pair does
    using from = open_base<type_list_front<FromNum>>;
    using to = open_base<type_list_front<ToNum>>;
    if constexpr (SourceIsKind != not_a_kind || OpenFactor<type_list_front<FromNum>>)
      return detail::with_kind_boundary<
        from, to, detail::convertible_from_kind<from, to, SourceIsKind == not_a_kind ? quantity_kind : SourceIsKind>(),
        SourceIsKind == not_a_kind ? quantity_kind : SourceIsKind>();
    else if constexpr (TargetIsKind)
      return detail::with_kind_boundary<from, to, detail::convertible_to_kind<from, to>()>();
    else
      return detail::with_kind_boundary<from, to, detail::convertible_named<from, to>()>();
  } else if constexpr (detail::twin_blocks_v<FromNum, FromDen, ToNum, ToDen>)
    return conversion_rank::none;
  else if constexpr (constexpr conversion_rank rank =
                       detail::reduce<conversion_rank::implicit, FromNum, FromDen, ToNum, ToDen, SourceIsKind>();
                     rank == conversion_rank::none)
    // the kind boundary can only lower the rank
    return conversion_rank::none;
  else
    return detail::weaker(rank, detail::kind_boundary<FromNum, FromDen, ToNum, ToDen, SourceIsKind, TargetIsKind>());
}

// Whether two factor lists have a base in common, the only case in which simplifying them against
// each other changes them.
template<typename E, typename List>
inline constexpr bool has_base = false;

template<typename E, typename... Ts>
inline constexpr bool has_base<E, type_list<Ts...>> = (... || std::is_same_v<expr_type<Ts>, expr_type<E>>);

template<typename Lhs, typename Rhs>
inline constexpr bool share_a_base = false;

template<typename... Ls, typename Rhs>
inline constexpr bool share_a_base<type_list<Ls...>, Rhs> = (... || has_base<Ls, Rhs>);

// A factor common to both sides doesn't change how they relate: a factor present on both sides,
// in the same part, is canceled before anything else, so `A * X -> B * X` is decided exactly as
// `A -> B`, the kind boundary included, as long as no factor of `X` cancels against `A` or `B`.
template<typename From, typename To, kind_source SourceIsKind = not_a_kind, bool TargetIsKind = false>
[[nodiscard]] consteval conversion_rank convertible_by_equations()
{
  using from = quantity_spec_factors<From>;
  using to = quantity_spec_factors<To>;
  // a kind beside a kind of a derived root, decided before the common factors cancel; nested so that a
  // conversion between typed quantities instantiates nothing for it
  if constexpr (SourceIsKind != not_a_kind || TargetIsKind || KindFactorBearing<From>) {
    if constexpr (((SourceIsKind != not_a_kind || KindFactorBearing<From>) &&
                   (any_of_derived_root<typename from::num> || any_of_derived_root<typename from::den>)) ||
                  (TargetIsKind && (any_of_derived_root<typename to::num> || any_of_derived_root<typename to::den>))) {
      if constexpr (detail::kind_beside_derived_root<typename from::num, typename from::den, typename to::num,
                                                     typename to::den, SourceIsKind != not_a_kind, TargetIsKind>())
        return conversion_rank::none;
    }
  }
  if constexpr (!share_a_base<typename from::num, typename to::num> &&
                !share_a_base<typename from::den, typename to::den>)
    // nothing to cancel, which is the common case
    return detail::convertible_factors<typename from::num, typename from::den, typename to::num, typename to::den,
                                       SourceIsKind, TargetIsKind>();
  else {
    using num = simplify_quantity_spec_factors<typename from::num, typename to::num>;
    using den = simplify_quantity_spec_factors<typename from::den, typename to::den>;
    return detail::convertible_factors<typename num::num, typename den::num, typename num::den, typename den::den,
                                       SourceIsKind, TargetIsKind>();
  }
}

}  // namespace mp_units::detail
