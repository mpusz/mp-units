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
#include <mp-units/bits/unsatisfied.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework/quantity_concepts.h>
#include <mp-units/framework/quantity_point_concepts.h>
#include <mp-units/framework/reference.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <type_traits>
#endif
#endif

MP_UNITS_EXPORT
namespace mp_units {

/**
 * Forces a quantity to another quantity type of the same hierarchy
 *
 * The cast doesn't change the value (the unit, the representation type, and the numerical
 * value of `q` stay the same), only the quantity specification becomes `ToQS`. The cast exists
 * for two quantities of the same kind on different branches of a hierarchy, such as _distance_
 * and _height_, which neither an implicit nor an explicit conversion connects:
 *
 * @code{.cpp}
 * // the height a glider with a glide ratio of 40 loses over the distance left to the finish
 * quantity distance_left = isq::distance(60. * km);
 * quantity glide_ratio = 40. * one;
 * // auto lost = isq::height(distance_left / glide_ratio);                  // ❌ a distance isn't a height
 * quantity lost = quantity_cast<isq::height>(distance_left / glide_ratio);  // 1.5 km
 * @endcode
 *
 * The cast also performs every conversion that an explicit conversion does. Where the explicit
 * conversion compiles, as `isq::width(isq::length(42 * m))` does, prefer it because it is
 * stricter. Two quantities that share only a dimension, such as _frequency_ and _activity_,
 * can't be cast.
 *
 * @param q the quantity to cast
 * @return `q` as a quantity of `ToQS`
 *
 * @tparam ToQS the quantity specification of the result
 *
 * @see @ref utility::castable for testing whether the quantity specifications allow the cast
 * @see [Quantity Specification Conversions](docs:users_guide/advanced_topics/quantity_spec_conversions#outcomes) for
 * the rules
 */
template<QuantitySpec auto ToQS, typename FwdQ, Quantity Q = std::remove_cvref_t<FwdQ>>
  requires(mp_units::utility::castable(Q::quantity_spec, ToQS) ||
           detail::unsatisfied<"'{}' cannot be cast to '{}'">(detail::type_name(Q::quantity_spec),
                                                              detail::type_name(ToQS))) &&
          requires { typename quantity<make_reference(ToQS, Q::unit), typename Q::rep>; }
[[nodiscard]] constexpr Quantity auto quantity_cast(FwdQ&& q)
{
  return quantity{std::forward<FwdQ>(q).numerical_value_is_an_implementation_detail_, make_reference(ToQS, Q::unit)};
}

/**
 * Forces a quantity point to another quantity type of the same hierarchy
 *
 * The cast doesn't change the point (the point origin, the unit, the representation type, and
 * the numerical value of `qp` stay the same), only the quantity specification becomes `ToQS`.
 * The origin has to suit `ToQS` as well (see @ref PointOriginFor), so a point measured from an
 * origin of _length_ can be cast to _width_, while one measured from an origin of _height_
 * can't.
 *
 * @param qp the point to cast
 * @return The point `qp` as a point of `ToQS`
 *
 * @tparam ToQS the quantity specification of the result
 *
 * @see @ref utility::castable for testing whether the quantity specifications allow the cast
 */
template<QuantitySpec auto ToQS, typename FwdQP, QuantityPoint QP = std::remove_cvref_t<FwdQP>>
  requires(mp_units::utility::castable(QP::quantity_spec, ToQS) ||
           detail::unsatisfied<"'{}' cannot be cast to '{}'">(detail::type_name(QP::quantity_spec),
                                                              detail::type_name(ToQS))) &&
          requires { typename quantity_point<make_reference(ToQS, QP::unit), QP::point_origin, typename QP::rep>; }
[[nodiscard]] constexpr QuantityPoint auto quantity_cast(FwdQP&& qp)
{
  return quantity_point{quantity_cast<ToQS>(std::forward<FwdQP>(qp).quantity_from_origin_is_an_implementation_detail_),
                        // NOLINTNEXTLINE(bugprone-use-after-move)
                        qp.point_origin};
}

}  // namespace mp_units
