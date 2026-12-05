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
#include <mp-units/bits/diagnostics.h>  // IWYU pragma: keep

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <type_traits>
#include <utility>
#endif
#endif

// Algorithms over a list of types, any specialization `List<Ts...>` of a class template with a type
// parameter pack. Each is one class template partial specialization, instantiated once per list and argument,
// with no recursion (but for a join of more than four lists, and the sort and merge that only tests use). A pack
// is indexed with C++26 pack indexing, the `__type_pack_element` builtin, or, where neither exists, by overload
// resolution over an indexed multiple inheritance.
namespace mp_units::detail {

template<typename T>
constexpr bool is_type_list = false;

template<template<typename...> typename T, typename... Types>
constexpr bool is_type_list<T<Types...>> = true;

template<typename T>
concept TypeList = is_type_list<T>;

// size

// The primary is ill-formed on use: only a list has a size.
template<typename List>
constexpr std::size_t type_list_size = List::type_list_size_of_a_non_list;

template<template<typename...> typename List, typename... Types>
constexpr std::size_t type_list_size<List<Types...>> = sizeof...(Types);

// The indices `0` to `N - 1`, built by the compiler builtin where there is one: the
// `std::integer_sequence` of libc++ 22 and later derives from a base that evaluates every index again.
// Only declared, as it is only ever named through a pointer, and with the shape `__make_integer_seq` fills in,
// because an alias in between evaluates every index once more.
template<typename T, T... Is>
struct type_list_indices;

// `MP_UNITS_TYPE_LIST_INDICES(N)` spells `make_type_list_indices<N>` without the alias, for the hottest uses: an
// alias in between evaluates `N` once more.
#if MP_UNITS_HAS_BUILTIN(__make_integer_seq)
template<std::size_t N>
using make_type_list_indices = __make_integer_seq<type_list_indices, std::size_t, N>;

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define MP_UNITS_TYPE_LIST_INDICES(N) __make_integer_seq<::mp_units::detail::type_list_indices, std::size_t, (N)>
#elif MP_UNITS_HAS_BUILTIN(__integer_pack)
template<std::size_t N>
using make_type_list_indices = type_list_indices<std::size_t, __integer_pack(N)...>;

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define MP_UNITS_TYPE_LIST_INDICES(N) ::mp_units::detail::type_list_indices<std::size_t, __integer_pack((N))...>
#else
template<std::size_t... Is>
type_list_indices<std::size_t, Is...>* to_type_list_indices(std::index_sequence<Is...>);

template<std::size_t N>
using make_type_list_indices =
  std::remove_pointer_t<decltype(detail::to_type_list_indices(std::make_index_sequence<N>{}))>;

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define MP_UNITS_TYPE_LIST_INDICES(N) ::mp_units::detail::make_type_list_indices<(N)>
#endif

// The type at index `I` of a pack. `MP_UNITS_TYPE_PACK_ELEMENT(I, Pack)` spells the same without an alias,
// for the hottest uses: every alias in between evaluates the index once more.
#if MP_UNITS_HAS_PACK_INDEXING

template<std::size_t I, typename... Ts>
using type_pack_element = Ts...[I];

// `Pack` is a pack, which can't be parenthesized
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage,bugprone-macro-parentheses)
#define MP_UNITS_TYPE_PACK_ELEMENT(I, Pack) Pack...[(I)]

#elif MP_UNITS_HAS_BUILTIN(__type_pack_element) && !MP_UNITS_TYPE_PACK_ELEMENT_HACK

template<std::size_t I, typename... Ts>
using type_pack_element = __type_pack_element<I, Ts...>;

// `Pack` is a pack, which can't be parenthesized
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage,bugprone-macro-parentheses)
#define MP_UNITS_TYPE_PACK_ELEMENT(I, Pack) __type_pack_element<(I), Pack...>

#else

template<std::size_t I, typename T>
struct indexed_type {};

template<typename Indices, typename... Ts>
struct indexed_types;

template<std::size_t... Is, typename... Ts>
struct indexed_types<type_list_indices<std::size_t, Is...>, Ts...> : indexed_type<Is, Ts>... {};

template<std::size_t I, typename T>
T indexed_type_at(const indexed_type<I, T>*);

template<std::size_t I, typename... Ts>
using type_pack_element = decltype(detail::indexed_type_at<I>(
  static_cast<indexed_types<make_type_list_indices<sizeof...(Ts)>, Ts...>*>(nullptr)));

// `Pack` is a pack, which can't be parenthesized
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage,bugprone-macro-parentheses)
#define MP_UNITS_TYPE_PACK_ELEMENT(I, Pack) ::mp_units::detail::type_pack_element<(I), Pack...>

#endif

// The type at index `I` of the types listed, with no alias that takes `I` in between: the builtin where there is
// one. `type_list_same` only lets GCC name a member of the result.
template<typename T>
using type_list_same = T;

#if MP_UNITS_HAS_BUILTIN(__type_pack_element) && !MP_UNITS_TYPE_PACK_ELEMENT_HACK
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define MP_UNITS_TYPE_PACK_ELEMENT_OF(I, ...) ::mp_units::detail::type_list_same<__type_pack_element<(I), __VA_ARGS__>>
#else
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define MP_UNITS_TYPE_PACK_ELEMENT_OF(I, ...) ::mp_units::detail::type_pack_element<(I), __VA_ARGS__>
#endif

// map

template<typename From, template<typename...> typename To>
struct type_list_map_impl;

template<template<typename...> typename From, typename... Types, template<typename...> typename To>
struct type_list_map_impl<From<Types...>, To> {
  using type = To<Types...>;
};

template<typename From, template<typename...> typename To>
using type_list_map = type_list_map_impl<From, To>::type;

// element

template<typename List, std::size_t I>
struct type_list_element_impl;

template<template<typename...> typename List, typename... Types, std::size_t I>
struct type_list_element_impl<List<Types...>, I> {
  using type = MP_UNITS_TYPE_PACK_ELEMENT(I, Types);
};

template<typename List, std::size_t I>
using type_list_element = type_list_element_impl<List, I>::type;

// front

// The two most used algorithms are the return type of a declared function called in `decltype`, with a qualified
// call: an alias of a class member costs one more constraint check at every mention in a template definition.
template<template<typename...> typename List, typename T, typename... Ts>
T type_list_front_of(List<T, Ts...>*);

template<typename List>
using type_list_front = decltype(detail::type_list_front_of(static_cast<List*>(nullptr)));

// back

template<typename List>
struct type_list_back_impl;

template<template<typename...> typename List, typename T, typename... Ts>
struct type_list_back_impl<List<T, Ts...>> {
  using type = type_pack_element<sizeof...(Ts), T, Ts...>;
};

template<typename List>
using type_list_back = type_list_back_impl<List>::type;

// pop_front

template<template<typename...> typename List, typename T, typename... Ts>
List<Ts...> type_list_pop_front_of(List<T, Ts...>*);

template<typename List>
using type_list_pop_front = decltype(detail::type_list_pop_front_of(static_cast<List*>(nullptr)));

// push_front

template<typename List, typename... Types>
struct type_list_push_front_impl;

template<template<typename...> typename List, typename... OldTypes, typename... NewTypes>
struct type_list_push_front_impl<List<OldTypes...>, NewTypes...> {
  using type = List<NewTypes..., OldTypes...>;
};

template<typename List, typename... Types>
using type_list_push_front = type_list_push_front_impl<List, Types...>::type;

// push_back

template<typename List, typename... Types>
struct type_list_push_back_impl;

template<template<typename...> typename List, typename... OldTypes, typename... NewTypes>
struct type_list_push_back_impl<List<OldTypes...>, NewTypes...> {
  using type = List<OldTypes..., NewTypes...>;
};

template<typename List, typename... Types>
using type_list_push_back = type_list_push_back_impl<List, Types...>::type;

// join: up to four lists in one step, more four at a time

template<typename... Lists>
struct type_list_join_impl;

template<template<typename...> typename List, typename... As>
struct type_list_join_impl<List<As...>> {
  using type = List<As...>;
};

template<template<typename...> typename List, typename... As, typename... Bs>
struct type_list_join_impl<List<As...>, List<Bs...>> {
  using type = List<As..., Bs...>;
};

template<template<typename...> typename List, typename... As, typename... Bs, typename... Cs>
struct type_list_join_impl<List<As...>, List<Bs...>, List<Cs...>> {
  using type = List<As..., Bs..., Cs...>;
};

template<template<typename...> typename List, typename... As, typename... Bs, typename... Cs, typename... Ds,
         typename... Rest>
struct type_list_join_impl<List<As...>, List<Bs...>, List<Cs...>, List<Ds...>, Rest...> :
    type_list_join_impl<List<As..., Bs..., Cs..., Ds...>, Rest...> {};

template<typename... Lists>
using type_list_join = type_list_join_impl<Lists...>::type;

// slice: `Count` elements from `First`

template<typename List, std::size_t First, typename Indices>
struct type_list_slice_impl;

template<template<typename...> typename List, typename... Types, std::size_t First, std::size_t... Is>
struct type_list_slice_impl<List<Types...>, First, type_list_indices<std::size_t, Is...>> {
  using type = List<MP_UNITS_TYPE_PACK_ELEMENT(First + Is, Types)...>;
};

template<typename List, std::size_t First, std::size_t Count>
using type_list_slice = type_list_slice_impl<List, First, make_type_list_indices<Count>>::type;

// split

template<typename List, std::size_t N>
struct type_list_split {
  using first_list = type_list_slice<List, 0, N>;
  using second_list = type_list_slice<List, N, type_list_size<List> - N>;
};

// split_half

template<typename List>
struct type_list_split_half : type_list_split<List, (type_list_size<List> + 1) / 2> {};

// extract

template<typename List, std::size_t I, typename Indices>
struct type_list_extract_impl;

template<template<typename...> typename List, typename... Types, std::size_t I, std::size_t... Is>
struct type_list_extract_impl<List<Types...>, I, type_list_indices<std::size_t, Is...>> {
  using element = MP_UNITS_TYPE_PACK_ELEMENT(I, Types);
  using rest = List<MP_UNITS_TYPE_PACK_ELEMENT((Is < I ? Is : Is + 1), Types)...>;
};

// the first element: `Is < I` would compare an unsigned index with zero, which MSVC reports (C4296)
template<template<typename...> typename List, typename... Types, std::size_t... Is>
struct type_list_extract_impl<List<Types...>, 0, type_list_indices<std::size_t, Is...>> {
  using element = MP_UNITS_TYPE_PACK_ELEMENT(0, Types);
  using rest = List<MP_UNITS_TYPE_PACK_ELEMENT(Is + 1, Types)...>;
};

template<typename List, std::size_t I>
using type_list_extract = type_list_extract_impl<List, I, make_type_list_indices<type_list_size<List> - 1>>;

// sort and merge_sorted, which only the tests use, are short rather than cheap

// sort: a stable insertion sort by `Pred` (`Pred<T1, T2>::value`); `T` goes after the prefix of `Sorted` that is not
// greater than it

template<typename Sorted, typename T, template<typename, typename> typename Pred>
struct type_list_insert;

template<template<typename...> typename List, typename... Ss, typename T, template<typename, typename> typename Pred>
struct type_list_insert<List<Ss...>, T, Pred> {
  static constexpr std::size_t pos = (std::size_t{0} + ... + std::size_t{!Pred<T, Ss>::value});
  using type = type_list_join<type_list_slice<List<Ss...>, 0, pos>, List<T>,
                              type_list_slice<List<Ss...>, pos, sizeof...(Ss) - pos>>;
};

template<typename Sorted, typename List, template<typename, typename> typename Pred>
struct type_list_sort_impl {
  using type = Sorted;
};

template<typename Sorted, template<typename...> typename List, typename T, typename... Ts,
         template<typename, typename> typename Pred>
struct type_list_sort_impl<Sorted, List<T, Ts...>, Pred> :
    type_list_sort_impl<typename type_list_insert<Sorted, T, Pred>::type, List<Ts...>, Pred> {};

template<typename List, template<typename, typename> typename Pred>
using type_list_sort = type_list_sort_impl<type_list_slice<List, 0, 0>, List, Pred>::type;

// merge_sorted: merges two lists sorted by `Pred`; on a tie the element of the left list goes first, as a stable
// sort of the two lists joined keeps it
template<typename SortedList1, typename SortedList2, template<typename, typename> typename Pred>
using type_list_merge_sorted = type_list_sort<type_list_join<SortedList1, SortedList2>, Pred>;

// unique: drops the adjacent repetitions of a type

template<typename List>
struct type_list_unique_impl;

template<template<typename...> typename List, typename... Types>
struct type_list_unique_impl<List<Types...>> {
  using type = List<Types...>;
};

template<template<typename...> typename List, typename T, typename... Rest>
struct type_list_unique_impl<List<T, T, Rest...>> : type_list_unique_impl<List<T, Rest...>> {};

template<template<typename...> typename List, typename T1, typename T2, typename... Rest>
  requires(!std::is_same_v<T1, T2>)
struct type_list_unique_impl<List<T1, T2, Rest...>> {
  using type = type_list_push_front<typename type_list_unique_impl<List<T2, Rest...>>::type, T1>;
};

template<typename List>
using type_list_unique = type_list_unique_impl<List>::type;

}  // namespace mp_units::detail
