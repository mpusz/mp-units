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
#include <mp-units/bits/diagnostic_annotations.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/sudo_cast.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/quantity_concepts.h>
#include <mp-units/framework/quantity_point_concepts.h>
#include <mp-units/framework/reference.h>
#include <mp-units/framework/representation_concepts.h>
#include <mp-units/framework/rounding.h>
#include <mp-units/framework/unit_concepts.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <type_traits>
#endif
#endif

namespace mp_units {

namespace detail {

template<typename Rep, Unit UFrom, Unit UTo>
[[nodiscard]] consteval bool scaling_overflows_non_zero_values(UFrom, UTo)
{
  if constexpr (std::is_same_v<UFrom, UTo> || treat_as_floating_point<Rep>)
    return false;
  else if constexpr (std::totally_ordered_with<Rep, std::uintmax_t> &&
                     requires(Rep v) { representation_values<Rep>::max(); }) {
    constexpr UnitMagnitude auto ratio =
      mp_units::detail::get_canonical_unit(UFrom{}).mag / mp_units::detail::get_canonical_unit(UTo{}).mag;
    // The sign of a negative factor overflows only a type that has no negative values, and then for
    // every non-zero value. Otherwise only its absolute value can overflow.
    if constexpr (!magnitude_is_positive<ratio> && requires {
                    representation_values<Rep>::min();
                    representation_values<Rep>::zero();
                  }) {
      if (!(representation_values<Rep>::min() < representation_values<Rep>::zero())) return true;
    }
    const auto factor = try_get_value<std::uintmax_t>(numerator(abs_magnitude(ratio)));
    if (!factor.has_value())
      return true;  // factor overflows uintmax_t => certainly overflows Rep too
    else if constexpr (std::is_integral_v<Rep>) {
      // the lowest value of a signed type is one further from zero than the highest
      if constexpr (!magnitude_is_positive<ratio>)
        return !std::in_range<Rep>(*factor - 1);
      else
        return !std::in_range<Rep>(*factor);
    } else
      return *factor > representation_values<Rep>::max();
  } else
    // if the representation is not totally ordered with std::uintmax_t or does not have max() defined
    // then we assume that it might store any value
    return false;
}

template<auto FromU, auto ToU, typename Rep>
consteval auto scaling_does_not_overflow_message()
{
  return explain_text<
    "the result of scaling '{}' to '{}' overflows the '{}' representation type; use a "
    "representation type with a wider range">(pretty_name(FromU), pretty_name(ToU), type_pretty_name<Rep>());
}

template<auto FromU, auto ToU, typename Rep>
concept ScalingDoesNotOverflow MP_UNITS_EXPLAIN(scaling_does_not_overflow_message) =
  !scaling_overflows_non_zero_values<Rep>(FromU, ToU);

template<auto FromU, auto ToU, typename Rep>
consteval auto scaling_factor_applicable_message()
{
  return explain_text<
    "scaling '{}' to '{}' takes an irrational factor, which an integral '{}' that does not "
    "convert to its element type cannot be scaled by; use a floating-point element type "
    "instead">(pretty_name(FromU), pretty_name(ToU), type_pretty_name<Rep>());
}

template<auto FromU, auto ToU, typename Rep>
concept ScalingFactorApplicable MP_UNITS_EXPLAIN(scaling_factor_applicable_message) =
  std::convertible_to<Rep, value_type_t<Rep>> || FromU == ToU || !integer_wrapper_without_element<Rep, Rep> ||
  is_rational(mp_units::detail::get_canonical_unit(FromU).mag / mp_units::detail::get_canonical_unit(ToU).mag);

template<auto FromU, auto ToU, typename Rep>
concept ExplicitlyCastable = UnitConvertibleTo<MP_UNITS_NTTP_HACK(decltype(FromU)), ToU> &&
                             ScalingDoesNotOverflow<FromU, ToU, Rep> && ScalingFactorApplicable<FromU, ToU, Rep>;

// A change of unit that keeps the quantity specification. The caller checks that `ToU` measures that
// quantity (`UnitOf`), so only the scaling between the two units is asked here, not whether their
// kinds relate on their own: `Hz * ms` and `Smpl` are of unrelated kinds, yet a sampling rate in
// hertz times a duration is a number of samples. A conversion that changes the quantity
// specification asks the kinds as well (`ExplicitlyCastable`).
template<auto FromU, auto ToU, typename Rep>
concept UnitChangeCastable = (FromU == ToU || ConvertibleUnits<FromU, ToU>) &&
                             ScalingDoesNotOverflow<FromU, ToU, Rep> && ScalingFactorApplicable<FromU, ToU, Rep>;

// The `truncated` policy is the exact replacement for the pre-2.6.0 forcing conversions, so it keeps
// supporting every representation type they did.
//
// Rounding is only ever performed on the way to an integral destination, so the two requirements below
// apply exactly there: an adjusting policy has to decide which side of a rounding boundary the exact
// result falls on, which needs a real scalar (a vector, a tensor, or a complex value offers no single
// value to compare against a boundary), and rounding a floating-point value works on its integral
// part, which the library performs for standard floating-point types only. A floating-point
// destination stores the exact result to within half ULP, which leaves an adjusting policy nothing to
// adjust. It rejects one instead of ignoring it because the caller who passes it expects a rounded result.
//
// Each requirement is stated as a plain predicate naming the case that violates it, and
// `ValidRoundingPolicyFor` explains each one in a concept of its own.

// An adjusting policy is one that may move the result to a neighboring representable value, which is
// every policy but `truncated`.
template<typename T>
concept AdjustingRoundingPolicy = RoundingPolicy<T> && !std::is_same_v<T, truncated_t>;

template<typename Policy, typename FromRep, typename ToRep>
constexpr bool rounding_lacks_real_scalars =
  AdjustingRoundingPolicy<Policy> && treat_as_integral<ToRep> && (!RealScalar<FromRep> || !RealScalar<ToRep>);

// a representation type treated as floating-point without being one of the standard floating-point
// types (e.g. a fixed-point wrapper used as a real number) cannot have its integral part taken
template<typename Policy, typename FromRep, typename ToRep>
constexpr bool rounding_lacks_standard_floating_point =
  AdjustingRoundingPolicy<Policy> && treat_as_integral<ToRep> && treat_as_floating_point<FromRep> &&
  !std::floating_point<FromRep>;

template<typename Policy, typename ToRep>
constexpr bool rounding_lacks_integral_destination = AdjustingRoundingPolicy<Policy> && treat_as_floating_point<ToRep>;

template<typename Policy, typename FromRep, typename ToRep>
constexpr bool rounding_policy_applies =
  RoundingPolicy<Policy> && !rounding_lacks_real_scalars<Policy, FromRep, ToRep> &&
  !rounding_lacks_standard_floating_point<Policy, FromRep, ToRep> &&
  !rounding_lacks_integral_destination<Policy, ToRep> &&
  (std::is_same_v<Policy, truncated_t> ||
   (!UsesUnitMagnitudeAwareScaling<FromRep> && !UsesUnitMagnitudeAwareScaling<ToRep>));

template<typename Policy, typename FromRep, typename ToRep>
consteval auto rounding_has_real_scalars_message()
{
  return explain_text<
    "rounding policies other than 'truncated' need to compare against a rounding boundary, "
    "which requires real scalar representation types (here: '{}' to '{}')">(type_pretty_name<FromRep>(),
                                                                            type_pretty_name<ToRep>());
}

template<typename Policy, typename FromRep, typename ToRep>
concept RoundingHasRealScalars MP_UNITS_EXPLAIN(rounding_has_real_scalars_message) =
  !rounding_lacks_real_scalars<Policy, FromRep, ToRep>;

template<typename Policy, typename FromRep, typename ToRep>
consteval auto rounding_has_standard_floating_point_message()
{
  return explain_text<
    "rounding a floating-point '{}' to an integral '{}' requires a standard floating-point "
    "source type">(type_pretty_name<FromRep>(), type_pretty_name<ToRep>());
}

template<typename Policy, typename FromRep, typename ToRep>
concept RoundingHasStandardFloatingPoint MP_UNITS_EXPLAIN(rounding_has_standard_floating_point_message) =
  !rounding_lacks_standard_floating_point<Policy, FromRep, ToRep>;

template<typename Policy, typename ToRep>
consteval auto rounding_has_integral_destination_message()
{
  return explain_text<
    "a floating-point '{}' destination keeps the fractional part, so only the 'truncated' policy "
    "applies to it; use 'floor', 'ceil', or 'round' to round to a whole number of a unit">(type_pretty_name<ToRep>());
}

template<typename Policy, typename ToRep>
concept RoundingHasIntegralDestination MP_UNITS_EXPLAIN(rounding_has_integral_destination_message) =
  !rounding_lacks_integral_destination<Policy, ToRep>;

template<typename Policy, typename Rep>
consteval auto rounding_mode_reaches_rep_message()
{
  return explain_text<
    "'{}' scales itself through 'operator*(T, UnitMagnitude)', which is given no rounding mode, so "
    "only the 'truncated' policy applies to it">(type_pretty_name<Rep>());
}

template<typename Policy, typename Rep>
concept RoundingModeReachesRep MP_UNITS_EXPLAIN(rounding_mode_reaches_rep_message) =
  std::is_same_v<Policy, truncated_t> || !UsesUnitMagnitudeAwareScaling<Rep>;

template<typename Policy, typename FromRep, typename ToRep>
concept ValidRoundingPolicyFor =
  RoundingPolicy<Policy> && RoundingHasRealScalars<Policy, FromRep, ToRep> &&
  RoundingHasStandardFloatingPoint<Policy, FromRep, ToRep> && RoundingHasIntegralDestination<Policy, ToRep> &&
  RoundingModeReachesRep<Policy, FromRep> && RoundingModeReachesRep<Policy, ToRep>;

template<auto FromQS, auto ToQS>
consteval auto value_cast_keeps_quantity_spec_message()
{
  return explain_text<
    "'value_cast' changes only the unit and the representation type, not the quantity type ('{}' to '{}')">(
    pretty_name(FromQS), pretty_name(ToQS));
}

template<auto FromQS, auto ToQS>
concept ValueCastKeepsQuantitySpec MP_UNITS_EXPLAIN(value_cast_keeps_quantity_spec_message) = FromQS == ToQS;

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

/**
 * Tests whether a value in one unit is a whole multiple of the other unit
 *
 * It is `true` when converting from `from` to `to` multiplies the value by an integer, as from
 * `km` to `m`. Such a conversion truncates no integral value, and this is what the default of
 * @ref implicitly_scalable checks for two representation types that aren't floating-point:
 *
 * @code{.cpp}
 * constexpr bool to_smaller = is_integral_scaling(km, m);  // true, a factor of 1000
 * constexpr bool to_larger = is_integral_scaling(m, km);   // false, a factor of 1/1000
 * @endcode
 *
 * A specialization of @ref implicitly_scalable calls it when a representation type keeps a
 * precision of its own. A type that stores thousandths of a unit also receives a factor of 1/1000
 * exactly, so the conversion is exact when the factor to a thousandth of `To` is an integer:
 *
 * @code{.cpp}
 * // snippet-setup: struct thousandths;
 * // an integral count of thousandths of the unit, so 1500 m converts exactly to 1.500 km,
 * // while a conversion of metres to feet still needs a rounding policy
 * template<Unit auto From, Unit auto To>
 * constexpr bool mp_units::implicitly_scalable<From, int, To, thousandths> =
 *   is_integral_scaling(From, mag_ratio<1, 1000> * To);
 * @endcode
 *
 * @param from the unit converted from
 * @param to the unit converted to
 * @return `true` if the conversion multiplies a value by an integer
 *
 * @see @ref implicitly_scalable for the customization point
 */
[[nodiscard]] consteval bool is_integral_scaling(Unit auto from, Unit auto to)
{
  if constexpr (std::is_same_v<decltype(from), decltype(to)>)
    return true;
  else
    return is_integral(mp_units::detail::get_canonical_unit(from).mag / mp_units::detail::get_canonical_unit(to).mag);
}

/**
 * Customization point: whether a conversion between two quantity types is implicit
 *
 * `true` when converting a `quantity<FromUnit, FromRep>` to a `quantity<ToUnit, ToRep>` truncates
 * nothing, which holds when `ToRep` is treated as floating-point (see @ref treat_as_floating_point),
 * or when neither type is and the ratio of the units is an integer, as from metres to millimetres.
 * Any other conversion needs `value_cast` or a rounding policy.
 *
 * A fixed-point decimal type with six fractional digits stores `1234 mm` as `1.234 m` exactly, but
 * isn't floating-point, so the default asks for a cast. Specializing @ref treat_as_floating_point
 * for it would make the conversions implicit, but would also reject the `rounded`, `rounded_down`,
 * and `rounded_up` policies. When all the conversions a program makes fit in six digits, this
 * specialization makes them implicit instead:
 *
 * @code{.cpp}
 * class decimal;  // fixed-point, with six fractional digits
 *
 * template<auto FromUnit, auto ToUnit>
 * constexpr bool mp_units::implicitly_scalable<FromUnit, decimal, ToUnit, decimal> = true;
 * @endcode
 *
 * @tparam FromUnit the unit converted from
 * @tparam FromRep the representation type converted from
 * @tparam ToUnit the unit converted to
 * @tparam ToRep the representation type converted to
 *
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#implicitly_scalable) in
 * the User's Guide
 */
template<Unit auto FromUnit, typename FromRep, Unit auto ToUnit, typename ToRep>
constexpr bool implicitly_scalable =
  treat_as_floating_point<ToRep> || (!treat_as_floating_point<FromRep> && is_integral_scaling(FromUnit, ToUnit));

/**
 * Converts a quantity to the unit `ToU`, accepting a loss of precision
 *
 * A conversion that may truncate, such as an integral value from `ms` to `s`, isn't implicit.
 * This function performs it and rounds as the policy says, towards zero when none is passed.
 * It is the non-member form of `q.in(ToU, policy)`.
 *
 * @code{.cpp}
 * constexpr quantity whole = value_cast<s>(1234 * ms);             // 1 s
 * constexpr quantity nearest = value_cast<s>(1567 * ms, rounded);  // 2 s
 * @endcode
 *
 * @param q the quantity to convert
 * @return `q` in the unit `ToU`
 *
 * @tparam ToU the unit of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<auto ToU, typename FwdQ, detail::RoundingPolicy Policy = truncated_t, Quantity Q = std::remove_cvref_t<FwdQ>>
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(ToU)), Q::quantity_spec> &&
           detail::UnitChangeCastable<Q::unit, ToU, typename Q::rep> &&
           detail::ValidRoundingPolicyFor<Policy, typename Q::rep, typename Q::rep>
[[nodiscard]] constexpr Quantity auto value_cast(FwdQ&& q, Policy = Policy{})
{
  return detail::sudo_cast<quantity<detail::make_reference(Q::quantity_spec, ToU), typename Q::rep>,
                           detail::rounding_mode_of<Policy>>(std::forward<FwdQ>(q));
}

/**
 * Converts a quantity to the representation type `ToRep`, accepting a loss of precision
 *
 * It is the non-member form of `q.in<ToRep>(policy)`. In a template, where the type of `q`
 * depends on a template parameter, the member function needs the `template` keyword and this
 * function doesn't:
 *
 * @code{.cpp}
 * template<Quantity Q>
 * constexpr Quantity auto to_counter(const Q& q)
 * {
 *   return value_cast<int>(q, rounded);
 * }
 *
 * constexpr quantity ticks = to_counter(1.55 * ms);  // 2 ms
 * @endcode
 *
 * @param q the quantity to convert
 * @return `q` with the representation type `ToRep`
 *
 * @tparam ToRep the representation type of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<typename ToRep, typename FwdQ, detail::RoundingPolicy Policy = truncated_t,
         Quantity Q = std::remove_cvref_t<FwdQ>>
  requires RepresentationOf<ToRep, Q::quantity_spec> && std::constructible_from<ToRep, typename Q::rep> &&
           detail::ValidRoundingPolicyFor<Policy, typename Q::rep, ToRep>
[[nodiscard]] constexpr quantity<Q::reference, ToRep> value_cast(FwdQ&& q, Policy = Policy{})
{
  return detail::sudo_cast<quantity<Q::reference, ToRep>, detail::rounding_mode_of<Policy>>(std::forward<FwdQ>(q));
}

/**
 * Converts a quantity to the unit `ToU` and the representation type `ToRep` in one step
 *
 * It is the non-member form of `q.in<ToRep>(ToU, policy)`. Doing both at once keeps the
 * precision that two separate conversions may lose:
 *
 * @code{.cpp}
 * constexpr quantity one_step = value_cast<us, int>(1.23 * ms);               // 1230 µs
 * constexpr quantity two_steps = value_cast<us>(value_cast<int>(1.23 * ms));  // 1000 µs
 * @endcode
 *
 * A generic function that returns the duration type its caller names converts to both at once:
 *
 * @code{.cpp}
 * template<typename Duration>
 * Duration travel_time(QuantityOf<isq::distance> auto distance, QuantityOf<isq::speed> auto speed)
 * {
 *   return value_cast<unit_for<Duration>, rep_for<Duration>>(distance / speed);
 * }
 *
 * std::chrono::minutes eta = travel_time<std::chrono::minutes>(50. * km, 100. * km / h);  // 30 min
 * @endcode
 *
 * @param q the quantity to convert
 * @return `q` in the unit `ToU`, with the representation type `ToRep`
 *
 * @tparam ToU the unit of the result
 * @tparam ToRep the representation type of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<Unit auto ToU, typename ToRep, typename FwdQ, detail::RoundingPolicy Policy = truncated_t,
         Quantity Q = std::remove_cvref_t<FwdQ>>
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(ToU)), Q::quantity_spec> && RepresentationOf<ToRep, Q::quantity_spec> &&
           std::constructible_from<ToRep, typename Q::rep> && detail::UnitChangeCastable<Q::unit, ToU, ToRep> &&
           detail::ValidRoundingPolicyFor<Policy, typename Q::rep, ToRep>
[[nodiscard]] constexpr Quantity auto value_cast(FwdQ&& q, Policy = Policy{})
{
  return detail::sudo_cast<quantity<detail::make_reference(Q::quantity_spec, ToU), ToRep>,
                           detail::rounding_mode_of<Policy>>(std::forward<FwdQ>(q));
}

/**
 * Converts a quantity to the representation type `ToRep` and the unit `ToU` in one step
 *
 * It does what `value_cast<ToU, ToRep>` does, with the template arguments in the other order.
 *
 * @param q the quantity to convert
 * @param policy the rounding policy
 * @return `q` in the unit `ToU`, with the representation type `ToRep`
 *
 * @tparam ToRep the representation type of the result
 * @tparam ToU the unit of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<typename ToRep, Unit auto ToU, typename FwdQ, detail::RoundingPolicy Policy = truncated_t,
         Quantity Q = std::remove_cvref_t<FwdQ>>
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(ToU)), Q::quantity_spec> && RepresentationOf<ToRep, Q::quantity_spec> &&
           std::constructible_from<ToRep, typename Q::rep> && detail::UnitChangeCastable<Q::unit, ToU, ToRep> &&
           detail::ValidRoundingPolicyFor<Policy, typename Q::rep, ToRep>
[[nodiscard]] constexpr Quantity auto value_cast(FwdQ&& q, Policy policy = Policy{})
{
  return value_cast<ToU, ToRep>(std::forward<FwdQ>(q), policy);
}


/**
 * Converts a quantity to the unit and the representation type of the quantity type `ToQ`
 *
 * Use it when the target is given as a type, such as an alias from another interface. Only
 * the unit and the representation type may differ. A `ToQ` with another quantity specification
 * doesn't compile.
 *
 * @code{.cpp}
 * using wire_duration = quantity<si::micro<si::second>, int>;  // what a protocol field stores
 *
 * constexpr wire_duration field = value_cast<wire_duration>(1.23 * ms);  // 1230 µs
 * @endcode
 *
 * @param q the quantity to convert
 * @return `q` as a `ToQ`
 *
 * @tparam ToQ the quantity type of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<Quantity ToQ, typename FwdQ, detail::RoundingPolicy Policy = truncated_t,
         Quantity Q = std::remove_cvref_t<FwdQ>>
  requires detail::ValueCastKeepsQuantitySpec<Q::quantity_spec, ToQ::quantity_spec> &&
           UnitOf<decltype(ToQ::unit), Q::quantity_spec> &&
           std::constructible_from<typename ToQ::rep, typename Q::rep> &&
           detail::UnitChangeCastable<Q::unit, ToQ::unit, typename ToQ::rep> &&
           detail::ValidRoundingPolicyFor<Policy, typename Q::rep, typename ToQ::rep>
[[nodiscard]] constexpr Quantity auto value_cast(FwdQ&& q, Policy = Policy{})
{
  return detail::sudo_cast<ToQ, detail::rounding_mode_of<Policy>>(std::forward<FwdQ>(q));
}

/**
 * Converts a quantity point to the unit `ToU`, accepting a loss of precision
 *
 * The origin doesn't change. The quantity that the point stores is converted like a quantity by
 * `value_cast<ToU>`.
 *
 * @code{.cpp}
 * // an event log that keeps whole seconds since the start of a recording
 * constexpr quantity_point event = point<ms>(1'234);
 * constexpr quantity_point logged = value_cast<s>(event);  // 1 s into the recording
 * @endcode
 *
 * @param qp the point to convert
 * @param policy the rounding policy
 * @return The point `qp` in the unit `ToU`
 *
 * @tparam ToU the unit of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<Unit auto ToU, typename FwdQP, detail::RoundingPolicy Policy = truncated_t,
         QuantityPoint QP = std::remove_cvref_t<FwdQP>>
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(ToU)), QP::quantity_spec> &&
           detail::UnitChangeCastable<QP::unit, ToU, typename QP::rep> &&
           detail::ValidRoundingPolicyFor<Policy, typename QP::rep, typename QP::rep>
[[nodiscard]] constexpr QuantityPoint auto value_cast(FwdQP&& qp, Policy policy = Policy{})
{
  return quantity_point{
    value_cast<ToU>(std::forward<FwdQP>(qp).quantity_from_origin_is_an_implementation_detail_, policy),
    QP::point_origin};
}

/**
 * Converts a quantity point to the representation type `ToRep`, accepting a loss of precision
 *
 * The origin doesn't change. The quantity that the point stores is converted like a quantity by
 * `value_cast<ToRep>`.
 *
 * @code{.cpp}
 * constexpr quantity_point measured = point<deg_C>(21.7);
 * constexpr quantity_point stored = value_cast<int>(measured, rounded);  // 22 °C
 * @endcode
 *
 * @param qp the point to convert
 * @param policy the rounding policy
 * @return The point `qp` with the representation type `ToRep`
 *
 * @tparam ToRep the representation type of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<typename ToRep, typename FwdQP, detail::RoundingPolicy Policy = truncated_t,
         QuantityPoint QP = std::remove_cvref_t<FwdQP>>
  requires RepresentationOf<ToRep, QP::quantity_spec> && std::constructible_from<ToRep, typename QP::rep> &&
           detail::ValidRoundingPolicyFor<Policy, typename QP::rep, ToRep>
[[nodiscard]] constexpr quantity_point<QP::reference, QP::point_origin, ToRep> value_cast(FwdQP&& qp,
                                                                                          Policy policy = Policy{})
{
  return {value_cast<ToRep>(std::forward<FwdQP>(qp).quantity_from_origin_is_an_implementation_detail_, policy),
          QP::point_origin};
}

/**
 * Converts a quantity point to the unit `ToU` and the representation type `ToRep` in one step
 *
 * The origin doesn't change. The quantity that the point stores is converted like a quantity by
 * `value_cast<ToU, ToRep>`.
 *
 * @code{.cpp}
 * constexpr quantity_point logged = point<ms>(1.23);
 * constexpr quantity_point stored = value_cast<us, int>(logged);  // 1230 µs
 * @endcode
 *
 * @param qp the point to convert
 * @param policy the rounding policy
 * @return The point `qp` in the unit `ToU`, with the representation type `ToRep`
 *
 * @tparam ToU the unit of the result
 * @tparam ToRep the representation type of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<Unit auto ToU, typename ToRep, typename FwdQP, detail::RoundingPolicy Policy = truncated_t,
         QuantityPoint QP = std::remove_cvref_t<FwdQP>>
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(ToU)), QP::quantity_spec> && RepresentationOf<ToRep, QP::quantity_spec> &&
           std::constructible_from<ToRep, typename QP::rep> && detail::UnitChangeCastable<QP::unit, ToU, ToRep> &&
           detail::ValidRoundingPolicyFor<Policy, typename QP::rep, ToRep>
[[nodiscard]] constexpr QuantityPoint auto value_cast(FwdQP&& qp, Policy policy = Policy{})
{
  return quantity_point{
    value_cast<ToU, ToRep>(std::forward<FwdQP>(qp).quantity_from_origin_is_an_implementation_detail_, policy),
    QP::point_origin};
}

/**
 * Converts a quantity point to the representation type `ToRep` and the unit `ToU` in one step
 *
 * It does what `value_cast<ToU, ToRep>` does, with the template arguments in the other order.
 *
 * @param qp the point to convert
 * @param policy the rounding policy
 * @return The point `qp` in the unit `ToU`, with the representation type `ToRep`
 *
 * @tparam ToRep the representation type of the result
 * @tparam ToU the unit of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<typename ToRep, Unit auto ToU, typename FwdQP, detail::RoundingPolicy Policy = truncated_t,
         QuantityPoint QP = std::remove_cvref_t<FwdQP>>
  requires UnitOf<MP_UNITS_NTTP_HACK(decltype(ToU)), QP::quantity_spec> && RepresentationOf<ToRep, QP::quantity_spec> &&
           std::constructible_from<ToRep, typename QP::rep> && detail::UnitChangeCastable<QP::unit, ToU, ToRep> &&
           detail::ValidRoundingPolicyFor<Policy, typename QP::rep, ToRep>
[[nodiscard]] constexpr QuantityPoint auto value_cast(FwdQP&& qp, Policy policy = Policy{})
{
  return value_cast<ToU, ToRep>(std::forward<FwdQP>(qp), policy);
}

/**
 * Converts a quantity point to the unit and the representation type of the quantity type `ToQ`
 *
 * The origin doesn't change. The quantity that the point stores is converted like a quantity by
 * `value_cast<ToQ>`.
 *
 * @code{.cpp}
 * using wire_duration = quantity<si::micro<si::second>, int>;  // what a protocol field stores
 *
 * constexpr quantity_point logged = point<ms>(1.23);
 * constexpr quantity_point field = value_cast<wire_duration>(logged);  // 1230 µs
 * @endcode
 *
 * @param qp the point to convert
 * @param policy the rounding policy
 * @return The point `qp`, storing a `ToQ`
 *
 * @tparam ToQ the quantity type that the result stores
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<Quantity ToQ, typename FwdQP, detail::RoundingPolicy Policy = truncated_t,
         QuantityPoint QP = std::remove_cvref_t<FwdQP>>
  requires detail::ValueCastKeepsQuantitySpec<QP::quantity_spec, ToQ::quantity_spec> &&
           UnitOf<decltype(ToQ::unit), QP::quantity_spec> &&
           std::constructible_from<typename ToQ::rep, typename QP::rep> &&
           detail::UnitChangeCastable<QP::unit, ToQ::unit, typename ToQ::rep> &&
           detail::ValidRoundingPolicyFor<Policy, typename QP::rep, typename ToQ::rep>
[[nodiscard]] constexpr QuantityPoint auto value_cast(FwdQP&& qp, Policy policy = Policy{})
{
  return quantity_point{
    value_cast<ToQ>(std::forward<FwdQP>(qp).quantity_from_origin_is_an_implementation_detail_, policy),
    QP::point_origin};
}

/**
 * Converts a quantity point to the quantity point type `ToQP`, which may have another origin
 *
 * The result is the same point, with the unit, the representation type, and the origin of
 * `ToQP`. Both origins have to be defined from the same absolute origin.
 *
 * @code{.cpp}
 * inline constexpr struct start final : absolute_point_origin<isq::distance> {} start;
 * inline constexpr struct checkpoint final : relative_point_origin<start + isq::distance(1 * m)> {} checkpoint;
 *
 * using from_checkpoint = quantity_point<isq::distance[mm], checkpoint, int>;
 *
 * constexpr quantity_point position = start + isq::distance(1.25 * m);
 * constexpr from_checkpoint offset = value_cast<from_checkpoint>(position);  // 250 mm past the checkpoint
 * @endcode
 *
 * Changing the origin adds the offset between the two origins, which may be large. The
 * conversion steps are ordered to keep intermediate values from overflowing when `ToQP` can
 * represent the point. For a point that `ToQP` can't represent, the behavior may be undefined.
 *
 * When the representation types are integral, the units have a rational ratio, the origins are
 * defined with integral deltas, and the factors and the offset fit in 64 bits, the value and the
 * offset are added exactly, and the sum is rounded once. `absolute_zero + 300 K` is 26.85 °C, so it
 * becomes 26 °C under @ref truncated. Otherwise, as for an origin defined with a floating-point
 * delta such as `273.15 * K`, the offset is rounded on its own, and the result may differ from the
 * rounding of the exact value.
 *
 * @param qp the point to convert
 * @return The point `qp` as a `ToQP`
 *
 * @tparam ToQP the quantity point type of the result
 * @tparam Policy the rounding policy, @ref truncated unless a policy is passed
 *
 * @see @ref quantity_cast for changing the quantity type
 * @see [Value Conversions](docs:users_guide/framework_basics/value_conversions#value-truncating-conversions) in the
 * User's Guide
 */
template<QuantityPoint ToQP, typename FwdQP, detail::RoundingPolicy Policy = truncated_t,
         QuantityPoint QP = std::remove_cvref_t<FwdQP>>
  requires(ToQP::quantity_spec == QP::quantity_spec) && UnitOf<decltype(ToQP::unit), QP::quantity_spec> &&
          (detail::same_absolute_point_origins(ToQP::point_origin, QP::point_origin)) &&
          std::constructible_from<typename ToQP::rep, typename QP::rep> &&
          detail::UnitChangeCastable<QP::unit, ToQP::unit, typename ToQP::rep> &&
          detail::ValidRoundingPolicyFor<Policy, typename QP::rep, typename ToQP::rep>
[[nodiscard]] constexpr QuantityPoint auto value_cast(FwdQP&& qp, Policy = Policy{})
{
  return detail::sudo_cast<ToQP, detail::rounding_mode_of<Policy>>(std::forward<FwdQP>(qp));
}

MP_UNITS_EXPORT_END

}  // namespace mp_units
