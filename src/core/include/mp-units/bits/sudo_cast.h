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

#include <mp-units/compat_macros.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/quantity_concepts.h>
#include <mp-units/framework/reference_concepts.h>
#include <mp-units/framework/rounding.h>
#include <mp-units/framework/scaling.h>
#include <mp-units/framework/unit.h>
#include <mp-units/framework/unit_magnitude.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#endif
#endif

namespace mp_units::detail {

template<typename... Ts>
constexpr bool has_common_type_v = requires { typename std::common_type_t<Ts...>; };

template<typename T, typename Other>
using maybe_common_type =
  conditional<has_common_type_v<T, Other>, std::common_type<T, Other>, std::type_identity<T>>::type;

/**
 * Explicit cast between different quantity types
 *
 * @note This is a low-level facility and is too powerful to be used by the users directly. They should either use
 * `value_cast` or `quantity_cast`.
 *
 * @tparam To a target quantity type to cast to
 */
template<Quantity To, rounding_mode Mode = rounding_mode::truncated, typename FwdFrom,
         Quantity From = std::remove_cvref_t<FwdFrom>>
  requires(mp_units::utility::castable(From::quantity_spec, To::quantity_spec)) &&
          ((mp_units::utility::equivalent(From::unit, To::unit) &&
            std::constructible_from<typename To::rep, typename From::rep>) ||
           (!mp_units::utility::equivalent(From::unit, To::unit)))  // && scalable_with_<typename To::rep>))
// TODO how to constrain the second part here?
[[nodiscard]] constexpr Quantity auto sudo_cast(FwdFrom&& q)
{
  if constexpr (mp_units::utility::equivalent(From::unit, To::unit)) {
    // no scaling of the number needed; rounding applies only when a floating-point source
    // is narrowed to an integral destination (`silent_cast` truncates that case)
    if constexpr (Mode != rounding_mode::truncated && treat_as_floating_point<typename From::rep> &&
                  !treat_as_floating_point<typename To::rep>)
      return To{detail::silent_cast<typename To::rep>(
                  detail::round_fp<Mode>(std::forward<FwdFrom>(q).numerical_value_is_an_implementation_detail_)),
                To::reference};
    else
      return To{
        detail::silent_cast<typename To::rep>(std::forward<FwdFrom>(q).numerical_value_is_an_implementation_detail_),
        To::reference};
  } else {
    constexpr UnitMagnitude auto c_mag =
      mp_units::detail::get_canonical_unit(From::unit).mag / mp_units::detail::get_canonical_unit(To::unit).mag;

    auto res = scale_impl<typename To::rep, Mode>(c_mag, q.numerical_value_is_an_implementation_detail_);
    // A conversion factor built from measured constants is itself a measured value, so a
    // representation that opted into `fold_conversion_uncertainty` receives the factor's
    // uncertainty: one term per constant if it tracks the sources of its uncertainty, or else the
    // factor's relative standard uncertainty. For every other representation this block compiles
    // away, and with it the derivation, which is therefore never instantiated.
    if constexpr (FoldsMeasuredConstantTerms<std::remove_cvref_t<decltype(res)>>) {
      constexpr const auto& terms = conversion_measured_constant_terms<From::unit, To::unit>;
      if constexpr (terms.size() != 0) res = fold_conversion_uncertainty(std::move(res), terms);
    } else if constexpr (FoldsConversionUncertainty<std::remove_cvref_t<decltype(res)>>) {
      constexpr long double conversion_ur = conversion_relative_uncertainty_result<From::unit, To::unit>;
      if constexpr (conversion_ur != 0.0L) res = fold_conversion_uncertainty(std::move(res), conversion_ur);
    }
    return quantity{std::move(res), To::reference};
  }
}


// The offset of the origin of `FromQP` from the origin of `ToQP` as a `Q`, converted with `Mode`
template<Quantity Q, QuantityPoint FromQP, QuantityPoint ToQP, rounding_mode Mode>
[[nodiscard]] constexpr Q point_conversion_offset()
{
  constexpr auto zero_delta = quantity{typename Q::rep{0}, Q::reference};
  return sudo_cast<Q, Mode>(quantity_point{zero_delta, FromQP::point_origin} -
                            quantity_point{zero_delta, ToQP::point_origin});
}

// A point conversion `(value * mul + add) / div` in integers, or none (`exists` is false)
struct affine_integer_factors {
  std::uintmax_t mul = 0;
  std::intmax_t add = 0;
  std::uintmax_t div = 0;
  bool exists = false;
};

// The integers for which the value of a `FromQP` in its unit times `mul`, plus `add`, is `div` times its
// value as a `ToQP`: the value, the origin offset, and the destination unit all expressed as whole
// numbers of the largest magnitude they share. None when that takes an irrational ratio, when the offset
// is not an exact integer of its unit, or when a step leaves `std::intmax_t`.
template<QuantityPoint FromQP, QuantityPoint ToQP>
[[nodiscard]] consteval affine_integer_factors exact_point_conversion_factors()
{
  // with integral deltas the library computes the offset exactly (see `origin_offset`)
  constexpr auto zero_delta = quantity{std::intmax_t{0}, FromQP::reference};
  constexpr Quantity auto offset =
    quantity_point{zero_delta, FromQP::point_origin} - quantity_point{zero_delta, ToQP::point_origin};
  using offset_rep = MP_UNITS_NONCONST_TYPE(offset)::rep;
  if constexpr (!std::integral<offset_rep> || sizeof(offset_rep) > sizeof(std::intmax_t))
    return {};
  else {
    constexpr UnitMagnitude auto from_mag = mp_units::detail::get_canonical_unit(FromQP::unit).mag;
    constexpr UnitMagnitude auto to_mag = mp_units::detail::get_canonical_unit(ToQP::unit).mag;
    constexpr UnitMagnitude auto offset_mag = mp_units::detail::get_canonical_unit(offset.unit).mag;
    constexpr UnitMagnitude auto common = common_magnitude(common_magnitude(from_mag, to_mag), offset_mag);
    if constexpr (!is_integral(from_mag / common) || !is_integral(to_mag / common) || !is_integral(offset_mag / common))
      return {};
    else {
      // `auto`: a named `std::optional<std::uintmax_t>` is a non-dependent type, which every translation unit
      // would instantiate on reading this definition
      constexpr auto mul = try_get_value<std::uintmax_t>(from_mag / common);
      constexpr auto div = try_get_value<std::uintmax_t>(to_mag / common);
      constexpr auto offset_factor = try_get_value<std::uintmax_t>(offset_mag / common);
      const auto offset_value = static_cast<std::intmax_t>(offset.numerical_value_in(offset.unit));
      if (!mul || !div || !offset_factor) return {};
      if (offset_value == 0) return {*mul, 0, *div, true};
      if (*offset_factor > static_cast<std::uintmax_t>(std::numeric_limits<std::intmax_t>::max())) return {};
      const auto factor = static_cast<std::intmax_t>(*offset_factor);
      if (offset_value > std::numeric_limits<std::intmax_t>::max() / factor ||
          offset_value < std::numeric_limits<std::intmax_t>::min() / factor)
        return {};
      return {*mul, offset_value * factor, *div, true};
    }
  }
}

// A representation type the exact point conversion can scale: a plain integer, or a wrapper with the
// operators `scale_wider_integer` uses
template<typename Rep>
concept AffineIntegerScalable =
  treat_as_integral<Rep> && requires(const Rep& value, wider_int_for<value_type_t<Rep>> wf) {
    value * wf + wf;
    (value * wf + wf) / wf;
  };

/**
 * Explicit cast between different quantity_point types
 *
 * @note This is a low-level facility and is too powerful to be used by the users directly. They should either use
 * `value_cast` or `quantity_cast`.
 *
 * @tparam ToQP a target quantity point type to which to cast to
 */
template<QuantityPoint ToQP, rounding_mode Mode = rounding_mode::truncated, typename FwdFromQP,
         QuantityPoint FromQP = std::remove_cvref_t<FwdFromQP>>
  requires(mp_units::utility::castable(FromQP::quantity_spec, ToQP::quantity_spec)) &&
          (detail::same_absolute_point_origins(ToQP::point_origin, FromQP::point_origin)) &&
          ((mp_units::utility::equivalent(FromQP::unit, ToQP::unit) &&
            std::constructible_from<typename ToQP::rep, typename FromQP::rep>) ||
           (!mp_units::utility::equivalent(FromQP::unit, ToQP::unit)))
[[nodiscard]] constexpr QuantityPoint auto sudo_cast(FwdFromQP&& qp)
{
  if constexpr (std::is_same_v<MP_UNITS_NONCONST_TYPE(ToQP::point_origin),
                               MP_UNITS_NONCONST_TYPE(FromQP::point_origin)>) {
    // Same origin: delegate entirely to the quantity sudo_cast — no offset arithmetic needed.
    return quantity_point{
      sudo_cast<typename ToQP::quantity_type, Mode>(std::forward<FwdFromQP>(qp).delta_from(FromQP::point_origin)),
      ToQP::point_origin};
  } else if constexpr (treat_as_floating_point<maybe_common_type<typename FromQP::rep, typename ToQP::rep>>) {
    // A floating-point intermediate. The rounding policy applies once, when it is converted to the
    // destination.
    using c_rep_type = maybe_common_type<typename FromQP::rep, typename ToQP::rep>;
    if constexpr (mp_units::utility::equivalent(FromQP::unit, ToQP::unit)) {
      // Same unit, different origin: no scaling needed — add the offset directly in the
      // common rep without any unit conversion.
      using intermediate_type = quantity<FromQP::reference, c_rep_type>;
      constexpr auto offset = point_conversion_offset<intermediate_type, FromQP, ToQP, Mode>();
      return quantity_point{
        sudo_cast<typename ToQP::quantity_type, Mode>(
          sudo_cast<intermediate_type>(std::forward<FwdFromQP>(qp).delta_from(FromQP::point_origin)) + offset),
        ToQP::point_origin};
    } else {
      // Prefer the larger unit to minimize the magnitude of scaling applied to the input value, then
      // use point_for to let the library's common-unit quantity arithmetic handle the origin offset
      // (e.g. 2.0 km + 42 m → 2042.0 m, not 2.0 + 0.042 km). This avoids the precision loss that
      // would occur if we expressed the offset explicitly in the intermediate unit. The intermediate
      // is the common representation type itself, so that a wrapper such as `uncertain<double>` keeps
      // its uncertainty.
      constexpr UnitMagnitude auto c_mag =
        mp_units::detail::get_canonical_unit(FromQP::unit).mag / mp_units::detail::get_canonical_unit(ToQP::unit).mag;
      constexpr auto intermediate_ref = [&]() {
        if constexpr (!is_integral(pow<-1>(c_mag)))
          return FromQP::reference;  // from-unit is larger
        else
          return make_reference(FromQP::quantity_spec, ToQP::unit);  // to-unit is larger (or equal)
      }();
      using intermediate_type = quantity<intermediate_ref, c_rep_type>;
      return quantity_point{
        sudo_cast<typename ToQP::quantity_type, Mode>(
          quantity_point{sudo_cast<intermediate_type>(std::forward<FwdFromQP>(qp).delta_from(FromQP::point_origin)),
                         FromQP::point_origin}
            .point_for(ToQP::point_origin)
            .delta_from(ToQP::point_origin)),
        ToQP::point_origin};
    }
  } else if constexpr (constexpr affine_integer_factors factors = exact_point_conversion_factors<FromQP, ToQP>();
                       factors.exists && AffineIntegerScalable<typename FromQP::rep>) {
    // Integers and an exact conversion (see `exact_point_conversion_factors`): the result is
    // `(value * mul + add) / div` in integers, and it is rounded once. Converting the value and the
    // offset separately rounds twice: `absolute_zero + 300 K` is `26.85 deg_C`, while `300 K` plus the
    // offset rounded to `-273 deg_C` gives `27 deg_C` under `truncated`.
    return quantity_point{
      typename ToQP::quantity_type{
        static_cast<typename ToQP::rep>(
          scale_affine_integer<factors.mul, factors.add, factors.div, Mode, typename ToQP::rep>(
            std::forward<FwdFromQP>(qp).delta_from(FromQP::point_origin).numerical_value_is_an_implementation_detail_)),
        ToQP::reference},
      ToQP::point_origin};
  } else {
    // Integers and a conversion that is not exact in integers (an irrational unit ratio, an offset
    // that is not computed exactly, or a step beyond 64 bits), or a representation type without the
    // scalar operations `AffineIntegerScalable` needs. The offset is rounded on its own, so the result
    // can differ from the rounding of the exact value.
    using c_rep_type = maybe_common_type<typename FromQP::rep, typename ToQP::rep>;
    constexpr auto output_unit_ref = make_reference(FromQP::quantity_spec, ToQP::unit);
    if constexpr (mp_units::utility::equivalent(FromQP::unit, ToQP::unit)) {
      using intermediate_type = quantity<FromQP::reference, c_rep_type>;
      constexpr auto offset = point_conversion_offset<intermediate_type, FromQP, ToQP, Mode>();
      return quantity_point{
        sudo_cast<typename ToQP::quantity_type, Mode>(
          sudo_cast<intermediate_type>(std::forward<FwdFromQP>(qp).delta_from(FromQP::point_origin)) + offset),
        ToQP::point_origin};
    } else {
      // Use the output unit, so the result is already in the right unit before the addition. If the
      // offset would overflow in the output unit (e.g. because it was defined in a larger one), or the
      // representation type has no range to check that against, fall back to the input unit.
      constexpr bool offset_fits_in_output = [&] {
        if constexpr (requires { static_cast<long double>(std::numeric_limits<c_rep_type>::max()); }) {
          constexpr long double offset_in_output_ld =
            point_conversion_offset<quantity<output_unit_ref, long double>, FromQP, ToQP, Mode>().numerical_value_in(
              ToQP::unit);
          return offset_in_output_ld >= static_cast<long double>(std::numeric_limits<c_rep_type>::min()) &&
                 offset_in_output_ld <= static_cast<long double>(std::numeric_limits<c_rep_type>::max());
        } else
          return false;
      }();
      const auto convert = [&]<typename Intermediate>(std::type_identity<Intermediate>) {
        constexpr auto offset = point_conversion_offset<Intermediate, FromQP, ToQP, Mode>();
        return quantity_point{
          sudo_cast<typename ToQP::quantity_type, Mode>(
            sudo_cast<Intermediate, Mode>(std::forward<FwdFromQP>(qp).delta_from(FromQP::point_origin)) + offset),
          ToQP::point_origin};
      };
      if constexpr (offset_fits_in_output)
        return convert(std::type_identity<quantity<output_unit_ref, c_rep_type>>{});
      else
        return convert(std::type_identity<quantity<FromQP::reference, c_rep_type>>{});
    }
  }
}

}  // namespace mp_units::detail
