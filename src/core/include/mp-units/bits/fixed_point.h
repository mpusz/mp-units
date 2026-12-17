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

#include <mp-units/bits/diagnostics.h>  // IWYU pragma: keep
#include <mp-units/bits/int_power.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/algorithm.h>
#include <mp-units/ext/type_traits.h>  // IWYU pragma: keep
#include <mp-units/framework/rounding.h>

// `double_width_int` only emulates `int128_t` on platforms without native `__int128` (notably
// MSVC).  On every other platform `int128_t` is the builtin and dwint is unused in library code
#if !defined(__SIZEOF_INT128__)
#include <mp-units/bits/double_width_int.h>
#endif

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <bit>
#include <compare>
#include <concepts>
#include <cstdint>
#include <limits>
#include <tuple>
#include <type_traits>
#endif
#endif

namespace mp_units::detail {

#if defined(__SIZEOF_INT128__)

MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_PEDANTIC

using int128_t = __int128;
using uint128_t = unsigned __int128;

// Specialize integer_rep_width_v for __int128 types.
// std::numeric_limits<__int128> is NOT available in strict mode (-std=c++20 on GCC
// without -std=gnu++20) so we cannot rely on ::digits there.
template<>
inline constexpr std::size_t integer_rep_width_v<__int128> = 128;

template<>
inline constexpr std::size_t integer_rep_width_v<unsigned __int128> = 128;

MP_UNITS_DIAGNOSTIC_POP

inline constexpr std::size_t max_native_width = 128;

#else

using int128_t = double_width_int<std::int64_t>;
using uint128_t = double_width_int<std::uint64_t>;
constexpr std::size_t max_native_width = 64;

#endif

template<typename T>
constexpr bool is_signed_v = std::is_signed_v<T>;

#if defined(__SIZEOF_INT128__)

MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_PEDANTIC

// Specialize is_signed_v for __int128 types.
// std::is_signed<__int128> = false in GCC strict mode (-std=c++20) because
// std::is_signed requires std::is_arithmetic, which is false for __int128
// in strict mode.  Hard-code the known signedness instead.
// These specializations must come after the primary is_signed_v template above.
template<>
inline constexpr bool is_signed_v<__int128> = true;

template<>
inline constexpr bool is_signed_v<unsigned __int128> = false;

MP_UNITS_DIAGNOSTIC_POP

#else

// Only needed when `double_width_int` doubles as `int128_t`; the dwint header was included
// for that purpose above.
template<typename T>
constexpr bool is_signed_v<double_width_int<T>> = double_width_int<T>::is_signed;

#endif

template<typename T>
using make_signed_t =
  conditional<!std::is_same_v<T, uint128_t>, std::make_signed<T>, std::type_identity<int128_t>>::type;

template<std::size_t N>
using min_width_uint_t =
  std::tuple_element_t<detail::max<std::size_t>(4u, std::bit_width(N) + (std::has_single_bit(N) ? 0u : 1u)) - 4u,
                       std::tuple<std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t, uint128_t>>;

template<std::size_t N>
using min_width_int_t = make_signed_t<min_width_uint_t<N>>;

// Sign-aware integer comparisons with `std::cmp_less`/`std::cmp_equal` semantics.  Written by
// hand rather than reusing the standard ones so they also work with the extended 128-bit
// integer types, which `std::cmp_*` reject in GCC's strict `-std=c++20` mode (`std::is_integral`
// is `false` for `__int128` there).  For two integers of different signedness, comparing through
// the common unsigned type would silently convert a negative value into a large positive one — the
// trap behind both `-1 < 1u` (wrongly ordered) and `-1 == 4294967295u` (wrongly equal).  See GH #703.
template<typename L, typename R>
[[nodiscard]] constexpr bool cmp_less(L lhs, R rhs)
{
  if constexpr (is_signed_v<L> == is_signed_v<R>)
    return lhs < rhs;
  else if constexpr (is_signed_v<L>)
    return lhs < 0 || static_cast<min_width_uint_t<integer_rep_width_v<L>>>(lhs) < rhs;
  else
    return rhs >= 0 && lhs < static_cast<min_width_uint_t<integer_rep_width_v<R>>>(rhs);
}

template<typename L, typename R>
[[nodiscard]] constexpr bool cmp_equal(L lhs, R rhs)
{
  if constexpr (is_signed_v<L> == is_signed_v<R>)
    return lhs == rhs;
  else if constexpr (is_signed_v<L>)
    return lhs >= 0 && static_cast<min_width_uint_t<integer_rep_width_v<L>>>(lhs) == rhs;
  else
    return rhs >= 0 && lhs == static_cast<min_width_uint_t<integer_rep_width_v<R>>>(rhs);
}

template<typename L, typename R>
[[nodiscard]] constexpr std::strong_ordering cmp_three_way(L lhs, R rhs)
{
  if (detail::cmp_less(lhs, rhs)) return std::strong_ordering::less;
  if (detail::cmp_less(rhs, lhs)) return std::strong_ordering::greater;
  return std::strong_ordering::equal;
}

template<typename T>
using double_width_int_for_t = conditional<is_signed_v<T>, min_width_int_t<integer_rep_width_v<T> * 2>,
                                           min_width_uint_t<integer_rep_width_v<T> * 2>>;

#if !defined(__SIZEOF_INT128__)
// On platforms with native `__int128` the widest type needing a double-width product is
// `int64_t`, whose double-width type is `__int128` — already handled by `double_width_int_for_t`.
// The `else` branch below is only reachable when `Lhs`/`Rhs` are themselves 128-bit, which only
// happens on MSVC where `int128_t == double_width_int<int64_t>` and `max_native_width == 64`.
template<typename Lhs, typename Rhs>
constexpr auto wide_product_of(Lhs lhs, Rhs rhs)
{
  if constexpr (integer_rep_width_v<Lhs> + integer_rep_width_v<Rhs> <= max_native_width) {
    using T = std::common_type_t<double_width_int_for_t<Lhs>, double_width_int_for_t<Rhs>>;
    return static_cast<T>(lhs) * static_cast<T>(rhs);
  } else {
    using T = double_width_int<std::common_type_t<Lhs, Rhs>>;
    return T::wide_product_of(lhs, rhs);
  }
}
#endif

// A positive real factor `M` approximated as `mantissa * 2^-shift`, with the mantissa in [2^62, 2^63], so that
// it carries 63 significant bits whatever the size of `M`. Scaling an integer of up to 64 bits is then one
// unsigned 64 x 64 -> 128-bit multiplication of its magnitude and a shift. `M` comes from a `long double`, so
// the factor is as precise as that type: 64 significant bits with the x87 `long double` of GCC and Clang on
// x86, 53 where `long double` is `double`.
//
// `T` is the type the scaled value is computed and returned in. The caller picks one wide enough for the
// result, which may be wider than the type converted from.
template<std::integral T>
  requires(integer_rep_width_v<T> <= 64)
struct fixed_point {
  // A shift of at most 126 keeps `uint128_t{1} << shift_` representable. A factor that would need a larger one is
  // below 2^-64, so it moves no `std::int64_t` value by half a unit. Its mantissa is kept at least 1 so that
  // its sign survives.
  static constexpr int max_shift = 126;

  explicit constexpr fixed_point(long double factor)
  {
    // factor * 2^shift_ lands in [2^62, 2^63). Multiplying by a power of two is exact.
    const long double low = int_power<long double>(2, 62);
    const long double high = int_power<long double>(2, 63);
    long double scaled = factor;
    while (scaled < low && shift_ < max_shift) {
      scaled *= 2;
      ++shift_;
    }
    while (scaled >= high) {
      scaled /= 2;
      --shift_;
    }
    // Round to nearest. A factor never rounds to a zero mantissa, which would lose its sign.
    // NOLINTNEXTLINE(bugprone-incorrect-roundings)
    mantissa_ = static_cast<std::uint64_t>(scaled + 0.5L);
    if (mantissa_ == 0) mantissa_ = 1;
  }

  [[nodiscard]] constexpr std::uint64_t mantissa() const { return mantissa_; }
  [[nodiscard]] constexpr int shift() const { return shift_; }

private:
  std::uint64_t mantissa_{};
  int shift_ = 0;
};

// `value * Mantissa * 2^-Shift` rounded according to `Mode`, for the factor of a `fixed_point<T>`.
//
// The magnitude is scaled, which compilers emit as a single unsigned widening multiplication, and the
// sign is applied afterwards with masks rather than a branch, because the sign depends on run-time
// data. Rounding to nearest with ties to even is symmetric, and `floor(-x) == -ceil(x)`, so a
// negative value rounds its magnitude in the mirrored direction. With a shift below 64, the fraction
// is the low word alone.
template<rounding_mode Mode, std::uint64_t Mantissa, int Shift, std::integral T>
  requires(integer_rep_width_v<T> <= 64)
[[nodiscard]] constexpr T scale_by_fixed_point(T value)
{
  const bool negative = is_signed_v<T> && value < T{0};
  const std::uint64_t sign_mask = std::uint64_t{0} - static_cast<std::uint64_t>(negative);
  const std::uint64_t abs_value = (static_cast<std::uint64_t>(value) ^ sign_mask) - sign_mask;
  const uint128_t res = static_cast<uint128_t>(abs_value) * static_cast<uint128_t>(Mantissa);
  std::uint64_t quot = 0;
  if constexpr (Shift <= 0)
    quot = static_cast<std::uint64_t>(res << static_cast<unsigned>(-Shift));
  else {
    quot = static_cast<std::uint64_t>(res >> static_cast<unsigned>(Shift));
    if constexpr (Mode != rounding_mode::truncated) {
      // whether the fraction is above, at, or below one half, and whether it is not zero
      bool above_half = false;
      bool at_half = false;
      bool inexact = false;
      if constexpr (Shift < 64) {
        constexpr std::uint64_t half = std::uint64_t{1} << (Shift - 1);
        const std::uint64_t frac = static_cast<std::uint64_t>(res) & ((half << 1) - 1u);
        above_half = frac > half;
        at_half = frac == half;
        inexact = frac != 0;
      } else {
        const uint128_t half = uint128_t{1} << static_cast<unsigned>(Shift - 1);
        const uint128_t frac = res & ((half << 1) - uint128_t{1});
        above_half = frac > half;
        at_half = frac == half;
        inexact = frac != uint128_t{0};
      }
      if constexpr (Mode == rounding_mode::rounded)
        quot += static_cast<std::uint64_t>(above_half | (at_half & ((quot & 1u) != 0)));
      else {
        // away from zero for the magnitude when the value rounds away from zero
        const bool away = (Mode == rounding_mode::rounded_up) != negative;
        quot += static_cast<std::uint64_t>(away & inexact);
      }
    }
  }
  return static_cast<T>((quot ^ sign_mask) - sign_mask);
}

}  // namespace mp_units::detail
