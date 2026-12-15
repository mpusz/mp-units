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

// IWYU pragma: private, include <mp-units/framework/unit.h>
#include <mp-units/bits/config.h>
#include <mp-units/bits/diagnostic_annotations.h>
#include <mp-units/bits/measured_constant_identity.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/unit_magnitude.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/inplace_vector.h>
#include <mp-units/framework/unit_concepts.h>
#include <mp-units/framework/unit_definitions.h>
#include <mp-units/framework/unit_magnitude.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <concepts>
#include <cstddef>
#include <span>
#include <string_view>
#endif
#endif

namespace mp_units {

namespace detail {

// The unit expression a named constant is defined with, in which its value is written
template<symbol_text Symbol, Unit auto U, auto... Args>
[[nodiscard]] consteval Unit auto constant_definition(const named_constant<Symbol, U, Args...>&)
{
  return U;
}

}  // namespace detail

/**
 * Returns the relative standard uncertainty of a measured constant
 *
 * The result is a magnitude, the ratio of the standard uncertainty to the absolute value of
 * the constant. For a constant defined with `uncertainty` it is computed from the
 * two as an exact ratio.
 *
 * An uncertainty budget combines the relative uncertainties of its inputs:
 *
 * @code{.cpp}
 * // snippet-template: codata
 * // weighing the Earth with a pendulum, where G enters the budget next to the measured length
 * double from_pendulum_length = 1.5e-5;
 * double from_G = get_value<double>(get_relative_standard_uncertainty(codata::newtonian_constant_of_gravitation));
 * double combined = std::hypot(from_pendulum_length, from_G);  // ≈ 2.7e-5
 * @endcode
 *
 * The call doesn't compile for a constant that is exact by definition.
 *
 * @param u the measured constant
 *
 * @tparam U the type of the constant
 *
 * @see @ref get_standard_uncertainty for the uncertainty in the unit of the constant
 * @see [Working with Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
 */
MP_UNITS_EXPORT template<MeasuredConstant U>
[[nodiscard]] consteval UnitMagnitude auto get_relative_standard_uncertainty(U u)
{
  if constexpr (requires { requires UnitMagnitude<decltype(U::_relative_standard_uncertainty_)>; })
    return U::_relative_standard_uncertainty_;
  else
    // unqualified on purpose: `abs_magnitude` is a hidden friend of the magnitude, found via ADL
    return abs_magnitude(mp_units::detail::get_canonical_unit(U::_standard_uncertainty_).mag /
                         mp_units::detail::get_canonical_unit(mp_units::detail::constant_definition(u)).mag);
}

/**
 * Returns the standard uncertainty of a measured constant
 *
 * A constant is a unit in this library, and so is its uncertainty. The result is a unit of
 * the dimension of the constant, positive also for a constant of a negative value. For
 * a constant defined with `relative_uncertainty` it is the unit the constant is defined with
 * scaled by that magnitude, the same kind of unit that `uncertainty` declares.
 *
 * @code{.cpp}
 * // snippet-template: codata
 * // how far a laboratory's measurement of G lies from the CODATA value, in standard uncertainties
 * constexpr Unit auto gravitational_constant = codata::newtonian_constant_of_gravitation;
 * quantity measured = 6.67545e-11 * (m3 / kg / s2);
 * quantity difference = measured - 1. * gravitational_constant;
 * quantity deviation = (difference / (1. * get_standard_uncertainty(gravitational_constant))).in(one);  // ≈ 7.7
 * @endcode
 *
 * A constant that is exact by definition has no uncertainty to return. It doesn't satisfy
 * @ref MeasuredConstant, so the call doesn't compile for it.
 *
 * @param u the measured constant
 *
 * @tparam U the type of the constant
 *
 * @see @ref get_relative_standard_uncertainty for the uncertainty as a fraction of the constant
 * @see [Working with Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
 */
MP_UNITS_EXPORT template<MeasuredConstant U>
[[nodiscard]] consteval Unit auto get_standard_uncertainty(U u)
{
  if constexpr (requires { requires Unit<decltype(U::_standard_uncertainty_)>; })
    return U::_standard_uncertainty_;
  else if constexpr (detail::is_positive_canonical_unit_mag<U{}>)
    return U::_relative_standard_uncertainty_ * mp_units::detail::constant_definition(u);
  else
    return (-U::_relative_standard_uncertainty_) * mp_units::detail::constant_definition(u);
}

namespace detail {

// The qualified name of `T` as a null-terminated text
template<typename T>
constexpr auto null_terminated_identity = [] {
  constexpr std::string_view name = mp_units::detail::measured_constant_identity<T>();
  std::array<char, name.size() + 1> text{};
  for (std::size_t pos = 0; pos < name.size(); ++pos) text[pos] = name[pos];
  return text;
}();

// The absolute value of a measured constant, from the exact magnitude of its definition
template<auto C>
constexpr long double measured_constant_value =
  get_value<long double>(abs_magnitude(mp_units::detail::get_canonical_unit(constant_definition(C)).mag));

// The base a measured constant `C` contributes to a canonical magnitude, so that the magnitude of
// every unit defined with `C` keeps it as a factor of its own: a conversion cancels it like any
// other base, and the uncertainty of the factor that is left is read from its bases. Its value is
// the constant's absolute value. The sign of a negative constant stays outside, on the magnitude.
// Exported only so that `utility::uncertain` can name it from its module.
MP_UNITS_EXPORT template<auto C>
struct measured_constant_base final :
#if MP_UNITS_HAS_FLOATING_POINT_NTTP
    mag_constant<MP_UNITS_NONCONST_TYPE(C)::_symbol_, measured_constant_value<C>> {
#else
    mag_constant<MP_UNITS_NONCONST_TYPE(C)::_symbol_> {
  static constexpr long double _value_ = measured_constant_value<C>;
#endif
  static constexpr auto _constant_ = C;
  // the qualified name orders two constants of one value and one symbol, such as `G` of two
  // CODATA adjustments
  static constexpr const char* _identity_ = null_terminated_identity<MP_UNITS_NONCONST_TYPE(C)>.data();
};

template<typename T>
constexpr bool is_measured_constant_base = false;

template<auto C>
constexpr bool is_measured_constant_base<measured_constant_base<C>> = true;

}  // namespace detail

MP_UNITS_EXPORT class measured_constant_factor;

namespace detail {

// The factors of the measured constant `C`, checked, for a factor that names `C` as its source.
// Declared here and defined below, after `measured_constant_factors`.
template<auto C>
[[nodiscard]] consteval std::span<const measured_constant_factor> measured_constant_expansion();

struct measured_constant_factor_access;

}  // namespace detail

/**
 * A source of uncertainty that measured constants share, when it is not a constant of its own
 *
 * We want two constants derived from one measurement to be correlated, also when that
 * measurement is not a constant the program defines. Two speeds of sound measured with the same
 * thermometer share the thermometer's calibration error, and nothing else in the program stands
 * for it. A type derived from `measured_source` names it, so that both constants can name it in
 * @ref measured_constant_factors:
 *
 * @code{.cpp}
 * // snippet-template: codata
 * inline constexpr struct thermometer_calibration final : measured_source {} thermometer_calibration;
 * @endcode
 *
 * The qualified name of the type identifies the source, so declare it at namespace scope with a
 * name unique in the program, and not in an unnamed namespace.
 */
// not proposed in P3045: the correlations of the measured constants of mp-units
MP_UNITS_EXPORT struct measured_source {};

/**
 * One source of the uncertainty of a measured constant, and how much of it the constant contains
 *
 * An element of @ref measured_constant_factors. Its source is either a @ref measured_source, or
 * another measured constant, which stands for that constant's whole error. A constant derived
 * from a reference constant names the reference itself:
 *
 * @code{.cpp}
 * // snippet-template: codata
 * // a weight of 0.8: the reference contributes 0.8 of the derived constant's u_r
 * constexpr measured_constant_factor from_reference{codata::bohr_radius, 0.8};
 * @endcode
 *
 * A constant named as a source is expanded at compile time into its own factors, so the derived
 * constant is correlated with everything the reference is correlated with. The weight is in
 * units of the constant's relative standard uncertainty: its relative error is
 * `u_r · Σ weight · source`, where each source has a unit variance.
 */
// not proposed in P3045: the correlations of the measured constants of mp-units
MP_UNITS_EXPORT class measured_constant_factor {
  friend struct detail::measured_constant_factor_access;

  std::string_view source_;
  double weight_;
  // the factors of a constant named as the source, none for a `measured_source`; a pointer and a
  // size, as a `std::span` of the class being defined doesn't compile with libc++ 16
  const measured_constant_factor* expansion_data_ = nullptr;
  std::size_t expansion_size_ = 0;

public:
  /// `weight` of the source `S`
  template<std::derived_from<measured_source> S>
  consteval measured_constant_factor(S, double weight) :
      source_(mp_units::detail::measured_constant_identity<S>()), weight_(weight)
  {
  }

  /// `weight` of the whole error of the measured constant `C`
  template<MeasuredConstant C>
  consteval measured_constant_factor(C, double weight) :
      source_(mp_units::detail::measured_constant_identity<C>()),
      weight_(weight),
      expansion_data_(mp_units::detail::measured_constant_expansion<C{}>().data()),
      expansion_size_(mp_units::detail::measured_constant_expansion<C{}>().size())
  {
  }
};

/**
 * The sources a measured constant shares with the constants correlated with it
 *
 * We want a quantity converted through two measured constants to carry the uncertainty of the
 * conversion factor, as it follows from the uncertainties of both. Constants derived from a
 * common input are correlated, though, so their errors cancel in some ratios and add up in
 * others. Treating them as independent then reports too much uncertainty for the first kind of
 * ratio and too little for the second.
 *
 * A specialization splits the relative error of a constant into independent sources of unit
 * variance, each with a weight, and constants naming the same source are correlated through
 * it. A source is a @ref measured_source or another measured constant. The weights have a unit
 * Euclidean norm once the constants named as sources are expanded, so that the constant keeps
 * its own relative standard uncertainty. A constant names each source at most once, and at most
 * 16 sources after the expansion. The primary template is empty, which makes the constant a
 * source of its own, independent of every other constant.
 *
 * Two working gains calibrated against one reference gain share the reference's error. Their ratio
 * doesn't contain that error, so converting between them reports only the errors of the two
 * comparisons:
 *
 * @code{.cpp}
 * // snippet-template: codata
 * // a reference gain known to 0.1 %, and two gains compared with it to 0.075 % each
 * inline constexpr struct reference_gain final :
 *   named_constant<"G_ref", mag_ratio<1001, 1000> * one, relative_uncertainty{mag_power<10, -3>}> {} reference_gain;
 * inline constexpr struct gain_a final :
 *   named_constant<"G_a", mag_ratio<2003, 1000> * one,
 *                  relative_uncertainty{mag_ratio<125, 100> * mag_power<10, -3>}> {} gain_a;
 * inline constexpr struct gain_b final :
 *   named_constant<"G_b", mag_ratio<4991, 1000> * one,
 *                  relative_uncertainty{mag_ratio<125, 100> * mag_power<10, -3>}> {} gain_b;
 * inline constexpr struct comparison_a final : measured_source {} comparison_a;
 * inline constexpr struct comparison_b final : measured_source {} comparison_b;
 *
 * // of its 0.125 %, 0.1 % comes from the reference and 0.075 % from the comparison, in quadrature
 * template<>
 * inline constexpr auto mp_units::measured_constant_factors<gain_a> =
 *   std::array{measured_constant_factor{reference_gain, 0.8}, measured_constant_factor{comparison_a, 0.6}};
 * template<>
 * inline constexpr auto mp_units::measured_constant_factors<gain_b> =
 *   std::array{measured_constant_factor{reference_gain, 0.8}, measured_constant_factor{comparison_b, 0.6}};
 *
 * // 0.00177 if the two gains were independent
 * const quantity reading = utility::uncertain<double>{1.0} * gain_a;
 * std::println("{:.3}", relative_standard_uncertainty(reading.in(gain_b)));  // 0.00106
 * @endcode
 *
 * The CODATA constants of the library specialize it from the correlation coefficients NIST
 * publishes for the 2018 and 2022 adjustments.
 *
 * A specialization must be declared before the first conversion through the constant, and before
 * the specialization of any constant that names it as a source, in every translation unit that uses
 * it. Otherwise the
 * program is ill-formed, no diagnostic required. It goes next to the constant's definition, outside
 * your own namespace, because an explicit specialization of `mp_units::measured_constant_factors`
 * can only be declared in a namespace that encloses `mp_units`. A constant can't name itself as a
 * source, and two constants can't name each other. The specializations would then depend on each
 * other, which doesn't compile.
 *
 * @tparam C the measured constant
 */
// not proposed in P3045: the correlations of the measured constants of mp-units
MP_UNITS_EXPORT template<MeasuredConstant auto C>
constexpr auto measured_constant_factors = std::array<measured_constant_factor, 0>{};

namespace detail {

// One independent source of a constant's relative error and its weight, after the constants
// named as sources are expanded
struct measured_source_weight {
  std::string_view source;
  long double weight;
};

// the most sources a constant has after the expansion
inline constexpr std::size_t max_measured_constant_sources = 16;

// The same, as a value that depends on a template parameter: a buffer sized by it in a template is
// instantiated only with the template, and not when the header is parsed
template<typename...>
constexpr std::size_t max_measured_constant_sources_for = max_measured_constant_sources;

// A template, as everything below, so that a header that converts through no measured constant
// instantiates none of it
template<std::size_t N>
struct expanded_measured_constant_factors {
  inplace_vector<measured_source_weight, N> weights;
  bool valid = true;
};

struct measured_constant_factor_access {
  // adds one factor, or the factors of the constant it names, scaled by `scale`
  template<typename Out>
  static consteval void add(const measured_constant_factor& factor, long double scale, Out& out)
  {
    const long double weight = scale * factor.weight_;
    for (std::size_t pos = 0; pos < factor.expansion_size_; ++pos) add(factor.expansion_data_[pos], weight, out);
    if (factor.expansion_size_ != 0) return;
    for (measured_source_weight& entry : out.weights)
      if (entry.source == factor.source_) {
        entry.weight += weight;
        return;
      }
    if (out.weights.size() == out.weights.capacity())
      out.valid = false;
    else
      out.weights.push_back(measured_source_weight{factor.source_, weight});
  }

  // a template so that only a conversion through a measured constant instantiates what it calls
  template<typename Factors>
  [[nodiscard]] static consteval auto expand_checked(const Factors& factors)
  {
    constexpr long double tolerance = 1e-6L;
    expanded_measured_constant_factors<max_measured_constant_sources_for<Factors>> out;
    for (std::size_t pos = 0; pos < factors.size(); ++pos) {
      for (std::size_t prev = 0; prev < pos; ++prev)
        if (factors[prev].source_ == factors[pos].source_) out.valid = false;
      const long double weight = factors[pos].weight_;
      // a validation, so in the positive form on purpose: it rejects a NaN, and before any
      // arithmetic, because Clang treats any arithmetic whose result is a NaN as not a constant
      // expression, which would make the constraint a hard error instead of false
      if (!(weight >= -1.0L - tolerance && weight <= 1.0L + tolerance)) out.valid = false;
    }
    if (!out.valid) return out;
    for (const measured_constant_factor& factor : factors) add(factor, 1.0L, out);
    if (!out.valid || out.weights.empty()) return out;
    long double norm = 0.0L;
    for (const measured_source_weight& entry : out.weights) norm += entry.weight * entry.weight;
    out.valid = norm - 1.0L <= tolerance && 1.0L - norm <= tolerance;
    return out;
  }
};

template<MeasuredConstant auto C>
constexpr auto expanded_measured_constant_factors_of =
  measured_constant_factor_access::expand_checked(measured_constant_factors<C>);

template<auto C>
consteval auto valid_measured_constant_factors_message()
{
  return explain_text<
    "`measured_constant_factors<{}>` must name distinct sources with weights in [-1, 1] and of a "
    "unit Euclidean norm, at most {} once expanded">(pretty_name(C), max_measured_constant_sources);
}

template<auto C>
concept ValidMeasuredConstantFactors MP_UNITS_EXPLAIN(valid_measured_constant_factors_message) =
  expanded_measured_constant_factors_of<C>.valid;

// the sources of a measured constant and their weights, checked and expanded once per constant
template<MeasuredConstant auto C>
  requires ValidMeasuredConstantFactors<C>
constexpr auto checked_measured_constant_factors = [] {
  constexpr auto& expanded = expanded_measured_constant_factors_of<C>;
  std::array<measured_source_weight, expanded.weights.size()> weights{};
  for (std::size_t pos = 0; pos < weights.size(); ++pos) weights[pos] = expanded.weights[pos];
  return weights;
}();

template<auto C>
[[nodiscard]] consteval std::span<const measured_constant_factor> measured_constant_expansion()
{
  // checks the factors of `C` where the constant naming it is defined
  static_cast<void>(checked_measured_constant_factors<C>);
  return measured_constant_factors<C>;
}

// One independent source of the uncertainty of a magnitude, and the magnitude's relative
// sensitivity to it: `∂(Π Cᵢ^eᵢ)/∂s / Π Cᵢ^eᵢ = Σᵢ eᵢ · u_r(Cᵢ) · wᵢₛ` over its measured-constant
// bases `Cᵢ^eᵢ`, with `wᵢₛ` the weight of the source `s` in `Cᵢ` (1 for a constant that is a source
// of its own). The library's tracking representation (`utility::uncertain<T, tracked<N>>`) reads
// the list of them, so that a constant met in two conversions stays one source.
// Exported only so that `utility::uncertain` can name it from its module.
MP_UNITS_EXPORT struct magnitude_uncertainty_source {
  std::string_view source;
  long double relative_sensitivity;
};

// the most measured constants a magnitude may have as bases
inline constexpr std::size_t max_measured_bases = 16;

template<typename Sources>
consteval void add_uncertainty_source(Sources& out, std::string_view source, long double sensitivity)
{
  for (magnitude_uncertainty_source& entry : out)
    if (entry.source == source) {
      entry.relative_sensitivity += sensitivity;
      return;
    }
  out.push_back(magnitude_uncertainty_source{source, sensitivity});
}

// adds the sources of the measured constant `C` raised to `exponent`
template<auto C, typename Sources>
consteval void add_measured_constant_sources(Sources& out, long double exponent)
{
  const long double sensitivity = exponent * get_value<long double>(mp_units::get_relative_standard_uncertainty(C));
  constexpr const auto& sources = checked_measured_constant_factors<C>;
  if constexpr (sources.size() == 0)
    mp_units::detail::add_uncertainty_source(out, measured_constant_identity<MP_UNITS_NONCONST_TYPE(C)>(), sensitivity);
  else
    for (const measured_source_weight& entry : sources)
      mp_units::detail::add_uncertainty_source(out, entry.source, sensitivity * entry.weight);
}

// adds the sources of one element of a magnitude, if its base is a measured constant
template<auto Element, typename Sources>
consteval void add_element_sources(Sources& out)
{
  using element = MP_UNITS_NONCONST_TYPE(Element);
  if constexpr (is_specialization_of_power_v<element>) {
    if constexpr (is_measured_constant_base<MP_UNITS_NONCONST_TYPE(element::base)>)
      mp_units::detail::add_measured_constant_sources<element::base._constant_>(
        out, static_cast<long double>(element::exponent.num) / static_cast<long double>(element::exponent.den));
  } else if constexpr (is_measured_constant_base<element>)
    mp_units::detail::add_measured_constant_sources<element::_constant_>(out, 1.0L);
}

template<auto... Elems>
[[nodiscard]] consteval auto magnitude_uncertainty_sources_impl(unit_magnitude<Elems...>)
{
  // sized through the dependent constant, so that it is instantiated only with this function
  using sources = inplace_vector<magnitude_uncertainty_source,
                                 max_measured_bases * max_measured_constant_sources_for<unit_magnitude<Elems...>>>;
  sources all;
  (mp_units::detail::add_element_sources<Elems>(all), ...);
  sources surviving;
  for (const magnitude_uncertainty_source& entry : all)
    if (entry.relative_sensitivity != 0.0L) surviving.push_back(entry);
  return surviving;
}

// the sources of the uncertainty of a magnitude, those whose contributions don't cancel;
// exported only so that `utility::uncertain` can read them from its module
MP_UNITS_EXPORT template<UnitMagnitude auto M>
constexpr auto magnitude_uncertainty_sources = [] {
  constexpr auto surviving = mp_units::detail::magnitude_uncertainty_sources_impl(M);
  std::array<magnitude_uncertainty_source, surviving.size()> sources{};
  for (std::size_t pos = 0; pos < sources.size(); ++pos) sources[pos] = surviving[pos];
  return sources;
}();

// the sources combined in quadrature
template<typename M>
[[nodiscard]] consteval long double measured_relative_uncertainty(M)
{
  long double sum = 0.0L;
  for (const magnitude_uncertainty_source& entry : magnitude_uncertainty_sources<M{}>)
    sum += entry.relative_sensitivity * entry.relative_sensitivity;
  // `std::sqrt` is not constexpr before C++26, so the library's own compile-time root is used
  return sum > 0.0L ? mp_units::detail::root(sum, 2).value_or(0.0L) : 0.0L;
}

template<typename M>
constexpr long double magnitude_relative_uncertainty = mp_units::detail::measured_relative_uncertainty(M{});

}  // namespace detail

/**
 * The relative standard uncertainty of the value of a magnitude
 *
 * A magnitude has one when it keeps a measured constant as a factor, as the factor of a conversion
 * from the Bohr radius to meters does, and it is zero for every exact magnitude. The measured
 * constants of a conversion factor are those that its two units don't share, and the correlations
 * declared between them (`measured_constant_factors`) are taken into account.
 *
 * A representation type that carries an uncertainty adds the factor's uncertainty when it is scaled:
 *
 * @code{.cpp}
 * struct measurement {
 *   double value;
 *   double uncertainty;
 *
 *   // ... the arithmetic and comparison operators of a representation type ...
 *
 *   double relative_standard_uncertainty() const { return uncertainty / std::abs(value); }
 *
 *   // called by the library during a unit conversion, with the conversion factor
 *   template<UnitMagnitude M>
 *   friend measurement operator*(const measurement& lhs, M factor)
 *   {
 *     const double scaled = scale_by_magnitude<double>(factor, lhs.value);
 *     const double scaled_uncertainty = std::abs(scale_by_magnitude<double>(factor, lhs.uncertainty));
 *     const double factor_uncertainty = mp_units::relative_standard_uncertainty(factor);
 *     return {scaled, std::hypot(scaled_uncertainty, std::abs(scaled) * factor_uncertainty)};
 *   }
 * };
 * @endcode
 *
 * @tparam T the floating-point type of the result
 */
// not proposed in P3045: a helper of the scaling engine for the measured constants of mp-units
// not a hidden friend: a member of the same name in the calling class would turn ADL off
MP_UNITS_EXPORT template<std::floating_point T = double, UnitMagnitude M>
[[nodiscard]] constexpr T relative_standard_uncertainty(M)
{
  if constexpr (!mp_units::detail::desc_of<M>.has_constants)
    return T{0};
  else
    return static_cast<T>(mp_units::detail::magnitude_relative_uncertainty<M>);
}

}  // namespace mp_units
