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
#include <mp-units/bits/constexpr_math.h>
#include <mp-units/bits/diagnostic_annotations.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/ratio.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/prime.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/symbolic_expression.h>
#include <mp-units/framework/unit_magnitude_concepts.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#endif
#endif

// A magnitude is the type `unit_magnitude<Elems...>`, whose pack is the sorted sequence of the basis
// powers of a nonzero real number: the sign `negative_tag{}` first when the number is negative,
// then one element per base in ascending order of the base's value. A base is a prime, stored as a
// `std::intmax_t`, or a declared constant (a type derived from `mag_constant`). An element with the
// exponent one is the bare base, any other exponent is `power_v<base, num, den>`. Every magnitude
// has exactly one such spelling when the library produces it, so equality of magnitudes is
// identity of types.
//
// Every operation is computed in the value domain: the elements of the operands are read once per
// magnitude type into an array of terms (`mag_desc`), one `consteval` routine computes the result
// as a list of (base, exponent) entries, and the result type is materialized once by indexing the
// bases of the operands. No operation recurses through a pack.

namespace mp_units::detail {

/**
 * The sign element of a negative magnitude
 *
 * It is always the first element of the pack, so the sign of a magnitude is read in O(1).
 */
struct negative_tag final {};

// One variable template, so that the constraint of `power_v` is a single atom evaluated once per exponent.
template<int Num, int... Den>
constexpr bool valid_power_exponent = detail::valid_ratio<Num, Den...> && !detail::ratio_one<Num, Den...>;

/**
 * A base raised to a rational exponent other than one
 *
 * @tparam V the base: a prime as a `std::intmax_t`, or a declared constant
 * @tparam Num the numerator of the exponent
 * @tparam Den the denominator of the exponent, omitted when it is one
 */
template<auto V, int Num, int... Den>
  requires valid_power_exponent<Num, Den...>
struct power_v final {
  static constexpr auto base = V;
  static constexpr ratio exponent{Num, Den...};
};

template<typename T>
constexpr bool is_specialization_of_power_v = false;

template<auto V, int Num, int... Den>
constexpr bool is_specialization_of_power_v<power_v<V, Num, Den...>> = true;

template<typename T>
constexpr bool is_negative_tag = false;

template<>
inline constexpr bool is_negative_tag<negative_tag> = true;

template<>
inline constexpr bool is_negative_tag<const negative_tag> = true;

// A type a magnitude can be created from with `mag<V>`. `ratio` is deprecated there. One variable template, so that the
// concept has a single atomic constraint.
template<typename T>
constexpr bool is_mag_arg = std::integral<T> || is_mag_constant<T> || std::is_same_v<T, ratio>;

template<typename T>
concept MagArg = is_mag_arg<T>;

template<typename T>
[[nodiscard]] MP_UNITS_CONSTEVAL_HACK bool mag_arg_is_nonzero(T value)
{
  if constexpr (std::integral<T>)
    return value != 0;
  else if constexpr (std::is_same_v<T, ratio>)
    return value.num != 0;
  else
    return true;
}

template<typename T>
[[nodiscard]] MP_UNITS_CONSTEVAL_HACK bool mag_arg_is_positive(T value)
{
  if constexpr (std::integral<T>)
    return value > 0;
  else if constexpr (std::is_same_v<T, ratio>)
    return value.num > 0;
  else
    return true;
}

template<typename T>
[[nodiscard]] MP_UNITS_CONSTEVAL_HACK bool mag_arg_is_representable(T value)
{
  if constexpr (std::integral<T>)
    return !std::cmp_less(value, -std::numeric_limits<std::intmax_t>::max()) &&
           !std::cmp_greater(value, std::numeric_limits<std::intmax_t>::max());
  else
    return true;
}

template<auto V>
constexpr bool is_nonzero_mag_arg = detail::mag_arg_is_nonzero(V);

[[nodiscard]] MP_UNITS_CONSTEVAL_HACK bool valid_mag_ratio(std::intmax_t num, std::intmax_t den)
{
  return num != 0 && den != 0 && detail::mag_arg_is_representable(num) && detail::mag_arg_is_representable(den);
}

template<auto V>
constexpr bool is_positive_mag_arg = detail::mag_arg_is_positive(V);

/**
 * The base of an element: the base of a `power_v`, otherwise the element itself
 */
template<typename T>
[[nodiscard]] consteval auto get_base(T element)
{
  if constexpr (is_specialization_of_power_v<T>)
    return T::base;
  else
    return element;
}

/**
 * The numeric value of the base of an element, `-1` for the sign
 */
template<typename T>
[[nodiscard]] consteval auto get_base_value(T element)
{
  if constexpr (is_negative_tag<T>)
    return std::intmax_t{-1};
  else if constexpr (is_specialization_of_power_v<T>)
    return detail::get_base_value(T::base);
  else if constexpr (is_mag_constant<T>)
    return T::_value_;
  else
    return element;
}

// The base an element contributes to a materialized result: an integer base as a `std::intmax_t`,
// so that a non-canonical spelling (`unit_magnitude<2>`) still produces the canonical one.
template<typename T>
[[nodiscard]] consteval auto base_of(T element)
{
  if constexpr (is_specialization_of_power_v<T>)
    return detail::base_of(T::base);
  else if constexpr (std::integral<T>)
    return static_cast<std::intmax_t>(element);
  else
    return element;
}

// The element of base `Base` raised to `Num/Den` (in lowest terms, `Den > 0`, `Num != 0`).
template<auto Base, int Num, int Den>
constexpr auto make_element = power_v<Base, Num, Den>{};

template<auto Base, int Num>
constexpr auto make_element<Base, Num, 1> = power_v<Base, Num>{};

template<auto Base>
constexpr auto make_element<Base, 1, 1> = Base;


/////////////// THE VALUE DOMAIN ///////////////

enum class term_kind : std::int8_t { sign, integer, constant };

// One element of a magnitude as values. `value` orders the bases and evaluates them; `id` tells
// two constant types apart, and the symbol orders two constants of one value.
struct mag_term {
  term_kind kind = term_kind::integer;
  std::intmax_t prime = 0;
  long double value = 0;
  const void* id = nullptr;
  // the symbol as null-terminated texts: with libc++ in C++23 and C++26, a `std::string_view` member
  // cost about 2,000 constraint checks in a measured translation unit (its range constructor)
  const char8_t* utf8 = u8"";
  const char* basic = "";
  // the qualified name of a constant that has one (`_identity_`), which orders two constants of one
  // value and one symbol, such as `G` of two CODATA adjustments
  const char* identity = nullptr;
  std::intmax_t num = 1;
  std::intmax_t den = 1;
};

// The identity of a constant type, compared by address.
template<typename T>
inline constexpr char type_token = 0;

template<typename T>
[[nodiscard]] consteval mag_term describe_term(T element)
{
  if constexpr (is_specialization_of_power_v<T>) {
    mag_term term = detail::describe_term(T::base);
    term.num = T::exponent.num;
    term.den = T::exponent.den;
    return term;
  } else if constexpr (std::integral<T>)
    return {.kind = term_kind::integer,
            .prime = static_cast<std::intmax_t>(element),
            .value = static_cast<long double>(element)};
  else if constexpr (is_negative_tag<T>)
    return {.kind = term_kind::sign, .prime = -1};
  else if constexpr (requires { T::_identity_; })
    return {.kind = term_kind::constant,
            .value = T::_value_,
            .id = &type_token<T>,
            .utf8 = T::_symbol_.utf8().c_str(),
            .basic = T::_symbol_.basic().c_str(),
            .identity = T::_identity_};
  else
    return {.kind = term_kind::constant,
            .value = T::_value_,
            .id = &type_token<T>,
            .utf8 = T::_symbol_.utf8().c_str(),
            .basic = T::_symbol_.basic().c_str()};
}

// The terms of the elements, memoized per element.
template<auto Element>
constexpr mag_term term_of = detail::describe_term(Element);

// A magnitude as values, with the classification every query reads.
template<std::size_t N>
struct mag_desc {
  mag_term terms[N + 1];
  std::size_t size = N;
  bool negative = false;
  bool integral =
    true;  // every exponent of an integer base a positive integer, no constant, the magnitude of either sign
  bool rational = true;           // every exponent of an integer base an integer, no constant
  bool positive_integral = true;  // every exponent a positive integer, no sign
  bool has_constants = false;
  bool has_measured_constants = false;  // a constant with an `_identity_`, which carries an uncertainty
  int exponent_signs = 0;               // bits: 1 a positive exponent, 2 a negative exponent, 4 a negative magnitude
};

template<auto... Elems>
[[nodiscard]] consteval mag_desc<sizeof...(Elems)> make_mag_desc(unit_magnitude<Elems...>)
{
  mag_desc<sizeof...(Elems)> desc{{term_of<Elems>...}};
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind == term_kind::sign) {
      desc.negative = true;
      desc.positive_integral = false;
      desc.exponent_signs |= 4;
      continue;
    }
    desc.exponent_signs |= term.num > 0 ? 1 : 2;
    if (term.kind == term_kind::constant) {
      desc.has_constants = true;
      if (term.identity != nullptr) desc.has_measured_constants = true;
      desc.integral = false;
      desc.rational = false;
    } else if (term.den != 1) {
      desc.integral = false;
      desc.rational = false;
    } else if (term.num < 0)
      desc.integral = false;
    if (term.den != 1 || term.num < 0) desc.positive_integral = false;
  }
  return desc;
}

// The terms of a magnitude, read once per magnitude type.
template<typename M>
constexpr auto desc_of = detail::make_mag_desc(M{});

// `true` if the magnitude is negative: the sign is the first element when present.
template<typename M>
constexpr bool mag_is_negative = false;

template<auto... Rest>
constexpr bool mag_is_negative<unit_magnitude<negative_tag{}, Rest...>> = true;

// GCC 12 gives a class-type template parameter object a `const` type in `decltype`
template<typename M>
constexpr bool mag_is_negative<const M> = mag_is_negative<M>;


/////////////// RESULT PLANS ///////////////

[[nodiscard]] constexpr bool fits_int(ratio power)
{
  return !std::cmp_less(power.num, std::numeric_limits<int>::min()) &&
         !std::cmp_greater(power.num, std::numeric_limits<int>::max()) &&
         !std::cmp_greater(power.den, std::numeric_limits<int>::max());
}

// The exponent of one element of a result.
struct element_exponent {
  int num = 1;
  int den = 1;
};

// A result: element `I` is the base of the operand element `src[I]` (counting the elements of
// `lhs`, then those of `rhs`) to `exponents[I]`.
template<std::size_t N>
struct mag_plan {
  std::size_t src[N + 1] = {};
  element_exponent exponents[N + 1] = {};
  std::size_t size = 0;
  bool valid = true;
  bool overflow = false;  // an exponent of the result does not fit `int`

  // Both checks in one call, so that the constraint of `*` and `/` evaluates one atom when the
  // operation is valid.
  [[nodiscard]] constexpr bool ok() const { return valid && !overflow; }

  constexpr void push(std::size_t source, ratio power)
  {
    if (!detail::fits_int(power)) {
      overflow = true;
      return;
    }
    src[size] = source;
    exponents[size] = {static_cast<int>(power.num), static_cast<int>(power.den)};
    ++size;
  }
};

// The lexicographic order of two null-terminated texts, by code unit.
template<typename CharT>
[[nodiscard]] consteval int text_order(const CharT* lhs, const CharT* rhs)
{
  for (; *lhs != CharT{} && *lhs == *rhs; ++lhs, ++rhs) {
  }
  return *lhs == *rhs ? 0 : (static_cast<unsigned char>(*lhs) < static_cast<unsigned char>(*rhs) ? -1 : 1);
}

// The order of two bases: < 0, 0 for the same base, > 0. Integer bases compare by value, a
// constant by its `long double` value and, on an equal value, after an integer base, then by its
// symbol, and then by its qualified name when both constants have one. Two other different
// constants of equal value and symbol cannot share a magnitude.
[[nodiscard]] consteval int base_order(const mag_term& lhs, const mag_term& rhs, bool& conflict)
{
  if (lhs.kind == term_kind::sign || rhs.kind == term_kind::sign)
    return (lhs.kind == term_kind::sign ? 0 : 1) - (rhs.kind == term_kind::sign ? 0 : 1);
  if (lhs.kind == term_kind::integer && rhs.kind == term_kind::integer)
    return lhs.prime < rhs.prime ? -1 : (rhs.prime < lhs.prime ? 1 : 0);
  if (lhs.value < rhs.value) return -1;
  if (rhs.value < lhs.value) return 1;
  if (lhs.kind != rhs.kind) return lhs.kind == term_kind::integer ? -1 : 1;
  if (const int cmp = detail::text_order(lhs.utf8, rhs.utf8); cmp != 0) return cmp;
  if (const int cmp = detail::text_order(lhs.basic, rhs.basic); cmp != 0) return cmp;
  if (lhs.id != rhs.id && lhs.identity != nullptr && rhs.identity != nullptr)
    if (const int cmp = detail::text_order(lhs.identity, rhs.identity); cmp != 0) return cmp;
  if (lhs.id != rhs.id) conflict = true;
  return 0;
}

[[nodiscard]] consteval ratio term_exponent(const mag_term& term) { return ratio{term.num, term.den}; }

enum class merge_mode : std::int8_t { product, quotient, common };

// The result of `lhs * rhs`, `lhs / rhs` or `common_magnitude(lhs, rhs)` over the bases of `lhs`
// followed by the bases of `rhs`.
template<merge_mode Mode, std::size_t N1, std::size_t N2>
[[nodiscard]] consteval mag_plan<N1 + N2> merge_terms(const mag_desc<N1>& lhs, const mag_desc<N2>& rhs)
{
  mag_plan<N1 + N2> plan{};
  std::size_t lhs_pos = 0;
  std::size_t rhs_pos = 0;
  if constexpr (Mode != merge_mode::common) {
    // two signs cancel
    const bool lhs_negative = lhs.negative;
    const bool rhs_negative = rhs.negative;
    if (lhs_negative != rhs_negative) plan.push(lhs_negative ? 0 : N1, ratio{1});
  }
  if (lhs.negative) ++lhs_pos;
  if (rhs.negative) ++rhs_pos;
  const ratio zero_power{0};
  while (lhs_pos < lhs.size || rhs_pos < rhs.size) {
    int order = 0;
    if (lhs_pos == lhs.size)
      order = 1;
    else if (rhs_pos == rhs.size)
      order = -1;
    else {
      bool conflict = false;
      order = detail::base_order(lhs.terms[lhs_pos], rhs.terms[rhs_pos], conflict);
      if (conflict) plan.valid = false;
    }
    if (order < 0) {
      const ratio power = detail::term_exponent(lhs.terms[lhs_pos]);
      if constexpr (Mode == merge_mode::common) {
        // a measured constant only one side has is left out, so that converting the other side
        // into the common magnitude adds no uncertainty to it
        if (power < zero_power && lhs.terms[lhs_pos].identity == nullptr) plan.push(lhs_pos, power);
      } else
        plan.push(lhs_pos, power);
      ++lhs_pos;
    } else if (order > 0) {
      const ratio power = detail::term_exponent(rhs.terms[rhs_pos]);
      if constexpr (Mode == merge_mode::common) {
        if (power < zero_power && rhs.terms[rhs_pos].identity == nullptr) plan.push(N1 + rhs_pos, power);
      } else if constexpr (Mode == merge_mode::quotient)
        plan.push(N1 + rhs_pos, -power);
      else
        plan.push(N1 + rhs_pos, power);
      ++rhs_pos;
    } else {
      const ratio lhs_power = detail::term_exponent(lhs.terms[lhs_pos]);
      const ratio rhs_power = detail::term_exponent(rhs.terms[rhs_pos]);
      ratio power = zero_power;
      if constexpr (Mode == merge_mode::common) {
        // a measured constant stays only with the same exponent on both sides, for the same reason
        if (lhs.terms[lhs_pos].identity == nullptr)
          power = rhs_power < lhs_power ? rhs_power : lhs_power;
        else if (lhs_power == rhs_power)
          power = lhs_power;
      } else if constexpr (Mode == merge_mode::quotient)
        power = lhs_power - rhs_power;
      else
        power = lhs_power + rhs_power;
      if (power.num != 0) plan.push(lhs_pos, power);
      ++lhs_pos;
      ++rhs_pos;
    }
  }
  return plan;
}

enum class filter_mode : std::int8_t { numerator, denominator, rational_part, positive_constants, negative_constants };

// A part of one magnitude over its own bases.
template<filter_mode Mode, std::size_t N>
[[nodiscard]] consteval mag_plan<N> filter_terms(const mag_desc<N>& desc)
{
  mag_plan<N> plan{};
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind == term_kind::sign) {
      if (Mode == filter_mode::numerator || Mode == filter_mode::rational_part) plan.push(pos, ratio{1});
      continue;
    }
    if constexpr (Mode == filter_mode::numerator || Mode == filter_mode::denominator) {
      if (term.kind != term_kind::integer) continue;
      // the integer part of the exponent, of its negation for the denominator
      const std::intmax_t whole = (Mode == filter_mode::numerator ? term.num : -term.num) / term.den;
      if (whole > 0) plan.push(pos, ratio{whole});
    } else if constexpr (Mode == filter_mode::rational_part) {
      if (term.kind == term_kind::integer) plan.push(pos, detail::term_exponent(term));
    } else if constexpr (Mode == filter_mode::positive_constants) {
      if (term.kind == term_kind::constant && term.num > 0) plan.push(pos, detail::term_exponent(term));
    } else {
      if (term.kind == term_kind::constant && term.num < 0) plan.push(pos, detail::term_exponent(term));
    }
  }
  return plan;
}

template<merge_mode Mode, typename Lhs, typename Rhs>
struct merge_plan {
  static constexpr auto value = detail::merge_terms<Mode>(desc_of<Lhs>, desc_of<Rhs>);
};

template<filter_mode Mode, typename M>
struct filter_plan {
  static constexpr auto value = detail::filter_terms<Mode>(desc_of<M>);
};

// The prime factorization of `|num| / |den|` in lowest terms, with the sign of `num / den`: the
// prime of an entry is `-1` for the sign.
struct int_plan_entry {
  std::intmax_t prime = 0;
  int num = 0;
};

struct int_plan {
  // at most 15 distinct primes fit in 64 bits, for each of the two terms, and the sign
  int_plan_entry entries[32];
  std::size_t size = 0;
};

struct prime_powers {
  int_plan_entry entries[16];
  std::size_t size = 0;
};

[[nodiscard]] consteval prime_powers factorize(std::uintmax_t value)
{
  prime_powers result{};
  while (value > 1u) {
    const std::uintmax_t prime = detail::find_first_factor(value);
    int count = 0;
    while (value % prime == 0u) {
      value /= prime;
      ++count;
    }
    result.entries[result.size++] = {static_cast<std::intmax_t>(prime), count};
  }
  return result;
}

[[nodiscard]] consteval int_plan factorize_ratio(std::intmax_t num, std::intmax_t den)
{
  const bool negative = (num < 0) != (den < 0);
  std::uintmax_t abs_num = static_cast<std::uintmax_t>(num < 0 ? -num : num);
  std::uintmax_t abs_den = static_cast<std::uintmax_t>(den < 0 ? -den : den);
  const std::uintmax_t gcd = std::gcd(abs_num, abs_den);
  abs_num /= gcd;
  abs_den /= gcd;
  const prime_powers num_powers = detail::factorize(abs_num);
  const prime_powers den_powers = detail::factorize(abs_den);
  int_plan plan{};
  if (negative) plan.entries[plan.size++] = {-1, 1};
  std::size_t num_pos = 0;
  std::size_t den_pos = 0;
  // the two factorizations are disjoint and each ascending
  while (num_pos < num_powers.size || den_pos < den_powers.size) {
    if (den_pos == den_powers.size ||
        (num_pos < num_powers.size && num_powers.entries[num_pos].prime < den_powers.entries[den_pos].prime))
      plan.entries[plan.size++] = num_powers.entries[num_pos++];
    else {
      plan.entries[plan.size++] = {den_powers.entries[den_pos].prime, -den_powers.entries[den_pos].num};
      ++den_pos;
    }
  }
  return plan;
}

template<std::intmax_t Num, std::intmax_t Den>
struct ratio_factors {
  static constexpr int_plan value = detail::factorize_ratio(Num, Den);
};


/////////////// MATERIALIZATION ///////////////

// The indices `0` to `N - 1`. A plain list, built by the compiler builtin where there is one: the
// `std::integer_sequence` of libc++ 22 and later derives from a base that evaluates every index again.
template<typename T, T... Is>
struct index_pack {};

#if MP_UNITS_HAS_BUILTIN(__make_integer_seq)
template<std::size_t N>
using index_sequence_of = __make_integer_seq<index_pack, std::size_t, N>;
#elif MP_UNITS_HAS_BUILTIN(__integer_pack)
template<std::size_t N>
using index_sequence_of = index_pack<std::size_t, __integer_pack(N)...>;
#else
template<std::size_t... Is>
index_pack<std::size_t, Is...> to_index_pack(std::index_sequence<Is...>);

template<std::size_t N>
using index_sequence_of = decltype(detail::to_index_pack(std::make_index_sequence<N>{}));
#endif

template<int_plan_entry Entry>
constexpr auto int_element = make_element<Entry.prime, Entry.num, 1>;

template<>
inline constexpr auto int_element<int_plan_entry{-1, 1}> = negative_tag{};

template<typename Plan, std::size_t... Is>
[[nodiscard]] consteval auto materialize_ints(index_pack<std::size_t, Is...>)
{
  return unit_magnitude<int_element<Plan::value.entries[Is]>...>{};
}

template<std::intmax_t Num, std::intmax_t Den>
[[nodiscard]] consteval auto make_ratio_magnitude()
{
  using plan = ratio_factors<Num, Den>;
  return detail::materialize_ints<plan>(index_sequence_of<plan::value.size>{});
}

// The elements of a magnitude as types, boxed once per magnitude type, so that a result can index
// them as a type pack.
template<auto V>
struct value_box {
  static constexpr auto value = V;
};

template<typename... Boxes>
struct box_list {};

template<typename M>
struct boxed_elements;

template<auto... Elements>
struct boxed_elements<unit_magnitude<Elements...>> {
  using type = box_list<value_box<Elements>...>;
};

// An element of a result: the base of the boxed element to the exponent `Exp`, memoized per pair.
template<typename Box, element_exponent Exp>
constexpr auto with_exponent = make_element<detail::base_of(Box::value), Exp.num, Exp.den>;

#if MP_UNITS_HAS_BUILTIN(__type_pack_element)

template<typename Plan, typename... Lhs, typename... Rhs, std::size_t... Is>
[[nodiscard]] consteval auto materialize_from(box_list<Lhs...>, box_list<Rhs...>, index_pack<std::size_t, Is...>)
{
  return unit_magnitude<
    with_exponent<__type_pack_element<Plan::value.src[Is], Lhs..., Rhs...>, Plan::value.exponents[Is]>...>{};
}

#elif MP_UNITS_HAS_PACK_INDEXING

template<typename Plan, typename... Boxes, std::size_t... Is>
[[nodiscard]] consteval auto materialize_indexed(index_pack<std::size_t, Is...>)
{
  return unit_magnitude<with_exponent<Boxes...[Plan::value.src[Is]], Plan::value.exponents[Is]>...>{};
}

template<typename Plan, typename... Lhs, typename... Rhs, std::size_t... Is>
[[nodiscard]] consteval auto materialize_from(box_list<Lhs...>, box_list<Rhs...>, index_pack<std::size_t, Is...> seq)
{
  return detail::materialize_indexed<Plan, Lhs..., Rhs...>(seq);
}

#else

// The "indexed" multiple-inheritance trick of `type_list`: overload resolution picks the leaf,
// with no recursion.
template<std::size_t I, typename T>
struct box_leaf {};

template<typename Seq, typename... Ts>
struct indexed_boxes;

template<std::size_t... Ks, typename... Ts>
struct indexed_boxes<index_pack<std::size_t, Ks...>, Ts...> : box_leaf<Ks, Ts>... {};

template<std::size_t I, typename T>
T box_at(const box_leaf<I, T>&);

template<typename Plan, typename... Lhs, typename... Rhs, std::size_t... Is>
[[nodiscard]] consteval auto materialize_from(box_list<Lhs...>, box_list<Rhs...>, index_pack<std::size_t, Is...>)
{
  using boxes = indexed_boxes<index_sequence_of<sizeof...(Lhs) + sizeof...(Rhs)>, Lhs..., Rhs...>;
  return unit_magnitude<
    with_exponent<decltype(detail::box_at<Plan::value.src[Is]>(boxes{})), Plan::value.exponents[Is]>...>{};
}

#endif

// The result of `Plan` over the elements of `lhs` followed by those of `rhs`.
template<typename Plan, typename Lhs, typename Rhs>
[[nodiscard]] consteval auto materialize(Lhs, Rhs)
{
  return detail::materialize_from<Plan>(typename boxed_elements<Lhs>::type{}, typename boxed_elements<Rhs>::type{},
                                        index_sequence_of<Plan::value.size>{});
}

// An element raised to `Exp`, memoized per element and exponent. The sign stays.
template<typename Box, element_exponent Exp>
[[nodiscard]] consteval auto pow_element()
{
  if constexpr (is_negative_tag<decltype(Box::value)>)
    return Box::value;
  else {
    constexpr ratio power = detail::get_exponent(Box::value) * ratio{Exp.num, Exp.den};
    return make_element<detail::base_of(Box::value), static_cast<int>(power.num), static_cast<int>(power.den)>;
  }
}

template<typename Box, element_exponent Exp>
constexpr auto powered_element = detail::pow_element<Box, Exp>();

template<element_exponent Exp, typename... Boxes>
[[nodiscard]] consteval auto pow_elements(box_list<Boxes...>)
{
  return unit_magnitude<powered_element<Boxes, Exp>...>{};
}

// `mag<1>`, named through a dependent call in the interface below, where `unit_magnitude` is
// still incomplete
template<auto... Elems>
[[nodiscard]] consteval auto magnitude_one(unit_magnitude<Elems...>);

template<auto First, auto... Rest>
[[nodiscard]] consteval auto drop_first(unit_magnitude<First, Rest...>)
{
  return unit_magnitude<Rest...>{};
}

// `true` for a nonzero `den`, unless `num/den` in lowest terms is an even root of a negative magnitude
[[nodiscard]] MP_UNITS_CONSTEVAL_HACK bool valid_pow_exponent(std::intmax_t num, std::intmax_t den, bool negative)
{
  if (den == 0) return false;
  if (!negative || num == 0) return true;
  return (detail::abs(den) / std::gcd(num, den)) % 2 == 1;
}

// `true` if `num/den` and every exponent of the magnitude raised to it fit `int`.
template<std::size_t N>
[[nodiscard]] consteval bool pow_exponents_fit(const mag_desc<N>& desc, std::intmax_t num, std::intmax_t den)
{
  const ratio power{num, den};
  if (!detail::fits_int(power)) return false;
  for (std::size_t pos = 0; pos < desc.size; ++pos)
    if (desc.terms[pos].kind != term_kind::sign && !detail::fits_int(detail::term_exponent(desc.terms[pos]) * power))
      return false;
  return true;
}

enum class pow_check : unsigned char { ok, even_root_of_negative, exponent_beyond_int };

template<std::size_t N>
[[nodiscard]] consteval pow_check check_pow(const mag_desc<N>& desc, std::intmax_t num, std::intmax_t den,
                                            bool negative)
{
  if (!detail::valid_pow_exponent(num, den, negative)) return pow_check::even_root_of_negative;
  if (!detail::pow_exponents_fit(desc, num, den)) return pow_check::exponent_beyond_int;
  return pow_check::ok;
}

// Both checks of `pow` in one variable template, so that its constraint evaluates one atom when
// the call is valid, and reads a constant instead of calling a `consteval` function, which
// Clang 17 and 18 reject in the requires-clause of a function template.
template<std::intmax_t Num, std::intmax_t Den, typename M>
constexpr pow_check pow_check_of = detail::check_pow(desc_of<M>, Num, Den, mag_is_negative<M>);


/////////////// VALUES ///////////////

// The value of a base raised to `num/den` in `long double`: the power by checked repeated
// squaring, then the root by a binary search, a negative exponent as the inverse.
[[nodiscard]] consteval std::optional<long double> base_power_value(long double base, std::intmax_t num,
                                                                    std::intmax_t den)
{
  if (num < 0) {
    const std::optional<long double> inverse = detail::base_power_value(base, -num, den);
    if (!inverse) return std::nullopt;
    return 1.0L / *inverse;
  }
  const std::optional<long double> power = detail::checked_int_pow(base, static_cast<std::uintmax_t>(num));
  if (!power || den == 1) return power;
  return detail::root(*power, static_cast<std::uintmax_t>(den));
}

// The value of a magnitude in `long double`, element by element, as the right fold over the pack
// `e₁ * (e₂ * (... * (eₙ * 1)))`. The association decides the last bit of some values (`180/π`
// among them), so changing it changes results.
template<std::size_t N>
[[nodiscard]] consteval std::optional<long double> magnitude_value(const mag_desc<N>& desc)
{
  long double result = 1.0L;
  for (std::size_t pos = desc.size; pos > 0; --pos) {
    const mag_term& term = desc.terms[pos - 1];
    if (term.kind == term_kind::sign) {
      result = -1.0L * result;
      continue;
    }
    const std::optional<long double> value = detail::base_power_value(term.value, term.num, term.den);
    if (!value) return std::nullopt;
    // an overflow is no value, checked before the product, which some compilers reject as a constant
    const long double abs_result = result < 0 ? -result : result;
    if (*value > 1.0L && abs_result > std::numeric_limits<long double>::max() / *value) return std::nullopt;
    result = *value * result;
  }
  return result;
}

// The value of an integral magnitude in the integral type `T`, if it is representable.
template<typename T, std::size_t N>
[[nodiscard]] consteval std::optional<T> magnitude_int_value(const mag_desc<N>& desc)
{
  if (!desc.integral) return std::nullopt;
  if constexpr (!std::numeric_limits<T>::is_signed) {
    if (desc.negative) return std::nullopt;
  }
  // a negative value is accumulated as a negative number, so that `T`'s minimum is reachable
  T result = desc.negative ? static_cast<T>(-1) : static_cast<T>(1);
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind == term_kind::sign) continue;
    if constexpr (std::numeric_limits<T>::digits < std::numeric_limits<std::intmax_t>::digits) {
      if (term.prime > static_cast<std::intmax_t>(std::numeric_limits<T>::max())) return std::nullopt;
    }
    // through `std::uintmax_t`: an unsigned `double_width_int` (MSVC) converts from no signed integer
    // and would take its `long double` constructor, which can round a prime
    const auto prime = static_cast<T>(static_cast<std::uintmax_t>(term.prime));
    for (std::intmax_t step = 0; step < term.num; ++step) {
      if (desc.negative) {
        if (result < std::numeric_limits<T>::min() / prime) return std::nullopt;
      } else if (result > std::numeric_limits<T>::max() / prime)
        return std::nullopt;
      result = result * prime;
    }
  }
  return result;
}

// `floor(d / 2)` for a positive integral magnitude `d` in the integral type `T`, if it is representable,
// also where `d` itself is not. It is built a prime at a time: with `a = 2 * h + r`, `floor(a * p / 2)` is
// `h * p + r * floor(p / 2)`, and `a * p` is odd only when both `a` and `p` are.
template<typename T, std::size_t N>
[[nodiscard]] consteval std::optional<T> magnitude_half_value(const mag_desc<N>& desc)
{
  constexpr T max = std::numeric_limits<T>::max();
  T half = static_cast<T>(0);
  bool odd = true;
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind == term_kind::sign) continue;
    const auto prime = static_cast<T>(static_cast<std::uintmax_t>(term.prime));
    for (std::intmax_t step = 0; step < term.num; ++step) {
      const T carry = odd ? static_cast<T>(prime / static_cast<T>(2)) : static_cast<T>(0);
      if (half > (max - carry) / prime) return std::nullopt;
      half = half * prime + carry;
      odd = odd && term.prime % 2 != 0;
    }
  }
  return half;
}

template<typename M>
constexpr std::optional<long double> fp_value_of = detail::magnitude_value(desc_of<M>);

template<typename T, typename M>
constexpr std::optional<T> int_value_of = detail::magnitude_int_value<T>(desc_of<M>);

template<typename T, typename M>
constexpr std::optional<T> half_value_of = detail::magnitude_half_value<T>(desc_of<M>);

template<typename T, typename M>
[[nodiscard]] consteval bool value_is_representable()
{
  if constexpr (std::numeric_limits<T>::is_integer)
    return int_value_of<T, M>.has_value();
  else
    return fp_value_of<M>.has_value();
}

template<typename T, typename M>
constexpr bool magnitude_value_representable = detail::value_is_representable<T, M>();

/**
 * The numerator and the denominator of a positive rational magnitude, read without forming them
 * as magnitudes
 */
template<typename T>
struct ratio_terms {
  T num;
  T den;
};

template<typename T, std::size_t N>
[[nodiscard]] consteval ratio_terms<T> make_ratio_terms(const mag_desc<N>& desc)
{
  long double num = 1.0L;
  long double den = 1.0L;
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind != term_kind::integer) continue;
    const auto power =
      detail::checked_int_pow(term.value, static_cast<std::uintmax_t>(term.num < 0 ? -term.num : term.num));
    if (!power) return {std::numeric_limits<T>::infinity(), std::numeric_limits<T>::infinity()};
    if (term.num > 0)
      num = num * *power;
    else
      den = den * *power;
  }
  return {static_cast<T>(num), static_cast<T>(den)};
}

template<std::size_t N>
[[nodiscard]] consteval ratio get_power_impl(std::intmax_t prime, const mag_desc<N>& desc)
{
  for (std::size_t pos = 0; pos < desc.size; ++pos)
    if (desc.terms[pos].kind == term_kind::integer && desc.terms[pos].prime == prime)
      return detail::term_exponent(desc.terms[pos]);
  return ratio{0};
}

template<std::size_t N>
[[nodiscard]] consteval std::intmax_t extract_power_of_10_impl(const mag_desc<N>& desc)
{
  const ratio power_of_2 = detail::get_power_impl(2, desc);
  const ratio power_of_5 = detail::get_power_impl(5, desc);
  if (power_of_2.num == 0 || power_of_5.num == 0 || (power_of_2.num > 0) != (power_of_5.num > 0)) return 0;
  const ratio smaller = detail::abs(power_of_2.num * power_of_5.den) < detail::abs(power_of_5.num * power_of_2.den)
                          ? power_of_2
                          : power_of_5;
  // the integer part, truncated toward zero
  return smaller.num / smaller.den;
}


/////////////// THE INTERFACE ///////////////

template<merge_mode Mode, typename Lhs, typename Rhs>
consteval auto mergeable_magnitudes_message()
{
  if constexpr (merge_plan<Mode, Lhs, Rhs>::value.valid)
    return explain_text("an exponent of the magnitude does not fit `int`");
  else
    return explain_text("two different magnitude constants share a value and a symbol");
}

template<merge_mode Mode, typename Lhs, typename Rhs>
concept MergeableMagnitudes MP_UNITS_EXPLAIN(mergeable_magnitudes_message) = merge_plan<Mode, Lhs, Rhs>::value.ok();

template<merge_mode Mode, typename Lhs, typename Rhs>
consteval auto distinct_magnitude_constants_message()
{
  return explain_text("two different magnitude constants share a value and a symbol");
}

template<merge_mode Mode, typename Lhs, typename Rhs>
concept DistinctMagnitudeConstants MP_UNITS_EXPLAIN(distinct_magnitude_constants_message) =
  merge_plan<Mode, Lhs, Rhs>::value.valid;

template<std::intmax_t Num, std::intmax_t Den, typename M>
consteval auto magnitude_power_defined_message()
{
  if constexpr (pow_check_of<Num, Den, M> == pow_check::even_root_of_negative)
    return explain_text("an even root of a negative magnitude is not a real number");
  else
    return explain_text("an exponent of the magnitude does not fit `int`");
}

template<std::intmax_t Num, std::intmax_t Den, typename M>
concept MagnitudePowerDefined MP_UNITS_EXPLAIN(magnitude_power_defined_message) =
  pow_check_of<Num, Den, M> == pow_check::ok;

template<typename T, typename M>
consteval auto magnitude_representable_in_message()
{
  return explain_text("the magnitude is not representable in the requested type");
}

template<typename T, typename M>
concept MagnitudeRepresentableIn MP_UNITS_EXPLAIN(magnitude_representable_in_message) =
  magnitude_value_representable<T, M>;

// The identity of a magnitude type, which equality compares.
struct magnitude_identity {
  const void* token;
};

// The interface is a set of hidden friends of a non-template base, so that it is declared once and
// not once per magnitude type.
struct magnitude_base {
  /**
   * The product of two magnitudes
   */
  template<auto... Lhs, auto... Rhs>
    requires(sizeof...(Lhs) * sizeof...(Rhs) == 0 ||
             MergeableMagnitudes<merge_mode::product, unit_magnitude<Lhs...>, unit_magnitude<Rhs...>>)
  [[nodiscard]] friend consteval auto operator*(unit_magnitude<Lhs...> lhs, unit_magnitude<Rhs...> rhs)
  {
    if constexpr (sizeof...(Lhs) == 0)
      return rhs;
    else if constexpr (sizeof...(Rhs) == 0)
      return lhs;
    else
      return detail::materialize<merge_plan<merge_mode::product, unit_magnitude<Lhs...>, unit_magnitude<Rhs...>>>(lhs,
                                                                                                                  rhs);
  }

  /**
   * The quotient of two magnitudes
   */
  template<auto... Lhs, auto... Rhs>
    requires(sizeof...(Rhs) == 0 ||
             MergeableMagnitudes<merge_mode::quotient, unit_magnitude<Lhs...>, unit_magnitude<Rhs...>>)
  [[nodiscard]] friend consteval auto operator/(unit_magnitude<Lhs...> lhs, unit_magnitude<Rhs...> rhs)
  {
    if constexpr (sizeof...(Rhs) == 0)
      return lhs;
    else
      return detail::materialize<merge_plan<merge_mode::quotient, unit_magnitude<Lhs...>, unit_magnitude<Rhs...>>>(lhs,
                                                                                                                   rhs);
  }

  /**
   * The magnitude of the opposite sign
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval auto operator-(unit_magnitude<Elems...> self)
  {
    if constexpr (mag_is_negative<unit_magnitude<Elems...>>)
      return detail::drop_first(self);
    else
      return unit_magnitude<negative_tag{}, Elems...>{};
  }

  /**
   * Two magnitudes are equal when they are the same type
   *
   * Every magnitude converts to its identity, so that a comparison resolves to this one
   * non-template function instead of deducing a function template for every pair of magnitudes.
   */
  [[nodiscard]] friend consteval bool operator==(magnitude_identity lhs, magnitude_identity rhs)
  {
    return lhs.token == rhs.token;
  }

  /**
   * A magnitude raised to the rational power `Num/Den`
   *
   * An even root of a negative magnitude is not a real number, so it does not satisfy the
   * constraint.
   */
  template<std::intmax_t Num, std::intmax_t Den = 1, auto... Elems>
    requires MagnitudePowerDefined<Num, Den, unit_magnitude<Elems...>>
  [[nodiscard]] friend consteval auto pow(unit_magnitude<Elems...> self)
  {
    constexpr ratio power{Num, Den};
    if constexpr (Num == 0)
      return detail::magnitude_one(self);
    else if constexpr (power.num == 1 && power.den == 1)
      return self;
    else if constexpr (mag_is_negative<unit_magnitude<Elems...>> && power.num % 2 == 0)
      return detail::pow_elements<element_exponent{static_cast<int>(power.num), static_cast<int>(power.den)}>(
        typename boxed_elements<decltype(detail::drop_first(self))>::type{});
    else
      return detail::pow_elements<element_exponent{static_cast<int>(power.num), static_cast<int>(power.den)}>(
        typename boxed_elements<unit_magnitude<Elems...>>::type{});
  }

  /**
   * The value of a magnitude in `T`
   *
   * An integral `T` takes only an integral magnitude whose value it can represent, and a negative
   * one needs a signed `T`. A floating-point `T` takes a magnitude whose elements, their powers and
   * the partial products all stay finite in `long double`. The result is then converted to `T`
   * unchecked.
   */
  template<typename T, auto... Elems>
    requires MagnitudeRepresentableIn<T, unit_magnitude<Elems...>>
  [[nodiscard]] friend constexpr T get_value(unit_magnitude<Elems...>)
  {
    if constexpr (std::numeric_limits<T>::is_integer)
      return *int_value_of<T, unit_magnitude<Elems...>>;
    else
      return static_cast<T>(*fp_value_of<unit_magnitude<Elems...>>);
  }

  /**
   * The value of a magnitude in the integral type `T`, or none when it isn't representable there
   */
  template<typename T, auto... Elems>
    requires std::numeric_limits<T>::is_integer
  [[nodiscard]] friend constexpr std::optional<T> try_get_value(unit_magnitude<Elems...>)
  {
    return int_value_of<T, unit_magnitude<Elems...>>;
  }

  /**
   * The numerator and the denominator of a positive rational magnitude in the floating-point type `T`
   */
  template<typename T, auto... Elems>
  [[nodiscard]] friend consteval ratio_terms<T> get_ratio_terms(unit_magnitude<Elems...>)
  {
    return detail::make_ratio_terms<T>(desc_of<unit_magnitude<Elems...>>);
  }

  /**
   * `true` if the magnitude is a nonzero integer
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval bool is_integral(unit_magnitude<Elems...>)
  {
    return desc_of<unit_magnitude<Elems...>>.integral;
  }

  /**
   * `true` if the magnitude is a nonzero rational number
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval bool is_rational(unit_magnitude<Elems...>)
  {
    return desc_of<unit_magnitude<Elems...>>.rational;
  }

  /**
   * `true` if the magnitude is positive and every exponent, constants included, is a positive integer
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval bool is_positive_integral_power(unit_magnitude<Elems...>)
  {
    return desc_of<unit_magnitude<Elems...>>.positive_integral;
  }

  /**
   * The signs as bits: 1 if an exponent is positive, 2 if an exponent is negative, 4 if the
   * magnitude is negative
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval int exponent_signs(unit_magnitude<Elems...>)
  {
    return desc_of<unit_magnitude<Elems...>>.exponent_signs;
  }

  /**
   * The sign times the integer bases to the integer part of their positive exponents
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval auto numerator(unit_magnitude<Elems...> self)
  {
    return detail::materialize<filter_plan<filter_mode::numerator, unit_magnitude<Elems...>>>(
      self, detail::magnitude_one(self));
  }

  /**
   * `numerator(pow<-1>(abs_magnitude(m)))`, always positive
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval auto denominator(unit_magnitude<Elems...> self)
  {
    return detail::materialize<filter_plan<filter_mode::denominator, unit_magnitude<Elems...>>>(
      self, detail::magnitude_one(self));
  }

  /**
   * The common magnitude of two magnitudes, on their absolute values
   *
   * Every base takes the smaller of its two exponents, an absent base counting as zero. For two
   * rational magnitudes, this is their greatest common divisor.
   */
  template<auto... Lhs, auto... Rhs>
    requires DistinctMagnitudeConstants<merge_mode::common, unit_magnitude<Lhs...>, unit_magnitude<Rhs...>>
  [[nodiscard]] friend consteval auto common_magnitude(unit_magnitude<Lhs...> lhs, unit_magnitude<Rhs...> rhs)
  {
    return detail::materialize<merge_plan<merge_mode::common, unit_magnitude<Lhs...>, unit_magnitude<Rhs...>>>(lhs,
                                                                                                               rhs);
  }

  /**
   * The magnitude without its sign
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval auto abs_magnitude(unit_magnitude<Elems...> self)
  {
    if constexpr (mag_is_negative<unit_magnitude<Elems...>>)
      return detail::drop_first(self);
    else
      return self;
  }

  /**
   * `true` if the magnitude is positive, read from the first element
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval bool check_magnitude_is_positive(unit_magnitude<Elems...>)
  {
    return !mag_is_negative<unit_magnitude<Elems...>>;
  }

  /**
   * The exponent of the integer base `prime` in the magnitude, zero when it is absent
   *
   * A constant of the same value is a different base.
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval ratio get_power(std::intmax_t prime, unit_magnitude<Elems...>)
  {
    return detail::get_power_impl(prime, desc_of<unit_magnitude<Elems...>>);
  }

  /**
   * The power of ten in the magnitude
   *
   * Zero unless the exponents of 2 and 5 are both nonzero and of one sign. Then it is the integer
   * part of the one of the smaller absolute value.
   */
  template<auto... Elems>
  [[nodiscard]] friend consteval std::intmax_t extract_power_of_10(unit_magnitude<Elems...>)
  {
    return detail::extract_power_of_10_impl(desc_of<unit_magnitude<Elems...>>);
  }
};

template<auto... Elems>
struct unit_magnitude : magnitude_base {
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  [[nodiscard]] consteval explicit(false) operator magnitude_identity() const { return {&type_token<unit_magnitude>}; }
};

template<auto... Elems>
[[nodiscard]] consteval auto magnitude_one(unit_magnitude<Elems...>)
{
  return unit_magnitude<>{};
}

template<UnitMagnitude auto M>
constexpr bool magnitude_is_positive = !mag_is_negative<decltype(M)>;

// `mag<ratio{N, D}>`, deprecated in favor of `mag_ratio<N, D>`.
template<ratio R>
[[deprecated("2.6.0: Use `mag_ratio<N, D>` instead of `mag<ratio{N, D}>`")]] [[nodiscard]] consteval auto
make_magnitude_from_ratio()
{
  return detail::make_ratio_magnitude<R.num, R.den>();
}

template<MagArg auto V>
[[nodiscard]] consteval auto make_magnitude()
{
  if constexpr (std::integral<decltype(V)>)
    return detail::make_ratio_magnitude<static_cast<std::intmax_t>(V), 1>();
  else if constexpr (requires { V.den; })
    return detail::make_magnitude_from_ratio<V>();
  else
    return unit_magnitude<V>{};
}


}  // namespace mp_units::detail
