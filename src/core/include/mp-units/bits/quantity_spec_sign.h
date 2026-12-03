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
#include <mp-units/bits/module_macros.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/quantity_spec_definitions.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <type_traits>
#endif
#endif

// The sign of a quantity specification expression. The operators of `quantity_spec_definitions.h`
// declare these functions and call them. They are defined here because they need `dimensionless`
// and `kind_of`, which that header defines last.
namespace mp_units::detail {

// The sign tag of a derived quantity specification. It leads the template arguments and
// is not a factor: `derived_quantity_spec<possibly_negative, isq::length>`. It appears only where an
// operation knows more than the factors say.
template<typename Q>
[[nodiscard]] consteval bool has_sign_flag()
{
  return is_sign_tagged<Q>;
}

template<typename Q>
struct untagged_derived;

template<typename T, typename... E>
struct untagged_derived<derived_quantity_spec<T, E...>> {
  using type = derived_quantity_spec<E...>;
  using tag = T;
  static constexpr std::size_t size = sizeof...(E);
};

template<typename T>
constexpr bool is_bare_named_factor =
  !is_specialization_of<T, per> && !is_specialization_of_power<T> && !std::is_same_v<T, struct dimensionless>;

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto strip_sign(Q q)
{
  if constexpr (!is_sign_tagged<Q>)
    return q;
  else if constexpr (QuantityKindSpec<Q>)
    return kind_of<strip_sign(Q::_quantity_spec_)>;
  else {
    using D = untagged_derived<Q>::type;
    if constexpr (untagged_derived<Q>::size == 0)
      return dimensionless;
    else if constexpr (untagged_derived<Q>::size == 1 && !std::is_same_v<typename D::_num_, type_list<>>) {
      using F = type_list_front<typename D::_num_>;
      if constexpr (is_bare_named_factor<F>)
        return F{};
      else
        return close_kinds<D>(D{});
    } else
      return close_kinds<D>(D{});
  }
}

// The sign of an operand: a plain dimensionless quantity carries no more than a raw number does
[[nodiscard]] consteval sign_class combine_mul(sign_class lhs, sign_class rhs)
{
  if (lhs == sign_class::unknown || rhs == sign_class::unknown) return sign_class::unknown;
  if (lhs == sign_class::neutral) return rhs;
  if (rhs == sign_class::neutral) return lhs;
  return (lhs == sign_class::non_negative && rhs == sign_class::non_negative) ? sign_class::non_negative
                                                                              : sign_class::possibly_negative;
}

[[nodiscard]] consteval sign_class combine_add(sign_class lhs, sign_class rhs)
{
  if (lhs == sign_class::unknown || rhs == sign_class::unknown) return sign_class::unknown;
  // a plain number of dimension one added to anything carries no more than a raw number does
  if (lhs == sign_class::neutral || rhs == sign_class::neutral) return sign_class::neutral;
  if (lhs == rhs) return lhs;
  return sign_class::possibly_negative;
}

template<std::intmax_t Num, std::intmax_t Den>
[[nodiscard]] consteval sign_class pow_sign(sign_class base)
{
  if (Num == 0) return sign_class::neutral;                // the number one
  if (base != sign_class::possibly_negative) return base;  // a kind stays unknown
  constexpr ratio exponent{Num, Den};
  // an even power is a square, and an even root is a principal root: neither is negative
  return (exponent.num % 2 == 0 || exponent.den % 2 == 0) ? sign_class::non_negative : sign_class::possibly_negative;
}

// A power of one value. Whatever the sign of the value, its square and its principal root are
// non-negative, as `abs()` of it is. An odd power keeps the sign of a plain number or a kind.
template<std::intmax_t Num, std::intmax_t Den>
[[nodiscard]] consteval sign_class value_pow_sign(sign_class base)
{
  if (base == sign_class::non_negative || base == sign_class::possibly_negative) return pow_sign<Num, Den>(base);
  return pow_sign<Num, Den>(sign_class::possibly_negative) == sign_class::non_negative ? sign_class::non_negative
                                                                                       : pow_sign<Num, Den>(base);
}

template<QuantitySpec Q>
[[nodiscard]] consteval sign_class sign_of()
{
  if constexpr (is_specialization_of<Q, derived_quantity_spec>) {
    if constexpr (is_sign_tagged<Q>)
      return std::is_same_v<typename untagged_derived<Q>::tag, struct mp_units::non_negative>
               ? sign_class::non_negative
               : sign_class::possibly_negative;
    else if constexpr (std::is_same_v<typename Q::_num_, type_list<>> && std::is_same_v<typename Q::_den_, type_list<>>)
      return sign_class::neutral;
    else if constexpr (any_kind_factor<typename Q::_num_> || any_kind_factor<typename Q::_den_>)
      return sign_class::unknown;
    else
      return Q::_is_non_negative_ ? sign_class::non_negative : sign_class::possibly_negative;
  } else if constexpr (std::is_same_v<Q, struct dimensionless>)
    return sign_class::neutral;
  else if constexpr (QuantityKindSpec<Q>) {
    using K = MP_UNITS_NONCONST_TYPE(Q::_quantity_spec_);
    if constexpr (std::is_same_v<K, struct dimensionless>)
      return sign_class::neutral;
    else if constexpr (is_sign_tagged<K>)
      return sign_of<K>();  // marked by an operation on values, as `non_negative(2. * A)` does
    else
      return sign_class::unknown;
  } else
    return Q::_is_non_negative_ ? sign_class::non_negative : sign_class::possibly_negative;
}

template<typename Tag, QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto make_sign_tagged(Q q)
{
  if constexpr (std::is_same_v<Q, struct dimensionless>)
    return derived_quantity_spec<Tag>{};
  else if constexpr (QuantityKindSpec<Q>)
    return kind_of<make_sign_tagged<Tag>(Q::_quantity_spec_)>;
  else if constexpr (is_specialization_of<Q, derived_quantity_spec>)
    return []<typename... E>(derived_quantity_spec<E...>) { return derived_quantity_spec<Tag, E...>{}; }(q);
  else
    return derived_quantity_spec<Tag, Q>{};
}

// Tags a quantity specification with the sign an operation produced, unless its factors already say so
template<sign_class S, QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto attach_sign(Q)
{
  constexpr QuantitySpec auto plain = strip_sign(Q{});
  using P = MP_UNITS_NONCONST_TYPE(plain);
  constexpr sign_class def = sign_of<P>();
  constexpr character_mask mask = P::_character_;
  if constexpr (S == sign_class::unknown && def == sign_class::non_negative && !QuantityKindSpec<P>)
    // a kind cancels by dimension, not by value: in `t / alt * h` the two lengths differ
    return attach_sign<sign_class::possibly_negative>(plain);
  else if constexpr (S == def || S == sign_class::neutral || S == sign_class::unknown ||
                     (def == sign_class::unknown && S == sign_class::possibly_negative))
    return plain;
  else if constexpr (!(admits(mask.order, quantity_tensor_order::scalar) && admits(mask.field, quantity_field::real)))
    return plain;
  else if constexpr (S == sign_class::non_negative)
    return make_sign_tagged<struct mp_units::non_negative>(plain);
  else
    return make_sign_tagged<struct mp_units::possibly_negative>(plain);
}

template<typename T>
[[nodiscard]] constexpr auto make_possibly_negative(const T& t)
{
  if constexpr (QuantitySpec<T>)
    // `T{}` rather than `t`: Clang 16 rejects a consteval call on a constexpr function's parameter
    return attach_sign<sign_class::possibly_negative>(T{});
  else if constexpr (requires { T::quantity_spec; })
    return attach_sign<sign_class::possibly_negative>(T::quantity_spec)(t);
  else
    return attach_sign<sign_class::possibly_negative>(dimensionless)(t);
}

template<QuantitySpec Q>
[[nodiscard]] consteval QuantitySpec auto make_non_negative_spec(Q q)
{
  return attach_sign<sign_class::non_negative>(q);
}

template<typename T>
[[nodiscard]] constexpr auto make_non_negative_number(const T& value)
{
  return make_non_negative_spec(dimensionless)(value);
}

}  // namespace mp_units::detail
