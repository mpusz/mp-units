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
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/ratio.h>
#include <mp-units/bits/type_list.h>
#include <mp-units/ext/type_name.h>
#include <mp-units/ext/type_traits.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstdint>
#include <type_traits>
#endif
#endif

// Symbolic expressions: the products of powers of atoms that dimensions, quantity specifications and units are
// made of.
//
// An expression denotes a map from atoms to non-zero rational exponents, and its type is the one spelling of that
// map: the terms with a positive exponent sorted by the order of the domain, then `per<...>` with the terms of a
// negative exponent. Each operation computes the terms of its result in one constant evaluation over the keys and
// exponents of the operands' terms (`expr_make_plan`), and then names the result type once, by indexing the packs
// of the operands' terms (`expr_build`). The helpers are class templates, which add no function declaration per
// use, and their non-type arguments are as few as possible, as each is one more constant evaluation.
namespace mp_units {

namespace detail {

// `SymbolicArg` is provided because `SymbolicConstant` requires a complete type which is not the case
// for `OneType` below.
// A variable template whose partial specializations reject `const` and references, so that `SymbolicArg` is one
// atomic constraint and not two. It is checked for every element of every `type_list`.
template<typename T>
constexpr bool symbolic_arg = true;
template<typename T>
constexpr bool symbolic_arg<const T> = false;
template<typename T>
constexpr bool symbolic_arg<T&> = false;
template<typename T>
constexpr bool symbolic_arg<T&&> = false;

template<typename T>
concept SymbolicArg = symbolic_arg<T>;

// This concept is checked for every unit, dimension and quantity spec, so each `std` trait it names
// costs one class template instantiation per symbolic constant. On libc++ that is ~8% of a translation
// unit's instantiations; on libstdc++ it is zero, because libstdc++ already defines these helpers as
// builtins. The builtins below are the same predicates by definition - `is_trivially_copy_constructible`
// is specified as `is_trivially_constructible<T, const T&>` - and skip the instantiation.
//
// Everything is gated on `MP_UNITS_HAS_BUILTIN`: a compiler that does not advertise the builtins (or
// lacks `__has_builtin` altogether, as MSVC does) gets exactly the previous `std` spelling, so this can
// only ever be a no-op, never a portability regression.
#if MP_UNITS_HAS_BUILTIN(__is_empty) && MP_UNITS_HAS_BUILTIN(__is_trivially_constructible)
#if MP_UNITS_HAS_BUILTIN(__is_trivially_destructible)
#define MP_UNITS_TRIVIALLY_DESTRUCTIBLE(T) __is_trivially_destructible(T)
#elif MP_UNITS_HAS_BUILTIN(__has_trivial_destructor)  // GCC before 16 spells it this way
#define MP_UNITS_TRIVIALLY_DESTRUCTIBLE(T) __has_trivial_destructor(T)
#else
#define MP_UNITS_TRIVIALLY_DESTRUCTIBLE(T) std::is_trivially_destructible_v<T>
#endif
// NOLINTBEGIN(bugprone-macro-parentheses)
#define MP_UNITS_SYMBOLIC_CONSTANT_TRAITS(T)                                                        \
  (__is_empty(T) && __is_trivially_constructible(T) && __is_trivially_constructible(T, const T&) && \
   __is_trivially_constructible(T, T&&) && MP_UNITS_TRIVIALLY_DESTRUCTIBLE(T))
// NOLINTEND(bugprone-macro-parentheses)
#else
#define MP_UNITS_SYMBOLIC_CONSTANT_TRAITS(T)                                                                          \
  (std::is_empty_v<T> && std::is_trivially_default_constructible_v<T> && std::is_trivially_copy_constructible_v<T> && \
   std::is_trivially_move_constructible_v<T> && std::is_trivially_destructible_v<T>)
#endif

// Possibly const-qualified, the way the standard's type categories are: `const second` is still a unit.
//
// The traits are folded into one variable template so that the concept has a single atomic
// constraint. Written as the `&&` chain directly, parentheses notwithstanding, the concept would
// normalize into five atoms, each evaluated and cached separately for every type that meets a
// `Unit`, `QuantitySpec`, `Dimension` or `PointOrigin` constraint.
template<typename T>
constexpr bool symbolic_constant_traits = MP_UNITS_SYMBOLIC_CONSTANT_TRAITS(T);

template<typename T>
concept SymbolicConstant = symbolic_constant_traits<T>;

// A term of a symbolic expression must not be const-qualified, or `const second / second` would not
// simplify, because `const second` and `second` are different types.
template<typename T>
constexpr bool symbolic_term = symbolic_constant_traits<T>;
template<typename T>
constexpr bool symbolic_term<const T> = false;
template<typename T>
constexpr bool symbolic_term<T&> = false;
template<typename T>
constexpr bool symbolic_term<T&&> = false;

template<typename T>
concept SymbolicTerm = symbolic_term<T>;

/**
 * Type list type used by the expression template framework
 *
 * @tparam Ts The list of types
 */
template<SymbolicArg... Ts>
struct type_list {};

// A pack carried as a pointer type only, so that it is never instantiated nor constrained.
template<typename... Ts>
struct expr_pack;

}  // namespace detail

/**
 * Type list type storing the list of components with negative exponents
 *
 * The factors of a derived dimension, quantity specification or unit raised to a negative exponent are
 * listed in this type, last in the list of the factors:
 *
 * @code{.cpp}
 * // snippet-template: si_excerpt
 * static_assert(metre / second == derived_unit<struct metre, per<struct second>>{});
 * static_assert(inverse(second) == derived_unit<struct one, per<struct second>>{});
 * @endcode
 *
 * @note Can't be empty
 */
template<detail::SymbolicArg T, detail::SymbolicArg... Ts>
struct per final {};

namespace detail {

// Folds rather than partial specializations: matching a specialization evaluates the arguments again
template<int Num, int... Den>
constexpr bool valid_ratio = (Num != 0) && (... && (Den != 0));

template<int Num, int... Den>
constexpr bool ratio_one = sizeof...(Den) == 0 ? Num == 1 : (... && (Num == Den));

// The only spelling of an exponent other than one: positive, in lowest terms, and `Den` only when it is not `1`.
// One variable template, so that the constraint of `power` is a single atom evaluated once per spelling.
template<typename F, int Num, int... Den>
constexpr bool valid_power_spelling =
  symbolic_arg<F> && Num > 0 &&
  (sizeof...(Den) == 0 ? Num != 1 : sizeof...(Den) == 1 && (... && (Den > 1 && std::gcd(Num, Den) == 1)));

}  // namespace detail


/**
 * Type container for exponents with ratio different than `1`
 *
 * Ratio must be mathematically valid and non-negative. Negative exponents are passed to
 * `per<...>` with inverted sign (as positive exponents). The ratio is in lowest terms, so one
 * exponent has one spelling:
 *
 * @code{.cpp}
 * // snippet-template: si_excerpt
 * static_assert(metre * metre == derived_unit<power<struct metre, 2>>{});
 * static_assert(pow<4, 2>(metre) == derived_unit<power<struct metre, 2>>{});
 * static_assert(sqrt(metre) == derived_unit<power<struct metre, 1, 2>>{});
 * static_assert(inverse(metre * metre) == derived_unit<struct one, per<power<struct metre, 2>>>{});
 * @endcode
 *
 * @tparam F factor to be raised to specified power
 * @tparam Num Power ratio numerator
 * @tparam Den [optional] Power ration denominator
 *
 * @note @p Den is an optional parameter to shorten the types presented to the user in the case when  @p Den equals `1`.
 */
template<typename F, int Num, int... Den>
  requires detail::valid_power_spelling<F, Num, Den...>
struct power final {
  using _factor_ = F;
  static constexpr detail::ratio _exponent_{Num, Den...};
};

namespace detail {

template<typename T>
constexpr bool is_specialization_of_power = false;

template<typename F, int... Ints>
constexpr bool is_specialization_of_power<power<F, Ints...>> = true;

// The base of a term: `F` for `power<F, ...>`, else the term itself. An overload set called in `decltype` rather
// than a class: a partial specialization on `power<F, ...>` checks the constraint of `power` again at every use.
template<typename T>
T expr_type_of(T*);

template<typename F, int... Ints>
F expr_type_of(power<F, Ints...>*);

template<typename T>
using expr_type = decltype(detail::expr_type_of(static_cast<T*>(nullptr)));

template<typename T>
[[nodiscard]] MP_UNITS_CONSTEVAL_HACK ratio get_exponent(T)
{
  // this covers both `power` and `power_v`
  if constexpr (requires { T::_exponent_; })
    return T::_exponent_;
  else if constexpr (requires { T::exponent; })
    return T::exponent;
  else
    return ratio{1};
}

// The exponent of a term, computed once per term
template<typename T>
constexpr ratio expr_term_exponent{1};

template<typename F, int Num, int... Den>
constexpr ratio expr_term_exponent<power<F, Num, Den...>>{Num, Den...};

template<typename T, int Num, int Den>
constexpr ratio expr_scaled_exponent = expr_term_exponent<T> * ratio{Num, Den};

// The order of the terms of one list: the bare atom before a power of it, two powers of one atom by exponent,
// any other two terms by the order `Pred` gives their atoms.
template<typename Lhs, typename Rhs, template<typename, typename> typename Pred>
struct expr_less {
  static constexpr bool value = Pred<expr_type<Lhs>, expr_type<Rhs>>::value;
};

template<typename T, int... Ints, template<typename, typename> typename Pred>
struct expr_less<T, power<T, Ints...>, Pred> {
  static constexpr bool value = true;
};

template<typename T, int... Ints1, int... Ints2, template<typename, typename> typename Pred>
struct expr_less<power<T, Ints1...>, power<T, Ints2...>, Pred> {
  static constexpr bool value = ratio{Ints1...} < ratio{Ints2...};
};

template<typename T1, typename T2>
using type_list_name_less = expr_less<T1, T2, type_name_less>;

/////////////// ORDER KEYS ///////////////

// The order of the atoms of a domain, evaluated from one key per atom. The fields compare lexicographically,
// one `std::string_view::compare` each, then a key without `open` sorts before one with it.
struct expr_key {
  std::string_view first;
  std::string_view second;
  std::string_view third;
  bool open;
  bool reject_name_collisions{};  // true for a domain that forbids two atoms with the same type name
};

// A type-name collision calls this non-`constexpr` function during constant evaluation.
// This prevents the result type from depending on the order of the operands.
void expr_type_name_collision_use_distinct_names_or_namespace_scope();

// `constexpr`, not `consteval`: an immediate invocation is one more constant evaluation for every plan
[[nodiscard]] constexpr int expr_key_compare(const expr_key& lhs, const expr_key& rhs)
{
  if (const int cmp = lhs.first.compare(rhs.first); cmp != 0) return cmp;
  if (const int cmp = lhs.second.compare(rhs.second); cmp != 0) return cmp;
  if (const int cmp = lhs.third.compare(rhs.third); cmp != 0) return cmp;
  if (lhs.open != rhs.open) return lhs.open ? 1 : -1;
  if (lhs.reject_name_collisions && &lhs != &rhs) expr_type_name_collision_use_distinct_names_or_namespace_scope();
  return 0;
}

// The keys of the atoms ordered by `Pred`: `key<T>` is computed once per atom, and its address identifies the
// atom. Each predicate a domain passes to the operations below specializes it with the same order as `Pred`.
template<template<typename, typename> typename Pred>
struct expr_order;

// `type_name_less`: the name of the type
template<>
struct expr_order<type_list_name_less> {
  template<typename T>
  static constexpr expr_key key{detail::type_name<T>(), {}, {}, false, true};
};

// The key and the exponent of a term, computed once per term and domain.
struct expr_term_desc {
  const expr_key* key;
  int num;
  int den;
};

template<template<typename, typename> typename Pred, typename T>
constexpr expr_term_desc expr_term_desc_of{&expr_order<Pred>::template key<T>, 1, 1};

template<template<typename, typename> typename Pred, typename F, int Num, int... Den>
constexpr expr_term_desc expr_term_desc_of<Pred, power<F, Num, Den...>>{&expr_order<Pred>::template key<F>, Num,
                                                                        (1 * ... * Den)};

/////////////// THE PLAN ///////////////

// The terms of the operands of an operation come in segments: `count` consecutive terms whose exponents are
// multiplied by `mult_num / mult_den` in the result (`1` and `-1` for a product and a quotient). The segments
// are few and fixed per operation, so that the terms themselves are passed as bare descriptions.
struct expr_plan_segment {
  std::size_t count;
  int mult_num;
  int mult_den;
};

// The shells of a result: the identity, a single atom, the operand terms as they are, `To<N...>`,
// `To<OneType, per<D...>>`, `To<N..., per<D...>>`, and any of them with respelled terms to append first
enum class expr_shape : unsigned char { identity, atom, as_is, numerator, denominator, fraction, respelled };

// A sum of two rational exponents in lowest terms, with no `consteval` call: the plan is computed by a
// `constexpr` function, as an immediate invocation is one more constant evaluation for every plan
struct expr_exponent {
  std::intmax_t num;
  std::intmax_t den;
};

[[nodiscard]] constexpr expr_exponent expr_exponent_reduce(std::intmax_t num, std::intmax_t den)
{
  if (den < 0) {
    num = -num;
    den = -den;
  }
  const std::intmax_t gcd = std::gcd(num < 0 ? -num : num, den);
  return gcd == 0 ? expr_exponent{0, 1} : expr_exponent{num / gcd, den / gcd};
}

// The terms of a result: `num_count` numerator terms and `den_count` denominator terms, each picked from the
// operand terms followed by the respelled terms: `num_pick` and `den_pick` index that sequence. An operand term
// is picked when it already spells the result exponent. Respelled term `r` is the atom of operand term `src[r]`
// raised to the exponent `exp[r]`, encoded as `num * expr_exponent_code_base + den`.
template<std::size_t N>
struct expr_plan {
  expr_shape shape;
  expr_shape shell;
  std::size_t index_count;  // the result terms `expr_build` indexes first: the numerator, else the denominator
  std::size_t num_count;
  std::size_t den_count;
  std::size_t respell_count;
  std::size_t num_pick[N];
  std::size_t den_pick[N];
  std::size_t src[N];
  std::intmax_t exp[N];
};

// An exponent in one value, so that naming a respelled term evaluates one value for it
inline constexpr std::intmax_t expr_exponent_code_base = std::intmax_t{1} << 24;

// Not `constexpr`: a plan whose exponent does not fit the encoding fails to compile here instead of naming a
// wrong term
void expr_exponent_does_not_fit();

// Sums the exponents of each atom, drops the zeros, sorts by key, and puts the positive exponents first.
template<std::size_t N, std::size_t K>
[[nodiscard]] constexpr expr_plan<N> expr_make_plan(const expr_term_desc* const (&descs)[N],
                                                    const expr_plan_segment (&segments)[K])
{
  struct term {
    const expr_term_desc* desc;
    int mult_num;
    int mult_den;
  };
  term terms[N]{};
  std::size_t at = 0;
  for (const expr_plan_segment& segment : segments)
    for (std::size_t seg_idx = 0; seg_idx < segment.count; ++seg_idx, ++at)
      terms[at] = {descs[at], segment.mult_num, segment.mult_den};

  std::size_t group[N]{};
  std::intmax_t group_num[N]{};
  std::intmax_t group_den[N]{};
  bool alone[N]{};
  bool taken[N]{};
  std::size_t count = 0;
  for (std::size_t first = 0; first < N; ++first) {
    if (taken[first]) continue;
    const expr_term_desc& desc = *terms[first].desc;
    expr_exponent sum = expr_exponent_reduce(std::intmax_t{desc.num} * terms[first].mult_num,
                                             std::intmax_t{desc.den} * terms[first].mult_den);
    bool single = true;
    for (std::size_t other = first + 1; other < N; ++other) {
      if (terms[other].desc->key != desc.key) continue;
      taken[other] = true;
      single = false;
      const std::intmax_t num = std::intmax_t{terms[other].desc->num} * terms[other].mult_num;
      const std::intmax_t den = std::intmax_t{terms[other].desc->den} * terms[other].mult_den;
      sum = expr_exponent_reduce(sum.num * den + num * sum.den, sum.den * den);
    }
    if (sum.num == 0) continue;
    group[count] = first;
    group_num[count] = sum.num;
    group_den[count] = sum.den;
    alone[count] = single;
    ++count;
  }

  // the insertion sort preserves input order where equal keys are allowed
  std::size_t order[N]{};
  for (std::size_t sorted = 0; sorted < count; ++sorted) {
    order[sorted] = sorted;
    for (std::size_t pos = sorted; pos > 0 && detail::expr_key_compare(*terms[group[order[pos]]].desc->key,
                                                                       *terms[group[order[pos - 1]]].desc->key) < 0;
         --pos) {
      const std::size_t tmp = order[pos];
      order[pos] = order[pos - 1];
      order[pos - 1] = tmp;
    }
  }

  expr_plan<N> plan{};
  // the numerator first, then the denominator
  for (std::size_t pass = 0; pass < 2; ++pass) {
    const bool positive = pass == 0;
    for (std::size_t sorted = 0; sorted < count; ++sorted) {
      const std::size_t idx = order[sorted];
      if ((group_num[idx] > 0) != positive) continue;
      const std::intmax_t num = positive ? group_num[idx] : -group_num[idx];
      const expr_term_desc& desc = *terms[group[idx]].desc;
      std::size_t& pick = positive ? plan.num_pick[plan.num_count++] : plan.den_pick[plan.den_count++];
      if (alone[idx] && num == desc.num && group_den[idx] == desc.den)
        pick = group[idx];
      else {
        if (num >= expr_exponent_code_base || group_den[idx] >= expr_exponent_code_base)
          detail::expr_exponent_does_not_fit();
        const std::size_t respelled = plan.respell_count++;
        pick = N + respelled;
        plan.src[respelled] = group[idx];
        plan.exp[respelled] = num * expr_exponent_code_base + group_den[idx];
      }
    }
  }
  if (plan.num_count == 0)
    plan.shell = plan.den_count == 0 ? expr_shape::identity : expr_shape::denominator;
  else if (plan.den_count != 0)
    plan.shell = expr_shape::fraction;
  else if (plan.num_count == 1 &&
           (plan.num_pick[0] < N ? terms[plan.num_pick[0]].desc->num == 1 && terms[plan.num_pick[0]].desc->den == 1
                                 : plan.exp[plan.num_pick[0] - N] == expr_exponent_code_base + 1))
    plan.shell = expr_shape::atom;
  else {
    bool as_is = plan.num_count == N;
    for (std::size_t term_idx = 0; as_is && term_idx < N; ++term_idx) as_is = plan.num_pick[term_idx] == term_idx;
    plan.shell = as_is ? expr_shape::as_is : expr_shape::numerator;
  }
  plan.shape = plan.respell_count != 0 ? expr_shape::respelled : plan.shell;
  plan.index_count = plan.shell == expr_shape::denominator                                       ? plan.den_count
                     : plan.shell == expr_shape::numerator || plan.shell == expr_shape::fraction ? plan.num_count
                                                                                                 : 0;
  return plan;
}

/////////////// MATERIALIZATION ///////////////

// A term with the exponent `Num/Den` of the atom `F`: `F` itself, `power<F, Num>` or `power<F, Num, Den>`. The
// selectors are classes that are not templates, so choosing a spelling instantiates nothing.
struct expr_spell_factor {
  template<typename F, int Num, int Den>
  using type = F;
};

struct expr_spell_integral_power {
  template<typename F, int Num, int Den>
  using type = power<F, Num>;
};

struct expr_spell_rational_power {
  template<typename F, int Num, int Den>
  using type = power<F, Num, Den>;
};

// One evaluation picks the spelling: the index into a pack of selectors.
template<typename F, int Num, int Den>
using expr_spell = typename MP_UNITS_TYPE_PACK_ELEMENT_OF((Den != 1   ? 2
                                                           : Num != 1 ? 1
                                                                      : 0),
                                                          expr_spell_factor, expr_spell_integral_power,
                                                          expr_spell_rational_power)::template type<F, Num, Den>;

// A term raised to the exponent `Num/Den` times its own
template<typename T, int Num, int Den>
using expr_powered = expr_spell<expr_type<T>, static_cast<int>(expr_scaled_exponent<T, Num, Den>.num),
                                static_cast<int>(expr_scaled_exponent<T, Num, Den>.den)>;

// The atom `F` raised to the exponent `Code` (`num * expr_exponent_code_base + den`), one class per atom and
// exponent, so that a term respelled again by another plan costs nothing more. A plan is a class with the result
// as its `value`, not a value passed as a template argument: GCC 12 to 15 take two plans built by assignments in a
// constant evaluation for one template argument when they differ only in which member holds which value.
template<typename F, std::intmax_t Code>
struct expr_respelled {
  using type =
    expr_spell<F, static_cast<int>(Code / expr_exponent_code_base), static_cast<int>(Code % expr_exponent_code_base)>;
};

// The result of `Plan` over the operand terms `Ts...`, one class per operation: `num_pick` and `den_pick` of
// `Plan::value` index the operand terms into the shell. The shell is a tag type picked by one evaluation, as matching a
// partial specialization on an enumerator evaluates it again. Respelled terms are appended to the operand terms first.
struct expr_identity_shape;
struct expr_atom_shape;
struct expr_as_is_shape;
struct expr_numerator_shape;
struct expr_denominator_shape;
struct expr_fraction_shape;
struct expr_respelled_shape;

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define MP_UNITS_EXPR_SHAPE_TAG(S)                                                                                    \
  MP_UNITS_TYPE_PACK_ELEMENT_OF(static_cast<std::size_t>(S), ::mp_units::detail::expr_identity_shape,                 \
                                ::mp_units::detail::expr_atom_shape, ::mp_units::detail::expr_as_is_shape,            \
                                ::mp_units::detail::expr_numerator_shape, ::mp_units::detail::expr_denominator_shape, \
                                ::mp_units::detail::expr_fraction_shape, ::mp_units::detail::expr_respelled_shape)

template<template<typename...> typename To, typename OneType, typename Plan, typename Shape, typename Pack,
         typename Indices>
struct expr_build;

template<template<typename...> typename To, typename OneType, typename Plan, typename Pack, typename Respelled,
         typename Indices>
struct expr_build_respelled;

template<template<typename...> typename To, typename OneType, typename Plan, typename... Ts, std::size_t... Ks,
         typename Indices>
struct expr_build_respelled<To, OneType, Plan, expr_pack<Ts...>, type_list_indices<std::size_t, Ks...>, Indices> {
  using type =
    expr_build<To, OneType, Plan, MP_UNITS_EXPR_SHAPE_TAG(Plan::value.shell),
               expr_pack<Ts..., typename expr_respelled<expr_type<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.src[Ks], Ts)>,
                                                        Plan::value.exp[Ks]>::type...>,
               Indices>::type;
};

template<template<typename...> typename To, typename OneType, typename Plan, typename Pack, typename Indices>
struct expr_build<To, OneType, Plan, expr_respelled_shape, Pack, Indices> {
  using type =
    expr_build_respelled<To, OneType, Plan, Pack, MP_UNITS_TYPE_LIST_INDICES(Plan::value.respell_count), Indices>::type;
};

template<template<typename...> typename To, typename OneType, typename Plan, typename Pack, typename Indices>
struct expr_build<To, OneType, Plan, expr_identity_shape, Pack, Indices> {
  using type = OneType;
};

template<template<typename...> typename To, typename OneType, typename Plan, typename... Cs, typename Indices>
struct expr_build<To, OneType, Plan, expr_atom_shape, expr_pack<Cs...>, Indices> {
  using type = MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.num_pick[0], Cs);
};

template<template<typename...> typename To, typename OneType, typename Plan, typename... Ts, typename Indices>
struct expr_build<To, OneType, Plan, expr_as_is_shape, expr_pack<Ts...>, Indices> {
  using type = To<Ts...>;
};

template<template<typename...> typename To, typename OneType, typename Plan, typename... Cs, std::size_t... Is>
struct expr_build<To, OneType, Plan, expr_numerator_shape, expr_pack<Cs...>, type_list_indices<std::size_t, Is...>> {
  using type = To<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.num_pick[Is], Cs)...>;
};

template<template<typename...> typename To, typename OneType, typename Plan, typename... Cs, std::size_t... Js>
struct expr_build<To, OneType, Plan, expr_denominator_shape, expr_pack<Cs...>, type_list_indices<std::size_t, Js...>> {
  using type = To<OneType, per<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.den_pick[Js], Cs)...>>;
};

// A fraction indexes its denominator second
template<template<typename...> typename To, typename OneType, typename Plan, typename Pack, typename NumIndices,
         typename DenIndices>
struct expr_build_fraction;

template<template<typename...> typename To, typename OneType, typename Plan, typename... Cs, std::size_t... Is,
         std::size_t... Js>
struct expr_build_fraction<To, OneType, Plan, expr_pack<Cs...>, type_list_indices<std::size_t, Is...>,
                           type_list_indices<std::size_t, Js...>> {
  using type = To<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.num_pick[Is], Cs)...,
                  per<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.den_pick[Js], Cs)...>>;
};

template<template<typename...> typename To, typename OneType, typename Plan, typename Pack, typename Indices>
struct expr_build<To, OneType, Plan, expr_fraction_shape, Pack, Indices> {
  using type =
    expr_build_fraction<To, OneType, Plan, Pack, Indices, MP_UNITS_TYPE_LIST_INDICES(Plan::value.den_count)>::type;
};

// The result of `Plan`
template<template<typename...> typename To, typename OneType, typename Plan>
using expr_result = expr_build<To, OneType, Plan, MP_UNITS_EXPR_SHAPE_TAG(Plan::value.shape), typename Plan::pack,
                               MP_UNITS_TYPE_LIST_INDICES(Plan::value.index_count)>::type;

// The numerator and the denominator of `Plan` over the operand terms, as two lists `num` and `den`
template<typename Plan, typename Shape, typename Pack, typename NumIndices, typename DenIndices>
struct expr_build_lists {
  using num = type_list<>;
  using den = type_list<>;
};

template<typename Plan, typename Pack, typename Respelled, typename NumIndices, typename DenIndices>
struct expr_build_lists_respelled;

template<typename Plan, typename... Ts, std::size_t... Ks, typename NumIndices, typename DenIndices>
struct expr_build_lists_respelled<Plan, expr_pack<Ts...>, type_list_indices<std::size_t, Ks...>, NumIndices,
                                  DenIndices> :
    expr_build_lists<
      Plan, MP_UNITS_EXPR_SHAPE_TAG(Plan::value.shell),
      expr_pack<Ts..., typename expr_respelled<expr_type<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.src[Ks], Ts)>,
                                               Plan::value.exp[Ks]>::type...>,
      NumIndices, DenIndices> {};

template<typename Plan, typename Pack, typename NumIndices, typename DenIndices>
struct expr_build_lists<Plan, expr_respelled_shape, Pack, NumIndices, DenIndices> :
    expr_build_lists_respelled<Plan, Pack, MP_UNITS_TYPE_LIST_INDICES(Plan::value.respell_count), NumIndices,
                               DenIndices> {};

template<typename Plan, typename... Ts, typename NumIndices, typename DenIndices>
struct expr_build_lists<Plan, expr_as_is_shape, expr_pack<Ts...>, NumIndices, DenIndices> {
  using num = type_list<Ts...>;
  using den = type_list<>;
};

template<typename Plan, typename... Cs, typename NumIndices, typename DenIndices>
struct expr_build_lists<Plan, expr_atom_shape, expr_pack<Cs...>, NumIndices, DenIndices> {
  using num = type_list<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.num_pick[0], Cs)>;
  using den = type_list<>;
};

template<typename Plan, typename... Cs, std::size_t... Is, std::size_t... Js>
struct expr_build_lists<Plan, expr_numerator_shape, expr_pack<Cs...>, type_list_indices<std::size_t, Is...>,
                        type_list_indices<std::size_t, Js...>> {
  using num = type_list<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.num_pick[Is], Cs)...>;
  using den = type_list<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.den_pick[Js], Cs)...>;
};

template<typename Plan, typename... Cs, std::size_t... Is, std::size_t... Js>
struct expr_build_lists<Plan, expr_denominator_shape, expr_pack<Cs...>, type_list_indices<std::size_t, Is...>,
                        type_list_indices<std::size_t, Js...>> {
  using num = type_list<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.num_pick[Is], Cs)...>;
  using den = type_list<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.den_pick[Js], Cs)...>;
};

template<typename Plan, typename... Cs, std::size_t... Is, std::size_t... Js>
struct expr_build_lists<Plan, expr_fraction_shape, expr_pack<Cs...>, type_list_indices<std::size_t, Is...>,
                        type_list_indices<std::size_t, Js...>> {
  using num = type_list<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.num_pick[Is], Cs)...>;
  using den = type_list<MP_UNITS_TYPE_PACK_ELEMENT(Plan::value.den_pick[Js], Cs)...>;
};

template<typename Plan>
using expr_result_lists = expr_build_lists<Plan, MP_UNITS_EXPR_SHAPE_TAG(Plan::value.shape), typename Plan::pack,
                                           MP_UNITS_TYPE_LIST_INDICES(Plan::value.num_count),
                                           MP_UNITS_TYPE_LIST_INDICES(Plan::value.den_count)>;

// The shell of a result whose numerator and denominator terms are already sorted and spelled
template<template<typename...> typename To, typename OneType, typename Num, typename Den>
struct expr_shell;

template<template<typename...> typename To, typename OneType, template<typename...> typename NumList,
         template<typename...> typename DenList>
struct expr_shell<To, OneType, NumList<>, DenList<>> {
  using type = OneType;
};

template<template<typename...> typename To, typename OneType, template<typename...> typename NumList,
         template<typename...> typename DenList, typename N>
struct expr_shell<To, OneType, NumList<N>, DenList<>> {
  using type = N;
};

template<template<typename...> typename To, typename OneType, template<typename...> typename NumList,
         template<typename...> typename DenList, typename F, int... Ints>
struct expr_shell<To, OneType, NumList<power<F, Ints...>>, DenList<>> {
  using type = To<power<F, Ints...>>;
};

template<template<typename...> typename To, typename OneType, template<typename...> typename NumList,
         template<typename...> typename DenList, typename N1, typename N2, typename... Ns>
struct expr_shell<To, OneType, NumList<N1, N2, Ns...>, DenList<>> {
  using type = To<N1, N2, Ns...>;
};

template<template<typename...> typename To, typename OneType, template<typename...> typename NumList,
         template<typename...> typename DenList, typename D, typename... Ds>
struct expr_shell<To, OneType, NumList<>, DenList<D, Ds...>> {
  using type = To<OneType, per<D, Ds...>>;
};

template<template<typename...> typename To, typename OneType, template<typename...> typename NumList,
         template<typename...> typename DenList, typename N, typename... Ns, typename D, typename... Ds>
struct expr_shell<To, OneType, NumList<N, Ns...>, DenList<D, Ds...>> {
  using type = To<N, Ns..., per<D, Ds...>>;
};

/////////////// OPERANDS ///////////////

// The numerator and the denominator terms of an operand: the identity has none, an atom is its own numerator,
// and a `To` specialization lists its terms in `_num_` and `_den_`. A partial specialization matches the exact
// type, so a class derived from a `To` specialization (a named unit defined by a derived one inherits `_num_`)
// stays an atom. The lists of an atom and of the identity are `expr_pack`s, as a `type_list` is constrained.
template<typename T, template<typename...> typename To, typename OneType>
struct expr_parts {
  using num = expr_pack<T>;
  using den = expr_pack<>;
};

template<template<typename...> typename To, typename OneType>
struct expr_parts<OneType, To, OneType> {
  using num = expr_pack<>;
  using den = expr_pack<>;
};

template<typename... Ts, template<typename...> typename To, typename OneType>
struct expr_parts<To<Ts...>, To, OneType> {
  using num = To<Ts...>::_num_;
  using den = To<Ts...>::_den_;
};

template<typename T, template<typename...> typename To, typename OneType>
constexpr bool expr_is_atom = !std::is_same_v<T, OneType> && !is_specialization_of<T, To>;

// Every result of the operations below is returned as `expr_value<T>`, whose type is `T` and nothing more.
// `T{}` would keep the spelling that produced `T` - the plan, the pack index, the function whose parameter it
// was - in the type of every entity defined with the result. A module serializes that spelling, and every
// importer that looks up a unit loads it again.
template<typename T>
constexpr T expr_value{};

/////////////// FRACTIONS ///////////////

// `_num_` and `_den_` of `To<Ts...>`: `per<...>`, when present, is the last term, and the identity is the whole
// numerator of a pure denominator. One partial specialization per number of terms up to 4 with and without
// `per<...>`, so that parsing evaluates nothing and instantiates nothing but the class every derived entity
// inherits anyway; a longer list indexes its last term.
template<typename... Ds>
type_list<Ds...> expr_per_terms_of(per<Ds...>*);

type_list<> expr_per_terms_of(const void*);

/**
 * The numerator and the denominator terms of a derived dimension, quantity specification or unit
 *
 * @tparam OneType the identity of the domain
 * @tparam Ts the terms, as `To<Ts...>` spells them
 */
template<typename OneType, typename... Ts>
// Not CRTP, although the check takes it for one: `OneType` is the neutral element, such as `one`,
// and it derives from `expr_fractions<OneType>`.
// NOLINTNEXTLINE(bugprone-crtp-constructor-accessibility)
struct expr_fractions {
  using _den_ = decltype(detail::expr_per_terms_of(static_cast<type_pack_element<sizeof...(Ts) - 1, Ts...>*>(nullptr)));
  using _num_ = type_list_slice<type_list<Ts...>, 0, sizeof...(Ts) - (type_list_size<_den_> == 0 ? 0 : 1)>;
};

template<typename OneType>
struct expr_fractions<OneType> {
  using _num_ = type_list<>;
  using _den_ = type_list<>;
};

template<typename OneType, typename T1>
struct expr_fractions<OneType, T1> {
  using _num_ = type_list<T1>;
  using _den_ = type_list<>;
};

template<typename OneType, typename T1, typename T2>
struct expr_fractions<OneType, T1, T2> {
  using _num_ = type_list<T1, T2>;
  using _den_ = type_list<>;
};

template<typename OneType, typename T1, typename... Ds>
struct expr_fractions<OneType, T1, per<Ds...>> {
  using _num_ = type_list<T1>;
  using _den_ = type_list<Ds...>;
};

template<typename OneType, typename T1, typename T2, typename T3>
struct expr_fractions<OneType, T1, T2, T3> {
  using _num_ = type_list<T1, T2, T3>;
  using _den_ = type_list<>;
};

template<typename OneType, typename T1, typename T2, typename... Ds>
struct expr_fractions<OneType, T1, T2, per<Ds...>> {
  using _num_ = type_list<T1, T2>;
  using _den_ = type_list<Ds...>;
};

template<typename OneType, typename T1, typename T2, typename T3, typename T4>
struct expr_fractions<OneType, T1, T2, T3, T4> {
  using _num_ = type_list<T1, T2, T3, T4>;
  using _den_ = type_list<>;
};

template<typename OneType, typename T1, typename T2, typename T3, typename... Ds>
struct expr_fractions<OneType, T1, T2, T3, per<Ds...>> {
  using _num_ = type_list<T1, T2, T3>;
  using _den_ = type_list<Ds...>;
};

// a pure denominator
template<typename OneType, typename... Ds>
struct expr_fractions<OneType, OneType, per<Ds...>> {
  using _num_ = type_list<>;
  using _den_ = type_list<Ds...>;
};

/////////////// PRODUCT AND QUOTIENT ///////////////

// The plan of `Lhs * Rhs` or `Lhs / Rhs`, given by the numerator and denominator terms of both
// The operation as a type: a non-type argument would be one more constant evaluation for every plan
struct expr_times {
  static constexpr int sign = 1;
};

struct expr_over {
  static constexpr int sign = -1;
};

template<template<typename, typename> typename Pred, typename Op, typename LhsNum, typename LhsDen, typename RhsNum,
         typename RhsDen>
struct expr_product_plan;

template<template<typename, typename> typename Pred, typename Op, template<typename...> typename LhsNum,
         template<typename...> typename LhsDen, template<typename...> typename RhsNum,
         template<typename...> typename RhsDen, typename... LN, typename... LD, typename... RN, typename... RD>
struct expr_product_plan<Pred, Op, LhsNum<LN...>, LhsDen<LD...>, RhsNum<RN...>, RhsDen<RD...>> {
  using pack = expr_pack<LN..., LD..., RN..., RD...>;
  static constexpr auto value = detail::expr_make_plan(
    {&expr_term_desc_of<Pred, LN>..., &expr_term_desc_of<Pred, LD>..., &expr_term_desc_of<Pred, RN>...,
     &expr_term_desc_of<Pred, RD>...},
    {expr_plan_segment{sizeof...(LN), 1, 1}, expr_plan_segment{sizeof...(LD), -1, 1},
     expr_plan_segment{sizeof...(RN), Op::sign, 1}, expr_plan_segment{sizeof...(RD), -Op::sign, 1}});
};

/**
 * Multiplies two symbolic expressions
 *
 * @tparam To the template of a derived entity of the domain
 * @tparam OneType the identity of the domain
 * @tparam Pred the order of the atoms of the domain
 */
template<template<typename...> typename To, typename OneType,
         template<typename, typename> typename Pred = type_list_name_less, typename Lhs, typename Rhs>
[[nodiscard]] MP_UNITS_CONSTEVAL_HACK auto expr_multiply(Lhs, Rhs)
{
  if constexpr (std::is_same_v<Lhs, OneType>)
    return expr_value<Rhs>;
  else if constexpr (std::is_same_v<Rhs, OneType>)
    return expr_value<Lhs>;
  else if constexpr (expr_is_atom<Lhs, To, OneType> && expr_is_atom<Rhs, To, OneType>) {
    if constexpr (std::is_same_v<Lhs, Rhs>)
      return expr_value<To<power<Lhs, 2>>>;
    else if constexpr (detail::expr_key_compare(expr_order<Pred>::template key<Lhs>,
                                                expr_order<Pred>::template key<Rhs>) < 0)
      return expr_value<To<Lhs, Rhs>>;
    else
      return expr_value<To<Rhs, Lhs>>;
  } else
    return expr_value<expr_result<
      To, OneType,
      expr_product_plan<Pred, expr_times, typename expr_parts<Lhs, To, OneType>::num,
                        typename expr_parts<Lhs, To, OneType>::den, typename expr_parts<Rhs, To, OneType>::num,
                        typename expr_parts<Rhs, To, OneType>::den>>>;
}

/**
 * Inverts a symbolic expression
 *
 * @tparam To the template of a derived entity of the domain
 * @tparam OneType the identity of the domain
 */
template<template<typename...> typename To, typename OneType, typename T>
[[nodiscard]] consteval auto expr_invert(T)
{
  if constexpr (std::is_same_v<T, OneType>)
    return expr_value<OneType>;
  else if constexpr (is_specialization_of<T, To>)
    return expr_value<typename expr_shell<To, OneType, typename T::_den_, typename T::_num_>::type>;
  else
    return expr_value<To<OneType, per<T>>>;
}

/**
 * Divides two symbolic expressions
 *
 * @tparam To the template of a derived entity of the domain
 * @tparam OneType the identity of the domain
 * @tparam Pred the order of the atoms of the domain
 */
template<template<typename...> typename To, typename OneType,
         template<typename, typename> typename Pred = type_list_name_less, typename Lhs, typename Rhs>
[[nodiscard]] MP_UNITS_CONSTEVAL_HACK auto expr_divide(Lhs, Rhs rhs)
{
  if constexpr (std::is_same_v<Rhs, OneType>)
    return expr_value<Lhs>;
  else if constexpr (std::is_same_v<Lhs, Rhs>)
    return expr_value<OneType>;
  else if constexpr (std::is_same_v<Lhs, OneType>)
    return detail::expr_invert<To, OneType>(rhs);
  else if constexpr (expr_is_atom<Lhs, To, OneType> && expr_is_atom<Rhs, To, OneType>)
    return expr_value<To<Lhs, per<Rhs>>>;
  else
    return expr_value<expr_result<
      To, OneType,
      expr_product_plan<Pred, expr_over, typename expr_parts<Lhs, To, OneType>::num,
                        typename expr_parts<Lhs, To, OneType>::den, typename expr_parts<Rhs, To, OneType>::num,
                        typename expr_parts<Rhs, To, OneType>::den>>>;
}

/////////////// POWER ///////////////

// Every term of a list raised to `Num/Den` times its own exponent; the order stays
template<typename List, int Num, int Den>
struct expr_power_list;

template<template<typename...> typename List, typename... Ts, int Num, int Den>
struct expr_power_list<List<Ts...>, Num, Den> {
  using type = expr_pack<expr_powered<Ts, Num, Den>...>;
};

/**
 * Raises a symbolic expression to the power `Num/Den`
 *
 * @tparam Num the numerator of the exponent
 * @tparam Den the denominator of the exponent, which can't be zero
 * @tparam To the template of a derived entity of the domain
 * @tparam OneType the identity of the domain
 * @tparam Pred the order of the atoms of the domain; a power keeps the order of the terms
 */
template<std::intmax_t Num, std::intmax_t Den, template<typename...> typename To, typename OneType,
         template<typename, typename> typename Pred = type_list_name_less, typename T>
  requires(Den != 0)
[[nodiscard]] consteval auto expr_pow(T)
{
  constexpr ratio exp{Num, Den};
  if constexpr (exp.num == 0 || std::is_same_v<T, OneType>)
    return expr_value<OneType>;
  else if constexpr (exp.num == 1 && exp.den == 1)
    return expr_value<T>;
  else if constexpr (exp.num > 0)
    return expr_value<
      typename expr_shell<To, OneType,
                          typename expr_power_list<typename expr_parts<T, To, OneType>::num, static_cast<int>(exp.num),
                                                   static_cast<int>(exp.den)>::type,
                          typename expr_power_list<typename expr_parts<T, To, OneType>::den, static_cast<int>(exp.num),
                                                   static_cast<int>(exp.den)>::type>::type>;
  else
    return expr_value<
      typename expr_shell<To, OneType,
                          typename expr_power_list<typename expr_parts<T, To, OneType>::den, static_cast<int>(-exp.num),
                                                   static_cast<int>(exp.den)>::type,
                          typename expr_power_list<typename expr_parts<T, To, OneType>::num, static_cast<int>(-exp.num),
                                                   static_cast<int>(exp.den)>::type>::type>;
}

/////////////// PROJECTION ///////////////

template<template<typename> typename Proj, template<typename...> typename To, typename OneType, typename NumList,
         typename DenList>
constexpr bool expr_projects_to_atoms = false;

template<template<typename> typename Proj, template<typename...> typename To, typename OneType, typename... Ns,
         typename... Ds>
constexpr bool expr_projects_to_atoms<Proj, To, OneType, type_list<Ns...>, type_list<Ds...>> =
  (... && expr_is_atom<Proj<expr_type<Ns>>, To, OneType>) && (... && expr_is_atom<Proj<expr_type<Ds>>, To, OneType>);

// The plan over the terms `Fs...` of all projections, those of each projection in turn
template<template<typename, typename> typename Pred, std::size_t K, typename... Fs>
[[nodiscard]] constexpr auto expr_make_map_plan(const expr_plan_segment (&segments)[K], expr_pack<Fs...>*)
{
  if constexpr (sizeof...(Fs) == 0)
    return expr_plan<1>{};
  else
    return detail::expr_make_plan({&expr_term_desc_of<Pred, Fs>...}, segments);
}

// The plan of the projection of the terms `Ns...` over `Ds...`
template<template<typename> typename Proj, template<typename...> typename To, typename OneType,
         template<typename, typename> typename Pred, bool AllAtoms, typename NumList, typename DenList>
struct expr_map_plan;

// A term with its atom projected: `Proj<A>`, or `power<Proj<A>, ...>` with the exponent of the term
template<template<typename> typename Proj, typename T>
struct expr_projected_term {
  using type = Proj<T>;
};

template<template<typename> typename Proj, typename F, int... Ints>
struct expr_projected_term<Proj, power<F, Ints...>> {
  using type = power<Proj<F>, Ints...>;
};

// Every projection is an atom: the projected terms are the terms of the plan, so that a projection that merges
// no two atoms keeps every term as it is spelled
template<template<typename> typename Proj, template<typename...> typename To, typename OneType,
         template<typename, typename> typename Pred, typename... Ns, typename... Ds>
struct expr_map_plan<Proj, To, OneType, Pred, true, type_list<Ns...>, type_list<Ds...>> {
  using pack =
    expr_pack<typename expr_projected_term<Proj, Ns>::type..., typename expr_projected_term<Proj, Ds>::type...>;
  static constexpr auto value =
    detail::expr_make_plan({&expr_term_desc_of<Pred, typename expr_projected_term<Proj, Ns>::type>...,
                            &expr_term_desc_of<Pred, typename expr_projected_term<Proj, Ds>::type>...},
                           {expr_plan_segment{sizeof...(Ns), 1, 1}, expr_plan_segment{sizeof...(Ds), -1, 1}});
};

// Some projection is the identity or a `To` specialization: the terms of all projections, flattened
template<template<typename> typename Proj, template<typename...> typename To, typename OneType,
         template<typename, typename> typename Pred, typename... Ns, typename... Ds>
struct expr_map_plan<Proj, To, OneType, Pred, false, type_list<Ns...>, type_list<Ds...>> {
  using pack = type_list_join_impl<
    typename type_list_map_impl<typename expr_parts<Proj<expr_type<Ns>>, To, OneType>::num, expr_pack>::type...,
    typename type_list_map_impl<typename expr_parts<Proj<expr_type<Ds>>, To, OneType>::num, expr_pack>::type...,
    typename type_list_map_impl<typename expr_parts<Proj<expr_type<Ns>>, To, OneType>::den, expr_pack>::type...,
    typename type_list_map_impl<typename expr_parts<Proj<expr_type<Ds>>, To, OneType>::den, expr_pack>::type...>::type;
  // the numerator and the denominator terms of each projection, multiplied by the exponent of the term it projects
  static constexpr auto value = detail::expr_make_map_plan<Pred>(
    {expr_plan_segment{type_list_size<typename expr_parts<Proj<expr_type<Ns>>, To, OneType>::num>,
                       static_cast<int>(expr_term_exponent<Ns>.num), static_cast<int>(expr_term_exponent<Ns>.den)}...,
     expr_plan_segment{type_list_size<typename expr_parts<Proj<expr_type<Ds>>, To, OneType>::num>,
                       static_cast<int>(-expr_term_exponent<Ds>.num), static_cast<int>(expr_term_exponent<Ds>.den)}...,
     expr_plan_segment{type_list_size<typename expr_parts<Proj<expr_type<Ns>>, To, OneType>::den>,
                       static_cast<int>(-expr_term_exponent<Ns>.num), static_cast<int>(expr_term_exponent<Ns>.den)}...,
     expr_plan_segment{type_list_size<typename expr_parts<Proj<expr_type<Ds>>, To, OneType>::den>,
                       static_cast<int>(expr_term_exponent<Ds>.num), static_cast<int>(expr_term_exponent<Ds>.den)}...},
    static_cast<pack*>(nullptr));
};

/**
 * Projects every atom of a symbolic expression to another domain
 *
 * Each term `A^e` of `x` becomes `Proj<A>^e`: a projection to `OneType` contributes nothing, and a projection to
 * a `To` specialization contributes its own terms.
 *
 * @tparam Proj the projection of an atom
 * @tparam To the template of a derived entity of the target domain
 * @tparam OneType the identity of the target domain
 * @tparam Pred the order of the atoms of the target domain
 * @tparam T a type with `_num_` and `_den_` members
 */
template<template<typename> typename Proj, template<typename...> typename To, typename OneType,
         template<typename, typename> typename Pred = type_list_name_less, typename T>
[[nodiscard]] consteval auto expr_map(T)
{
  using num = T::_num_;
  using den = T::_den_;
  if constexpr (type_list_size<num> + type_list_size<den> == 0)
    return expr_value<OneType>;
  else
    return expr_value<expr_result<
      To, OneType,
      expr_map_plan<Proj, To, OneType, Pred, expr_projects_to_atoms<Proj, To, OneType, num, den>, num, den>>>;
}

/////////////// LISTS ///////////////

// The list algorithms of the quantity specification conversion engine, which works on lists of terms rather
// than on `To` specializations.

// `T` raised to `R`: `T` itself when `R` is one, else `power<T, ...>`; a class per factor and exponent, so that
// the spelling is chosen once
template<typename T, int Num, int Den>
struct power_or_T_impl {
  using type = expr_spell<T, Num, Den>;
  using list = type_list<type>;
};

template<typename T, int Den>
struct power_or_T_impl<T, 0, Den> {
  using list = type_list<>;
};

// `auto`, not `ratio`: GCC 12 (12.5 tested) crashes on a `ratio` parameter here ("internal compiler error: in
// tsubst_copy")
template<typename T, auto R>
using power_or_T = power_or_T_impl<T, static_cast<int>(R.num), static_cast<int>(R.den)>::type;

// `T` raised to `R` as a list, empty when `R` is zero
template<typename T, auto R>
using power_or_T_list = power_or_T_impl<T, static_cast<int>(R.num), static_cast<int>(R.den)>::list;

template<typename List, int Num, int Den>
struct expr_rational_power_list;

template<typename... Ts, int Num, int Den>
struct expr_rational_power_list<type_list<Ts...>, Num, Den> {
  using type = type_list<expr_powered<Ts, Num, Den>...>;
};

// most exponents the conversion engine passes are one
template<typename... Ts>
struct expr_rational_power_list<type_list<Ts...>, 1, 1> {
  using type = type_list<Ts...>;
};

// Every term of `List` raised to `R`
template<typename List, ratio R>
using rational_power_list = expr_rational_power_list<List, static_cast<int>(R.num), static_cast<int>(R.den)>::type;

// The product of two lists of terms with positive exponents, sorted by `Pred`; an empty side needs no plan
template<template<typename, typename> typename Pred, typename Lhs, typename Rhs>
struct expr_merge_impl;

template<template<typename, typename> typename Pred, typename... Ts>
struct expr_merge_impl<Pred, type_list<Ts...>, type_list<>> {
  using type = type_list<Ts...>;
};

template<template<typename, typename> typename Pred, typename T, typename... Ts>
struct expr_merge_impl<Pred, type_list<>, type_list<T, Ts...>> {
  using type = type_list<T, Ts...>;
};

template<template<typename, typename> typename Pred, typename L, typename... Ls, typename R, typename... Rs>
struct expr_merge_impl<Pred, type_list<L, Ls...>, type_list<R, Rs...>> {
  using type = expr_result_lists<
    expr_product_plan<Pred, expr_times, type_list<L, Ls...>, type_list<>, type_list<R, Rs...>, type_list<>>>::num;
};

// `Num` over `Den`, two lists of terms with positive exponents, with what the two have in common canceled: `num`
// and `den`; an empty side, or two equal sides, need no plan
template<template<typename, typename> typename Pred, typename Num, typename Den>
struct expr_simplify_impl :
    expr_result_lists<expr_product_plan<Pred, expr_over, Num, type_list<>, Den, type_list<>>> {};

template<template<typename, typename> typename Pred, typename... Ts>
struct expr_simplify_impl<Pred, type_list<Ts...>, type_list<>> {
  using num = type_list<Ts...>;
  using den = type_list<>;
};

template<template<typename, typename> typename Pred, typename T, typename... Ts>
struct expr_simplify_impl<Pred, type_list<>, type_list<T, Ts...>> {
  using num = type_list<>;
  using den = type_list<T, Ts...>;
};

template<template<typename, typename> typename Pred, typename T, typename... Ts>
struct expr_simplify_impl<Pred, type_list<T, Ts...>, type_list<T, Ts...>> {
  using num = type_list<>;
  using den = type_list<>;
};

// The normal form of the sorted, simplified numerator and denominator lists
template<typename NumList, typename DenList, typename OneType, template<typename...> typename To>
[[nodiscard]] consteval auto expr_make_spec_impl()
{
  return expr_value<typename expr_shell<To, OneType, NumList, DenList>::type>;
}

}  // namespace detail

}  // namespace mp_units
