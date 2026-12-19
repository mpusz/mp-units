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
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/ratio.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/quantity.h>
#include <mp-units/framework/quantity_point.h>
#include <mp-units/framework/rounding.h>
#include <mp-units/framework/unit.h>
#include <mp-units/framework/value_cast.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <type_traits>
#include <utility>
#include <version>
#if MP_UNITS_HOSTED
#include <cmath>
#endif  // MP_UNITS_HOSTED
#if MP_UNITS_HOSTED || __cpp_lib_freestanding_numeric >= 202502L
#include <numeric>
#endif
#endif  // MP_UNITS_IMPORT_STD
#endif  // MP_UNITS_IN_MODULE_INTERFACE

namespace mp_units::detail {

// `base` raised to a positive integral power by repeated squaring: exact for an integral
// representation type unless it overflows, and usable in a constant expression
template<std::intmax_t N, typename Rep>
  requires(N > 0)
[[nodiscard]] constexpr Rep integral_power(const Rep& base)
{
  if constexpr (N == 1)
    return base;
  else {
    // an unsigned type is multiplied unsigned: `std::uint16_t` promotes to `int`, where 65535²
    // overflows
    using product_type =
      std::conditional_t<std::is_unsigned_v<Rep>, std::common_type<Rep, unsigned>, std::type_identity<Rep>>::type;
    const Rep half = ::mp_units::detail::integral_power<N / 2>(base);
    const Rep square = static_cast<Rep>(static_cast<product_type>(half) * static_cast<product_type>(half));
    if constexpr (N % 2 == 0)
      return square;
    else
      return static_cast<Rep>(static_cast<product_type>(square) * static_cast<product_type>(base));
  }
}

namespace pow_impl {

void pow() = delete;  // poison pill

// a `pow` found by argument-dependent lookup, never the global `::pow` that `<cmath>` may declare
template<typename Rep>
concept HasOwnPow = requires(const Rep& value) { pow(value, 1.0); };

}  // namespace pow_impl

template<typename Rep>
concept HasPow = pow_impl::HasOwnPow<Rep>
#if MP_UNITS_HOSTED
                 || requires(const Rep& value) { std::pow(value, 1.0); }
#endif
;

// an integral power is a product of the base, and a negative one also divides `one()` by it
template<typename Rep, std::intmax_t Num, std::intmax_t Den>
concept PowerByMultiplication =
  (ratio{Num, Den}.den == 1) && requires(const Rep& value) { static_cast<Rep>(value * value); } &&
  (ratio{Num, Den}.num > 0 ||
   requires(const Rep& value) { static_cast<Rep>(representation_values<Rep>::one() / value); });

}  // namespace mp_units::detail

MP_UNITS_EXPORT
namespace mp_units {

// The math functions below customize on their standard-library counterparts through ADL. Only the
// `std::`-qualified fallback (and its use in the constraints) is guarded on availability, so a user
// providing an ADL overload for a custom representation type can still use these in freestanding
// mode. `std::abs` (in `<cstdlib>`/`<cmath>`, freestanding since C++26 - P2338) and `std::midpoint`
// (in `<numeric>`, freestanding since C++26 - P2976) enable their fallback whenever the matching
// freestanding feature-test macro is present; the remaining functions rely on the rest of `<cmath>`,
// which is hosted-only.

/**
 * Computes the absolute value of a quantity
 *
 * The result has the unit and the representation type of the argument. Its quantity
 * specification is marked non-negative, unless it is a kind, which carries no sign. In a unit
 * with a negative magnitude, such as `mag<-1> * m`, a non-negative value has a non-positive
 * number, so an unsigned integer representation isn't accepted there.
 *
 * @code{.cpp}
 * quantity nominal = 230 * V;
 * quantity measured = 226 * V;
 * quantity deviation = abs(measured - nominal);  // 4 V
 * @endcode
 *
 * @param q the quantity to take the absolute value of
 * @return The absolute value of `q`
 */
template<auto R, typename Rep>
  requires(
            requires(Rep v) { abs(v); }
#if MP_UNITS_HOSTED || __cpp_lib_freestanding_cstdlib >= 202306L
            || requires(Rep v) { std::abs(v); }
#endif
            ) &&
          detail::holds_non_negative_value_in<get_unit(R), Rep>
[[nodiscard]] constexpr quantity<detail::non_negative_reference<R>, Rep> abs(const quantity<R, Rep>& q)
  MP_UNITS_POST(r : detail::quantity_is_non_negative(r))
{
#if MP_UNITS_HOSTED || __cpp_lib_freestanding_cstdlib >= 202306L
  using std::abs;
#endif
  // The body checks the value the result is built from. A named result would cost a copy constructor
  // and a `numerical_value_ref_in` instantiation for every result type, even where the check is empty.
  // In a unit with a negative magnitude, a non-negative value has a non-positive number.
  const Rep value = [&] {
    if constexpr (detail::is_positive_canonical_unit_mag<get_unit(R)>)
      return static_cast<Rep>(abs(q.numerical_value_ref_in(q.unit)));
    else
      return static_cast<Rep>(-abs(q.numerical_value_ref_in(q.unit)));
  }();
  MP_UNITS_POST_COMPAT(detail::value_in_is_non_negative<get_unit(R)>(value));
  return {value, detail::non_negative_reference<R>};
}

/**
 * Raises a quantity to the `Num/Den` power
 *
 * The numerical value and the reference are both raised, so the cube of a quantity in `m` is a
 * quantity in `m³`. A product such as `q * q` has the same dimension, but only `pow<2>(q)` knows
 * that both factors are one value, so an even power of a real scalar quantity that isn't a kind
 * is marked non-negative. A fractional power can't be written as a product at all:
 *
 * @code{.cpp}
 * quantity edge = 2. * m;
 * quantity volume = pow<3>(edge);  // 8 m³
 *
 * // the orbital period of a satellite, from Kepler's third law
 * quantity orbit_radius = 7'000. * km;
 * quantity earth_gm = 398'600.4418 * (cubic(km) / s2);
 * quantity period = 2 * std::numbers::pi * pow<3, 2>(orbit_radius) / sqrt(earth_gm);  // ≈ 5829 s
 * @endcode
 *
 * An integral exponent is computed by repeated multiplication when the representation type has
 * no `pow` of its own and either isn't floating-point or has no `std::pow` either. A type with
 * only `*` can thus be raised to a positive integral power, and with `/` also to a negative one.
 * For an integral type the result is exact unless it overflows, a negative exponent divides and
 * so truncates, and the call is usable in a constant expression when the arithmetic of the type is.
 * Otherwise, and for a fractional exponent, the value is computed with the `pow` of the type, or
 * `std::pow`, and converted back to `Rep`.
 *
 * An odd root of a negative value is real, so `pow<1, 3>(-8. * m3)` is `-2 m`, and
 * `pow<2, 3>(-8. * m3)` is `4 m²`. An even root of a negative value, such as `pow<1, 2>`, has no
 * real value and violates the precondition.
 *
 * @param q the base
 * @return `q` raised to the `Num/Den` power
 *
 * @tparam Num the numerator of the exponent
 * @tparam Den the denominator of the exponent, which can't be zero
 *
 * @see @ref sqrt for the square root
 * @see @ref cbrt for the cube root
 * @see @ref inverse for the power of -1
 */
template<std::intmax_t Num, std::intmax_t Den = 1, auto R, typename Rep>
  requires(Den != 0) &&
          // an even root of a negative magnitude isn't real
          (detail::ratio{Num, Den}.den % 2 != 0 || detail::is_positive_canonical_unit_mag<get_unit(R)>) &&
          requires { representation_values<Rep>::one(); } &&
          (detail::PowerByMultiplication<Rep, Num, Den> || detail::HasPow<Rep>)
[[nodiscard]] constexpr quantity<detail::pow_reference<Num, Den, R>, Rep> pow(const quantity<R, Rep>& q)
  MP_UNITS_PRE(detail::ratio{Num, Den}.den % 2 != 0 || detail::value_is_non_negative(q.numerical_value_ref_in(q.unit)))
    MP_UNITS_POST(r : !(Num % Den == 0 && (Num / Den) % 2 == 0) ||
                  detail::value_is_non_negative(r.numerical_value_ref_in(r.unit)))
{
  MP_UNITS_EXPECTS(
    (detail::ratio{Num, Den}.den % 2 != 0 || detail::value_is_non_negative(q.numerical_value_ref_in(q.unit))));
  if constexpr (Num == 0) {
    return {representation_values<Rep>::one(), detail::pow_reference<Num, Den, R>};
  } else if constexpr (Num == Den) {
    return {q.numerical_value_ref_in(q.unit), detail::pow_reference<Num, Den, R>};
  } else if constexpr (detail::PowerByMultiplication<Rep, Num, Den> && !detail::pow_impl::HasOwnPow<Rep> &&
                       (!treat_as_floating_point<Rep> || !detail::HasPow<Rep>)) {
    // An integral exponent multiplies, which a floating-point `pow` would round for a large integer
    // and which is usable in a constant expression. A floating-point type keeps `std::pow`, which
    // rounds once, and a type with a `pow` of its own keeps it: `uncertain` propagates its
    // uncertainty there, while a product would count two independent factors.
    constexpr std::intmax_t integral_exponent = detail::ratio{Num, Den}.num;
    const Rep& base = q.numerical_value_ref_in(q.unit);
    const Rep value = [&] {
      if constexpr (integral_exponent > 0)
        return ::mp_units::detail::integral_power<integral_exponent>(base);
      else
        return static_cast<Rep>(representation_values<Rep>::one() /
                                ::mp_units::detail::integral_power<-integral_exponent>(base));
    }();
    MP_UNITS_POST_COMPAT(!(Num % Den == 0 && (Num / Den) % 2 == 0) || detail::value_is_non_negative(value));
    return {value, detail::pow_reference<Num, Den, R>};
  } else {
#if MP_UNITS_HOSTED
    using std::pow;
#endif
    constexpr double exponent = static_cast<double>(Num) / static_cast<double>(Den);
    constexpr detail::ratio reduced{Num, Den};
    const Rep& base = q.numerical_value_ref_in(q.unit);
    const Rep value = [&] {
      // `std::pow` returns a NaN for a negative base and a fractional exponent, but an odd root of a
      // negative number is real: it is computed from the magnitude and takes the sign of an odd power.
      // An unsigned type is never negative, and MSVC rejects a unary minus on one (C4146).
      // NOLINTNEXTLINE(clang-analyzer-core.UndefinedBinaryOperatorResult)
      if constexpr (reduced.den != 1 && reduced.den % 2 != 0 && !std::is_unsigned_v<Rep>) {
        if (!detail::value_is_non_negative(base)) {
          const Rep power_of_abs = static_cast<Rep>(pow(-base, exponent));
          if constexpr (reduced.num % 2 != 0)
            return static_cast<Rep>(-power_of_abs);
          else
            return power_of_abs;
        }
      }
      return static_cast<Rep>(pow(base, exponent));
    }();
    MP_UNITS_POST_COMPAT(!(Num % Den == 0 && (Num / Den) % 2 == 0) || detail::value_is_non_negative(value));
    return {value, detail::pow_reference<Num, Den, R>};
  }
}

/**
 * Computes the square root of a quantity
 *
 * The root is taken of the numerical value and of the reference, so the result of a quantity
 * in `s²` is a quantity in `s`:
 *
 * @code{.cpp}
 * // the time a stone needs to fall from a height of 20 m
 * quantity height = isq::height(20. * m);
 * quantity gravity = isq::acceleration(9.81 * m / s2);
 * quantity fall_time = sqrt(2 * height / gravity);  // ≈ 2.02 s
 * @endcode
 *
 * A negative radicand has no real square root and violates the precondition. A NaN passes, so it
 * propagates as it does through `std::sqrt`.
 *
 * @param q the radicand
 * @return The square root of `q`
 *
 * @see @ref cbrt for the cube root
 * @see @ref pow for any rational power
 * @see @ref hypot for the square root of a sum of squares
 */
template<auto R, typename Rep>
  requires(
            requires(Rep v) { sqrt(v); }
#if MP_UNITS_HOSTED
            || requires(Rep v) { std::sqrt(v); }
#endif
            ) &&
          // the square root of a negative magnitude isn't real
          detail::is_positive_canonical_unit_mag<get_unit(R)>
[[nodiscard]] constexpr quantity<detail::pow_reference<1, 2, R>, Rep> sqrt(const quantity<R, Rep>& q)
  MP_UNITS_PRE(detail::value_is_non_negative(q.numerical_value_ref_in(q.unit)))
    MP_UNITS_POST(r : detail::value_is_non_negative(r.numerical_value_ref_in(r.unit)))
{
  MP_UNITS_EXPECTS(detail::value_is_non_negative(q.numerical_value_ref_in(q.unit)));
#if MP_UNITS_HOSTED
  using std::sqrt;
#endif
  const Rep value = static_cast<Rep>(sqrt(q.numerical_value_ref_in(q.unit)));
  MP_UNITS_POST_COMPAT(detail::value_is_non_negative(value));
  return {value, detail::pow_reference<1, 2, R>};
}

/**
 * Computes the cube root of a quantity
 *
 * The root is taken of the numerical value and of the reference, so the result of a quantity
 * in `m³` is a quantity in `m`:
 *
 * @code{.cpp}
 * // the edge of a cubic tank that holds 27 m³
 * quantity capacity = isq::volume(27. * m3);
 * quantity edge = cbrt(capacity);  // 3 m
 * @endcode
 *
 * @param q the radicand
 * @return The cube root of `q`
 *
 * @see @ref sqrt for the square root
 * @see @ref pow for any rational power
 */
template<auto R, typename Rep>
  requires requires(Rep v) { cbrt(v); }
#if MP_UNITS_HOSTED
           || requires(Rep v) { std::cbrt(v); }
#endif
[[nodiscard]] constexpr quantity<cbrt(R), Rep> cbrt(const quantity<R, Rep>& q)
{
#if MP_UNITS_HOSTED
  using std::cbrt;
#endif
  return {static_cast<Rep>(cbrt(q.numerical_value_ref_in(q.unit))), cbrt(R)};
}

/**
 * Computes e raised to the power of a dimensionless quantity
 *
 * Only a _dimensionless_ quantity is accepted, for example the ratio of two _durations_. The
 * result has the reference and the representation type of the argument.
 *
 * @code{.cpp}
 * // the voltage left on a capacitor 3 ms into a discharge with a time constant of 2 ms
 * quantity elapsed = 3. * ms;
 * quantity time_constant = 2. * ms;
 * // replaces `exp(-elapsed / time_constant)`
 * quantity voltage = 12. * V * std::exp((-elapsed / time_constant).numerical_value_in(one));  // ≈ 2.68 V
 * @endcode
 *
 * @deprecated The exponential of a number is a number. Call `exp` on the number in the unit
 *             `one`, as in `using std::exp; exp(q.numerical_value_in(one))`, which also refuses
 *             a quantity that has a dimension. Unlike this function, it accepts a strict kind under
 *             `dimensionless`, such as an angle.
 *
 * @param q the exponent
 * @return The number e raised to the power of `q`, in the unit of `q`
 */
template<ReferenceOf<dimensionless> auto R, typename Rep>
  requires requires(Rep v) { exp(v); }
#if MP_UNITS_HOSTED
           || requires(Rep v) { std::exp(v); }
#endif
[[deprecated("2.6.0: Call `exp` on `q.numerical_value_in(one)` instead")]] [[nodiscard]] constexpr quantity<R, Rep> exp(
  const quantity<R, Rep>& q) MP_UNITS_POST(r : detail::quantity_is_non_negative(r))
{
#if MP_UNITS_HOSTED
  using std::exp;
#endif
  const quantity<R, Rep> result = value_cast<get_unit(R)>(
    quantity{static_cast<Rep>(exp(q.numerical_value_in(one))), detail::clone_reference_with<one>(R)});
  MP_UNITS_POST_COMPAT(detail::quantity_is_non_negative(result));
  return result;
}

/**
 * Tests whether the numerical value of a quantity is finite
 *
 * With IEEE 754 arithmetic, an overflow leaves an infinity in a floating-point quantity, and
 * an operation such as subtracting two infinities leaves a NaN. Parsing text can produce either
 * of them too. This function tells whether a value is neither of them:
 *
 * @code{.cpp}
 * // text that parses as a number may still be "inf" or "nan"
 * std::optional<quantity<si::kilo<si::metre>>> parse_distance(const std::string& text)
 * {
 *   quantity distance = std::stod(text) * km;
 *   if (!isfinite(distance)) return std::nullopt;
 *   return distance;
 * }
 * @endcode
 *
 * @param a the quantity to test
 * @return `true` unless the value of `a` is an infinity or a NaN
 *
 * @see @ref isinf for telling an infinity apart
 * @see @ref isnan for telling a NaN apart
 */
template<auto R, typename Rep>
  requires requires(Rep v) { isfinite(v); }
#if MP_UNITS_HOSTED
           || requires(Rep v) { std::isfinite(v); }
#endif
[[nodiscard]] constexpr bool isfinite(const quantity<R, Rep>& a)
{
#if MP_UNITS_HOSTED
  using std::isfinite;
#endif
  return isfinite(a.numerical_value_ref_in(a.unit));
}

/**
 * Tests whether a quantity point is finite
 *
 * The test is applied to the quantity that the point stores.
 *
 * @code{.cpp}
 * // a sensor driver that reports a missing reading as a NaN
 * quantity_point reading = point<deg_C>(std::numeric_limits<double>::quiet_NaN());
 * bool usable = isfinite(reading);  // false
 * @endcode
 *
 * @param a the point to test
 * @return `true` unless the value of `a` is an infinity or a NaN
 *
 * @see @ref isinf for telling an infinity apart
 * @see @ref isnan for telling a NaN apart
 */
template<auto R, auto PO, typename Rep>
  requires requires(quantity<R, Rep> q) { isfinite(q); }
[[nodiscard]] constexpr bool isfinite(const quantity_point<R, PO, Rep>& a)
{
  return isfinite(a.quantity_ref_from(a.point_origin));
}

/**
 * Tests whether the numerical value of a quantity is an infinity
 *
 * @code{.cpp}
 * // a road without a speed limit stores an infinite one
 * quantity limit = std::numeric_limits<double>::infinity() * (km / h);
 * bool unrestricted = isinf(limit);  // true
 * @endcode
 *
 * @param a the quantity to test
 * @return `true` if the value of `a` is an infinity
 *
 * @see @ref isfinite for excluding an infinity and a NaN at once
 * @see @ref isnan for testing for a NaN
 */
template<auto R, typename Rep>
  requires requires(Rep v) { isinf(v); }
#if MP_UNITS_HOSTED
           || requires(Rep v) { std::isinf(v); }
#endif
[[nodiscard]] constexpr bool isinf(const quantity<R, Rep>& a)
{
#if MP_UNITS_HOSTED
  using std::isinf;
#endif
  return isinf(a.numerical_value_ref_in(a.unit));
}

/**
 * Tests whether a quantity point is an infinity
 *
 * The test is applied to the quantity that the point stores.
 *
 * @code{.cpp}
 * // a running maximum starts below every possible reading
 * quantity_point highest = point<deg_C>(-std::numeric_limits<double>::infinity());
 * bool no_readings_yet = isinf(highest);  // true
 * @endcode
 *
 * @param a the point to test
 * @return `true` if the value of `a` is an infinity
 *
 * @see @ref isfinite for excluding an infinity and a NaN at once
 * @see @ref isnan for testing for a NaN
 */
template<auto R, auto PO, typename Rep>
  requires requires(quantity<R, Rep> q) { isinf(q); }
[[nodiscard]] constexpr bool isinf(const quantity_point<R, PO, Rep>& a)
{
  return isinf(a.quantity_ref_from(a.point_origin));
}


/**
 * Tests whether the numerical value of a quantity is a NaN
 *
 * @code{.cpp}
 * // a data logger records a missing wind speed sample as a NaN
 * quantity sample = std::numeric_limits<double>::quiet_NaN() * (m / s);
 * bool missing = isnan(sample);  // true
 * @endcode
 *
 * @param a the quantity to test
 * @return `true` if the value of `a` is a NaN
 *
 * @see @ref isfinite for excluding an infinity and a NaN at once
 * @see @ref isinf for testing for an infinity
 */
template<auto R, typename Rep>
  requires requires(Rep v) { isnan(v); }
#if MP_UNITS_HOSTED
           || requires(Rep v) { std::isnan(v); }
#endif
[[nodiscard]] constexpr bool isnan(const quantity<R, Rep>& a)
{
#if MP_UNITS_HOSTED
  using std::isnan;
#endif
  return isnan(a.numerical_value_ref_in(a.unit));
}


/**
 * Tests whether a quantity point is a NaN
 *
 * The test is applied to the quantity that the point stores.
 *
 * @code{.cpp}
 * // a sensor driver that reports a missing reading as a NaN
 * quantity_point reading = point<deg_C>(std::numeric_limits<double>::quiet_NaN());
 * bool missing = isnan(reading);  // true
 * @endcode
 *
 * @param a the point to test
 * @return `true` if the value of `a` is a NaN
 *
 * @see @ref isfinite for excluding an infinity and a NaN at once
 * @see @ref isinf for testing for an infinity
 */
template<auto R, auto PO, typename Rep>
  requires requires(quantity<R, Rep> q) { isnan(q); }
[[nodiscard]] constexpr bool isnan(const quantity_point<R, PO, Rep>& a)
{
  return isnan(a.quantity_ref_from(a.point_origin));
}

/**
 * Computes `a * x + b` for three quantities, rounding only once
 *
 * `a * x + b` may round the product before the addition. This function rounds only the final
 * result, as `std::fma` does.
 *
 * @code{.cpp}
 * // the distance covered after 2 s at a constant speed, counted from 1 m
 * quantity speed = 3. * m / s;
 * quantity elapsed = 2. * s;
 * quantity start = 1. * m;
 * quantity covered = fma(speed, elapsed, start);  // 7 m
 * @endcode
 *
 * The three numerical values are used as they are. This is why the unit of `b` has to be
 * equivalent to the product of the units of `a` and `x`. The product `a * x` also has to be of
 * the same kind as `b`.
 *
 * @param a the first factor
 * @param x the second factor
 * @param b the quantity to add
 * @return `a * x + b`, rounded once
 */
template<auto R, auto S, auto T, typename Rep1, typename Rep2, typename Rep3>
  requires detail::QuantitySpecsOfTheSameKind<get_quantity_spec(R) * get_quantity_spec(S), get_quantity_spec(T)> &&
           (mp_units::utility::equivalent(get_unit(R) * get_unit(S), get_unit(T))) &&
           requires(Rep1 v1, Rep2 v2, Rep3 v3) {
             requires requires { fma(v1, v2, v3); }
#if MP_UNITS_HOSTED
                        || requires { std::fma(v1, v2, v3); }
#endif
                        ;
           }
[[nodiscard]] constexpr QuantityOf<
  decltype(std::declval<quantity<R, std::common_type_t<Rep1, Rep2, Rep3>>>() *
             std::declval<quantity<S, std::common_type_t<Rep1, Rep2, Rep3>>>() +
           std::declval<quantity<T, std::common_type_t<Rep1, Rep2, Rep3>>>())::quantity_spec> auto
fma(const quantity<R, Rep1>& a, const quantity<S, Rep2>& x, const quantity<T, Rep3>& b)
{
#if MP_UNITS_HOSTED
  using std::fma;
#endif
  return quantity{
    fma(a.numerical_value_ref_in(a.unit), x.numerical_value_ref_in(x.unit), b.numerical_value_ref_in(b.unit)),
    decltype(std::declval<quantity<R, std::common_type_t<Rep1, Rep2, Rep3>>>() *
               std::declval<quantity<S, std::common_type_t<Rep1, Rep2, Rep3>>>() +
             std::declval<quantity<T, std::common_type_t<Rep1, Rep2, Rep3>>>())::reference};
}

/**
 * Computes `a * x + b` for two quantities and a quantity point, rounding only once
 *
 * The result is a point measured from the origin of `b`.
 *
 * @code{.cpp}
 * // the position after 2 s at a constant speed, for a start 1 m from the origin
 * quantity speed = 3. * m / s;
 * quantity elapsed = 2. * s;
 * quantity_point start = point<m>(1.);
 * quantity_point position = fma(speed, elapsed, start);  // 7 m from the origin
 * @endcode
 *
 * The same requirements on the kinds and the units apply as for three quantities.
 *
 * @param a the first factor
 * @param x the second factor
 * @param b the point to add to
 * @return The point `a * x + b`, rounded once
 */
template<auto R, auto S, auto T, auto Origin, typename Rep1, typename Rep2, typename Rep3>
  requires detail::QuantitySpecsOfTheSameKind<get_quantity_spec(R) * get_quantity_spec(S), get_quantity_spec(T)> &&
           (mp_units::utility::equivalent(get_unit(R) * get_unit(S), get_unit(T))) &&
           requires(Rep1 v1, Rep2 v2, Rep3 v3) {
             requires requires { fma(v1, v2, v3); }
#if MP_UNITS_HOSTED
                        || requires { std::fma(v1, v2, v3); }
#endif
                        ;
           }
[[nodiscard]] constexpr QuantityPointOf<
  decltype(std::declval<quantity<R, std::common_type_t<Rep1, Rep2, Rep3>>>() *
             std::declval<quantity<S, std::common_type_t<Rep1, Rep2, Rep3>>>() +
           std::declval<quantity_point<T, Origin, std::common_type_t<Rep1, Rep2, Rep3>>>())::quantity_spec> auto
fma(const quantity<R, Rep1>& a, const quantity<S, Rep2>& x, const quantity_point<T, Origin, Rep3>& b)
{
#if MP_UNITS_HOSTED
  using std::fma;
#endif
  return Origin +
         quantity{fma(a.numerical_value_ref_in(a.unit), x.numerical_value_ref_in(x.unit),
                      b.quantity_ref_from(b.point_origin).numerical_value_ref_in(b.unit)),
                  decltype(std::declval<quantity<R, std::common_type_t<Rep1, Rep2, Rep3>>>() *
                             std::declval<quantity<S, std::common_type_t<Rep1, Rep2, Rep3>>>() +
                           std::declval<quantity_point<T, Origin, std::common_type_t<Rep1, Rep2, Rep3>>>())::reference};
}

/**
 * Computes the floating-point remainder of the division of two quantities
 *
 * The quotient is truncated towards zero, as with `std::fmod`, so the result has the sign of
 * `x` and is closer to zero than `y`. Both arguments are converted to their common unit, which
 * is also the unit of the result.
 *
 * @code{.cpp}
 * // an angle accumulated over two turns, reduced to a single turn
 * quantity accumulated = 725. * deg;
 * quantity within_turn = fmod(accumulated, 360. * deg);  // 5°
 * @endcode
 *
 * @param x the dividend
 * @param y the divisor
 * @return The remainder of `x / y` with the quotient truncated towards zero
 *
 * @see @ref remainder for a result centered on zero
 */
template<auto R1, typename Rep1, auto R2, typename Rep2>
  requires detail::QuantitiesOfTheSameKind<quantity<R1, Rep1>, quantity<R2, Rep2>> && requires(Rep1 v1, Rep2 v2) {
    mp_units::detail::find_common_reference(R1, R2);
    requires requires { fmod(v1, v2); }
#if MP_UNITS_HOSTED
               || requires { std::fmod(v1, v2); }
#endif
               ;
  }
[[nodiscard]] constexpr QuantityOf<get_quantity_spec(R1)> auto fmod(const quantity<R1, Rep1>& x,
                                                                    const quantity<R2, Rep2>& y)
{
  constexpr auto ref = mp_units::detail::find_common_reference(R1, R2);
  constexpr auto unit = get_unit(ref);
#if MP_UNITS_HOSTED
  using std::fmod;
#endif
  return quantity{fmod(x.numerical_value_in(unit), y.numerical_value_in(unit)), ref};
}

/**
 * Computes the IEEE remainder of the division of two quantities
 *
 * The quotient is rounded to the nearest integer, as with `std::remainder`, so the result is
 * no further from zero than half of `y` and may be negative for positive arguments. Both
 * arguments are converted to their common unit, which is also the unit of the result.
 *
 * @code{.cpp}
 * // the shortest turn from a heading of 350° to a heading of 10°
 * quantity current = 350. * deg;
 * quantity target = 10. * deg;
 * quantity turn = remainder(target - current, 360. * deg);  // 20°
 * @endcode
 *
 * @param x the dividend
 * @param y the divisor
 * @return The remainder of `x / y` with the quotient rounded to the nearest integer
 *
 * @see @ref fmod for a result with the sign of `x`
 */
template<auto R1, typename Rep1, auto R2, typename Rep2>
  requires detail::QuantitiesOfTheSameKind<quantity<R1, Rep1>, quantity<R2, Rep2>> && requires(Rep1 v1, Rep2 v2) {
    mp_units::detail::find_common_reference(R1, R2);
    requires requires { remainder(v1, v2); }
#if MP_UNITS_HOSTED
               || requires { std::remainder(v1, v2); }
#endif
               ;
  }
[[nodiscard]] constexpr QuantityOf<get_quantity_spec(R1)> auto remainder(const quantity<R1, Rep1>& x,
                                                                         const quantity<R2, Rep2>& y)
{
  constexpr auto ref = mp_units::detail::find_common_reference(R1, R2);
  constexpr auto unit = get_unit(ref);
#if MP_UNITS_HOSTED
  using std::remainder;
#endif
  return quantity{remainder(x.numerical_value_in(unit), y.numerical_value_in(unit)), ref};
}


/**
 * Returns the machine epsilon of `Rep` as a quantity of the reference `r`
 */
template<typename Rep, Reference R>
  requires RepresentationOf<Rep, get_quantity_spec(R{})> && requires { std::numeric_limits<Rep>::epsilon(); }
[[deprecated(
  "2.5.0: Use `std::numeric_limits<Quantity>::epsilon()` instead")]] [[nodiscard]] constexpr quantity<R{}, Rep>
  epsilon(R r)
{
  return {static_cast<Rep>(std::numeric_limits<Rep>::epsilon()), r};
}

/**
 * Rounds a quantity down to a whole number of the unit `To`
 *
 * The result is the largest quantity with an integral value in `To` that isn't greater than
 * `q`. For an integral representation type this is `q.in(To, rounded_down)`. For
 * a floating-point one, which that conversion rejects, the result is still a whole number of
 * `To`, stored in the floating-point type.
 *
 * @code{.cpp}
 * // the hours of parking that are already complete
 * constexpr quantity parked = 100 * min;
 * constexpr quantity completed = floor<h>(parked);            // 1 h
 * constexpr quantity by_policy = parked.in(h, rounded_down);  // 1 h
 *
 * quantity whole = floor<km>(1'999.5 * m);                 // 1 km
 * // auto converted = (1'999.5 * m).in(km, rounded_down);  // ❌ a double keeps the fraction
 * @endcode
 *
 * @param q the quantity to round
 * @return The largest whole number of `To` that isn't greater than `q`
 *
 * @tparam To the unit of the result
 *
 * @see @ref ceil for rounding up
 * @see @ref round for rounding to the nearest value
 * @see @ref rounded_down for the same rounding as a policy of a conversion
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) for how
 * the two differ
 */
template<Unit auto To, auto R, typename Rep>
[[nodiscard]] constexpr quantity<detail::clone_reference_with<To>(R), Rep> floor(const quantity<R, Rep>& q)
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(To)), get_quantity_spec(R)> && requires { q.in(To, truncated); } &&
           ((treat_as_floating_point<Rep> && (requires(Rep v) { floor(v); }
#if MP_UNITS_HOSTED
                                              || requires(Rep v) { std::floor(v); }
#endif
                                              )) ||
            (!treat_as_floating_point<Rep> && requires { representation_values<Rep>::one(); }))
{
  const quantity res = q.in(To, truncated);
  if constexpr (treat_as_floating_point<Rep>) {
#if MP_UNITS_HOSTED
    using std::floor;
#endif
    // in a unit with a negative magnitude, the floor of the value is the ceil of the number
    if constexpr (detail::is_positive_canonical_unit_mag<To>)
      return {static_cast<Rep>(floor(res.numerical_value_ref_in(res.unit))), res.reference};
    else
      return {static_cast<Rep>(-floor(-res.numerical_value_ref_in(res.unit))), res.reference};
  } else {
    if (res > q) {
      if constexpr (detail::is_positive_canonical_unit_mag<To>)
        return res - quantity{representation_values<Rep>::one(), res.reference};
      else
        return res + quantity{representation_values<Rep>::one(), res.reference};
    }
    return res;
  }
}

/**
 * Rounds a quantity point down to a whole number of the unit `To`
 *
 * The point is first expressed in `To`, as `qp.in(To)` does, and the quantity it then stores is
 * rounded.
 *
 * @code{.cpp}
 * // the start of the hour in which an event happened, 7500 s into a recording
 * constexpr quantity_point event = point<s>(7'500);
 * constexpr quantity_point hour_start = floor<h>(event);  // 2 h into the recording
 * @endcode
 *
 * @param qp the point to round
 * @return The point `qp` rounded down to a whole number of `To`
 *
 * @tparam To the unit of the result
 *
 * @see @ref ceil for rounding up
 * @see @ref round for rounding to the nearest value
 */
template<Unit auto To, auto R, auto PO, typename Rep>
[[nodiscard]] constexpr QuantityPointOf<quantity_point<R, PO, Rep>::quantity_spec> auto floor(
  const quantity_point<R, PO, Rep>& qp)
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(To)), get_quantity_spec(R)> && requires { qp.in(To, truncated); } &&
           ((treat_as_floating_point<Rep> && (requires(Rep v) { floor(v); }
#if MP_UNITS_HOSTED
                                              || requires(Rep v) { std::floor(v); }
#endif
                                              )) ||
            (!treat_as_floating_point<Rep> && requires { representation_values<Rep>::one(); }))
{
  const quantity_point res = qp.in(To, truncated);
  if constexpr (treat_as_floating_point<Rep>) {
    using ReturnType = std::remove_reference_t<decltype(res)>;
#if MP_UNITS_HOSTED
    using std::floor;
#endif
    // `res` may be measured from another origin than `qp`: a point in `deg_C` converted to `K` is
    // measured from absolute zero
    const Rep& number = res.quantity_ref_from(res.point_origin).numerical_value_ref_in(res.unit);
    // in a unit with a negative magnitude, the floor of the value is the ceil of the number
    if constexpr (detail::is_positive_canonical_unit_mag<To>)
      return ReturnType{quantity{static_cast<Rep>(floor(number)), res.reference}, res.point_origin};
    else
      return ReturnType{quantity{static_cast<Rep>(-floor(-number)), res.reference}, res.point_origin};
  } else {
    if (res > qp) {
      if constexpr (detail::is_positive_canonical_unit_mag<To>)
        return res - quantity{representation_values<Rep>::one(), res.reference};
      else
        return res + quantity{representation_values<Rep>::one(), res.reference};
    }
    return res;
  }
}

/**
 * Rounds a quantity up to a whole number of the unit `To`
 *
 * The result is the smallest quantity with an integral value in `To` that isn't less than `q`.
 * For an integral representation type this is `q.in(To, rounded_up)`. For a floating-point
 * one, which that conversion rejects, the result is still a whole number of `To`, stored in the
 * floating-point type.
 *
 * @code{.cpp}
 * // parking is billed for every hour started
 * constexpr quantity parked = 100 * min;
 * constexpr quantity billed = ceil<h>(parked);              // 2 h
 * constexpr quantity by_policy = parked.in(h, rounded_up);  // 2 h
 *
 * quantity whole = ceil<km>(1'000.5 * m);                // 2 km
 * // auto converted = (1'000.5 * m).in(km, rounded_up);  // ❌ a double keeps the fraction
 * @endcode
 *
 * @param q the quantity to round
 * @return The smallest whole number of `To` that isn't less than `q`
 *
 * @tparam To the unit of the result
 *
 * @see @ref floor for rounding down
 * @see @ref round for rounding to the nearest value
 * @see @ref rounded_up for the same rounding as a policy of a conversion
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) for how
 * the two differ
 */
template<Unit auto To, auto R, typename Rep>
[[nodiscard]] constexpr quantity<detail::clone_reference_with<To>(R), Rep> ceil(const quantity<R, Rep>& q)
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(To)), get_quantity_spec(R)> && requires { q.in(To, truncated); } &&
           ((treat_as_floating_point<Rep> && (requires(Rep v) { ceil(v); }
#if MP_UNITS_HOSTED
                                              || requires(Rep v) { std::ceil(v); }
#endif
                                              )) ||
            (!treat_as_floating_point<Rep> && requires { representation_values<Rep>::one(); }))
{
  const quantity res = q.in(To, truncated);
  if constexpr (treat_as_floating_point<Rep>) {
#if MP_UNITS_HOSTED
    using std::ceil;
#endif
    // in a unit with a negative magnitude, the ceil of the value is the floor of the number
    if constexpr (detail::is_positive_canonical_unit_mag<To>)
      return {static_cast<Rep>(ceil(res.numerical_value_ref_in(res.unit))), res.reference};
    else
      return {static_cast<Rep>(-ceil(-res.numerical_value_ref_in(res.unit))), res.reference};
  } else {
    if (res < q) {
      if constexpr (detail::is_positive_canonical_unit_mag<To>)
        return res + quantity{representation_values<Rep>::one(), res.reference};
      else
        return res - quantity{representation_values<Rep>::one(), res.reference};
    }
    return res;
  }
}

/**
 * Rounds a quantity point up to a whole number of the unit `To`
 *
 * The point is first expressed in `To`, as `qp.in(To)` does, and the quantity it then stores is
 * rounded.
 *
 * @code{.cpp}
 * // the first full hour after an event that happened 7500 s into a recording
 * constexpr quantity_point event = point<s>(7'500);
 * constexpr quantity_point next_hour = ceil<h>(event);  // 3 h into the recording
 * @endcode
 *
 * @param qp the point to round
 * @return The point `qp` rounded up to a whole number of `To`
 *
 * @tparam To the unit of the result
 *
 * @see @ref floor for rounding down
 * @see @ref round for rounding to the nearest value
 */
template<Unit auto To, auto R, auto PO, typename Rep>
[[nodiscard]] constexpr QuantityPointOf<quantity_point<R, PO, Rep>::quantity_spec> auto ceil(
  const quantity_point<R, PO,Rep>& qp)
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(To)), get_quantity_spec(R)> && requires { qp.in(To, truncated); } &&
           ((treat_as_floating_point<Rep> && (requires(Rep v) { ceil(v); }
#if MP_UNITS_HOSTED
                                              || requires(Rep v) { std::ceil(v); }
#endif
                                              )) ||
            (!treat_as_floating_point<Rep> && requires { representation_values<Rep>::one(); }))
{
  const quantity_point res = qp.in(To, truncated);
  if constexpr (treat_as_floating_point<Rep>) {
    using ReturnType = std::remove_reference_t<decltype(res)>;
#if MP_UNITS_HOSTED
    using std::ceil;
#endif
    // `res` may be measured from another origin than `qp`: a point in `deg_C` converted to `K` is
    // measured from absolute zero
    const Rep& number = res.quantity_ref_from(res.point_origin).numerical_value_ref_in(res.unit);
    // in a unit with a negative magnitude, the ceil of the value is the floor of the number
    if constexpr (detail::is_positive_canonical_unit_mag<To>)
      return ReturnType{quantity{static_cast<Rep>(ceil(number)), res.reference}, res.point_origin};
    else
      return ReturnType{quantity{static_cast<Rep>(-ceil(-number)), res.reference}, res.point_origin};
  } else {
    if (res < qp) {
      if constexpr (detail::is_positive_canonical_unit_mag<To>)
        return res + quantity{representation_values<Rep>::one(), res.reference};
      else
        return res - quantity{representation_values<Rep>::one(), res.reference};
    }
    return res;
  }
}

/**
 * Rounds a quantity to the nearest whole number of the unit `To`
 *
 * A value halfway between two whole numbers of `To` is rounded to the even one. For an integral
 * representation type this is `q.in(To, rounded)`. For a floating-point one, which that conversion
 * rejects, the result is still a whole number of `To`, stored in the floating-point type.
 *
 * @code{.cpp}
 * constexpr quantity parked = 100 * min;
 * constexpr quantity nearest = round<h>(parked);         // 2 h
 * constexpr quantity by_policy = parked.in(h, rounded);  // 2 h
 *
 * quantity halfway = round<km>(2'500. * m);          // 2 km, the even one of 2 km and 3 km
 * // auto converted = (2'500. * m).in(km, rounded);  // ❌ a double keeps the fraction
 * @endcode
 *
 * @param q the quantity to round
 * @return The whole number of `To` nearest to `q`, the even one in a tie
 *
 * @tparam To the unit of the result
 *
 * @see @ref floor for rounding down
 * @see @ref ceil for rounding up
 * @see @ref rounded for the same rounding of an integral value as a policy of a conversion
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) for how
 * the two differ
 */
template<Unit auto To, auto R, typename Rep>
[[nodiscard]] constexpr quantity<detail::clone_reference_with<To>(R), Rep> round(const quantity<R, Rep>& q)
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(To)), get_quantity_spec(R)> && requires {
    mp_units::floor<To>(q);
    representation_values<Rep>::one();
  } && std::constructible_from<std::int64_t, Rep>
{
  const auto res_low = mp_units::floor<To>(q);
  // the next whole number up in value, which is one less in a unit with a negative magnitude
  const auto res_high = [&] {
    if constexpr (detail::is_positive_canonical_unit_mag<To>)
      return res_low + quantity{representation_values<Rep>::one(), res_low.reference};
    else
      return res_low - quantity{representation_values<Rep>::one(), res_low.reference};
  }();
  const auto diff0 = q - res_low;
  const auto diff1 = res_high - q;
  if (diff0 == diff1) {
    // The parity test casts to `std::int64_t`, which is undefined when the value does not fit, and
    // that is reachable rather than theoretical. At a magnitude where the ULP is already at least 1
    // the value is integral, `res_high` compares equal to `res_low`, and the difference test above
    // reports a tie that is not one: `round<si::metre>(1e300 * m)` arrives here and casts 1e300 to
    // an integer. Such a value is its own rounding, so return it instead of asking which of two
    // equal answers is even.
    if (!detail::value_fits_in<std::int64_t>(res_low.numerical_value_ref_in(To))) return res_low;
    // TODO How to extend this to custom representation types?
    if (static_cast<std::int64_t>(res_low.numerical_value_ref_in(To)) & 1) return res_high;
    return res_low;
  } else if (diff0 < diff1)
    return res_low;
  return res_high;
}

/**
 * Rounds a quantity point to the nearest whole number of the unit `To`
 *
 * The point is first expressed in `To`, as `qp.in(To)` does, and the quantity it then stores is
 * rounded.
 *
 * @code{.cpp}
 * // a thermometer display that shows whole degrees
 * quantity_point measured = point<deg_C>(21.7);
 * quantity_point displayed = round<deg_C>(measured);  // 22 °C
 * @endcode
 *
 * @param qp the point to round
 * @return The point `qp` rounded to the nearest whole number of `To`
 *
 * @tparam To the unit of the result
 *
 * @see @ref floor for rounding down
 * @see @ref ceil for rounding up
 */
template<Unit auto To, auto R, auto PO, typename Rep>
[[nodiscard]] constexpr QuantityPointOf<quantity_point<R, PO, Rep>::quantity_spec> auto round(
  const quantity_point<R, PO, Rep>& qp)
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(To)), get_quantity_spec(R)> && requires {
    mp_units::floor<To>(qp);
    representation_values<Rep>::one();
  } && std::constructible_from<std::int64_t, Rep>
{
  const auto res_low = mp_units::floor<To>(qp);
  // the next whole number up in value, which is one less in a unit with a negative magnitude
  const auto res_high = [&] {
    if constexpr (detail::is_positive_canonical_unit_mag<To>)
      return res_low + quantity{representation_values<Rep>::one(), res_low.reference};
    else
      return res_low - quantity{representation_values<Rep>::one(), res_low.reference};
  }();
  const auto diff0 = qp - res_low;
  const auto diff1 = res_high - qp;
  if (diff0 == diff1) {
    // The parity test casts to `std::int64_t`, which is undefined when the value does not fit, and
    // that is reachable rather than theoretical. At a magnitude where the ULP is already at least 1
    // the value is integral, `res_high` compares equal to `res_low`, and the difference test above
    // reports a tie that is not one: `round<si::metre>(1e300 * m)` arrives here and casts 1e300 to
    // an integer. Such a value is its own rounding, so return it instead of asking which of two
    // equal answers is even.
    const auto& low_value = res_low.quantity_ref_from(res_low.point_origin).numerical_value_ref_in(To);
    if (!detail::value_fits_in<std::int64_t>(low_value)) return res_low;
    // TODO How to extend this to custom representation types?
    if (static_cast<std::int64_t>(low_value) & 1) return res_high;
    return res_low;
  } else if (diff0 < diff1)
    return res_low;
  return res_high;
}

/**
 * Computes the inverse of a quantity directly in the unit `To`
 *
 * `1 / q` is a quantity in the inverse of the unit of `q`. For an integral representation type
 * its value is often truncated to zero before any conversion can save it. This function
 * scales the dividend first, so that the division gives the value in `To`:
 *
 * @code{.cpp}
 * constexpr quantity period = 10 * us;
 * constexpr quantity lost = 1 / period;                 // 0 1/µs
 * constexpr quantity frequency = inverse<kHz>(period);  // 100 kHz
 * @endcode
 *
 * @param q the quantity to invert
 * @return `1 / q` in the unit `To`
 *
 * @tparam To the unit of the result
 *
 * @see @ref pow for any rational power
 */
template<Unit auto To, auto R, typename Rep>
[[nodiscard]] constexpr Quantity auto inverse(const quantity<R, Rep>& q)
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(To)), dimensionless / get_quantity_spec(R)> && requires {
    representation_values<Rep>::one();
    value_cast<To>(representation_values<Rep>::one() / q);
  }
{
  constexpr QuantitySpec auto spec = get_quantity_spec(To) * quantity<R, Rep>::quantity_spec;
  constexpr Unit auto unit = To * quantity<R, Rep>::unit;
  return spec(representation_values<Rep>::one() * one).in(unit, truncated) / q;
}

/**
 * Computes the square root of the sum of the squares of two quantities
 *
 * The intermediate squares don't overflow or underflow unduly, as with `std::hypot`. Both
 * arguments are converted to their common unit, which is also the unit of the result.
 *
 * @code{.cpp}
 * // the straight-line distance to a place 3 km to the east and 4000 m to the north
 * quantity east = 3. * km;
 * quantity north = 4'000. * m;
 * quantity distance = hypot(east, north);  // 5000 m
 * @endcode
 *
 * @param x the first quantity
 * @param y the second quantity
 * @return The square root of `x² + y²`
 *
 * @see @ref sqrt for the square root of a single quantity
 */
template<auto R1, typename Rep1, auto R2, typename Rep2>
  requires detail::QuantitiesOfTheSameKind<quantity<R1, Rep1>, quantity<R2, Rep2>> && requires(Rep1 v1, Rep2 v2) {
    mp_units::detail::find_common_reference(R1, R2);
    requires requires { hypot(v1, v2); }
#if MP_UNITS_HOSTED
               || requires { std::hypot(v1, v2); }
#endif
               ;
  }
[[nodiscard]] constexpr QuantityOf<decltype(std::declval<quantity<R1, Rep1>>() +
                                            std::declval<quantity<R2, Rep2>>())::quantity_spec> auto
hypot(const quantity<R1, Rep1>& x, const quantity<R2, Rep2>& y) MP_UNITS_POST(r : detail::quantity_is_non_negative(r))
{
  constexpr auto ref = decltype(std::declval<quantity<R1, Rep1>>() + std::declval<quantity<R2, Rep2>>())::reference;
  constexpr auto unit = get_unit(ref);
#if MP_UNITS_HOSTED
  using std::hypot;
#endif
  // negated in a unit with a negative magnitude: see `value_in_is_non_negative`
  const auto value = [&] {
    if constexpr (detail::is_positive_canonical_unit_mag<unit>)
      return hypot(x.numerical_value_in(unit), y.numerical_value_in(unit));
    else
      return -hypot(x.numerical_value_in(unit), y.numerical_value_in(unit));
  }();
  MP_UNITS_POST_COMPAT(detail::value_in_is_non_negative<unit>(value));
  return quantity{value, detail::non_negative_reference<ref>};
}

/**
 * Computes the square root of the sum of the squares of three quantities
 *
 * The intermediate squares don't overflow or underflow unduly, as with `std::hypot`. All
 * arguments are converted to their common unit, which is also the unit of the result.
 *
 * @code{.cpp}
 * // the distance to an aircraft 3 km to the east, 4 km to the north, and 12 km up
 * quantity east = 3. * km;
 * quantity north = 4. * km;
 * quantity up = 12. * km;
 * quantity distance = hypot(east, north, up);  // 13 km
 * @endcode
 *
 * @param x the first quantity
 * @param y the second quantity
 * @param z the third quantity
 * @return The square root of `x² + y² + z²`
 *
 * @see @ref sqrt for the square root of a single quantity
 */
template<auto R1, typename Rep1, auto R2, typename Rep2, auto R3, typename Rep3>
  requires detail::QuantitiesOfTheSameKind<quantity<R1, Rep1>, quantity<R2, Rep2>> &&
           detail::QuantitiesOfTheSameKind<quantity<R1, Rep1>, quantity<R3, Rep3>> &&
           requires(Rep1 v1, Rep2 v2, Rep3 v3) {
             mp_units::detail::find_common_reference(R1, R2, R3);
             requires requires { hypot(v1, v2, v3); }
#if MP_UNITS_HOSTED
                        || requires { std::hypot(v1, v2, v3); }
#endif
                        ;
           }
// The common reference of all three arguments at once, whose unit doesn't depend on their order.
// The unit of `(x + y) + z` can.
[[nodiscard]] constexpr QuantityOf<get_quantity_spec(mp_units::detail::find_common_reference(R1, R2, R3))> auto hypot(
  const quantity<R1, Rep1>& x, const quantity<R2, Rep2>& y, const quantity<R3, Rep3>& z)
  MP_UNITS_POST(r : detail::quantity_is_non_negative(r))
{
  constexpr auto ref = mp_units::detail::find_common_reference(R1, R2, R3);
  constexpr auto unit = get_unit(ref);
#if MP_UNITS_HOSTED
  using std::hypot;
#endif
  // negated in a unit with a negative magnitude: see `value_in_is_non_negative`
  const auto value = [&] {
    if constexpr (detail::is_positive_canonical_unit_mag<unit>)
      return hypot(x.numerical_value_in(unit), y.numerical_value_in(unit), z.numerical_value_in(unit));
    else
      return -hypot(x.numerical_value_in(unit), y.numerical_value_in(unit), z.numerical_value_in(unit));
  }();
  MP_UNITS_POST_COMPAT(detail::value_in_is_non_negative<unit>(value));
  return quantity{value, detail::non_negative_reference<ref>};
}

/**
 * Interpolates linearly between two quantity points
 *
 * The result is the point `a + t * (b - a)`, like `std::lerp`. A factor
 * between 0 and 1 gives a point between `a` and `b`, and a factor outside that range
 * extrapolates. Both points have to be measured from the same origin and are converted to
 * their common unit.
 *
 * @code{.cpp}
 * // an estimate for 9:00 from readings taken at 8:00 and at 12:00
 * constexpr quantity_point morning = point<deg_C>(12.);
 * constexpr quantity_point noon = point<deg_C>(20.);
 * constexpr quantity_point estimate = lerp(morning, noon, 0.25);  // 14 °C
 * @endcode
 *
 * @param a the point for a factor of 0
 * @param b the point for a factor of 1
 * @param t the interpolation factor
 * @return The point `a + t * (b - a)`
 *
 * @tparam Factor the type of the interpolation factor
 *
 * @see @ref midpoint for the point halfway between two points
 */
template<auto R1, auto Origin, typename Rep1, auto R2, typename Rep2, typename Factor>
  requires requires(Rep1 a, Rep2 b, Factor t) {
    mp_units::detail::find_common_reference(R1, R2);
    requires requires { lerp(a, b, t); }
#if MP_UNITS_HOSTED
               || requires { std::lerp(a, b, t); }
#endif
               ;
  }
// `decltype(a - b)` on the parameters crashes GCC 12 once `midpoint` spells its result the same way
[[nodiscard]] constexpr QuantityPointOf<decltype(std::declval<quantity_point<R1, Origin, Rep1>>() -
                                                 std::declval<quantity_point<R2, Origin, Rep2>>())::quantity_spec> auto
lerp(const quantity_point<R1, Origin, Rep1>& a, const quantity_point<R2, Origin, Rep2>& b, const Factor& t)
{
  constexpr auto ref = decltype(std::declval<quantity_point<R1, Origin, Rep1>>() -
                                std::declval<quantity_point<R2, Origin, Rep2>>())::reference;
  constexpr auto unit = get_unit(ref);
#if MP_UNITS_HOSTED
  using std::lerp;
#endif
  return Origin + quantity{lerp(a.quantity_ref_from(Origin).numerical_value_in(unit),
                                b.quantity_ref_from(Origin).numerical_value_in(unit), t),
                           ref};
}

/**
 * Computes the point halfway between two quantity points
 *
 * Two points can't be added, so `(a + b) / 2` doesn't compile. This function gives the point
 * in the middle, like `std::midpoint`. Both points have to be measured
 * from the same origin and are converted to their common unit.
 *
 * @code{.cpp}
 * constexpr quantity_point morning = point<deg_C>(12.);
 * constexpr quantity_point noon = point<deg_C>(20.);
 * constexpr quantity_point halfway = midpoint(morning, noon);  // 16 °C
 * @endcode
 *
 * @param a the first point
 * @param b the second point
 * @return The point halfway between `a` and `b`
 *
 * @see @ref lerp for any other point on the line through two points
 */
template<auto R1, auto Origin, typename Rep1, auto R2, typename Rep2>
  requires requires(Rep1 a, Rep2 b) {
    mp_units::detail::find_common_reference(R1, R2);
    requires requires { midpoint(a, b); }
#if MP_UNITS_HOSTED || __cpp_lib_freestanding_numeric >= 202502L
               || requires { std::midpoint(a, b); }
#endif
               ;
  }
[[nodiscard]] constexpr QuantityPointOf<decltype(std::declval<quantity_point<R1, Origin, Rep1>>() -
                                                 std::declval<quantity_point<R2, Origin, Rep2>>())::quantity_spec> auto
midpoint(const quantity_point<R1, Origin, Rep1>& a, const quantity_point<R2, Origin, Rep2>& b)
{
  constexpr auto ref = decltype(std::declval<quantity_point<R1, Origin, Rep1>>() -
                                std::declval<quantity_point<R2, Origin, Rep2>>())::reference;
  constexpr auto unit = get_unit(ref);
#if MP_UNITS_HOSTED || __cpp_lib_freestanding_numeric >= 202502L
  using std::midpoint;
#endif
  return Origin + quantity{midpoint(a.quantity_ref_from(Origin).numerical_value_in(unit),
                                    b.quantity_ref_from(Origin).numerical_value_in(unit)),
                           ref};
}

}  // namespace mp_units
