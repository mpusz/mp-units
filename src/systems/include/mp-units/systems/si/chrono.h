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

#include <mp-units/bits/requires_hosted.h>
//
#include <mp-units/bits/module_macros.h>
#include <mp-units/compat_macros.h>
#include <mp-units/systems/isq/si_quantities.h>
#include <mp-units/systems/si/non_si.h>
#include <mp-units/systems/si/prefixes.h>
#include <mp-units/systems/si/units.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/quantity_point.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <chrono>
#include <type_traits>
#endif
#endif

namespace mp_units {

namespace detail {

template<typename Period>
[[nodiscard]] consteval auto time_unit_from_chrono_period()
{
  using namespace si;

  if constexpr (std::is_same_v<Period, std::chrono::nanoseconds::period>)
    return nano<second>;
  else if constexpr (std::is_same_v<Period, std::chrono::microseconds::period>)
    return micro<second>;
  else if constexpr (std::is_same_v<Period, std::chrono::milliseconds::period>)
    return milli<second>;
  else if constexpr (std::is_same_v<Period, std::chrono::seconds::period>)
    return second;
  else if constexpr (std::is_same_v<Period, std::chrono::minutes::period>)
    return minute;
  else if constexpr (std::is_same_v<Period, std::chrono::hours::period>)
    return hour;
  else if constexpr (std::is_same_v<Period, std::chrono::days::period>)
    return day;
  else if constexpr (std::is_same_v<Period, std::chrono::weeks::period>)
    return mag<7> * day;
  else
    return mag_ratio<Period::num, Period::den> * second;
}

}  // namespace detail

// specialization is exported automatically because the primary template is exported;
// MSVC (C7760) rejects `export` applied directly to a partial specialization
template<typename Rep, typename Period>
struct quantity_like_traits<std::chrono::duration<Rep, Period>> {
  static constexpr auto reference = detail::time_unit_from_chrono_period<Period>();
  static constexpr bool explicit_import = false;
  static constexpr bool explicit_export = false;
  using rep = Rep;
  using T = std::chrono::duration<Rep, Period>;

  [[nodiscard]] static constexpr rep to_numerical_value(const T& q) noexcept(std::is_nothrow_copy_constructible_v<rep>)
  {
    return q.count();
  }

  [[nodiscard]] static constexpr T from_numerical_value(const rep& val) noexcept(
    std::is_nothrow_copy_constructible_v<rep>)
  {
    return T(val);
  }
};

template<typename C>
struct chrono_point_origin_ final : absolute_point_origin<isq::time> {
  using clock = C;
};
/**
 * The epoch of the `std::chrono` clock `C`, as a point origin
 *
 * A quantity point measured from it converts to and from `std::chrono::time_point<C>`:
 *
 * @code{.cpp}
 * using timestamp =
 *   quantity_point<isq::time[si::second], chrono_point_origin<std::chrono::system_clock>>;
 *
 * const timestamp takeoff(std::chrono::system_clock::now());
 * @endcode
 *
 * @tparam C the clock
 *
 * @see [Converting External Quantity Types](docs:how_to_guides/integration/converting_external_quantity_types)
 */
MP_UNITS_EXPORT template<typename C>
constexpr chrono_point_origin_<C> chrono_point_origin;

MP_UNITS_EXPORT_BEGIN

template<typename C, typename Rep, typename Period>
struct quantity_point_like_traits<std::chrono::time_point<C, std::chrono::duration<Rep, Period>>> {
  static constexpr auto reference = detail::time_unit_from_chrono_period<Period>();
  static constexpr auto point_origin = chrono_point_origin<C>;
  static constexpr bool explicit_import = false;
  static constexpr bool explicit_export = false;
  using rep = Rep;
  using T = std::chrono::time_point<C, std::chrono::duration<Rep, Period>>;

  [[nodiscard]] static constexpr rep to_numerical_value(const T& tp) noexcept(std::is_nothrow_copy_constructible_v<rep>)
  {
    return tp.time_since_epoch().count();
  }

  [[nodiscard]] static constexpr T from_numerical_value(const rep& val) noexcept(
    std::is_nothrow_copy_constructible_v<rep>)
  {
    return T(std::chrono::duration<Rep, Period>(val));
  }
};

namespace detail {

[[nodiscard]] constexpr auto as_ratio(UnitMagnitude auto m)
  requires(is_rational(m))
{
  return std::ratio<get_value<std::intmax_t>(numerator(m)), get_value<std::intmax_t>(denominator(m))>{};
}

}  // namespace detail

/**
 * Converts a quantity of _duration_ to the `std::chrono::duration` of the same representation and unit
 *
 * Where the code names a `std::chrono::duration` type, a quantity converts to it implicitly,
 * as long as the value isn't truncated, e.g., `std::chrono::milliseconds d = 250 * ms;`.
 * The standard names only a few such types, and all of them count in integers, while most
 * quantities hold a `double`. For those, the user would have to spell the type out, with the
 * period worked out from the unit, e.g., `std::chrono::duration<double, std::ratio<3600>>` for
 * hours. Code that names no type at all, such as `auto` or a function template like
 * `std::this_thread::sleep_for`, has nothing to convert to. This function returns the
 * `std::chrono::duration` that matches the quantity: the same representation type, and the
 * unit as the period.
 *
 * @code{.cpp}
 * constexpr quantity exposure = 2.5 * ms;
 * std::this_thread::sleep_for(to_chrono_duration(exposure));  // passes a std::chrono::duration<double, std::milli>
 * @endcode
 *
 * @param q the quantity to convert
 * @return The `std::chrono::duration` holding the value of `q`
 *
 * @tparam Q the type of the quantity
 *
 * @see @ref to_chrono_time_point for a quantity point
 * @see [Converting External Quantity Types](docs:how_to_guides/integration/converting_external_quantity_types)
 */
template<QuantityOf<isq::duration> Q>
[[nodiscard]] constexpr auto to_chrono_duration(const Q& q)
{
  return std::chrono::duration<typename Q::rep,
                               decltype(detail::as_ratio(mp_units::detail::get_canonical_unit(Q::unit).mag))>{q};
}

/**
 * Converts a quantity point to the `std::chrono::time_point` of the same clock, representation, and unit
 *
 * The point has to be measured from @ref chrono_point_origin of a clock, or from an origin
 * defined relative to it. Where the code names a `std::chrono::time_point` type, a point
 * measured from @ref chrono_point_origin converts to it implicitly, as long as the value isn't
 * truncated, e.g., a point of `int` seconds to `std::chrono::sys_seconds`.
 * As with @ref to_chrono_duration, the ready-made types such as `std::chrono::sys_seconds`
 * count in integers, so a point that holds a `double` needs its type spelled out, e.g.,
 * `std::chrono::time_point<std::chrono::system_clock, std::chrono::duration<double>>`. Code
 * that names no type, such as `auto` or a function template like
 * `std::this_thread::sleep_until`, has nothing to convert to, and a point measured from an
 * origin defined relative to the clock's one has no implicit conversion at all. This function
 * returns the `std::chrono::time_point` that matches the point: the clock of its origin, the
 * same representation type, and the unit as the period.
 *
 * @code{.cpp}
 * quantity_point deadline = chrono_point_origin<std::chrono::system_clock> + 1.7e9 * s;
 * std::this_thread::sleep_until(to_chrono_time_point(deadline));  // passes a time_point of duration<double>
 * @endcode
 *
 * @param qp the point to convert
 * @return The `std::chrono::time_point` of the same instant
 *
 * @tparam QP the type of the quantity point
 *
 * @see @ref to_chrono_duration for a quantity
 * @see @ref chrono_point_origin for the origin of such a point
 * @see [Converting External Quantity Types](docs:how_to_guides/integration/converting_external_quantity_types)
 */
template<QuantityPointOf<isq::time> QP>
  requires is_specialization_of<MP_UNITS_NONCONST_TYPE(QP::absolute_point_origin), chrono_point_origin_>
[[nodiscard]] constexpr auto to_chrono_time_point(const QP& qp)
{
  using clock = decltype(QP::absolute_point_origin)::clock;
  using rep = QP::rep;
  using ret_type = std::chrono::time_point<
    clock, std::chrono::duration<rep, decltype(detail::as_ratio(mp_units::detail::get_canonical_unit(QP::unit).mag))>>;
  return ret_type(to_chrono_duration(qp - qp.absolute_point_origin));
}

MP_UNITS_EXPORT_END

}  // namespace mp_units
