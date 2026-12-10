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
#include <mp-units/systems/isq/si_quantities.h>
#include <mp-units/systems/si/units.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/quantity.h>
#include <mp-units/framework/rounding.h>
#include <mp-units/framework/unit.h>
#include <mp-units/framework/value_cast.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cmath>
#endif
#endif


MP_UNITS_EXPORT
namespace mp_units::si {
/**
 * Computes the sine of an angular measure
 *
 * The angle may be in any unit of _angular measure_, and the result is a _dimensionless_ quantity in
 * @ref one:
 *
 * @code{.cpp}
 * // snippet-template: si
 * // the eastward part of a velocity on a heading of 30°
 * quantity heading = 30. * deg;
 * quantity speed = 12. * (m / s);
 * quantity east = speed * si::sin(heading);  // 6 m/s
 * @endcode
 *
 * A quantity of a strict kind under _angular measure_, such as `isq::loss_angle` or a user's bearing, is
 * accepted too: the function accepts every angle.
 *
 * An integral representation is converted to floating point before the angle is converted to
 * radians, so `si::sin(90 * deg)` is `1`.
 *
 * @param q the angle
 * @return The sine of `q`
 *
 * @see @ref si::asin for the inverse
 * @see @ref angular::sin for the version of the `angular` system
 */
template<Reference auto R, typename Rep>
  requires(mp_units::utility::implicitly_convertible(get_quantity_spec(R), isq::angular_measure) ||
           mp_units::utility::is_derived_from(get_quantity_spec(R), isq::angular_measure)) &&
          requires(const quantity<R, Rep>& q, Rep v) {
            q.numerical_value_in(radian, truncated);
            requires requires { sin(v); } || requires { std::sin(v); };
          }
[[nodiscard]] inline QuantityOf<dimensionless> auto sin(const quantity<R, Rep>& q)
{
  using std::sin;
  if constexpr (!treat_as_floating_point<Rep>) {
    // check what is the return type when called with the integral value
    using rep = decltype(sin(q.numerical_value_in(radian, truncated)));
    // use this type ahead of calling the function to prevent narrowing if a unit conversion is needed
    return quantity{sin(value_cast<rep>(q).numerical_value_in(radian)), possibly_negative(dimensionless)[one]};
  } else
    return quantity{sin(q.numerical_value_in(radian)), possibly_negative(dimensionless)[one]};
}

/**
 * Computes the cosine of an angular measure
 *
 * The angle may be in any unit of _angular measure_, and the result is a _dimensionless_ quantity in
 * @ref one:
 *
 * @code{.cpp}
 * // snippet-template: si
 * // the northward part of a velocity on a heading of 30°
 * quantity heading = 30. * deg;
 * quantity speed = 12. * (m / s);
 * quantity north = speed * si::cos(heading);  // 10.3923 m/s
 * @endcode
 *
 * A quantity of a strict kind under _angular measure_, such as `isq::loss_angle` or a user's bearing, is
 * accepted too: the function accepts every angle.
 *
 * An integral representation is converted to floating point before the angle is converted to
 * radians, so `si::cos(180 * deg)` is `-1`.
 *
 * @param q the angle
 * @return The cosine of `q`
 *
 * @see @ref si::acos for the inverse
 * @see @ref angular::cos for the version of the `angular` system
 */
template<Reference auto R, typename Rep>
  requires(mp_units::utility::implicitly_convertible(get_quantity_spec(R), isq::angular_measure) ||
           mp_units::utility::is_derived_from(get_quantity_spec(R), isq::angular_measure)) &&
          requires(const quantity<R, Rep>& q, Rep v) {
            q.numerical_value_in(radian, truncated);
            requires requires { cos(v); } || requires { std::cos(v); };
          }
[[nodiscard]] inline QuantityOf<dimensionless> auto cos(const quantity<R, Rep>& q)
{
  using std::cos;
  if constexpr (!treat_as_floating_point<Rep>) {
    // check what is the return type when called with the integral value
    using rep = decltype(cos(q.numerical_value_in(radian, truncated)));
    // use this type ahead of calling the function to prevent narrowing if a unit conversion is needed
    return quantity{cos(value_cast<rep>(q).numerical_value_in(radian)), possibly_negative(dimensionless)[one]};
  } else
    return quantity{cos(q.numerical_value_in(radian)), possibly_negative(dimensionless)[one]};
}

/**
 * Computes the tangent of an angular measure
 *
 * The angle may be in any unit of _angular measure_, and the result is a _dimensionless_ quantity in
 * @ref one:
 *
 * @code{.cpp}
 * // snippet-template: si
 * // the rise of a road with a slope of 5° over a horizontal distance of 200 m
 * quantity slope = 5. * deg;
 * quantity rise = 200. * m * si::tan(slope);  // 17.4977 m
 * @endcode
 *
 * A quantity of a strict kind under _angular measure_, such as `isq::loss_angle` or a user's bearing, is
 * accepted too: the function accepts every angle.
 *
 * An integral representation is converted to floating point before the angle is converted to
 * radians, so `si::tan(45 * deg)` is close to `1` instead of `0` (the tangent of 45° truncated to 0 rad).
 *
 * @param q the angle
 * @return The tangent of `q`
 *
 * @see @ref si::atan for the inverse
 * @see @ref angular::tan for the version of the `angular` system
 */
template<Reference auto R, typename Rep>
  requires(mp_units::utility::implicitly_convertible(get_quantity_spec(R), isq::angular_measure) ||
           mp_units::utility::is_derived_from(get_quantity_spec(R), isq::angular_measure)) &&
          requires(const quantity<R, Rep>& q, Rep v) {
            q.numerical_value_in(radian, truncated);
            requires requires { tan(v); } || requires { std::tan(v); };
          }
[[nodiscard]] inline QuantityOf<dimensionless> auto tan(const quantity<R, Rep>& q)
{
  using std::tan;
  if constexpr (!treat_as_floating_point<Rep>) {
    // check what is the return type when called with the integral value
    using rep = decltype(tan(q.numerical_value_in(radian, truncated)));
    // use this type ahead of calling the function to prevent narrowing if a unit conversion is needed
    return quantity{tan(value_cast<rep>(q).numerical_value_in(radian)), possibly_negative(dimensionless)[one]};
  } else
    return quantity{tan(q.numerical_value_in(radian)), possibly_negative(dimensionless)[one]};
}

/**
 * Computes the arc sine of a dimensionless quantity
 *
 * The argument may be in any unit of a _dimensionless_ quantity, such as the ratio of two
 * lengths, and the result is an angular measure in @ref si::radian:
 *
 * @code{.cpp}
 * // snippet-template: si
 * // the incline of a 3 m ramp that rises 1.5 m
 * quantity rise = 1.5 * m;
 * quantity ramp = 3. * m;
 * quantity incline = si::asin(rise / ramp).in(deg);  // 30°
 * @endcode
 *
 * An integral representation is converted to floating point before the call.
 *
 * @param q the sine, in `[-1, 1]`
 * @return The arc sine of `q`, in radians
 *
 * @see @ref si::sin for the inverse
 * @see @ref angular::asin for the version of the `angular` system
 */
template<ReferenceOf<dimensionless> auto R, typename Rep>
  requires requires(Rep v) { asin(v); } || requires(Rep v) { std::asin(v); }
[[nodiscard]] inline QuantityOf<isq::angular_measure> auto asin(const quantity<R, Rep>& q)
{
  using std::asin;
  if constexpr (!treat_as_floating_point<Rep>) {
    // check what is the return type when called with the integral value
    using rep = decltype(asin(q.numerical_value_in(one, truncated)));
    // use this type ahead of calling the function to prevent narrowing if a unit conversion is needed
    return quantity{asin(value_cast<rep>(q).numerical_value_in(one)), radian};
  } else
    return quantity{asin(q.numerical_value_in(one)), radian};
}

/**
 * Computes the arc cosine of a dimensionless quantity
 *
 * The argument may be in any unit of a _dimensionless_ quantity, such as the ratio of two
 * lengths, and the result is an angular measure in @ref si::radian:
 *
 * @code{.cpp}
 * // snippet-template: si
 * // the angle between the floor and a 5 m ladder whose foot is 2.5 m from the wall
 * quantity foot = 2.5 * m;
 * quantity ladder = 5. * m;
 * quantity incline = si::acos(foot / ladder).in(deg);  // 60°
 * @endcode
 *
 * An integral representation is converted to floating point before the call.
 *
 * @param q the cosine, in `[-1, 1]`
 * @return The arc cosine of `q`, in radians
 *
 * @see @ref si::cos for the inverse
 * @see @ref angular::acos for the version of the `angular` system
 */
template<ReferenceOf<dimensionless> auto R, typename Rep>
  requires requires(Rep v) { acos(v); } || requires(Rep v) { std::acos(v); }
[[nodiscard]] inline QuantityOf<isq::angular_measure> auto acos(const quantity<R, Rep>& q)
{
  using std::acos;
  if constexpr (!treat_as_floating_point<Rep>) {
    // check what is the return type when called with the integral value
    using rep = decltype(acos(q.numerical_value_in(one, truncated)));
    // use this type ahead of calling the function to prevent narrowing if a unit conversion is needed
    return quantity{acos(value_cast<rep>(q).numerical_value_in(one)), radian};
  } else
    return quantity{acos(q.numerical_value_in(one)), radian};
}

/**
 * Computes the arc tangent of a dimensionless quantity
 *
 * The argument may be in any unit of a _dimensionless_ quantity, such as the ratio of two
 * lengths, and the result is an angular measure in @ref si::radian:
 *
 * @code{.cpp}
 * // snippet-template: si
 * // the pitch of a roof that rises 3 m over a horizontal run of 4 m
 * quantity rise = 3. * m;
 * quantity run = 4. * m;
 * quantity pitch = si::atan(rise / run).in(deg);  // 36.8699°
 * @endcode
 *
 * An integral representation is converted to floating point before the call.
 *
 * @param q the tangent
 * @return The arc tangent of `q`, in radians
 *
 * @see @ref si::tan for the inverse
 * @see @ref angular::atan for the version of the `angular` system
 */
template<ReferenceOf<dimensionless> auto R, typename Rep>
  requires requires(Rep v) { atan(v); } || requires(Rep v) { std::atan(v); }
[[nodiscard]] inline QuantityOf<isq::angular_measure> auto atan(const quantity<R, Rep>& q)
{
  using std::atan;
  if constexpr (!treat_as_floating_point<Rep>) {
    // check what is the return type when called with the integral value
    using rep = decltype(atan(q.numerical_value_in(one, truncated)));
    // use this type ahead of calling the function to prevent narrowing if a unit conversion is needed
    return quantity{atan(value_cast<rep>(q).numerical_value_in(one)), radian};
  } else
    return quantity{atan(q.numerical_value_in(one)), radian};
}

/**
 * Computes the arc tangent of `y/x` from two quantities
 *
 * The two arguments may be in different units, and are converted to their common unit first.
 * Their signs select the quadrant, which @ref si::atan of their ratio can't tell apart. The
 * result is an angular measure in @ref si::radian:
 *
 * @code{.cpp}
 * // snippet-template: si
 * // the bearing of a course, measured clockwise from north
 * quantity east = 10.8 * (km / h);
 * quantity north = 4. * (m / s);
 * quantity bearing = si::atan2(east, north).in(deg);  // 36.8699°
 * @endcode
 *
 * An integral representation is converted to floating point before the call.
 *
 * @param y the `y` coordinate
 * @param x the `x` coordinate
 * @return The angle of the point `(x, y)` from the positive `x` axis, in radians
 *
 * @see @ref si::atan for a ratio
 * @see @ref angular::atan2 for the version of the `angular` system
 */
template<auto R1, typename Rep1, auto R2, typename Rep2>
  requires requires(Rep1 v1, Rep2 v2) {
    typename std::common_type_t<quantity<R1, Rep1>, quantity<R2, Rep2>>;
    requires requires { atan2(v1, v2); } || requires { std::atan2(v1, v2); };
  }
[[nodiscard]] inline QuantityOf<isq::angular_measure> auto atan2(const quantity<R1, Rep1>& y,
                                                                 const quantity<R2, Rep2>& x)
{
  constexpr auto ref = std::common_type_t<quantity<R1, Rep1>, quantity<R2, Rep2>>::reference;
  constexpr auto unit = get_unit(ref);
  using std::atan2;
  if constexpr (!treat_as_floating_point<Rep1> || !treat_as_floating_point<Rep2>) {
    // check what is the return type when called with the integral value
    using rep = decltype(atan2(y.numerical_value_in(unit, truncated), x.numerical_value_in(unit, truncated)));
    // use this type ahead of calling the function to prevent narrowing if a unit conversion is needed
    return quantity{atan2(value_cast<rep>(y).numerical_value_in(unit), value_cast<rep>(x).numerical_value_in(unit)),
                    radian};
  } else
    return quantity{atan2(y.numerical_value_in(unit), x.numerical_value_in(unit)), radian};
}

}  // namespace mp_units::si
