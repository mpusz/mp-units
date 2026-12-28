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

#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <type_traits>
#include <utility>
#endif
#endif

namespace mp_units {

// conditional
namespace detail {

// The integral types whose values aren't numbers: a truth value or a character. As in
// `std::cmp_less`, `signed char` and `unsigned char` aren't among them.
//
// Specializations rather than a chain of `std::is_same_v`, which makes the compiler do a constraint
// check per comparison for every type asked about.
template<typename T>
constexpr bool is_bool_or_character = false;

template<typename T>
constexpr bool is_bool_or_character<const T> = is_bool_or_character<T>;

template<typename T>
constexpr bool is_bool_or_character<volatile T> = is_bool_or_character<T>;

template<typename T>
constexpr bool is_bool_or_character<const volatile T> = is_bool_or_character<T>;

template<>
inline constexpr bool is_bool_or_character<bool> = true;

template<>
inline constexpr bool is_bool_or_character<char> = true;

template<>
inline constexpr bool is_bool_or_character<wchar_t> = true;

template<>
inline constexpr bool is_bool_or_character<char8_t> = true;

template<>
inline constexpr bool is_bool_or_character<char16_t> = true;

template<>
inline constexpr bool is_bool_or_character<char32_t> = true;

// An integer type in the arithmetic sense: `bool` and the character types are excluded.
template<typename T>
constexpr bool is_integer = std::is_integral_v<T> && !is_bool_or_character<T>;


template<bool>
struct conditional_impl {
  template<typename T, typename F>
  using type = F;
};

template<>
struct conditional_impl<true> {
  template<typename T, typename F>
  using type = T;
};

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

template<bool B, typename T, typename F>
using conditional = detail::conditional_impl<B>::template type<T, F>;

// is_specialization_of
template<typename T, template<typename...> typename Type>
constexpr bool is_specialization_of = false;

template<typename... Params, template<typename...> typename Type>
constexpr bool is_specialization_of<Type<Params...>, Type> = true;

template<typename T, template<auto...> typename Type>
constexpr bool is_specialization_of_v = false;

template<auto... Params, template<auto...> typename Type>
constexpr bool is_specialization_of_v<Type<Params...>, Type> = true;

MP_UNITS_EXPORT_END

// is_derived_from_specialization_of
namespace detail {

template<template<typename...> typename Type, typename... Params>
void to_base_specialization_of(const volatile Type<Params...>*);

template<template<auto...> typename Type, auto... Params>
void to_base_specialization_of_v(const volatile Type<Params...>*);

}  // namespace detail

template<typename T, template<typename...> typename Type>
constexpr bool is_derived_from_specialization_of = requires(T* t) { detail::to_base_specialization_of<Type>(t); };

template<typename T, template<auto...> typename Type>
constexpr bool is_derived_from_specialization_of_v = requires(T* t) { detail::to_base_specialization_of_v<Type>(t); };


// is_scoped_enum
#if __cpp_lib_is_scoped_enum

template<class T>
constexpr bool is_scoped_enum_v = std::is_scoped_enum_v<T>;

#else

namespace detail {
void test_conversion(...);           // selected when E is complete and scoped
void test_conversion(int) = delete;  // selected when E is complete and unscoped

template<class E>
concept is_scoped_enum_impl = std::is_enum_v<E> &&                         // checked first
                              requires { detail::test_conversion(E{}); };  // ill-formed before overload resolution
                                                                           // when E is incomplete
}  // namespace detail

template<class T>
struct is_scoped_enum : std::bool_constant<detail::is_scoped_enum_impl<T> > {};

template<class T>
constexpr bool is_scoped_enum_v = is_scoped_enum<T>::value;

#endif

template<typename T, auto... Vs>
[[nodiscard]] consteval bool contains()
{
  return (false || ... || std::is_same_v<MP_UNITS_NTTP_HACK(decltype(Vs)), T>);
}

// the first list element is mandatory to disambiguate from the empty-pack case of the
// NTTP-values overload above
template<typename T, typename T1, typename... Ts>
[[nodiscard]] consteval bool contains()
{
  return std::is_same_v<T, T1> || (false || ... || std::is_same_v<T, Ts>);
}

template<template<typename...> typename T, typename... Ts>
[[nodiscard]] consteval bool contains()
{
  return (false || ... || is_specialization_of<Ts, T>);
}

template<template<auto...> typename T, typename... Ts>
[[nodiscard]] consteval bool contains()
{
  return (false || ... || is_specialization_of_v<Ts, T>);
}

template<typename T, auto... Vs>
[[nodiscard]] consteval std::size_t count()
{
  return (std::size_t{0} + ... + std::size_t{std::is_same_v<MP_UNITS_NTTP_HACK(decltype(Vs)), T>});
}

template<auto... Vs>
[[nodiscard]] consteval bool has_unique_types()
{
  return (true && ... && (count<MP_UNITS_NTTP_HACK(decltype(Vs)), Vs...>() == 1));
}

template<typename T, std::same_as<T> auto V>
[[nodiscard]] consteval auto get()
{
  return V;
}

template<typename T, auto V1, auto V2, auto... Vs>
[[nodiscard]] consteval auto get()
{
  if constexpr (std::is_same_v<T, MP_UNITS_NTTP_HACK(decltype(V1))>)
    return V1;
  else
    return get<T, V2, Vs...>();
}

template<template<typename...> typename T, typename T1>
  requires is_specialization_of<T1, T>
[[nodiscard]] consteval auto get()
{
  return T1{};
}

template<template<typename...> typename T, typename T1, typename T2, typename... Ts>
[[nodiscard]] consteval auto get()
{
  if constexpr (is_specialization_of<T1, T>)
    return T1{};
  else
    return get<T, T2, Ts...>();
}

template<template<auto...> typename T, typename T1>
  requires is_specialization_of_v<T1, T>
[[nodiscard]] consteval auto get()
{
  return T1{};
}

template<template<auto...> typename T, typename T1, typename T2, typename... Ts>
[[nodiscard]] consteval auto get()
{
  if constexpr (is_specialization_of_v<T1, T>)
    return T1{};
  else
    return get<T, T2, Ts...>();
}

}  // namespace mp_units
