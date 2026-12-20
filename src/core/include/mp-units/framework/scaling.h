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
#include <mp-units/bits/diagnostics.h>
#include <mp-units/bits/fixed_point.h>
#include <mp-units/bits/int_power.h>
#include <mp-units/bits/unit_magnitude.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework/representation_concepts.h>
#include <mp-units/framework/rounding.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/ext/contracts.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <type_traits>
#include <utility>
#endif
#endif


namespace mp_units {

namespace detail {

// Not `std::in_range`, which cannot express this: its *Mandates* require both types to be standard
// or extended integer types, so a floating-point source is ill-formed (libstdc++ fires a static
// assertion in `<bits/intcmp.h>`). It answers "does this integer value fit in that integer type";
// the question here is "is this floating-point value still representable after truncation", which
// is the one that maps to the undefined behavior. The integer-to-integer case is deliberately
// `true` below, because silent wrapping is exactly what `silent_cast` promises its callers.
//
// Total, so the `silent_cast` check reads the same whether or not the pair of types can be compared
// at all. The conversion truncates first, so the bounds are those of the truncated value:
// `value < max + 1` and `value > lowest - 1`. `static_cast<From>(max)` generally is not `max`: for
// a two's-complement width beyond the digits of `From` it rounds up to the next power of two, which
// is exactly the first value that does not fit, and adding one at that magnitude is a no-op.
// `lowest` converts exactly, but `lowest - 1` may round back to `lowest` (an `int64_t` in a
// `double`), and then no value lies between the two, so `lowest` itself is accepted separately. A
// NaN fails both comparisons. `bool` is excluded because converting any finite value to it is well
// defined.
template<typename To, typename From>
[[nodiscard]] constexpr bool value_fits_in(const From& value)
{
  if constexpr (std::is_floating_point_v<From> && std::is_integral_v<To> && !std::is_same_v<To, bool>) {
    const From lowest = static_cast<From>(std::numeric_limits<To>::lowest());
    return (value > lowest - From{1} || value == lowest) &&
           value < static_cast<From>(std::numeric_limits<To>::max()) + From{1};
  } else
    return true;
}

}  // namespace detail

// The public face of `detail::value_fits_in`. `detail` is never exported, and a name that has to
// cross a module boundary belongs in `mp_units::utility`, the supported extension tier - see the
// note at the top of `utility/representation.h`. Defined here rather than there so that
// `representation.h` does not have to include this header: doing so pulled `detail::RealScalar`
// into scope alongside `utility::RealScalar` and made the unqualified name ambiguous in any
// translation unit that opens both namespaces.
namespace utility {

/**
 * Tests whether a floating-point value, truncated, fits in an integral `To`
 *
 * Converting a floating-point value to an integral type truncates it, and the conversion is
 * undefined when the truncated value is outside the range of the target, as for a NaN or an
 * infinity. This function checks that before the cast. For any other pair of types it returns
 * `true` without checking. `std::in_range` can't answer this, since it accepts integer types
 * only:
 *
 * @code{.cpp}
 * double samples = 3e9;
 * bool fits_int = utility::value_fits_in<int>(samples);              // false
 * bool fits_long_long = utility::value_fits_in<long long>(samples);  // true
 * @endcode
 *
 * Code that picks a unit prefix casts a computed order of magnitude to `int`, which is undefined
 * for a NaN or an infinity:
 *
 * @code{.cpp}
 * std::optional<int> decimal_exponent(double value)
 * {
 *   const double order = std::floor(std::log10(std::abs(value)));
 *   if (!utility::value_fits_in<int>(order)) return std::nullopt;
 *   return static_cast<int>(order);
 * }
 * @endcode
 *
 * @param value the value to convert
 * @return `false` if `value` is a floating-point value whose truncation `To` can't represent
 *
 * @tparam To the target type
 * @tparam From the type of the value
 */
MP_UNITS_EXPORT template<typename To, typename From>
[[nodiscard]] constexpr bool value_fits_in(const From& value)
{
  return ::mp_units::detail::value_fits_in<To>(value);
}

}  // namespace utility

namespace detail {

/**
 * Narrowing cast with the compiler's conversion warnings suppressed
 *
 * @tparam To    target type
 * @tparam From  source type (deduced)
 */
MP_UNITS_EXPORT template<typename To, typename From>
[[nodiscard]] constexpr To silent_cast(const From& value)
{
  // Narrowing between integral types wraps, which is well defined and is the whole point of the
  // name. A floating-point source with an integral target is different: if the truncated value is
  // not representable in `To` the cast is undefined, and `value_cast<int>(1.5e300 * m)` reaches
  // this line - `-fsanitize=float-cast-overflow` reports it here, and that sanitizer is not part of
  // `-fsanitize=undefined`. A NaN is undefined for the same reason, and the predicate rejects it
  // rather than negating to let it through, because there is no correct integer to produce.
  //
  // `_DEBUG`, and so in the body: this is on every conversion path, and a contract on a
  // declaration cannot be limited to a debug build.
  MP_UNITS_PRECONDITION_DEBUG(::mp_units::detail::value_fits_in<To>(value));
  MP_UNITS_DIAGNOSTIC_PUSH
  MP_UNITS_DIAGNOSTIC_IGNORE_CONVERSION
  MP_UNITS_DIAGNOSTIC_IGNORE_FLOAT_CONVERSION
  MP_UNITS_DIAGNOSTIC_IGNORE_INT_CONVERSION
  MP_UNITS_DIAGNOSTIC_IGNORE_SIGN_CONVERSION
  MP_UNITS_DIAGNOSTIC_IGNORE_LOSS_OF_DATA
  return static_cast<To>(value);
  MP_UNITS_DIAGNOSTIC_POP
}

template<typename T>
inline constexpr bool treat_as_integral = !treat_as_floating_point<T>;

// A zero and a one of the same type as the value passed in, derived from that value instead of from
// the `representation_values` customization point. The types the scaling arithmetic runs in are
// widened or otherwise derived from the operands, so they are never the representation type a caller
// named and no constraint could speak about them. Subtracting a value from itself is exactly zero and
// dividing it by itself is exactly one, so these ask nothing of a type beyond the arithmetic
// `RealScalar` already mandates.
template<typename T>
[[nodiscard]] constexpr T get_zero(const T& value)
{
  return value - value;
}

template<typename T>
// Deferred reason 4: reached from `div_round` during constant evaluation.
[[nodiscard]] constexpr T get_one(const T& value) MP_UNITS_PRE_DEFERRED(value != get_zero(value))
{
  MP_UNITS_PRE_DEFERRED_COMPAT(value != get_zero(value));
  return value / value;
}

/**
 * Integer division with the quotient rounded according to @c Mode
 */
template<rounding_mode Mode, typename T, typename D>
// Deferred reason 2: deduced return type. The `auto` is load-bearing - the quotient type is derived
// from the operands.
[[nodiscard]] constexpr auto div_round(const T& dividend, const D& divisor)
  MP_UNITS_PRE_DEFERRED(divisor > get_zero(divisor))  // unit magnitude denominators are always positive
{
  MP_UNITS_PRE_DEFERRED_COMPAT(divisor > get_zero(divisor));
  using quot_type = MP_UNITS_NONCONST_TYPE(dividend / divisor);
  const quot_type quot = dividend / divisor;
  if constexpr (Mode == rounding_mode::truncated)
    return quot;
  else {
    // named `step` rather than `one`, which would shadow the `mp_units::one` unit (MSVC C4459)
    const quot_type step = get_one(divisor);
    const quot_type two_steps = step + step;
    // `%` lets the compiler share work with the division it has already emitted, which measures as
    // a couple of instructions fewer on some compilers (GCC produces the same code either way).
    // `%` is optional for a `RealScalar` though, so the subtraction stays as the general form: it
    // needs only the arithmetic the concept mandates, which is what the emulated 128-bit integer
    // and any other representation type without `%` rely on.
    const auto rem = [&] {
      if constexpr (requires { dividend % divisor; })
        return dividend % divisor;
      else
        return dividend - quot * divisor;
    }();
    using rem_type = MP_UNITS_NONCONST_TYPE(rem);
    const rem_type no_rem = get_zero(rem);
    if constexpr (Mode == rounding_mode::rounded_down)
      return rem < no_rem ? quot - step : quot;
    else if constexpr (Mode == rounding_mode::rounded_up)
      return rem > no_rem ? quot + step : quot;
    else {  // rounding_mode::rounded (to nearest, ties to even)
      const auto abs_rem = rem < no_rem ? rem_type{-rem} : rem;
      // `abs_rem > divisor / 2` rephrased as `abs_rem > divisor - abs_rem` to stay exact for
      // odd divisors, and with subtraction instead of `2 * abs_rem` to avoid overflow
      const auto complement = divisor - abs_rem;
      const bool is_odd = quot - (quot / two_steps) * two_steps != get_zero(quot);
      if (abs_rem > complement || (abs_rem == complement && is_odd)) return rem < no_rem ? quot - step : quot + step;
      return quot;
    }
  }
}

/**
 * Rounds a floating-point value to an integral value according to @c Mode
 *
 * Hand-rolled rather than delegating to `std::trunc`/`std::floor`/`std::ceil`, which lower to
 * a single hardware instruction but are not usable in constant expressions before C++23 and are not
 * guaranteed to exist at all in a freestanding build. `std::nearbyint` would not do for the
 * round-half-to-even mode either: it honors the dynamic rounding mode, while the policy is specified
 * as ties-to-even.
 */
template<rounding_mode Mode, std::floating_point T>
  requires(std::numeric_limits<T>::digits <= 128)
[[nodiscard]] constexpr T round_fp(T value)
{
  // in an IEEE format, all values with a magnitude at or above this threshold are integral (their ULP
  // is >= 1), and every value below it fits into `whole_int`: 2^63 for a type of up to 64 digits, and
  // 2^127 for a wider one such as `std::float128_t`
  using whole_int = conditional<(std::numeric_limits<T>::digits <= 64), std::int64_t, int128_t>;
  constexpr T integral_threshold = int_power<T>(2, std::numeric_limits<T>::digits - 1);
  if (!(value < integral_threshold && value > -integral_threshold)) return value;
  // `whole` and `lower` rather than `trunc` and `floor`, which would shadow the `mp_units::floor`
  // and `std::trunc`/`std::floor` function templates (MSVC C4459)
  const T whole = static_cast<T>(static_cast<whole_int>(value));
  if constexpr (Mode == rounding_mode::truncated)
    return whole;
  else if constexpr (Mode == rounding_mode::rounded_down)
    return whole > value ? whole - T{1} : whole;
  else if constexpr (Mode == rounding_mode::rounded_up)
    return whole < value ? whole + T{1} : whole;
  else {  // rounding_mode::rounded (to nearest, ties to even)
    const T lower = whole > value ? whole - T{1} : whole;
    const T frac = value - lower;
    if (frac > T{0.5}) return lower + T{1};
    if (frac < T{0.5}) return lower;
    const bool is_odd = static_cast<T>(static_cast<whole_int>(lower / T{2})) * T{2} != lower;
    return is_odd ? lower + T{1} : lower;
  }
}

// `true` if `To` and `From` are standard floating-point types and `To` has more digits
template<typename To, typename From>
constexpr bool more_precise_floating_point = std::floating_point<To> && std::floating_point<From> &&
                                             (std::numeric_limits<To>::digits > std::numeric_limits<From>::digits);

// `true` if the numerator and the denominator of the rational magnitude M are both exact in `T`
// `true` if `value`, an integer read in `long double`, is exact in a floating-point type of `digits`
// binary digits: it is at most 2^digits, and the `long double` holds it exactly as long as that is at
// most 2^64. A plain function, so that no conversion instantiates it.
[[nodiscard]] consteval bool exact_integer_in(long double value, int digits)
{
  long double limit = 1.0L;
  for (int i = digits < 64 ? digits : 64; i > 0; --i) limit *= 2;
  return !(value > limit);
}

// Exported only so that `utility::uncertain`, which scales itself, can scale its parts exactly as
// the library would from its module.
MP_UNITS_EXPORT template<auto M, typename T>
[[nodiscard]] constexpr auto scale_fp(const T& v)
{
  using element_t = value_type_t<T>;
  static_assert(treat_as_floating_point<element_t>);
  if constexpr (is_integral(pow<-1>(M)) && !is_integral(M) && std::floating_point<element_t>) {
    // M has an integral inverse (pure divisor).  For built-in floating-point element
    // types prefer division over multiplication to avoid the rounding errors introduced
    // by 1/x in floating-point.
    //
    // This optimization is restricted to std::floating_point because user-defined
    // floating-point-like representation types (treat_as_floating_point but not
    // std::floating_point, e.g. cnl::scaled_integer used as a fixed-point real) may
    // have a representable range much smaller than the divisor itself (e.g. converting
    // 100 into scaled_integer<int, power<-25>> would shift it left by 25 bits and
    // overflow int, breaking constexpr evaluation).  For such types the multiplier
    // path below is safer: the reciprocal is a small fraction that fits comfortably
    // in the wrapper's representable range.
    constexpr element_t div = detail::silent_cast<element_t>(get_value<long double>(pow<-1>(M)));
    return v / div;
  } else if constexpr (std::floating_point<element_t> && !is_integral(M)) {
    // nested rather than one more `&&`: a condition instantiates every operand it names
    if constexpr (!is_rational(M) || !(get_value<long double>(M) > 0)) {
      constexpr element_t ratio = detail::silent_cast<element_t>(get_value<long double>(M));
      return v * ratio;
    } else {
      // a rational factor's terms, read without forming the numerator and the denominator magnitudes
      constexpr ratio_terms<long double> terms = get_ratio_terms<long double>(M);
      if constexpr (!exact_integer_in(terms.num, std::numeric_limits<element_t>::digits) ||
                    !exact_integer_in(terms.den, std::numeric_limits<element_t>::digits)) {
        constexpr element_t ratio = detail::silent_cast<element_t>(get_value<long double>(M));
        return v * ratio;
      } else {
        // M is p/q with neither a whole number nor the inverse of one (1609344 m are exactly 1000 mi,
        // a factor of 125/201168). `v * p / q` rounds the division only, as `std::chrono::duration_cast`
        // does, and so gives the correctly rounded result wherever `v * p` is exact and finite.
        // Multiplying by the rounded ratio would round twice and can miss a whole number that is the
        // exact result.
        constexpr auto num = static_cast<element_t>(terms.num);
        constexpr auto den = static_cast<element_t>(terms.den);
        return v * num / den;
      }
    }
  } else {
    constexpr element_t ratio = detail::silent_cast<element_t>(get_value<long double>(M));
    return v * ratio;
  }
}

template<typename T>
constexpr decltype(auto) as_element(const T& value)
{
  if constexpr (std::convertible_to<T, value_type_t<T>>)
    return static_cast<value_type_t<T>>(value);
  else
    return value;
}

// A standard integral type other than `bool` of at most 64 bits. The integer scaling below is written for
// these directly, in their own width or in a 64-bit intermediate, so that a factor small enough for that
// avoids a 128-bit division, which compilers emit as a library call such as `__divti3`.
template<typename T>
concept NarrowStdInteger = std::integral<T> && !std::is_same_v<T, bool> && (sizeof(T) <= sizeof(std::int64_t));

// The type the integer scaling of a `From` into a `To` computes in: the wider of the two, with the signedness
// of `From` when that is the one widened, so that a negative value wraps into an unsigned destination
template<typename From, typename To>
using integer_scaling_t =
  conditional<!NarrowStdInteger<To> || sizeof(To) <= sizeof(From), std::type_identity<From>,
              conditional<std::is_signed_v<From>, std::make_signed<To>, std::type_identity<To>>>::type;

// `quot` and `rem` are the quotient truncated towards zero and the remainder of a division by `div`;
// returns the quotient rounded according to `Mode`. The divisor is an argument rather than a template
// parameter, so that conversions by different factors share an instantiation. After inlining, the
// compiler still sees a constant.
template<rounding_mode Mode, typename T>
[[nodiscard]] constexpr T round_truncated_quotient(T quot, T rem, [[maybe_unused]] T div)
{
  // the adjustments are formed from comparisons rather than branched on, because the rounding direction
  // depends on run-time data
  if constexpr (Mode == rounding_mode::truncated)
    return quot;
  else if constexpr (Mode == rounding_mode::rounded_down) {
    if constexpr (std::is_signed_v<T>)
      return T(quot - T(rem < 0));
    else
      return quot;
  } else if constexpr (Mode == rounding_mode::rounded_up)
    return T(quot + T(rem > 0));
  else {  // rounding_mode::rounded (to nearest, ties to even)
    T abs_rem = rem;
    if constexpr (std::is_signed_v<T>)
      if (rem < 0) abs_rem = T(-rem);
    // `abs_rem > div / 2` as `abs_rem > div - abs_rem`, exact for an odd `div`
    const T complement = T(div - abs_rem);
    const bool away = (abs_rem > complement) | ((abs_rem == complement) & ((quot & 1) != 0));
    if constexpr (std::is_signed_v<T>)
      return T(quot + (rem < 0 ? T(-T(away)) : T(away)));
    else
      return T(quot + T(away));
  }
}

// `quot_floor` and `frac` are the quotient rounded towards negative infinity and the remainder, in
// [0, div), of a division by `div`, and `negative` tells whether the exact quotient is below zero;
// returns the quotient rounded according to `Mode`. `quot_floor` may have wrapped on the way, so the
// sign is passed in rather than read from it, and the increment wraps too, as the narrowing of a
// result that does not fit does.
template<rounding_mode Mode, typename T, typename F>
[[nodiscard]] constexpr T round_floored_quotient(T quot_floor, F frac, [[maybe_unused]] F div,
                                                 [[maybe_unused]] bool negative)
{
  bool step = false;
  if constexpr (Mode == rounding_mode::rounded_up)
    step = frac != 0;
  else if constexpr (Mode == rounding_mode::truncated)
    step = (frac != 0) & negative;
  else if constexpr (Mode == rounding_mode::rounded) {  // to nearest, ties to even
    const F complement = div - frac;
    step = (frac > complement) | ((frac == complement) & ((quot_floor & 1) != 0));
  }
  return static_cast<T>(static_cast<std::make_unsigned_t<T>>(quot_floor) + static_cast<unsigned>(step));
}

// The smallest integer `v` for which `v * Mul + Add` is not negative, `ceil(-Add / Mul)`: comparing a
// value against it gives the sign of the exact scaled value without forming it
[[nodiscard]] consteval std::intmax_t non_negative_threshold(std::uintmax_t mul_term, std::intmax_t add_term)
{
  // -add_term is representable: `narrow_integer_strategy` bounds it by the maximum of `std::int64_t`
  const std::intmax_t neg_add = -add_term;
  if (mul_term > static_cast<std::uintmax_t>(std::numeric_limits<std::intmax_t>::max())) return neg_add > 0 ? 1 : 0;
  const auto mul = static_cast<std::intmax_t>(mul_term);
  const std::intmax_t quot = neg_add / mul;
  return quot + (neg_add % mul > 0 ? 1 : 0);
}

// How `scale_narrow_integer` computes `(value * Mul + Add) / Div` in `C`, or 0 when no way below is exact.
// Every intermediate that is not allowed to wrap is shown here to fit in `std::int64_t`.
//   1: `Div` divides `Mul`: `value * (Mul / Div)` plus the whole part of `Add / Div`, with the
//      fractional part of `Add / Div` a constant (a plain multiplication when `Add` is zero)
//   2: a pure divisor: one division of `value`, which never leaves its own type
//   3: a value of up to 32 bits: the numerator formed exactly in `std::int64_t`, then divided once
//   4: `value` split into `quot * Div + rem` first, so that only `rem * Mul + Add` is divided
// A plain function of the terms and of the properties of `C`, so that no conversion instantiates it.
[[nodiscard]] consteval int narrow_integer_strategy(std::uintmax_t mul, std::intmax_t add, std::uintmax_t div,
                                                    std::size_t size, std::uintmax_t max_abs_value,
                                                    std::uintmax_t promoted_max)
{
  constexpr auto int64_max = static_cast<std::uintmax_t>(std::numeric_limits<std::int64_t>::max());
  const std::uintmax_t abs_add =
    add < 0 ? static_cast<std::uintmax_t>(-(add + 1)) + 1u : static_cast<std::uintmax_t>(add);
  if (mul == 0 || div == 0 || div > int64_max || abs_add > int64_max) return 0;
  if (mul % div == 0) return 1;
  if (mul == 1 && add == 0 && div <= promoted_max) return 2;
  if (size <= sizeof(std::int32_t) && mul <= (int64_max - abs_add) / max_abs_value) return 3;
  if (div <= promoted_max && div - 1 <= (int64_max - abs_add) / mul) return 4;
  return 0;
}

// `narrow_integer_strategy` for a value of type `C`
template<std::uintmax_t Mul, std::intmax_t Add, std::uintmax_t Div, typename C>
inline constexpr int narrow_integer_strategy_for =
  narrow_integer_strategy(Mul, Add, Div, sizeof(C),
                          std::is_signed_v<C> ? static_cast<std::uintmax_t>(std::numeric_limits<C>::max()) + 1u
                                              : static_cast<std::uintmax_t>(std::numeric_limits<C>::max()),
                          static_cast<std::uintmax_t>(std::numeric_limits<decltype(+C{})>::max()));

// `(value * Mul + Add) / Div` rounded once according to `Mode`, for a strategy that
// `narrow_integer_strategy` found. A result that does not fit `C` wraps.
template<std::uintmax_t Mul, std::intmax_t Add, std::uintmax_t Div, rounding_mode Mode, NarrowStdInteger C>
[[nodiscard]] constexpr C scale_narrow_integer(C value)
{
  constexpr int strategy = narrow_integer_strategy_for<Mul, Add, Div, C>;
  using promoted = decltype(+value);
  // the products that may only overflow when the result does not fit wrap in the unsigned type instead
  using wrapping = std::make_unsigned_t<promoted>;
  // a `constexpr` variable rather than the call in place: in this function template Clang 16 can emit
  // an immediate invocation inside a run-time expression as a call to a function it never defines
  [[maybe_unused]] constexpr std::intmax_t threshold = non_negative_threshold(Mul, Add);
  if constexpr (strategy == 1) {
    constexpr auto div = static_cast<std::intmax_t>(Div);
    constexpr std::intmax_t add_quot = Add / div - (Add % div < 0 ? 1 : 0);
    constexpr std::intmax_t add_rem = Add - (add_quot * div);
    const auto quot_floor = static_cast<C>((static_cast<wrapping>(value) * static_cast<wrapping>(Mul / Div)) +
                                           static_cast<wrapping>(add_quot));
    return round_floored_quotient<Mode>(quot_floor, add_rem, div, std::cmp_less(value, threshold));
  } else if constexpr (strategy == 2) {
    constexpr auto div = static_cast<promoted>(Div);
    return static_cast<C>(
      round_truncated_quotient<Mode>(static_cast<promoted>(value / div), static_cast<promoted>(value % div), div));
  } else if constexpr (strategy == 3) {
    constexpr auto div = static_cast<std::int64_t>(Div);
    const std::int64_t num =
      (static_cast<std::int64_t>(value) * static_cast<std::int64_t>(Mul)) + static_cast<std::int64_t>(Add);
    return static_cast<C>(round_truncated_quotient<Mode>(num / div, num % div, div));
  } else {
    static_assert(strategy == 4);
    constexpr auto div = static_cast<promoted>(Div);
    constexpr auto div64 = static_cast<std::int64_t>(Div);
    const promoted quot = value / div;
    const std::int64_t tail =
      (static_cast<std::int64_t>(value % div) * static_cast<std::int64_t>(Mul)) + static_cast<std::int64_t>(Add);
    std::int64_t tail_quot = tail / div64;
    std::int64_t tail_rem = tail % div64;
    if (tail_rem < 0) {
      --tail_quot;
      tail_rem += div64;
    }
    const auto quot_floor =
      static_cast<C>((static_cast<wrapping>(quot) * static_cast<wrapping>(Mul)) + static_cast<wrapping>(tail_quot));
    return round_floored_quotient<Mode>(quot_floor, tail_rem, div64, std::cmp_less(value, threshold));
  }
}

// `value` as `T`, which has to hold it
template<typename T>
[[nodiscard]] consteval T integer_constant_as(std::uintmax_t value)
{
  if constexpr (integer_rep_width_v<T> <= 64)
    if (!std::in_range<T>(value)) std::abort();  // the constant does not fit the scaling type
  return static_cast<T>(value);
}

template<typename T>
[[nodiscard]] consteval T integer_constant_as(std::intmax_t value)
{
  if constexpr (integer_rep_width_v<T> <= 64)
    if (!std::in_range<T>(value)) std::abort();  // the constant does not fit the scaling type
  // through the integer of the signedness of `T`: an unsigned `double_width_int` (MSVC) converts from no
  // signed integer and would take its `long double` constructor
  using same_signedness = conditional<is_signed_v<T>, std::intmax_t, std::uintmax_t>;
  return static_cast<T>(static_cast<same_signedness>(value));
}

// `(value * Mul + Add) / Div` rounded according to `Mode` through the operators of `T` and a factor of
// `wider_int_for` its element type. This is the path for a wrapper (`safe_int` checks the arithmetic,
// `cartesian_vector` applies it element-wise) and for a 128-bit integer.
template<std::uintmax_t Mul, std::intmax_t Add, std::uintmax_t Div, rounding_mode Mode, typename T>
[[nodiscard]] constexpr auto scale_wider_integer(const T& value)
{
  using wider_t = wider_int_for<value_type_t<T>>;
  // `constexpr` variables rather than the calls in place, for Clang 16 (see `scale_narrow_integer`)
  constexpr wider_t mul = integer_constant_as<wider_t>(Mul);
  [[maybe_unused]] constexpr wider_t add = integer_constant_as<wider_t>(Add);
  [[maybe_unused]] constexpr wider_t div = integer_constant_as<wider_t>(Div);
  // the product is formed also for a factor of one: it is what widens a wrapper (`safe_int<int>` times
  // `std::int64_t` is a `safe_int<std::int64_t>`), which the destination may need to be constructed from
  const auto scaled_numerator = [&] {
    if constexpr (Add == 0)
      return value * mul;
    else
      return value * mul + add;
  };
  if constexpr (Div == 1)
    return scaled_numerator();
  else if constexpr (Mul == 1 && Add == 0)
    return div_round<Mode>(value, div);
  else
    return div_round<Mode>(scaled_numerator(), div);
}

// `(value * Mul + Add) / Div` rounded once according to `Mode`, computed in a type that holds the result
// in `To`: for a number this is the conversion of a unit (`Add` is zero) and of the origin of a point
template<std::uintmax_t Mul, std::intmax_t Add, std::uintmax_t Div, rounding_mode Mode, typename To, typename T>
[[nodiscard]] constexpr auto scale_affine_integer(const T& value)
{
  if constexpr (NarrowStdInteger<T> && NarrowStdInteger<To>) {
    using compute_t = integer_scaling_t<T, To>;
    if constexpr (narrow_integer_strategy_for<Mul, Add, Div, compute_t> != 0)
      return scale_narrow_integer<Mul, Add, Div, Mode>(static_cast<compute_t>(value));
    else {
      // a factor too large for every 64-bit way: `value * Mul + Add` is below 2^127 in magnitude for
      // any 64-bit value, so it is formed in 128 bits, where `wider_int_for` the type itself (64 bits
      // for a 32-bit value) could overflow
      using wide_t = conditional<std::is_signed_v<compute_t>, int128_t, uint128_t>;
      return scale_wider_integer<Mul, Add, Div, Mode>(static_cast<wide_t>(static_cast<compute_t>(value)));
    }
  } else
    return scale_wider_integer<Mul, Add, Div, Mode>(value);
}

// M has irrational factors (e.g. π): a fixed-point approximation of M scales a plain integer, in a type
// wide enough for the result (`irrational_scaling_of_integer_wrapper` rejects a wrapper that does not
// convert to its element type)
template<auto M, rounding_mode Mode, typename To, typename T>
[[nodiscard]] constexpr auto scale_int_irrationally(const T& v)
{
  using compute_t = integer_scaling_t<value_type_t<T>, value_type_t<To>>;
  constexpr auto ratio = fixed_point<compute_t>(get_value<long double>(M));
  return scale_by_fixed_point<Mode, ratio.mantissa(), ratio.shift()>(static_cast<compute_t>(as_element(v)));
}

// `product / d` rounded according to `Mode`, where `|product| < d`: the quotient is zero, and the result is
// zero or a step towards `product`. Rounding to the nearest takes the step when `2 * |product| > d`, that is
// when `|product|` exceeds `half`, the floor of `d / 2`, and never when `half` is beyond the type of `product`.
template<rounding_mode Mode, typename X, typename H>
[[nodiscard]] constexpr X round_zero_quotient(const X& product, [[maybe_unused]] const std::optional<H>& half)
{
  const X nil = get_zero(product);
  if constexpr (Mode == rounding_mode::truncated)
    return nil;
  else {
    constexpr bool is_signed = std::numeric_limits<value_type_t<X>>::is_signed;
    bool up = false;
    bool down = false;
    if constexpr (Mode == rounding_mode::rounded_up)
      up = product > nil;
    else if constexpr (Mode == rounding_mode::rounded_down) {
      if constexpr (is_signed) down = product < nil;
    } else if (half.has_value()) {  // rounding_mode::rounded
      up = product > *half;
      if constexpr (is_signed) down = product < -*half;
    }
    if (up) return get_one(product);
    if (down) return nil - get_one(product);
    return nil;
  }
}

// M is rational, and its numerator or its denominator is too large for the type the other paths of
// `scale_int` read it in. A standard integer is scaled in 128 bits, where its product with a numerator
// below 2^64 is exact, and a wrapper by its own operators with a factor of `wider_int_for` its element
// type. A denominator beyond that type exceeds `|value * numerator|`, so the quotient is zero. The product
// reaches the lowest value of a signed type, one further from zero than the highest, only with a
// numerator that is a power of two above one, as `value` is narrower: the denominator is then odd and
// still above it.
template<auto M, rounding_mode Mode, typename T>
[[nodiscard]] constexpr auto scale_int_by_large_terms(const T& value)
{
  using work_t = conditional<NarrowStdInteger<T>, conditional<std::is_signed_v<T>, int128_t, uint128_t>,
                             wider_int_for<value_type_t<T>>>;
  constexpr work_t num = get_value<work_t>(numerator(M));
  const auto product = [&] {
    if constexpr (NarrowStdInteger<T>)
      return static_cast<work_t>(value) * num;
    else
      return value * num;
  }();
  constexpr auto den = try_get_value<work_t>(denominator(M));
  if constexpr (den.has_value())
    return div_round<Mode>(product, *den);
  else
    return round_zero_quotient<Mode>(product, half_value_of<work_t, decltype(denominator(M))>);
}

template<auto M, rounding_mode Mode, typename To, typename T>
[[nodiscard]] constexpr auto scale_int(const T& v)
{
  using element_t = value_type_t<T>;
  static_assert(treat_as_integral<element_t>);
  using wider_t = wider_int_for<element_t>;
  if constexpr (sizeof(wider_t) > sizeof(std::uintmax_t)) {
    // A 64-bit value: `wider_t` has 128 bits, and where `__int128` is missing (MSVC) it is a
    // `double_width_int`, in which `get_value` fails for an unsigned element. The terms are read in
    // `std::uintmax_t`, which holds them for any factor below 2^64, and only a larger one in `wider_t`.
    if constexpr (!is_rational(M))
      return scale_int_irrationally<M, Mode, To>(v);
    else {
      constexpr auto num = try_get_value<std::uintmax_t>(numerator(M));
      constexpr auto den = try_get_value<std::uintmax_t>(denominator(M));
      if constexpr (num.has_value() && den.has_value())
        return scale_affine_integer<*num, 0, *den, Mode, To>(v);
      else
        return scale_int_by_large_terms<M, Mode>(v);
    }
  }
  // The terms of the factor are read in `wider_t`, here at most 64 bits, as the value of M itself, of
  // its inverse, or of its numerator and denominator, whichever is integral, so that only a ratio of two
  // integers pays for splitting M.
  else if constexpr (is_integral(M))
    return scale_affine_integer<static_cast<std::uintmax_t>(get_value<wider_t>(M)), 0, 1, Mode, To>(v);
  else if constexpr (is_rational(M) && !magnitude_value_representable<wider_t, decltype(denominator(M))>)
    return scale_int_by_large_terms<M, Mode>(v);
  else if constexpr (is_integral(pow<-1>(M)))
    return scale_affine_integer<1, 0, static_cast<std::uintmax_t>(get_value<wider_t>(pow<-1>(M))), Mode, To>(v);
  else if constexpr (is_rational(M))
    return scale_affine_integer<static_cast<std::uintmax_t>(get_value<wider_t>(numerator(M))), 0,
                                static_cast<std::uintmax_t>(get_value<wider_t>(denominator(M))), Mode, To>(v);
  else
    return scale_int_irrationally<M, Mode, To>(v);
}

// `true` if scaling a `From` into a `To` by an irrational M would reach the integer path with a
// wrapper that does not convert to its integral element type: the fixed-point approximation of M
// scales a plain integer only. A constraint rather than an assertion in the scaling, so that a
// conversion asking for it is rejected where it is written.
template<typename From, typename To>
constexpr bool integer_wrapper_without_element =
  !std::convertible_to<From, value_type_t<From>> && !UsesUnitMagnitudeAwareScaling<From> &&
  !UsesFloatingPointScaling<From> && !UsesFloatingPointScaling<To>;

template<typename From, typename To, UnitMagnitude auto M>
[[nodiscard]] consteval bool irrational_scaling_of_integer_wrapper()
{
  // the type check comes first, so that a plain number never instantiates anything for M
  if constexpr (!integer_wrapper_without_element<From, To>)
    return false;
  else
    return !is_rational(M);
}

// `-v`, except that a signed integer wraps where `-v` overflows, as for `-1` times the lowest
// value, the way a result too large for a positive factor wraps when it is narrowed
template<typename T>
[[nodiscard]] constexpr T wrapping_negate(const T& value)
{
  if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
    using U = std::make_unsigned_t<T>;
    return static_cast<T>(static_cast<U>(U{} - static_cast<U>(value)));
  } else
    return -value;
}

template<typename To, rounding_mode Mode, UnitMagnitude M, typename From>
  requires UnitMagnitudeScalable<From>
[[nodiscard]] constexpr auto scale_impl(M m, const From& value)
{
  if constexpr (!std::is_same_v<From, To> && requires(const To& converted) {
                  static_cast<To>(value);
                  converted * m;
                }) {
    // The destination type scales itself, so the value is converted first: a factor that carries
    // an uncertainty reaches a type that can hold it even when the source can't.
    static_assert(Mode == rounding_mode::truncated,
                  "Rounding policies are not supported for representation types providing "
                  "a custom operator*(T, UnitMagnitude) scaling");
    return static_cast<To>(value) * m;
  } else if constexpr (requires { value * m; }) {
    // Type provides magnitude-aware scaling via operator*(T, UnitMagnitude).
    // The customization point has no way to communicate a rounding mode, so only the
    // status-quo truncating semantics may reach it (guaranteed by the public API constraints).
    static_assert(Mode == rounding_mode::truncated,
                  "Rounding policies are not supported for representation types providing "
                  "a custom operator*(T, UnitMagnitude) scaling");
    return value * m;
  } else if constexpr (UsesFloatingPointScaling<From> || UsesFloatingPointScaling<To>) {
    // Floating-point path — handles both plain arithmetic types and wrappers.
    // Uses the type's own operator* / operator/ (element-wise for wrappers).
    // Convert to To first when:
    //  - From is integral (e.g. int → double): scaling must happen in FP space;
    //  - To is the more precise floating-point type (e.g. float → double): scaling in the
    //    source type would round the result to its precision, as `std::chrono::duration_cast`
    //    avoids by computing in the common type; or
    //  - the FP element type is not std::floating_point (e.g. a fixed-point wrapper
    //    like cnl::scaled_integer used as a real number): the wrapper's own
    //    operator* may produce a different, more-precise type whose conversion to
    //    To could overflow the wrapper's narrow rep (e.g. scaled_integer<int,P<-25>>
    //    times itself yields P<-50>, which cannot be downshifted to P<-15> within
    //    a 32-bit int).  Converting to To first keeps all arithmetic in To's type.
    using from_element = value_type_t<From>;
    using to_element = value_type_t<To>;
    const auto scaled = [&] {
      if constexpr (treat_as_integral<from_element> || !std::floating_point<from_element> ||
                    more_precise_floating_point<to_element, from_element>)
        return scale_fp<M{}>(static_cast<To>(value));
      else
        return scale_fp<M{}>(value);
    }();
    // A floating-point destination represents the scaled value with at most half ULP error
    // (`rounded` semantics, the only policy valid for it), so rounding applies only when the
    // destination is integral and a mode other than the `silent_cast` truncation is requested.
    if constexpr (Mode == rounding_mode::truncated || !treat_as_integral<value_type_t<To>>)
      return silent_cast<To>(scaled);
    else
      return silent_cast<To>(round_fp<Mode>(scaled));
  } else {
    // Integer arithmetic path (UsesIntegerScaling) — handles plain arithmetic types,
    // wrappers (safe_int), and containers (cartesian_vector<int>) alike.
    // A plain integer is scaled exactly in 64-bit arithmetic wherever that suffices
    // (see narrow_integer_strategy). A wrapper uses its own operator* / operator/
    // (safe_int's overflow checks, cartesian_vector's element-wise operations) with a
    // factor of `wider_int_for` its element type, which propagates through them.
    // static_cast<To> triggers the wrapper's checked narrowing constructor when needed.
    // The terms of a factor are read as unsigned integers, so a negative factor scales by its
    // absolute value, rounded the mirrored way, and the result is negated.
    if constexpr (magnitude_is_positive<M{}>)
      return static_cast<To>(scale_int<M{}, Mode, To>(value));
    else
      return static_cast<To>(wrapping_negate(scale_int<abs_magnitude(M{}), mirrored_rounding_mode<Mode>, To>(value)));
  }
}

}  // namespace detail

/**
 * Multiplies a value by a unit magnitude, for a result of type `To`
 *
 * This is the scaling step of a unit conversion. A representation type that defines its own
 * `operator*(T, UnitMagnitude)` can call it on its underlying value to reuse the library's
 * arithmetic.
 *
 * When `value * m` is well-formed, the result is that product, and its type may differ from
 * `To`. A representation with bounds may return a type whose bounds are scaled too.
 * Otherwise the library's own floating-point or integer arithmetic computes the product and
 * returns a `To`, with an integral result truncated towards zero.
 *
 * @code{.cpp}
 * int length_in_km = scale_by_magnitude<int>(mag_ratio<1, 1000>, 1999);  // 1
 * @endcode
 *
 * A representation type that keeps a variance next to its value has to scale the variance by the
 * square of the conversion factor:
 *
 * @code{.cpp}
 * struct estimate {
 *   double mean;
 *   double variance;
 *
 *   // ... the arithmetic and comparison operators of a representation type ...
 *
 *   // called by the library during a unit conversion, with the conversion factor
 *   template<UnitMagnitude M>
 *   friend constexpr estimate operator*(const estimate& lhs, M factor)
 *   {
 *     return {scale_by_magnitude<double>(factor, lhs.mean),
 *             scale_by_magnitude<double>(factor * factor, lhs.variance)};
 *   }
 * };
 * @endcode
 *
 * @param m the magnitude
 * @param value the value to scale
 * @return `value * m`
 *
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#unit-magnitude-aware-scaling)
 * for a representation type that scales its own bounds
 */
MP_UNITS_EXPORT template<typename To, UnitMagnitude M, typename From>
  requires detail::UnitMagnitudeScalable<From> && (std::convertible_to<From, detail::value_type_t<From>> ||
                                                   !detail::irrational_scaling_of_integer_wrapper<From, To, M{}>())
[[nodiscard]] constexpr auto scale_by_magnitude(M m, const From& value)
{
  return detail::scale_impl<To, detail::rounding_mode::truncated>(m, value);
}

/**
 * Multiplies a value by a unit magnitude and rounds the result to `To` according to a policy
 *
 * It scales like the overload without a policy, and rounds an integral result as the policy
 * states instead of truncating it. For a floating-point `To` the policy has no effect. For a
 * representation type that defines its own `operator*(T, UnitMagnitude)`, any policy but
 * @ref truncated is a compile error because that operator has no way to receive one.
 *
 * @code{.cpp}
 * int length_in_km = scale_by_magnitude<int>(mag_ratio<1, 1000>, 1999, rounded);  // 2
 * @endcode
 *
 * A representation type that always rounds in its own way keeps the policy in its type and
 * passes it on when the library scales it:
 *
 * @code{.cpp}
 * // a meter reading that a unit conversion rounds to the nearest whole unit, as billing requires
 * template<typename Policy>
 * struct rounding_count {
 *   std::int64_t value;
 *
 *   // ... the arithmetic and comparison operators of a representation type ...
 *
 *   template<UnitMagnitude M>
 *   friend constexpr rounding_count operator*(rounding_count count, M factor)
 *   {
 *     return {scale_by_magnitude<std::int64_t>(factor, count.value, Policy{})};
 *   }
 * };
 * @endcode
 *
 * @param m the magnitude
 * @param value the value to scale
 * @return `value * m`, rounded as the policy states
 *
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) for what
 * each policy does
 */
MP_UNITS_EXPORT template<typename To, UnitMagnitude M, typename From, detail::RoundingPolicy Policy>
  requires detail::UnitMagnitudeScalable<From> &&
           (std::convertible_to<From, detail::value_type_t<From>> ||
            !detail::irrational_scaling_of_integer_wrapper<From, To, M{}>()) &&
           (std::is_same_v<Policy, truncated_t> ||
            (!detail::UsesUnitMagnitudeAwareScaling<From> && !detail::UsesUnitMagnitudeAwareScaling<To>))
[[nodiscard]] constexpr auto scale_by_magnitude(M m, const From& value, Policy)
{
  return detail::scale_impl<To, detail::rounding_mode_of<Policy>>(m, value);
}

/**
 * The former name of @ref scale_by_magnitude.
 */
MP_UNITS_EXPORT template<typename To, UnitMagnitude M, typename From>
  requires detail::UnitMagnitudeScalable<From> && (std::convertible_to<From, detail::value_type_t<From>> ||
                                                   !detail::irrational_scaling_of_integer_wrapper<From, To, M{}>())
[[deprecated("2.6.0: Use `scale_by_magnitude` instead")]] [[nodiscard]] constexpr auto scale(M m, const From& value)
{
  return ::mp_units::scale_by_magnitude<To>(m, value);
}

/**
 * The former name of @ref scale_by_magnitude.
 */
MP_UNITS_EXPORT template<typename To, UnitMagnitude M, typename From, detail::RoundingPolicy Policy>
  requires detail::UnitMagnitudeScalable<From> &&
           (std::convertible_to<From, detail::value_type_t<From>> ||
            !detail::irrational_scaling_of_integer_wrapper<From, To, M{}>()) &&
           (std::is_same_v<Policy, truncated_t> ||
            (!detail::UsesUnitMagnitudeAwareScaling<From> && !detail::UsesUnitMagnitudeAwareScaling<To>))
[[deprecated("2.6.0: Use `scale_by_magnitude` instead")]] [[nodiscard]] constexpr auto scale(M m, const From& value,
                                                                                             Policy policy)
{
  return ::mp_units::scale_by_magnitude<To>(m, value, policy);
}

}  // namespace mp_units
