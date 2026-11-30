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
#include <mp-units/ext/contracts.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity.h>
#include <mp-units/framework/unit.h>
#include <mp-units/utility/format.h>
#include <mp-units/utility/representation.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <cmath>
#include <compare>
#include <concepts>
#include <iosfwd>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#endif
#endif

namespace mp_units::utility {

namespace detail {

// A quantity or a point whose representation is the `uncertain` specialization `U`, or its exact
// `value_type`. The other operand of a hidden friend of `U` may be exact, and requiring one of these
// two representations keeps the friends of two different `uncertain` specializations from both
// being viable for the same call.
template<typename Q, typename U>
concept MeasuredOrExact = std::same_as<typename Q::rep, U> || std::same_as<typename Q::rep, typename U::value_type>;

// A measured quantity or point with the representation `U`, and two exact limits it compares with
template<typename Val, typename Lower, typename Upper, typename U>
concept BoundedBy = (mp_units::Quantity<Val> || mp_units::QuantityPoint<Val>) && std::same_as<typename Val::rep, U> &&
                    requires(const Val& val, const Lower& lower_limit, const Upper& upper_limit) {
                      { lower_limit <= val } -> std::convertible_to<bool>;
                      { val <= upper_limit } -> std::convertible_to<bool>;
                      { upper_limit < lower_limit } -> std::convertible_to<bool>;
                    };

}  // namespace detail

/**
 * A representation type for values with uncertainties
 *
 * This class represents a value with its associated uncertainty (standard deviation),
 * providing automatic uncertainty propagation through mathematical operations.
 *
 * @tparam T The underlying real scalar type (e.g., double, float)
 *
 * **Uncertainty Propagation:**
 *
 * The class implements first-order uncertainty propagation (linear approximation) using
 * standard formulas from error analysis:
 *
 * - Addition/Subtraction: σ² = σ_x² + σ_y² (quadrature sum)
 * - Multiplication: σ_f² = (y·σ_x)² + (x·σ_y)² (partial derivatives in quadrature)
 * - Division: σ_f² = (σ_x/y)² + (x·σ_y/y²)²
 * - Functions: σ_f = |df/dx| × σ_x (derivative times uncertainty)
 *
 * **Important Assumptions and Limitations:**
 *
 * 1. **Independent Variables:** All values are assumed to be statistically independent.
 *    Operations like `x - x` will give non-zero uncertainty (should be zero for perfectly
 *    correlated variables). For correlated values, a more sophisticated approach with
 *    covariance matrices would be needed.
 *
 * 2. **First-Order Approximation:** Uses linear approximation (first derivative only).
 *    This is accurate when uncertainties are small relative to the values. For large
 *    relative uncertainties or highly non-linear functions, higher-order terms may be needed.
 *
 * 3. **Gaussian Distribution:** Assumes uncertainties represent one standard deviation (σ)
 *    of normally distributed errors. Not suitable for systematic errors or non-Gaussian
 *    distributions without additional consideration.
 *
 * 4. **No Correlation Tracking:** The class does not track which values are derived
 *    from common sources, so it cannot detect or handle correlations automatically.
 *
 * **When to Use:**
 * - Combining independent measurements from different instruments
 * - Propagating random uncertainties through calculations
 * - Working with measured physical constants (see `measurement_of`)
 *
 * **When NOT to Use:**
 * - When values are correlated (e.g., `f(x,x)` where x appears multiple times)
 * - When systematic uncertainties dominate
 * - When uncertainties are large relative to values (>10%)
 * - For Monte Carlo simulations (use direct sampling instead)
 *
 * **Example:**
 * @code
 * // snippet-template: utility
 * quantity length = utility::uncertain{10.0, 0.1} * m;  // 10.0 ± 0.1 m
 * quantity width = utility::uncertain{5.0, 0.05} * m;   // 5.0 ± 0.05 m
 * quantity area = length * width;                       // 50.0 ± 0.71 m²
 * @endcode
 */
// The element type is constrained (rather than left a bare `typename`) so that an unsupported one
// is rejected where `uncertain<T>` is named instead of deep inside a propagation formula:
// - `RealScalar` is what the propagation relies on - a real field (`hypot` and the derivative
//   formulas are real-valued) that is totally ordered (the uncertainty precondition compares
//   against zero),
// - `disable_representation` additionally excludes the types the library itself refuses to store
//   in a `quantity` (notably `bool`), so `uncertain<T>` is never a valid representation built on
//   an invalid one. It is checked directly rather than through `RepresentationOf` because the
//   latter needs the quantity-character machinery, which is not complete at this include point,
// - `representation_values<T>::zero()` is what the uncertainty precondition compares against.
//   `RealScalar` does not imply it: it requires `std::copyable` and `std::equality_comparable`
//   rather than `std::regular`, so neither default-construction nor construction from `int` is
//   guaranteed. Stating it here also keeps the requirement independent of whether the
//   precondition macro expands to anything in a given configuration,
// - `std::three_way_comparable` is what the order of `uncertain<T>` is defined by: it compares the
//   central values with `<=>`.
MP_UNITS_EXPORT template<typename T>
  requires RealScalar<T> && (!disable_representation<T>) && requires { representation_values<T>::zero(); } &&
           std::three_way_comparable<T>
class uncertain {
public:
  using value_type = T;

  [[nodiscard]] uncertain() = default;

  /**
   * Converts an exact value to an uncertain one (value ± 0)
   *
   * Intentionally implicit - an exact value is losslessly representable as an uncertain value
   * with a zero uncertainty, which lets exact quantities join uncertainty propagation in
   * mixed-representation arithmetic.
   */
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  [[nodiscard]] constexpr explicit(false) uncertain(value_type val) : value_(std::move(val)) {}

  /**
   * Constructs an uncertain value
   *
   * @param val The central value
   * @param err The absolute standard uncertainty (must be non-negative)
   */
  // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
  // The predicate names the parameter, not the member: a constructor's contract is checked before
  // the member initializers run, and naming `uncertainty_` there is ill-formed ("'this' required
  // when accessing a member").
  [[nodiscard]] constexpr explicit uncertain(value_type val, value_type err)
    MP_UNITS_PRE(!(err < representation_values<value_type>::zero())) :
      value_(std::move(val)), uncertainty_(std::move(err))
  {
    MP_UNITS_EXPECTS(!(err < representation_values<value_type>::zero()));
  }

  /// Returns the central value
  [[nodiscard]] constexpr const value_type& value() const { return value_; }

  /// Returns the absolute uncertainty (standard deviation)
  [[nodiscard]] constexpr const value_type& uncertainty() const { return uncertainty_; }

  /// Returns the relative standard uncertainty (σ/|x|)
  ///
  /// The absolute value follows GUM and the VIM: a relative standard uncertainty is a magnitude
  /// and is never negative, while the central value may well be (CODATA publishes negative
  /// magnetic moments and g-factors).
  // A zero central value is only a problem for an integral representation, where the division is
  // undefined; `uncertain<int>` is a supported instantiation. For a floating-point one the result
  // is an infinity, which is the honest answer for a relative uncertainty about zero. Written as a
  // disjunction rather than an `if constexpr` so it can sit on the declaration.
  [[nodiscard]] constexpr value_type relative_uncertainty() const
    MP_UNITS_PRE(treat_as_floating_point<value_type> || value() != representation_values<value_type>::zero())
  {
    MP_UNITS_EXPECTS(treat_as_floating_point<value_type> || value() != representation_values<value_type>::zero());
    using std::abs;
    return uncertainty() / abs(value());
  }

  /// Returns the lower bound of the uncertainty interval (value - σ)
  [[nodiscard]] constexpr value_type lower_bound() const { return value() - uncertainty(); }

  /// Returns the upper bound of the uncertainty interval (value + σ)
  [[nodiscard]] constexpr value_type upper_bound() const { return value() + uncertainty(); }

  /**
   * Returns the expanded uncertainty U = k·σ (GUM 6.2.1)
   *
   * @param coverage_factor The coverage factor `k`. The default `2` gives a coverage probability
   *        of about 95 % for a normal distribution (GUM 6.3.3).
   */
  [[nodiscard]] constexpr value_type expanded_uncertainty(value_type coverage_factor = static_cast<value_type>(2)) const
    MP_UNITS_PRE(!(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_EXPECTS(!(coverage_factor < representation_values<value_type>::zero()));
    return coverage_factor * uncertainty();
  }

  // Deferred reason 1 for every hidden friend below that takes a coverage factor.

  /**
   * Checks whether two measured values agree within their uncertainties
   *
   * Metrological compatibility (VIM 2.47): `|x - y| <= k·√(σ_x² + σ_y²)`. An exact value is the
   * case `σ = 0`, so the same function checks a measurement against a reference value. The two
   * values are taken as independent. Unlike `==`, the relation is not transitive.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // two laboratories measure the same acceleration of free fall
   * utility::uncertain lab_a{9.81, 0.02};
   * utility::uncertain lab_b{9.86, 0.02};
   * bool agree = metrologically_compatible(lab_a, lab_b);                   // true
   * bool agree_at_one_sigma = metrologically_compatible(lab_a, lab_b, 1.);  // false
   * @endcode
   *
   * @param lhs the first value
   * @param rhs the second value
   * @param coverage_factor the coverage factor `k`, `2` (about 95 % for a normal distribution) by
   *        default, which must not be negative
   * @return `true` if the central values differ by at most `k` times the standard uncertainty of
   *         their difference
   *
   * @see @ref certainly_within for comparing a measured value with the limits of a specification
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  [[nodiscard]] friend constexpr bool metrologically_compatible(const uncertain& lhs, const uncertain& rhs,
                                                                value_type coverage_factor = static_cast<value_type>(2))
    MP_UNITS_PRE_DEFERRED(!(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(coverage_factor < representation_values<value_type>::zero()));
    using std::abs;
    using std::hypot;
    return abs(lhs.value() - rhs.value()) <= coverage_factor * hypot(lhs.uncertainty(), rhs.uncertainty());
  }

  /**
   * Checks whether the whole expanded uncertainty interval lies within the limits
   *
   * Conformity with a specification (JCGM 106): the value is accepted only if
   * `[value - U, value + U]`, with `U = k·σ`, fits inside the limits.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * utility::uncertain diameter{10.04, 0.01};
   * bool accepted = certainly_within(diameter, 9.95, 10.05);  // false, 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured value
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, `2` (about 95 % for a normal distribution) by
   *        default, which must not be negative
   * @return `true` if `[value - U, value + U]` lies within `[lower_limit, upper_limit]`
   *
   * @see @ref possibly_within for the interval that only has to overlap the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  [[nodiscard]] friend constexpr bool certainly_within(const uncertain& val, const value_type& lower_limit,
                                                       const value_type& upper_limit,
                                                       value_type coverage_factor = static_cast<value_type>(2))
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const value_type expanded = val.expanded_uncertainty(coverage_factor);
    return lower_limit <= val.value() - expanded && val.value() + expanded <= upper_limit;
  }

  /**
   * Checks whether the expanded uncertainty interval overlaps the limits
   *
   * It returns `true` when the interval `[value - U, value + U]`, with `U = k·σ`, has at least
   * one point in common with the limits, so the value can't be rejected as outside them.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * utility::uncertain diameter{10.04, 0.01};
   * bool not_rejected = possibly_within(diameter, 9.95, 10.05);  // true, although 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured value
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, `2` (about 95 % for a normal distribution) by
   *        default, which must not be negative
   * @return `true` if `[value - U, value + U]` overlaps `[lower_limit, upper_limit]`
   *
   * @see @ref certainly_within for the interval that has to lie within the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  [[nodiscard]] friend constexpr bool possibly_within(const uncertain& val, const value_type& lower_limit,
                                                      const value_type& upper_limit,
                                                      value_type coverage_factor = static_cast<value_type>(2))
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const value_type expanded = val.expanded_uncertainty(coverage_factor);
    return val.value() - expanded <= upper_limit && lower_limit <= val.value() + expanded;
  }

  /**
   * Checks whether two measured quantities, or two measured points, agree within their
   * uncertainties for a given coverage factor
   *
   * The quantity form of `metrologically_compatible`. Both operands are converted to their
   * common unit by `lhs - rhs`, including the uncertainty of a conversion factor built from a
   * measured constant. An operand may be exact, with `value_type` as its representation.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity measured = utility::uncertain{9.812, 0.002} * (m / s2);
   * quantity standard = 9.80665 * (m / s2);
   * bool agree = metrologically_compatible(measured, standard, 3.);  // true, 0.00535 ≤ 3 × 0.002
   * @endcode
   *
   * @param lhs the first quantity or point
   * @param rhs the second quantity or point
   * @param coverage_factor the coverage factor `k`, which must not be negative
   * @return `true` if the central values differ by at most `k` times the standard uncertainty of
   *         their difference
   *
   * @tparam Lhs the type of the first quantity or point
   * @tparam Rhs the type of the second quantity or point
   *
   * @see @ref certainly_within for comparing a measured value with the limits of a specification
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Lhs, typename Rhs>
    requires((mp_units::Quantity<Lhs> && mp_units::Quantity<Rhs>) ||
             (mp_units::QuantityPoint<Lhs> && mp_units::QuantityPoint<Rhs>)) &&
            detail::MeasuredOrExact<Lhs, uncertain> && detail::MeasuredOrExact<Rhs, uncertain> &&
            requires(const Lhs& lhs, const Rhs& rhs) { lhs - rhs; }
  [[nodiscard]] friend constexpr bool metrologically_compatible(const Lhs& lhs, const Rhs& rhs,
                                                                value_type coverage_factor)
    MP_UNITS_PRE_DEFERRED(!(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(coverage_factor < representation_values<value_type>::zero()));
    const auto difference = lhs - rhs;
    return metrologically_compatible(difference.numerical_value_ref_in(difference.unit),
                                     representation_values<value_type>::zero(), coverage_factor);
  }

  // The coverage factor of the quantity forms defaults through an overload: MSVC 19.51 rejects
  // a default argument of a template hidden friend that names a type (C2061).

  /**
   * Checks whether two measured quantities, or two measured points, agree within their
   * uncertainties
   *
   * The coverage factor is `2`, about 95 % for a normal distribution. Points with different
   * origins can be compared when the origins share an absolute origin, as those of °C and K do:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity_point room = point<deg_C>(utility::uncertain{20.0, 0.1});
   * bool agree = metrologically_compatible(room, point<K>(293.3));  // true, 0.15 K ≤ 2 × 0.1 K
   * @endcode
   *
   * @param lhs the first quantity or point
   * @param rhs the second quantity or point
   * @return `true` if the central values differ by at most twice the standard uncertainty of
   *         their difference
   *
   * @tparam Lhs the type of the first quantity or point
   * @tparam Rhs the type of the second quantity or point
   *
   * @see @ref certainly_within for comparing a measured value with the limits of a specification
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Lhs, typename Rhs>
    requires((mp_units::Quantity<Lhs> && mp_units::Quantity<Rhs>) ||
             (mp_units::QuantityPoint<Lhs> && mp_units::QuantityPoint<Rhs>)) &&
            detail::MeasuredOrExact<Lhs, uncertain> && detail::MeasuredOrExact<Rhs, uncertain> &&
            requires(const Lhs& lhs, const Rhs& rhs) { lhs - rhs; }
  [[nodiscard]] friend constexpr bool metrologically_compatible(const Lhs& lhs, const Rhs& rhs)
  {
    return metrologically_compatible(lhs, rhs, static_cast<value_type>(2));
  }

  /**
   * Checks whether the whole expanded uncertainty interval of a measured quantity, or of a
   * measured point, lies within the limits for a given coverage factor
   *
   * The quantity form of `certainly_within`. The limits are taken as exact (only the central
   * value of an uncertain limit is used), and are compared with the value in their common unit.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity diameter = utility::uncertain{10.035, 0.01} * mm;
   * bool accepted = certainly_within(diameter, 9.95 * mm, 10.05 * mm, 1.);  // true, 10.035 + 0.01 < 10.05
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, which must not be negative
   * @return `true` if `val ± k·σ` lies within `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref possibly_within for the interval that only has to overlap the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool certainly_within(const Val& val, const Lower& lower_limit,
                                                       const Upper& upper_limit, value_type coverage_factor)
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const auto expanded = expanded_quantity(val, coverage_factor);
    return lower_limit <= val - expanded && val + expanded <= upper_limit;
  }

  /**
   * Checks whether the whole expanded uncertainty interval of a measured quantity, or of a
   * measured point, lies within the limits
   *
   * The coverage factor is `2`, about 95 % for a normal distribution. The limits are taken as
   * exact (only the central value of an uncertain limit is used), and are compared with the value
   * in their common unit:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * quantity diameter = utility::uncertain{10.04, 0.01} * mm;
   * bool accepted = certainly_within(diameter, 9.95 * mm, 10.05 * mm);  // false, 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @return `true` if `val ± 2σ` lies within `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref possibly_within for the interval that only has to overlap the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool certainly_within(const Val& val, const Lower& lower_limit,
                                                       const Upper& upper_limit)
  {
    return certainly_within(val, lower_limit, upper_limit, static_cast<value_type>(2));
  }

  /**
   * Checks whether the expanded uncertainty interval of a measured quantity, or of a measured
   * point, overlaps the limits for a given coverage factor
   *
   * The quantity form of `possibly_within`. The limits are taken as exact (only the central
   * value of an uncertain limit is used), and are compared with the value in their common unit.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity diameter = utility::uncertain{10.04, 0.01} * mm;
   * bool not_rejected = possibly_within(diameter, 9.95 * mm, 10.05 * mm, 3.);  // true
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, which must not be negative
   * @return `true` if `val ± k·σ` overlaps `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref certainly_within for the interval that has to lie within the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool possibly_within(const Val& val, const Lower& lower_limit,
                                                      const Upper& upper_limit, value_type coverage_factor)
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const auto expanded = expanded_quantity(val, coverage_factor);
    return val - expanded <= upper_limit && lower_limit <= val + expanded;
  }

  /**
   * Checks whether the expanded uncertainty interval of a measured quantity, or of a measured
   * point, overlaps the limits
   *
   * The coverage factor is `2`, about 95 % for a normal distribution. The limits are taken as
   * exact (only the central value of an uncertain limit is used), and are compared with the value
   * in their common unit:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * quantity diameter = utility::uncertain{10.04, 0.01} * mm;
   * bool not_rejected = possibly_within(diameter, 9.95 * mm, 10.05 * mm);  // true, although 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @return `true` if `val ± 2σ` overlaps `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref certainly_within for the interval that has to lie within the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool possibly_within(const Val& val, const Lower& lower_limit,
                                                      const Upper& upper_limit)
  {
    return possibly_within(val, lower_limit, upper_limit, static_cast<value_type>(2));
  }

  /// Unary negation (uncertainty unchanged)
  [[nodiscard]] constexpr uncertain operator-() const { return uncertain(-value(), uncertainty()); }

  /**
   * Addition of two uncertain values
   * @note Assumes independent values. Formula: σ² = σ_x² + σ_y²
   */
  [[nodiscard]] friend constexpr uncertain operator+(const uncertain& lhs, const uncertain& rhs)
  {
    using std::hypot;
    return uncertain(lhs.value() + rhs.value(), hypot(lhs.uncertainty(), rhs.uncertainty()));
  }

  /**
   * Subtraction of two uncertain values
   * @note Assumes independent values. Formula: σ² = σ_x² + σ_y²
   * @warning For correlated values (e.g., x - x), this will incorrectly give non-zero uncertainty.
   */
  [[nodiscard]] friend constexpr uncertain operator-(const uncertain& lhs, const uncertain& rhs)
  {
    using std::hypot;
    return uncertain(lhs.value() - rhs.value(), hypot(lhs.uncertainty(), rhs.uncertainty()));
  }

  /**
   * Multiplication of two uncertain values
   *
   * @note Assumes independent values. Formula: σ_f² = (y·σ_x)² + (x·σ_y)²
   * @note This is the absolute form of `(σ_f/f)² = (σ_x/x)² + (σ_y/y)²`. The two agree for
   *       non-zero operands, but the relative form divides by the value, so it yields NaN when
   *       an operand is zero (`0 ± 0.1` is a perfectly ordinary measurement).
   */
  [[nodiscard]] friend constexpr uncertain operator*(const uncertain& lhs, const uncertain& rhs)
  {
    using std::hypot;
    return uncertain(lhs.value() * rhs.value(),
                     hypot(rhs.value() * lhs.uncertainty(), lhs.value() * rhs.uncertainty()));
  }

  /**
   * Multiplication by an exact scalar
   * @note The scalar is treated as exact (no uncertainty). Formula: σ_f = |k| × σ_x
   */
  [[nodiscard]] friend constexpr uncertain operator*(const uncertain& lhs,
                                                     const std::convertible_to<value_type> auto& value)
  {
    using std::abs;
    return uncertain(static_cast<value_type>(lhs.value() * value),
                     static_cast<value_type>(abs(value) * lhs.uncertainty()));
  }

  /// Multiplication by an exact scalar (commutative)
  [[nodiscard]] friend constexpr uncertain operator*(const std::convertible_to<value_type> auto& value,
                                                     const uncertain& rhs)
  {
    using std::abs;
    return uncertain(value * rhs.value(), abs(value) * rhs.uncertainty());
  }

  /**
   * Division of two uncertain values
   *
   * @note Assumes independent values. Formula: σ_f² = (σ_x/y)² + (x·σ_y/y²)²
   * @note The absolute form is used for the same reason as in `operator*`: it stays well-defined
   *       for a zero numerator.
   */
  [[nodiscard]] friend constexpr uncertain operator/(const uncertain& lhs, const uncertain& rhs)
  {
    const auto val = lhs.value() / rhs.value();
    using std::hypot;
    return uncertain(val, hypot(lhs.uncertainty() / rhs.value(), val * rhs.relative_uncertainty()));
  }

  /**
   * Division by an exact scalar
   * @note The scalar is treated as exact (no uncertainty). Formula: σ_f = σ_x / |k|
   */
  [[nodiscard]] friend constexpr uncertain operator/(const uncertain& lhs,
                                                     const std::convertible_to<value_type> auto& value)
  {
    using std::abs;
    return uncertain(static_cast<value_type>(lhs.value()) / value,
                     static_cast<value_type>(lhs.uncertainty() / abs(value)));
  }

  /**
   * Division of an exact scalar by an uncertain value
   * @note Formula: σ_f = |f| × (σ_x / x)
   */
  [[nodiscard]] friend constexpr uncertain operator/(const std::convertible_to<value_type> auto& value,
                                                     const uncertain& rhs)
  {
    const auto val = static_cast<value_type>(value / rhs.value());
    using std::abs;
    return uncertain(val, abs(val) * rhs.relative_uncertainty());
  }

  /**
   * Combines the uncertainty of a unit conversion factor with the value
   *
   * Implements the `fold_conversion_uncertainty` customization point, which a unit conversion
   * calls when its factor is built from measured constants. The two uncertainties are taken as
   * independent, so they combine in quadrature: `σ' = √(σ² + (x·u_r)²)`. Because of that,
   * converting back into the constant's own unit adds the uncertainty again instead of removing
   * it. User code doesn't call this function. A unit conversion calls it:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the gravitational parameter of a 1000 kg body
   * quantity mass = 1000. * kg;
   * quantity parameter = utility::measurement_of(codata::newtonian_constant_of_gravitation) * mass;
   * quantity in_si = parameter.in(m3 / s2);  // 6.6743e-08 ± 1.5e-12 m³/s²
   * @endcode
   *
   * @param val the result of the conversion, already scaled by the factor
   * @param relative_uncertainty the relative standard uncertainty of the conversion factor
   * @return `val` with the uncertainty of the factor combined with its own
   *
   * @see @ref measurement_of for a measured constant as a quantity
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  [[nodiscard]] friend constexpr uncertain fold_conversion_uncertainty(const uncertain& val,
                                                                       long double factor_uncertainty)
  {
    using std::hypot;
    return uncertain(val.value(),
                     static_cast<value_type>(hypot(static_cast<long double>(val.uncertainty()),
                                                   static_cast<long double>(val.value()) * factor_uncertainty)));
  }

  /**
   * Comparison of two uncertain values
   *
   * `RealScalar` requires `std::totally_ordered`, so a real scalar representation cannot opt out
   * of ordering. Both the order and equality compare the central values only, so two values with
   * the same central value and different uncertainties are equal, and the order is at most a weak
   * one. A comparison with an exact value, such as a bound or zero, depends on the central value
   * alone. The comparison is not statistical: two values with different central values compare as
   * unequal even when their uncertainty intervals overlap. `metrologically_compatible` tells whether
   * two values agree within their uncertainties, and `certainly_within` and `possibly_within` tell
   * whether a value lies within limits. Compare `uncertainty()` to tell two values with the same
   * central value apart.
   */
  [[nodiscard]] friend constexpr bool operator==(const uncertain& lhs, const uncertain& rhs)
  {
    return lhs.value() == rhs.value();
  }

  [[nodiscard]] friend constexpr std::common_comparison_category_t<std::compare_three_way_result_t<value_type>,
                                                                   std::weak_ordering>
  operator<=>(const uncertain& lhs, const uncertain& rhs)
  {
    return lhs.value() <=> rhs.value();
  }

  friend std::ostream& operator<<(std::ostream& os, const uncertain& arg)
  {
    return os << arg.value() << " ± " << arg.uncertainty();
  }

  /**
   * Computes the absolute value of an uncertain value
   *
   * The uncertainty is unchanged. @ref mp_units::abs calls it for a quantity with an `uncertain`
   * representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity offset = utility::uncertain{-0.3, 0.05} * mm;
   * quantity misalignment = abs(offset);  // 0.3 ± 0.05 mm
   * @endcode
   *
   * @param arg the value to take the absolute value of
   * @return The absolute value of `arg`, with the uncertainty of `arg`
   */
  [[nodiscard]] friend constexpr uncertain abs(const uncertain& arg)
    requires requires { abs(arg.value()); } || requires { std::abs(arg.value()); }
  {
    using std::abs;
    return uncertain(abs(arg.value()), arg.uncertainty());
  }

  /**
   * Raises an uncertain value to an exact power
   *
   * The uncertainty propagates as `σ_f = |n·f/x·σ_x|`, so for a non-zero `x` the relative
   * uncertainty is multiplied by `|n|`. @ref mp_units::pow calls it for a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // radiated power grows with the fourth power of the temperature
   * quantity temperature = delta<K>(utility::uncertain{300., 3.});
   * quantity fourth_power = pow<4>(temperature);  // 8.1e+09 ± 3.24e+08 K⁴
   * @endcode
   *
   * @param base the base
   * @param exponent the exponent, which carries no uncertainty
   * @return `base` raised to the power `exponent`
   */
  [[nodiscard]] friend constexpr uncertain pow(const uncertain& base, const value_type& exponent)
    requires requires { pow(base.value(), exponent); } || requires { std::pow(base.value(), exponent); }
  {
    using std::abs;
    using std::pow;
    const auto val = pow(base.value(), exponent);
    return uncertain(val, abs(exponent * val / base.value() * base.uncertainty()));
  }

  /**
   * Computes the square root of an uncertain value
   *
   * The uncertainty propagates as `σ_f = σ_x / (2√x)`, so the relative uncertainty is halved.
   * @ref mp_units::sqrt calls it for a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity area = isq::area(utility::uncertain{16., 0.4} * m2);
   * quantity side = sqrt(area);  // 4 ± 0.05 m
   * @endcode
   *
   * @param arg the radicand
   * @return The square root of `arg`
   */
  [[nodiscard]] friend constexpr uncertain sqrt(const uncertain& arg)
    requires requires { sqrt(arg.value()); } || requires { std::sqrt(arg.value()); }
  {
    using std::sqrt;
    const auto val = sqrt(arg.value());
    return uncertain(val, arg.uncertainty() / (value_type{2} * val));
  }

  /**
   * Computes e raised to the power of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |f·σ_x|`, so the relative uncertainty of the result is
   * the absolute uncertainty of the exponent. The first-order approximation therefore needs a
   * small `σ_x`, whatever the value of `x`. Argument-dependent lookup finds it for the number of
   * a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the voltage left on a capacitor 3 ms into a discharge with a measured time constant
   * quantity elapsed = 3. * ms;
   * quantity time_constant = utility::uncertain{2., 0.1} * ms;
   * quantity voltage = 12. * V * exp((-elapsed / time_constant).numerical_value_in(one));  // ≈ 2.68 ± 0.2 V
   * @endcode
   *
   * @param arg the exponent
   * @return The number e raised to the power of `arg`
   */
  [[nodiscard]] friend constexpr uncertain exp(const uncertain& arg)
    requires requires { exp(arg.value()); } || requires { std::exp(arg.value()); }
  {
    using std::abs;
    using std::exp;
    const auto val = exp(arg.value());
    return uncertain(val, abs(val * arg.uncertainty()));
  }

  /**
   * Computes the natural logarithm of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |σ_x / x|`, so the relative uncertainty of the argument
   * becomes the absolute uncertainty of the result:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the decay constant of a source whose count rate fell to a quarter in 10 s
   * utility::uncertain count_ratio{4., 0.1};
   * quantity elapsed = 10. * s;
   * quantity decay_constant = log(count_ratio) / elapsed;  // 0.138629 ± 0.0025 1/s
   * @endcode
   *
   * @param arg the argument
   * @return The natural logarithm of `arg`
   *
   * @see @ref log10 for the common logarithm
   * @see @ref log2 for the binary logarithm
   */
  [[nodiscard]] friend constexpr uncertain log(const uncertain& arg)
    requires requires { log(arg.value()); } || requires { std::log(arg.value()); }
  {
    using std::abs;
    using std::log;
    return uncertain(log(arg.value()), abs(arg.uncertainty() / arg.value()));
  }

  /**
   * Computes the common (base-10) logarithm of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |σ_x / (x·ln 10)|`:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the gain of an amplifier from a measured power ratio
   * utility::uncertain power_ratio{100., 5.};
   * auto gain_in_db = 10. * log10(power_ratio);  // 20 ± 0.217147
   * @endcode
   *
   * @param arg the argument
   * @return The common logarithm of `arg`
   *
   * @see @ref log for the natural logarithm
   * @see @ref log2 for the binary logarithm
   */
  [[nodiscard]] friend constexpr uncertain log10(const uncertain& arg)
    requires requires { log10(arg.value()); } || requires { std::log10(arg.value()); }
  {
    using std::abs;
    using std::log;
    using std::log10;
    return uncertain(log10(arg.value()), abs(arg.uncertainty() / (arg.value() * log(value_type{10}))));
  }

  /**
   * Computes the binary (base-2) logarithm of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |σ_x / (x·ln 2)|`:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the number of doublings of a culture that grew eightfold
   * utility::uncertain growth{8., 0.4};
   * auto doublings = log2(growth);  // 3 ± 0.0721348
   * @endcode
   *
   * @param arg the argument
   * @return The binary logarithm of `arg`
   *
   * @see @ref log for the natural logarithm
   * @see @ref log10 for the common logarithm
   */
  [[nodiscard]] friend constexpr uncertain log2(const uncertain& arg)
    requires requires { log2(arg.value()); } || requires { std::log2(arg.value()); }
  {
    using std::abs;
    using std::log;
    using std::log2;
    return uncertain(log2(arg.value()), abs(arg.uncertainty() / (arg.value() * log(value_type{2}))));
  }

  /**
   * Computes the cube root of an uncertain value
   *
   * The uncertainty propagates as `σ_f = σ_x / (3·f²)`, so the relative uncertainty is divided
   * by three. @ref mp_units::cbrt calls it for a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity capacity = isq::volume(utility::uncertain{27., 0.27} * m3);
   * quantity edge = cbrt(capacity);  // 3 ± 0.01 m
   * @endcode
   *
   * @param arg the radicand
   * @return The cube root of `arg`
   */
  [[nodiscard]] friend constexpr uncertain cbrt(const uncertain& arg)
    requires requires { cbrt(arg.value()); } || requires { std::cbrt(arg.value()); }
  {
    using std::abs;
    using std::cbrt;
    const auto val = cbrt(arg.value());
    return uncertain(val, abs(arg.uncertainty() / (value_type{3} * val * val)));
  }

  /**
   * Computes the sine of an uncertain angle in radians
   *
   * The uncertainty propagates as `σ_f = |cos(x)|·σ_x`. @ref si::sin calls it for an angle with
   * an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the height of a point sighted at a measured distance and elevation
   * quantity distance = utility::uncertain{100., 0.5} * m;
   * quantity elevation = utility::uncertain{0.3, 0.002} * rad;
   * quantity height = distance * si::sin(elevation);  // 29.552 ± 0.241536 m
   * @endcode
   *
   * @param arg the angle in radians
   * @return The sine of `arg`
   */
  [[nodiscard]] friend constexpr uncertain sin(const uncertain& arg)
    requires requires { sin(arg.value()); } || requires { std::sin(arg.value()); }
  {
    using std::abs;
    using std::cos;
    using std::sin;
    return uncertain(sin(arg.value()), abs(cos(arg.value())) * arg.uncertainty());
  }

  /**
   * Computes the cosine of an uncertain angle in radians
   *
   * The uncertainty propagates as `σ_f = |sin(x)|·σ_x`. @ref si::cos calls it for an angle with
   * an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the horizontal distance to a point sighted at a measured distance and elevation
   * quantity distance = utility::uncertain{100., 0.5} * m;
   * quantity elevation = utility::uncertain{0.3, 0.002} * rad;
   * quantity horizontal = distance * si::cos(elevation);  // 95.5336 ± 0.481311 m
   * @endcode
   *
   * @param arg the angle in radians
   * @return The cosine of `arg`
   */
  [[nodiscard]] friend constexpr uncertain cos(const uncertain& arg)
    requires requires { cos(arg.value()); } || requires { std::cos(arg.value()); }
  {
    using std::abs;
    using std::cos;
    using std::sin;
    return uncertain(cos(arg.value()), abs(sin(arg.value())) * arg.uncertainty());
  }

  /**
   * Computes the tangent of an uncertain angle in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / cos²(x)`. @ref si::tan calls it for an angle with
   * an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the height of a tower sighted from 50 m away
   * quantity baseline = 50. * m;
   * quantity elevation = utility::uncertain{0.6, 0.005} * rad;
   * quantity height = baseline * si::tan(elevation);  // 34.2068 ± 0.367011 m
   * @endcode
   *
   * @param arg the angle in radians
   * @return The tangent of `arg`
   */
  [[nodiscard]] friend constexpr uncertain tan(const uncertain& arg)
    requires requires { tan(arg.value()); } || requires { std::tan(arg.value()); }
  {
    using std::abs;
    using std::cos;
    using std::tan;
    const auto cos_val = cos(arg.value());
    return uncertain(tan(arg.value()), abs(arg.uncertainty() / (cos_val * cos_val)));
  }

  /**
   * Computes the arc sine of an uncertain value, in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / √(1 - x²)`. @ref si::asin calls it for a
   * _dimensionless_ quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the incline of a 5 m ladder whose top is measured at a height of 3 m
   * quantity height = utility::uncertain{3., 0.1} * m;
   * quantity ladder = 5. * m;
   * quantity incline = si::asin(height / ladder);  // 0.643501 ± 0.025 rad
   * @endcode
   *
   * @param arg the sine, in `[-1, 1]`
   * @return The arc sine of `arg`, in radians
   */
  [[nodiscard]] friend constexpr uncertain asin(const uncertain& arg)
    requires requires { asin(arg.value()); } || requires { std::asin(arg.value()); }
  {
    using std::abs;
    using std::asin;
    using std::sqrt;
    return uncertain(asin(arg.value()), abs(arg.uncertainty() / sqrt(value_type{1} - arg.value() * arg.value())));
  }

  /**
   * Computes the arc cosine of an uncertain value, in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / √(1 - x²)`, the same as for @ref asin.
   * @ref si::acos calls it for a _dimensionless_ quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the incline of a 5 m ladder whose foot is measured 4 m from the wall
   * quantity foot = utility::uncertain{4., 0.1} * m;
   * quantity ladder = 5. * m;
   * quantity incline = si::acos(foot / ladder);  // 0.643501 ± 0.0333333 rad
   * @endcode
   *
   * @param arg the cosine, in `[-1, 1]`
   * @return The arc cosine of `arg`, in radians
   */
  [[nodiscard]] friend constexpr uncertain acos(const uncertain& arg)
    requires requires { acos(arg.value()); } || requires { std::acos(arg.value()); }
  {
    using std::abs;
    using std::acos;
    using std::sqrt;
    return uncertain(acos(arg.value()), abs(arg.uncertainty() / sqrt(value_type{1} - arg.value() * arg.value())));
  }

  /**
   * Computes the arc tangent of an uncertain value, in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / (1 + x²)`. @ref si::atan calls it for a
   * _dimensionless_ quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the pitch of a roof with a measured rise over a 4 m run
   * quantity rise = utility::uncertain{3., 0.1} * m;
   * quantity run = 4. * m;
   * quantity pitch = si::atan(rise / run);  // 0.643501 ± 0.016 rad
   * @endcode
   *
   * @param arg the tangent
   * @return The arc tangent of `arg`, in radians
   *
   * @see @ref atan2 for two measured legs
   */
  [[nodiscard]] friend constexpr uncertain atan(const uncertain& arg)
    requires requires { atan(arg.value()); } || requires { std::atan(arg.value()); }
  {
    using std::abs;
    using std::atan;
    return uncertain(atan(arg.value()), abs(arg.uncertainty() / (value_type{1} + arg.value() * arg.value())));
  }

  /**
   * Computes the arc tangent of `y/x` from two uncertain values, in radians
   *
   * The signs of both arguments select the quadrant, as for `std::atan2`. The two are taken as
   * independent, and the uncertainty propagates as `σ_f² = ((x·σ_y)² + (y·σ_x)²) / (x² + y²)²`.
   * @ref si::atan2 calls it for two quantities with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the pitch of a roof with a measured rise and run
   * quantity rise = utility::uncertain{3., 0.1} * m;
   * quantity run = utility::uncertain{4., 0.1} * m;
   * quantity pitch = si::atan2(rise, run);  // 0.643501 ± 0.02 rad
   * @endcode
   *
   * @param lhs the `y` coordinate
   * @param rhs the `x` coordinate
   * @return The angle of the point `(x, y)` from the positive `x` axis, in radians
   *
   * @see @ref atan for a ratio
   */
  [[nodiscard]] friend constexpr uncertain atan2(const uncertain& lhs, const uncertain& rhs)
    requires requires { atan2(lhs.value(), rhs.value()); } || requires { std::atan2(lhs.value(), rhs.value()); }
  {
    using std::atan2;
    using std::hypot;
    const auto sum_of_squares = rhs.value() * rhs.value() + lhs.value() * lhs.value();
    return uncertain(atan2(lhs.value(), rhs.value()),
                     hypot(rhs.value() * lhs.uncertainty(), lhs.value() * rhs.uncertainty()) / sum_of_squares);
  }

private:
  // `k·σ` of a measured quantity or point, as an exact quantity in its unit
  template<typename Val>
  [[nodiscard]] static constexpr auto expanded_quantity(const Val& val, const value_type& coverage_factor)
  {
    if constexpr (mp_units::QuantityPoint<Val>)
      return expanded_quantity(val.quantity_ref_from(Val::point_origin), coverage_factor);
    else
      return mp_units::quantity<Val::reference, value_type>{
        val.numerical_value_ref_in(Val::unit).expanded_uncertainty(coverage_factor), Val::reference};
  }

  value_type value_{};
  value_type uncertainty_{};
};

/**
 * Returns a measured constant as a quantity with an `uncertain` representation
 *
 * The uncertainty of a measured constant is relational: expressed in its own unit the constant
 * is exactly `1`, and the uncertainty belongs to the conversion factor between that unit and
 * others. This function therefore returns `1 ± 0` of the constant in an uncertainty-capable
 * representation, and the conversion engine materializes the relative standard uncertainty the
 * moment the quantity leaves units in which the constant cancels (see
 * `fold_conversion_uncertainty`). Seeding the value with `u_r` up front would double-count it on
 * such a conversion, because the value's uncertainty and the factor's are the same, fully
 * correlated one.
 *
 * @code{.cpp}
 * // snippet-template: codata
 * quantity gravitation = utility::measurement_of(codata::newtonian_constant_of_gravitation);    // 1 ± 0 G
 * quantity single = utility::measurement_of<float>(codata::newtonian_constant_of_gravitation);  // uncertain<float>
 *
 * quantity in_si = gravitation.in(m3 / kg / s2);  // 6.6743e-11 ± 1.5e-15 m³ kg⁻¹ s⁻²
 * @endcode
 *
 * @tparam Rep the underlying numeric type of the resulting `uncertain` representation
 * @tparam C the type of the measured constant
 *
 * @see @ref fold_conversion_uncertainty for how a conversion adds the uncertainty
 * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
 */
MP_UNITS_EXPORT template<typename Rep = double, MeasuredConstant C>
[[nodiscard]] constexpr Quantity auto measurement_of(C)
{
  return uncertain<Rep>{Rep{1}} * C{};
}

namespace detail {

// Significand digits (without the sign and the radix separator) and the decimal exponent of
// a value rendered with a scientific presentation type.
struct scientific_parts {
  std::string digits;
  int exponent = 0;
};

[[nodiscard]] inline scientific_parts split_scientific(std::string_view text)
{
  const auto exp_pos = text.find_first_of("eE");
  scientific_parts parts;
  for (const char glyph : text.substr(0, exp_pos))
    if ('0' <= glyph && glyph <= '9') parts.digits.push_back(glyph);
  if (exp_pos == std::string_view::npos) return parts;

  auto exp_text = text.substr(exp_pos + 1);
  const bool negative = !exp_text.empty() && exp_text.front() == '-';
  if (!exp_text.empty() && (exp_text.front() == '-' || exp_text.front() == '+')) exp_text.remove_prefix(1);
  for (const char glyph : exp_text) parts.exponent = parts.exponent * 10 + (glyph - '0');
  if (negative) parts.exponent = -parts.exponent;
  return parts;
}

// The shortest decimal form of `val` that reads back as `val`, the digits `{}` prints for
// it, as its significant digits and the exponent of the first of them.
template<std::floating_point T>
[[nodiscard]] scientific_parts shortest_decimal(T val)
{
  const std::string text = MP_UNITS_STD_FMT::format("{}", val);
  const auto exp_pos = text.find_first_of("eE");
  scientific_parts parts;
  int before_point = -1;
  for (const char glyph : std::string_view{text}.substr(0, exp_pos)) {
    if (glyph == '.')
      before_point = static_cast<int>(parts.digits.size());
    else if ('0' <= glyph && glyph <= '9')
      parts.digits.push_back(glyph);
  }
  if (before_point < 0) before_point = static_cast<int>(parts.digits.size());
  const auto leading = parts.digits.find_first_not_of('0');
  if (leading == std::string::npos) return {"0", 0};
  parts.digits.erase(0, leading);
  parts.digits.erase(parts.digits.find_last_not_of('0') + 1);
  const int exponent =
    exp_pos == std::string::npos ? 0 : split_scientific(std::string_view{text}.substr(exp_pos)).exponent;
  parts.exponent = exponent + before_point - static_cast<int>(leading) - 1;
  return parts;
}

// `parts` rounded to `count` significant digits, a tie to even, carrying into the exponent
// when the digits round up to the next power of ten
[[nodiscard]] inline scientific_parts round_significant(scientific_parts parts, int count)
{
  const auto kept = static_cast<std::size_t>(count);
  if (parts.digits.size() <= kept) {
    parts.digits.resize(kept, '0');
    return parts;
  }
  const char first_dropped = parts.digits[kept];
  const bool more_dropped = parts.digits.find_first_not_of('0', kept + 1) != std::string::npos;
  const bool odd = (parts.digits[kept - 1] - '0') % 2 == 1;
  parts.digits.resize(kept);
  if (first_dropped > '5' || (first_dropped == '5' && (more_dropped || odd))) {
    auto pos = kept;
    while (pos > 0 && parts.digits[pos - 1] == '9') parts.digits[--pos] = '0';
    if (pos > 0) {
      ++parts.digits[pos - 1];
    } else {
      parts.digits.insert(parts.digits.begin(), '1');
      parts.digits.pop_back();
      ++parts.exponent;
    }
  }
  return parts;
}

// `value`, moved by one step to the other side of a decimal tie at `position` (the power of
// ten of the last digit shown) when the formatter of `T` would round it away from the even
// digit. That formatter rounds the binary value, and the nearest `double` to `2.675` lies
// below it, so `{:.2f}` prints `2.67` although `2.675` rounded to even is `2.68`.
template<std::floating_point T>
[[nodiscard]] T round_as_written(T value, int position, bool scientific)
{
  using std::abs;
  using std::nextafter;
  if (value == representation_values<T>::zero()) return value;
  const scientific_parts written = shortest_decimal(value);
  const int kept = written.exponent - position + 1;
  const bool tie =
    kept >= (scientific ? 1 : 0) && std::cmp_equal(kept, written.digits.size() - 1) && written.digits.back() == '5';
  if (!tie) return value;
  const bool round_up = kept > 0 && (written.digits[static_cast<std::size_t>(kept) - 1] - '0') % 2 == 1;
  const T abs_value = abs(value);
  const std::string shown = scientific ? MP_UNITS_STD_FMT::format("{:.{}e}", abs_value, kept - 1)
                                       : MP_UNITS_STD_FMT::format("{:.{}f}", abs_value, -position);
  const auto significant = [](std::string digits) {
    digits.erase(0, std::min(digits.find_first_not_of('0'), digits.size()));
    return digits;
  };
  const bool rounds_up = significant(split_scientific(shown).digits) !=
                         significant(written.digits.substr(0, static_cast<std::size_t>(kept)));
  if (rounds_up == round_up) return value;
  // `value` is the nearest `T` to the tie, so the next one in that direction lies past it
  return nextafter(value, round_up ? value * 2 : representation_values<T>::zero());
}

/**
 * Renders `value(digits)` as specified in ISO 80000-1:2022, 7.2.4
 *
 * The digits in parentheses are the standard uncertainty expressed in terms of the least
 * significant digits of the value (`23.4782(32)` means `23.4782 ± 0.0032`). The uncertainty
 * is rounded from its shortest decimal form, the digits `{}` prints for it, with a tie going
 * to the even digit. So `1.5e-15` rounded to one digit is `2`, as it is written, although the
 * nearest `double` lies just below the tie. The value is rounded as it is written too. Its
 * digits still come from the formatter of `T`, so that `#` and `L` apply to it, and a value
 * whose nearest `T` lies on the wrong side of a decimal tie is moved across the tie first. A
 * carry (`9.99` becoming `10.0`) is resolved by the same rules that round any other number.
 *
 * @param sig_digits the number of significant digits of the uncertainty
 * @param type the presentation type: `e`/`f`/`g` and their uppercase forms, or `\0` for auto
 * @param sign the `sign` format option
 * @param format_value renders the value itself, given the number of decimals to quote it to and
 *        whether the scientific form was selected; supplied by the caller so that the `#` and
 *        `L` options reach the underlying formatter of `T`
 */
template<std::floating_point T, typename ValueFormatter>
[[nodiscard]] std::string format_concise(T value, T uncertainty_value, int sig_digits, char type, char sign,
                                         const ValueFormatter& format_value)
{
  using std::isfinite;
  const bool upper = (type == 'E' || type == 'F' || type == 'G');
  // Deriving how many digits to show never goes through the user's `#` and `L` options: the
  // count in parentheses is a plain integer, and a localized radix separator or an enforced
  // one would only get in the way of reading the exponent back out.
  const auto fmt_sci = [upper](T val, int decimals) {
    return upper ? MP_UNITS_STD_FMT::format("{:.{}E}", val, decimals)
                 : MP_UNITS_STD_FMT::format("{:.{}e}", val, decimals);
  };
  const auto with_sign = [sign](std::string text) {
    if (sign != '-' && !text.empty() && text.front() != '-') text.insert(text.begin(), sign);
    return text;
  };

  // Neither component can be quoted to a common decimal place, so fall back to the `±` form.
  if (!isfinite(value) || !isfinite(uncertainty_value))
    return with_sign(MP_UNITS_STD_FMT::format("{} ± {}", value, uncertainty_value));

  // Without an uncertainty there is no rounding rule; keep every digit the value shows.
  if (uncertainty_value == representation_values<T>::zero()) {
    std::string text = MP_UNITS_STD_FMT::format("{}", value);
    const auto exp_pos = text.find_first_of("eE");
    text.insert(exp_pos == std::string::npos ? text.size() : exp_pos, "(0)");
    return with_sign(std::move(text));
  }

  const scientific_parts unc = round_significant(shortest_decimal(uncertainty_value), sig_digits);
  const int place = unc.exponent - (sig_digits - 1);
  const int value_exponent = split_scientific(fmt_sci(value, 6)).exponent;

  // Quoting a value whose last shown digit sits left of the decimal point would leave its
  // trailing zeros ambiguous, exactly the ambiguity ISO 80000-1:2022, 7.2.4 warns about, so
  // `place > 0` switches to the scientific form where the significant digits are explicit.
  const bool scientific =
    (type == 'e' || type == 'E') || (type != 'f' && type != 'F' && (value_exponent < -4 || place > 0));
  // where the value's last shown digit sits, as the branches below choose it
  value = round_as_written(value, scientific ? std::min(place, value_exponent) : std::min(place, 0), scientific);

  int decimals = 0;
  int shown_place = 0;
  if (scientific) {
    decimals = (value_exponent > place) ? value_exponent - place : 0;
    // Rounding may carry into the next power of ten (9.99e2 becoming 1.00e3), which moves the
    // exponent and therefore the number of mantissa digits needed to reach `place`.
    int shown_exponent = split_scientific(fmt_sci(value, decimals)).exponent;
    if (shown_exponent != value_exponent) {
      decimals = (shown_exponent > place) ? shown_exponent - place : 0;
      shown_exponent = split_scientific(fmt_sci(value, decimals)).exponent;
    }
    shown_place = shown_exponent - decimals;
  } else {
    decimals = (place < 0) ? -place : 0;
    shown_place = -decimals;
  }

  // The parenthesized number counts units of the last digit actually shown, which is coarser
  // than `place` whenever the uncertainty outruns the digits the value can carry.
  std::string digits = unc.digits;
  for (int i = shown_place; i < place; ++i) digits.push_back('0');

  std::string text = format_value(value, decimals, scientific);
  const auto exp_pos = text.find_first_of("eE");
  text.insert(exp_pos == std::string::npos ? text.size() : exp_pos, "(" + digits + ")");
  return with_sign(std::move(text));
}

}  // namespace detail

}  // namespace mp_units::utility

template<typename T, typename U>
  requires requires { typename std::common_type_t<T, U>; }
struct std::common_type<mp_units::utility::uncertain<T>, mp_units::utility::uncertain<U>> {
  using type = mp_units::utility::uncertain<std::common_type_t<T, U>>;
};

// An exact value joins uncertainty propagation as `value ± 0`, so mixed-representation quantity
// arithmetic (e.g., an `uncertain` quantity plus an exact one) converges on `uncertain`.
template<typename T, typename U>
  requires(std::is_arithmetic_v<U>) && requires { typename std::common_type_t<T, U>; }
struct std::common_type<mp_units::utility::uncertain<T>, U> {
  using type = mp_units::utility::uncertain<std::common_type_t<T, U>>;
};

template<typename T, typename U>
  requires(std::is_arithmetic_v<U>) && requires { typename std::common_type_t<T, U>; }
struct std::common_type<U, mp_units::utility::uncertain<T>> {
  using type = mp_units::utility::uncertain<std::common_type_t<T, U>>;
};

/**
 * Formatting support for `uncertain`
 *
 * By default both components are printed as `value ± uncertainty`, each formatted with the
 * `format-spec` of the underlying representation type.
 *
 * A `~` appended to that spec selects instead the concise notation of ISO 80000-1:2022,
 * 7.2.4, in which the value is quoted to the last significant digit of the uncertainty and
 * the uncertainty follows in parentheses, counted in units of that digit. Where the default
 * form prints both components losslessly, this one quotes the value to the precision the
 * uncertainty justifies (GUM 7.2.6); for a constant transcribed from a metrology table it
 * reproduces the published notation verbatim:
 *
 * @code
 * // snippet-template: utility
 * utility::uncertain val{6.67430e-11, 1.5e-15};
 * std::println("{}", val);        // 6.6743e-11 ± 1.5e-15
 * std::println("{:~}", val);      // 6.67430(15)e-11
 * std::println("{:.1~}", val);    // 6.6743(2)e-11
 * @endcode
 *
 * In the concise form `precision` gives the number of significant digits of the uncertainty
 * (two by default, as used by CODATA and recommended by GUM 7.2.6) rather than a digit count
 * for the value, and `type` selects between the scientific (`e`) and fixed (`f`) forms. The
 * default picks the one that leaves no trailing digit of the value ambiguous.
 */
template<typename T, typename Char>
struct MP_UNITS_STD_FMT::formatter<mp_units::utility::uncertain<T>, Char> : formatter<T, Char> {
  // The options of the concise notation. `unit_symbol_formatting` is a public type because the
  // `unit_symbol` API takes one; these have no consumer outside this formatter, so they stay here.
  struct concise_formatting {
    int significant_digits = 2;
    char sign = '-';
    char type = '\0';
    bool alternate = false;
    bool localized = false;
  };
  struct format_specs : mp_units::utility::fill_align_width_format_specs<Char>, concise_formatting {};
  format_specs specs_{};
  bool concise_ = false;

  // Finds the end of this replacement field, skipping over the nested `{...}` of a dynamic
  // width or precision so that their closing braces are not mistaken for the field's own.
  template<std::forward_iterator It>
  [[nodiscard]] static constexpr It find_spec_end(It begin, It end)
  {
    for (auto it = begin; it != end; ++it) {
      if (*it == '{') {
        while (it != end && *it != '}') ++it;
        if (it == end) break;
      } else if (*it == '}')
        return it;
    }
    return end;
  }

  // Parses a concise spec, which follows `std-format-spec` up to the terminating '~'. The
  // options are taken in the order the standard grammar defines them, so this cannot use
  // `parse_fill_align_width` (that one goes straight from the alignment to the width, while
  // `sign` and `#` sit in between).
  template<std::forward_iterator It>
  constexpr It parse_concise_specs(It begin, It end, MP_UNITS_STD_FMT::basic_format_parse_context<Char>& ctx)
  {
    auto it = begin;
    if (it == end) return end;

    it = mp_units::utility::parse_align(it, end, specs_);
    if (it != end && (*it == '+' || *it == '-' || *it == ' ')) specs_.sign = static_cast<char>(*it++);
    if (it != end && *it == '#') {
      specs_.alternate = true;
      ++it;
    }
    if (it != end) it = mp_units::utility::parse_dynamic_spec(it, end, specs_.width, specs_.width_ref, ctx);
    if (it != end && *it == '.') {
      ++it;
      if (it == end || *it < '0' || '9' < *it)
        MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("dynamic precision is not supported with the '~' format option"));
      const int precision = mp_units::utility::parse_nonnegative_int(it, end, -1);
      if (precision <= 0)
        MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error(
          "the precision of the '~' format option is a number of significant digits and must be positive"));
      specs_.significant_digits = precision;
    }
    if (it != end && *it == 'L') {
      specs_.localized = true;
      ++it;
    }
    if (it != end) {
      constexpr auto valid_types = std::string_view{"eEfFgG"};
      if (valid_types.find(static_cast<char>(*it)) != std::string_view::npos) specs_.type = static_cast<char>(*it++);
    }
    if (it != end) MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid format specifier for 'uncertain'"));
    return end;
  }

public:
  constexpr auto parse(MP_UNITS_STD_FMT::basic_format_parse_context<Char>& ctx) -> decltype(ctx.begin())
  {
    const auto begin = ctx.begin();
    const auto spec_end = find_spec_end(begin, ctx.end());
    if (spec_end == begin || *(spec_end - 1) != '~') return formatter<T, Char>::parse(ctx);

    if constexpr (!std::floating_point<T>)
      MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error(
        "the '~' (concise uncertainty) format option requires a floating-point representation type"));

    concise_ = true;
    parse_concise_specs(begin, spec_end - 1, ctx);
    return spec_end;  // consume the terminating '~'
  }

  template<typename FormatContext>
  auto format(const mp_units::utility::uncertain<T>& arg, FormatContext& ctx) const
  {
    // `parse` rejects '~' for the other representation types, so the concise renderer is
    // never instantiated for them.
    if constexpr (std::floating_point<T>)
      if (concise_) {
        auto specs = specs_;
        mp_units::utility::handle_dynamic_spec<mp_units::utility::width_checker>(specs.width, specs.width_ref, ctx);
        // The number of decimals is derived from the uncertainty rather than taken from the
        // spec, so the value is rendered through a spec rebuilt around it. That keeps `#` and
        // `L` working, which the standard formatter of `T` applies for us.
        const auto format_value = [&specs, &ctx](const T& val, int decimals, bool scientific) {
          const bool upper = (specs.type == 'E' || specs.type == 'F' || specs.type == 'G');
          std::string spec = "{:";
          if (specs.alternate) spec += '#';
          spec += '.';
          spec += std::to_string(decimals);
          if (specs.localized) spec += 'L';
          spec += scientific ? (upper ? 'E' : 'e') : (upper ? 'F' : 'f');
          spec += '}';
          if (specs.localized)
            return MP_UNITS_STD_FMT::vformat(MP_UNITS_FMT_LOCALE(ctx.locale()), spec,
                                             MP_UNITS_STD_FMT::make_format_args(val));
          return MP_UNITS_STD_FMT::vformat(spec, MP_UNITS_STD_FMT::make_format_args(val));
        };
        const std::string text = mp_units::utility::detail::format_concise(
          arg.value(), arg.uncertainty(), specs.significant_digits, specs.type, specs.sign, format_value);
        return mp_units::utility::write_padded<Char>(ctx.out(), std::basic_string_view<Char>{text.data(), text.size()},
                                                     specs.width, specs.align, specs.fill);
      }

    auto out = formatter<T, Char>::format(arg.value(), ctx);
    out = MP_UNITS_STD_FMT::format_to(out, " ± ");
    ctx.advance_to(out);
    return formatter<T, Char>::format(arg.uncertainty(), ctx);
  }
};
