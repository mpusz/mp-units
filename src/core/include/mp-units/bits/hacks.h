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

// NOLINTBEGIN(bugprone-reserved-identifier, cppcoreguidelines-macro-usage, bugprone-std-namespace-modification)
#pragma once

#include <mp-units/bits/compiler.h>

// Each compiler-bug hack names the bugs it works around, one `UPSTREAM` line per report and affected
// compiler or library:
//
//   // UPSTREAM(<compiler> <versions>, <report>[, fixed in <version>])
//
// <compiler> is `gcc`, `clang` (LLVM Clang), `apple-clang`, `msvc` (versions as `_MSC_VER`),
// `libstdc++`, or `libc++`. <versions> are the ones confirmed to have the bug: `12`, `23..24`, or
// `..1952` when older versions were never tested. <report> is `llvm#N` (GitHub), `gcc#N` (GCC
// Bugzilla), the full URL for a tracker without short numbers such as Developer Community, or
// `none` when no report is on file. Don't repeat the link in the prose. Workarounds outside
// this file (`compat_macros.h`, the CMake files, `conanfile.py`) carry the same line.
//
// The macro tested by the `#ifndef` below the `UPSTREAM` lines switches the hack. Defined to 0 for
// every translation unit, the module interface included (`-DMP_UNITS_BIT_CAST_HACK=0`), it lets the
// tests show whether a compiler still needs the hack. The switch is for testing and is not part of
// the API.

// Hack for compiler bugs: `decltype(V)` of a class-type non-type template parameter should be
// the parameter's type, but two compilers get it wrong. GCC 12 gives `const T`. LLVM Clang 23 and 24
// give `const T&` once a constraint passes `V` on to another concept. Wrap such a `decltype(V)` in
// this macro: it adds the trait that undoes the bug on those two compilers and leaves the type alone
// everywhere else.
// Newer GCC still yields `const T` for a `V` mapped from a static member such as `T::_quantity_spec_`,
// which needs no hack because the classification concepts accept a const-qualified type.
// Extend a branch to a newer version only after that version is confirmed to have the same bug.
// UPSTREAM(gcc 12, gcc#98820, fixed in 13)
// UPSTREAM(clang 23..24, llvm#230945)
#ifndef MP_UNITS_NTTP_HACK_ENABLED
#if (MP_UNITS_COMP_CLANG >= 23 && MP_UNITS_COMP_CLANG <= 24 && !MP_UNITS_COMP_APPLE_CLANG) || MP_UNITS_COMP_GCC == 12
#define MP_UNITS_NTTP_HACK_ENABLED 1
#else
#define MP_UNITS_NTTP_HACK_ENABLED 0
#endif
#endif
#if MP_UNITS_NTTP_HACK_ENABLED && MP_UNITS_COMP_CLANG
#define MP_UNITS_NTTP_HACK(...) std::remove_cvref_t<__VA_ARGS__>
#elif MP_UNITS_NTTP_HACK_ENABLED
#define MP_UNITS_NTTP_HACK(...) std::remove_const_t<__VA_ARGS__>
#else
#define MP_UNITS_NTTP_HACK(...) __VA_ARGS__
#endif

// Hack for a compiler bug: Clang 16 rejects some valid immediate invocations, e.g. a `consteval`
// operator called in the initializer of a static data member of a class template ("cannot take
// address of consteval function ... outside of an immediate invocation"). Clang 17 accepts them.
// Apple Clang 15 and 16 keep the hack they always had, as nobody has tested them without it.
// Extend the branch to a newer version only after that version is confirmed to have the same bug.
// UPSTREAM(clang 16, none, fixed in 17)
// UPSTREAM(apple-clang 15..16, none)
#ifndef MP_UNITS_CONSTEVAL_HACK_ENABLED
#if (MP_UNITS_COMP_CLANG == 16 && !MP_UNITS_COMP_APPLE_CLANG) || MP_UNITS_COMP_APPLE_CLANG == 15 || \
  MP_UNITS_COMP_APPLE_CLANG == 16
#define MP_UNITS_CONSTEVAL_HACK_ENABLED 1
#else
#define MP_UNITS_CONSTEVAL_HACK_ENABLED 0
#endif
#endif
#if MP_UNITS_CONSTEVAL_HACK_ENABLED
#define MP_UNITS_CONSTEVAL_HACK constexpr
#else
#define MP_UNITS_CONSTEVAL_HACK consteval
#endif

// Hack for a compiler bug: Apple Clang 15 (Xcode 15) crashes or takes very long to compile the
// representation concepts when they require `WeaklyRegular`, so those concepts take a simpler form
// there. Apple Clang 16 does not need it.
// UPSTREAM(apple-clang 15, none, fixed in 16)
#ifndef MP_UNITS_XCODE15_HACKS_ENABLED
#if MP_UNITS_COMP_APPLE_CLANG == 15
#define MP_UNITS_XCODE15_HACKS_ENABLED 1
#else
#define MP_UNITS_XCODE15_HACKS_ENABLED 0
#endif
#endif
#if MP_UNITS_XCODE15_HACKS_ENABLED
#define MP_UNITS_XCODE15_HACKS
#endif

// Hack for a library bug: libstdc++ 15.1 in C++23 mode derives some `std::formatter`
// specializations from `std::formatter<__format::__disabled, wchar_t>` for an incomplete
// `__disabled`. Matching that against a constrained program-defined `std::formatter` partial
// specialization checks its constraint on the incomplete type, which is a hard error for a
// concept such as `Dimension`. Wrap such a constraint in this macro: on the affected library it
// first checks that `T` is complete.
// UPSTREAM(libstdc++ 15.1, gcc#120625, fixed in 15.2)
#ifndef MP_UNITS_FORMATTER_HACK_ENABLED
#if _GLIBCXX_RELEASE == 15 && __GLIBCXX__ < 20250808
#define MP_UNITS_FORMATTER_HACK_ENABLED 1
#else
#define MP_UNITS_FORMATTER_HACK_ENABLED 0
#endif
#endif
#if MP_UNITS_FORMATTER_HACK_ENABLED

namespace mp_units::detail {

template<typename T>
inline constexpr bool is_complete = requires { sizeof(T) > 0; };

}  // namespace mp_units::detail

#define MP_UNITS_FORMATTER_HACK(T, ...) (mp_units::detail::is_complete<T> && (__VA_ARGS__))

#else

#define MP_UNITS_FORMATTER_HACK(T, ...) (__VA_ARGS__)

#endif

// Hack for a compiler bug: in a module build, Clang 18 warns about a deprecated entity that the
// library uses inside a `MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED` region whenever the use is
// instantiated in the importing translation unit, outside that region. It happens for a deprecated
// data member read by the implicitly defined copy constructor of its class, and for a deprecated
// variable template read by a library template. Header builds and Clang 16, 17 and 20 to 23 are not
// affected. Wrap the entity's `[[deprecated]]` in this macro: on Clang 18 it drops the attribute,
// so the entity stays available without the warning.
// UPSTREAM(clang 18, none, fixed in 20)
#ifndef MP_UNITS_DEPRECATED_HACK_ENABLED
#if MP_UNITS_COMP_CLANG == 18 && !MP_UNITS_COMP_APPLE_CLANG
#define MP_UNITS_DEPRECATED_HACK_ENABLED 1
#else
#define MP_UNITS_DEPRECATED_HACK_ENABLED 0
#endif
#endif
#if MP_UNITS_DEPRECATED_HACK_ENABLED
#define MP_UNITS_DEPRECATED_HACK(...)
#else
#define MP_UNITS_DEPRECATED_HACK(...) __VA_ARGS__
#endif

// Hack for compiler bugs: during constant evaluation `std::bit_cast` leaves an empty base subobject
// uninitialized, so its result is unusable in a constant expression. GCC 12 and 13 and LLVM Clang 16
// to 18 are affected, GCC 14 and Clang 20 are not. Apple Clang below 19 keeps the hack it always had,
// as nobody has tested it without.
// UPSTREAM(gcc 12..13, none, fixed in 14)
// UPSTREAM(clang 16..18, none, fixed in 20)
// UPSTREAM(apple-clang ..18, none)
#ifndef MP_UNITS_BIT_CAST_HACK
#if MP_UNITS_COMP_GCC == 12 || MP_UNITS_COMP_GCC == 13 ||                                   \
  (MP_UNITS_COMP_CLANG >= 16 && MP_UNITS_COMP_CLANG <= 18 && !MP_UNITS_COMP_APPLE_CLANG) || \
  (MP_UNITS_COMP_APPLE_CLANG && MP_UNITS_COMP_APPLE_CLANG < 19)
#define MP_UNITS_BIT_CAST_HACK 1
#else
#define MP_UNITS_BIT_CAST_HACK 0
#endif
#endif

// Hack for a compiler bug: LLVM Clang 19 to 21 mis-evaluate constant expressions that reach a
// pack-indexed type through a module interface, reporting an initializer as non-constant with no
// cause. Header-mode builds are unaffected, and Clang 22 evaluates them correctly. Apple Clang below
// 22 keeps the hack it always had, as nobody has tested it without.
// UPSTREAM(clang 19..21, none, fixed in 22)
// UPSTREAM(apple-clang ..21, none)
#ifndef MP_UNITS_PACK_INDEXING_HACK
#if (MP_UNITS_COMP_CLANG >= 19 && MP_UNITS_COMP_CLANG <= 21 && !MP_UNITS_COMP_APPLE_CLANG) || \
  (MP_UNITS_COMP_APPLE_CLANG && MP_UNITS_COMP_APPLE_CLANG < 22)
#define MP_UNITS_PACK_INDEXING_HACK 1
#else
#define MP_UNITS_PACK_INDEXING_HACK 0
#endif
#endif

// Hack for a compiler bug: GCC 14 rejects `__type_pack_element` with a dependent index passed to an alias
// template that names its argument in `decltype` ("index is not an integral constant"). GCC 15 accepts it.
// GCC 14 indexes a pack the way GCC 13 does, without the builtin.
// UPSTREAM(gcc 14, none, fixed in 15)
#ifndef MP_UNITS_TYPE_PACK_ELEMENT_HACK
#if MP_UNITS_COMP_GCC == 14
#define MP_UNITS_TYPE_PACK_ELEMENT_HACK 1
#else
#define MP_UNITS_TYPE_PACK_ELEMENT_HACK 0
#endif
#endif

// Hack for a compiler bug: GCC 12 parses `t[i, j]` in a requires-expression as the deprecated comma
// subscript `t[(i, j)]`, so a probe for the C++23 multidimensional subscript is satisfied by a type
// with only a one-index `operator[]`. GCC 13 parses it correctly.
// UPSTREAM(gcc 12, none, fixed in 13)
#ifndef MP_UNITS_MULTIDIM_SUBSCRIPT_HACK
#if MP_UNITS_COMP_GCC == 12
#define MP_UNITS_MULTIDIM_SUBSCRIPT_HACK 1
#else
#define MP_UNITS_MULTIDIM_SUBSCRIPT_HACK 0
#endif
#endif

// Hack for compiler bugs: GCC 12 and 13 ICE on `decltype(auto(expr))` (in tsubst, at cp/pt.cc).
// UPSTREAM(gcc 12..13, none, fixed in 14)
#ifndef MP_UNITS_AUTO_CAST_HACK
#if MP_UNITS_COMP_GCC == 12 || MP_UNITS_COMP_GCC == 13
#define MP_UNITS_AUTO_CAST_HACK 1
#else
#define MP_UNITS_AUTO_CAST_HACK 0
#endif
#endif

// Hack for a compiler bug: MSVC rejects the implicit copy deduction candidate of a class template with
// a constrained `auto` non-type template parameter whose constraint depends on an earlier parameter,
// like `PO` of `quantity_point`, reporting its constraints as not satisfied. `quantity_point qp =
// other_qp;` then fails with C2641, so the hack adds an explicit copy deduction guide. Minimal
// reproducer, accepted by GCC and Clang:
//   template<typename T, int V> concept C = true;
//   template<int R, C<R> auto PO> struct X {};
//   X b = X<0, 1>{};  // error C2641
// Confirmed on MSVC 19.51 and 19.52 (`_MSC_VER` 1951 and 1952). Older versions were not tested and
// keep the hack. Extend the branch to a newer version only after that version is confirmed to have
// the same bug.
// UPSTREAM(msvc ..1952, https://developercommunity.visualstudio.com/t/C2641:-CTAD-rejects-the-copy-deduction-c/11188588)
#ifndef MP_UNITS_QUANTITY_POINT_CTAD_HACK
#if MP_UNITS_COMP_MSVC && MP_UNITS_COMP_MSVC <= 1952
#define MP_UNITS_QUANTITY_POINT_CTAD_HACK 1
#else
#define MP_UNITS_QUANTITY_POINT_CTAD_HACK 0
#endif
#endif

// Hack for a compiler bug: MSVC instantiates the initializer of a `constexpr` static data member of
// a class template together with the class, instead of only when the member is used ([temp.inst]).
// The deprecated `character` members of quantity specifications, `quantity`, and `quantity_point` are
// ill-formed when the character isn't definite (a quantity kind, a specification with a kind factor,
// or one defined by a kind equation), so on MSVC every such type fails (C3615 or C2131). The hack omits
// all of those members there. Confirmed on MSVC 19.51 and 19.52 (`_MSC_VER` 1951 and 1952). Older
// versions are untested and keep the hack. Extend the branch to a newer version only after that version
// is confirmed to have the same bug.
// UPSTREAM(msvc ..1952, https://developercommunity.visualstudio.com/t/Instantiation-of-class-template-causes-i/10580764)
// UPSTREAM(msvc ..1952, https://developercommunity.visualstudio.com/t/MSVC-implicitly-instantiate-constexpr-st/1603671)
#ifndef MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK
#if MP_UNITS_COMP_MSVC && MP_UNITS_COMP_MSVC <= 1952
#define MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK 1
#else
#define MP_UNITS_EAGER_STATIC_MEMBER_INIT_HACK 0
#endif
#endif

// Hack for a compiler bug: MSVC 19.52 checks the constraint of a constrained `auto` non-type template
// parameter, like `QuantitySpec auto Q` of `kind_of`, while it compiles a class template that passes
// a dependent argument to it, and rejects the argument (C7601) when the type of the variable template
// mentions `decltype(Q)`. A `requires` clause on the plain `auto` parameter is accepted, so the hack
// spells the constraint that way. Minimal reproducer, accepted by GCC and Clang:
//   template<typename T> concept Any = true;
//   template<typename T> struct W {};
//   template<Any auto V> constexpr W<decltype(V)> k;  // fine with `template<auto V> requires Any<decltype(V)>`
//   template<auto N> struct S {};
//   template<auto N> constexpr S<N> s;
//   template<auto A> struct B {};
//   template<auto C> struct X : B<k<s<C>>> {};  // error C7601
// It broke `si::candela_`, `lumen_`, and `lux_`, whose base is `named_unit<..., kind_of<isq::..._of<C>>>`.
// Confirmed on MSVC 19.52 (`_MSC_VER` 1952) only; 19.51 accepts it. Extend the branch to a newer version
// only after that version is confirmed to have the same bug.
// UPSTREAM(msvc 1952, https://developercommunity.visualstudio.com/t/Regression-in-1952-C7601:-constraint/11188589)
#ifndef MP_UNITS_CONSTRAINED_AUTO_NTTP_HACK
#if MP_UNITS_COMP_MSVC == 1952
#define MP_UNITS_CONSTRAINED_AUTO_NTTP_HACK 1
#else
#define MP_UNITS_CONSTRAINED_AUTO_NTTP_HACK 0
#endif
#endif

// Hack for a compiler bug: GCC 16 fails to constant-evaluate a contract predicate in some valid
// contexts ("contract condition is not constant"): the precondition of a constructor called in a
// template argument, which is how a relative point origin is defined, or in the initializer of a static
// variable, which GCC tries to constant-initialize. Wrap such a precondition in
// `MP_UNITS_PRE_CONSTEVAL_HACK` and its in-body check in `MP_UNITS_EXPECTS_CONSTEVAL_HACK` (both in
// `compat_macros.h`): on GCC 16 the check moves into the body, where `MP_UNITS_PRE_BODY` evaluates it
// without a contract during constant evaluation. Use them only where the plain `MP_UNITS_PRE` fails.
// Extend the branch to a newer version only after that version is confirmed to have the same bug.
// UPSTREAM(gcc 16, none)
#ifndef MP_UNITS_CONSTEVAL_PRE_HACK
#if MP_UNITS_COMP_GCC == 16
#define MP_UNITS_CONSTEVAL_PRE_HACK 1
#else
#define MP_UNITS_CONSTEVAL_PRE_HACK 0
#endif
#endif

// Hack for compiler bugs: GCC 16 cannot compile a `pre` in the positions listed above
// `MP_UNITS_PRE_DEFERRED` in `compat_macros.h`. On GCC 16 that macro drops the precondition from the
// declaration, and `MP_UNITS_PRE_DEFERRED_COMPAT` checks it in the body.
// UPSTREAM(gcc 16, gcc#127173)
// UPSTREAM(gcc 16, none)
#ifndef MP_UNITS_PRE_DEFERRED_HACK
#if MP_UNITS_COMP_GCC && MP_UNITS_COMP_GCC <= 16
#define MP_UNITS_PRE_DEFERRED_HACK 1
#else
#define MP_UNITS_PRE_DEFERRED_HACK 0
#endif
#endif

// Hack for a compiler bug: GCC 16 rejects a `post` predicate that reads the result binding when the
// call initializes a `constexpr` variable (see `MP_UNITS_POST` in `compat_macros.h`). On GCC 16
// `MP_UNITS_POST` expands to nothing, and `MP_UNITS_POST_COMPAT` checks the postcondition in the body.
// UPSTREAM(gcc 16, gcc#125587)
#ifndef MP_UNITS_POST_HACK
#if MP_UNITS_COMP_GCC && MP_UNITS_COMP_GCC <= 16
#define MP_UNITS_POST_HACK 1
#else
#define MP_UNITS_POST_HACK 0
#endif
#endif

// Hack: before C++23 the standard library has no `std::from_range`, which the `fixed_string`
// constructor taking a range relies on. Declaring it in `namespace std` is undefined behavior
// ([namespace.std]), accepted here so that C++20 users can spell the same constructor call.
#if !defined __cpp_lib_ranges_to_container

namespace std {

struct from_range_t {
  explicit from_range_t() = default;
};
inline constexpr from_range_t from_range{};

}  // namespace std

#endif

// NOLINTEND(bugprone-reserved-identifier, cppcoreguidelines-macro-usage, bugprone-std-namespace-modification)
