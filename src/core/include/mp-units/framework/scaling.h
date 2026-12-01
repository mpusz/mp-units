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
#include <limits>
#include <type_traits>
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
// at all. `value < max + 1` rather than `value <= max` because `static_cast<From>(max)`
// generally is not `max`: for every two's-complement width it rounds up to the next power of two,
// which is exactly the first value that does not fit, and adding one at that magnitude is a no-op.
// `lowest` needs no such care - it is already a power of two and converts exactly. `bool` is
// excluded because converting any finite value to it is well defined.
template<typename To, typename From>
[[nodiscard]] constexpr bool value_fits_in(const From& value)
{
  if constexpr (std::is_floating_point_v<From> && std::is_integral_v<To> && !std::is_same_v<To, bool>)
    return value >= static_cast<From>(std::numeric_limits<To>::lowest()) &&
           value < static_cast<From>(std::numeric_limits<To>::max()) + From{1};
  else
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
[[nodiscard]] constexpr To silent_cast(From value) noexcept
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
[[nodiscard]] constexpr T round_fp(T value)
{
  // all values with a magnitude at or above this threshold are integral (their ULP is >= 1),
  // and every value below it fits into `std::int64_t` (the threshold never exceeds 2^63)
  constexpr T integral_threshold = int_power<T>(2, std::numeric_limits<T>::digits - 1);
  if (!(value < integral_threshold && value > -integral_threshold)) return value;
  // `whole` and `lower` rather than `trunc` and `floor`, which would shadow the `mp_units::floor`
  // and `std::trunc`/`std::floor` function templates (MSVC C4459)
  const T whole = static_cast<T>(static_cast<std::int64_t>(value));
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
    const bool is_odd = static_cast<T>(static_cast<std::int64_t>(lower / T{2})) * T{2} != lower;
    return is_odd ? lower + T{1} : lower;
  }
}

template<auto M, typename T>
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

template<auto M, rounding_mode Mode, typename T>
[[nodiscard]] constexpr auto scale_int(const T& v)
{
  using element_t = value_type_t<T>;
  using wider_t = wider_int_for<element_t>;
  static_assert(treat_as_integral<element_t>);
  if constexpr (is_integral(M)) {
    constexpr wider_t mul = get_value<wider_t>(M);
    return v * mul;
  } else if constexpr (is_integral(pow<-1>(M))) {
    constexpr wider_t div = get_value<wider_t>(pow<-1>(M));
    return div_round<Mode>(v, div);
  } else if constexpr (is_integral(M * (denominator(M) / numerator(M)))) {
    // M is a pure rational p/q (no irrational factors such as π).
    // Use wider_t for the numerator to prevent intermediate overflow in v * num.
    // The wider type propagates through the type's own operators:
    // plain int widens via C++ promotion rules, safe_int widens via its
    // checked operator* template, cartesian_vector widens element-wise, etc.
    constexpr wider_t num = get_value<wider_t>(numerator(M));
    constexpr element_t den = get_value<element_t>(denominator(M));
    return div_round<Mode>(v * num, den);
  } else {
    // M has irrational factors (e.g. π): use long double fixed-point approximation.
    // fixed_point::scale operates on plain integers, so extract the scalar element.
    static_assert(std::convertible_to<T, element_t>,
                  "Scaling an integral-element wrapping type by an irrational magnitude factor "
                  "is not supported; use a floating-point element type instead");
    constexpr auto ratio = fixed_point<element_t>(get_value<long double>(M));
    return ratio.template scale<Mode>(as_element(v));
  }
}

template<typename To, rounding_mode Mode, UnitMagnitude M, typename From>
  requires UnitMagnitudeScalable<From>
[[nodiscard]] constexpr auto scale_impl(M m, const From& value)
{
  if constexpr (requires { value * m; }) {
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
    //  - From is integral (e.g. int → double): scaling must happen in FP space; or
    //  - the FP element type is not std::floating_point (e.g. a fixed-point wrapper
    //    like cnl::scaled_integer used as a real number): the wrapper's own
    //    operator* may produce a different, more-precise type whose conversion to
    //    To could overflow the wrapper's narrow rep (e.g. scaled_integer<int,P<-25>>
    //    times itself yields P<-50>, which cannot be downshifted to P<-15> within
    //    a 32-bit int).  Converting to To first keeps all arithmetic in To's type.
    const auto scaled = [&] {
      if constexpr (treat_as_integral<value_type_t<From>> || !std::floating_point<value_type_t<From>>)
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
    // For integral/pure-divisor magnitudes, uses the type's own operator* / operator/
    // (safe_int's overflow checks, cartesian_vector's element-wise operations).
    // For rational magnitudes, widens the factor to prevent intermediate overflow;
    // the wider factor propagates through the type's own operators.
    // static_cast<To> triggers the wrapper's checked narrowing constructor when needed.
    return static_cast<To>(scale_int<M{}, Mode>(value));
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
  requires detail::UnitMagnitudeScalable<From>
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
  requires detail::UnitMagnitudeScalable<From>
[[nodiscard]] constexpr auto scale_by_magnitude(M m, const From& value, Policy)
{
  return detail::scale_impl<To, detail::rounding_mode_of<Policy>>(m, value);
}

/**
 * The former name of @ref scale_by_magnitude.
 */
MP_UNITS_EXPORT template<typename To, UnitMagnitude M, typename From>
  requires detail::UnitMagnitudeScalable<From>
[[deprecated("2.6.0: Use `scale_by_magnitude` instead")]] [[nodiscard]] constexpr auto scale(M m, const From& value)
{
  return ::mp_units::scale_by_magnitude<To>(m, value);
}

/**
 * The former name of @ref scale_by_magnitude.
 */
MP_UNITS_EXPORT template<typename To, UnitMagnitude M, typename From, detail::RoundingPolicy Policy>
  requires detail::UnitMagnitudeScalable<From>
[[deprecated("2.6.0: Use `scale_by_magnitude` instead")]] [[nodiscard]] constexpr auto scale(M m, const From& value,
                                                                                             Policy policy)
{
  return ::mp_units::scale_by_magnitude<To>(m, value, policy);
}

}  // namespace mp_units
