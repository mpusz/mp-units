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

#include "test_tools.h"
#include <mp-units/overflow_policies.h>
#include <mp-units/systems/codata.h>
#include <mp-units/systems/hep.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <compare>
#include <complex>
#include <concepts>
#include <string>
#include <type_traits>
#include <utility>
#endif

namespace {

using namespace mp_units;
using mp_units::utility::measurement_of;
using mp_units::utility::uncertain;

// a valid representation type for scalar quantities (and their degenerate vector/tensor uses)
static_assert(RepresentationOf<uncertain<int>, quantity_tensor_order::scalar>);
static_assert(RepresentationOf<uncertain<int>, quantity_tensor_order::vector>);
static_assert(RepresentationOf<uncertain<double>, quantity_tensor_order::scalar>);
static_assert(RepresentationOf<uncertain<double>, quantity_tensor_order::vector>);

// an exact value converts implicitly (value ± 0); uncertainty requires explicit construction
static_assert(std::convertible_to<double, uncertain<double>>);
static_assert(!std::constructible_from<uncertain<double>, double, double, double>);

// the framework requires every real scalar representation to be totally ordered
static_assert(std::totally_ordered<uncertain<double>>);

// equality and the order compare the central values only, so a value with an uncertainty compares
// with an exact one, such as a bound of a range, by its central value
static_assert(uncertain{10., 0.1} == uncertain{10., 0.5});
static_assert(uncertain{10., 0.5} == 10.);
static_assert(!(uncertain{10., 0.5} < uncertain{10., 0.1}));
static_assert(!(uncertain{10., 0.1} < uncertain{10., 0.5}));
static_assert(uncertain{9.9, 5.} < uncertain{10., 0.});
static_assert(uncertain{10., 0.5} <= 10. && uncertain{10., 0.5} >= 10.);
static_assert(uncertain{10., 0.5}.standard_uncertainty() != uncertain{10., 0.1}.standard_uncertainty());

// values with the same central value are equivalent but not interchangeable, so the order is weak
static_assert(std::same_as<decltype(uncertain<int>{} <=> uncertain<int>{}), std::weak_ordering>);
static_assert(std::same_as<decltype(uncertain<double>{} <=> uncertain<double>{}), std::partial_ordering>);

// the expanded uncertainty uses the coverage factor `k = 2` unless told otherwise
static_assert(uncertain{10., 0.5}.expanded_uncertainty() == 1.);
static_assert(uncertain{10., 0.5}.expanded_uncertainty(3.) == 1.5);
static_assert(uncertain{10, 3}.expanded_uncertainty() == 6);

// a specification check: the whole interval inside the limits, or any part of it
static_assert(certainly_within(uncertain{10., 0.5}, 9., 11.));
static_assert(!certainly_within(uncertain{10., 0.5}, 9., 10.5));
static_assert(certainly_within(uncertain{10., 0.5}, 9., 10.5, 1.));
static_assert(certainly_within(uncertain{10., 0.}, 10., 10.));
static_assert(possibly_within(uncertain{10., 0.5}, 10.5, 12.));
static_assert(possibly_within(uncertain{10., 0.5}, 11., 12.));
static_assert(!possibly_within(uncertain{10., 0.5}, 11., 12., 1.));
static_assert(!possibly_within(uncertain{10., 0.5}, 7., 8.9));
static_assert(certainly_within(uncertain{10, 1}, 8, 12));
static_assert(!certainly_within(uncertain{10, 1}, 8, 11));

// the quantity forms need a measured operand, and quantities that can be subtracted or compared
template<typename Lhs, typename Rhs>
concept can_check_compatibility = requires(const Lhs& lhs, const Rhs& rhs) { metrologically_compatible(lhs, rhs); };
static_assert(can_check_compatibility<quantity<si::metre, uncertain<double>>, quantity<si::centi<si::metre>, double>>);
static_assert(can_check_compatibility<quantity<si::metre, double>, quantity<si::metre, uncertain<double>>>);
static_assert(!can_check_compatibility<quantity<si::metre, double>, quantity<si::metre, double>>);
static_assert(
  !can_check_compatibility<quantity<si::metre, uncertain<double>>, quantity<si::second, uncertain<double>>>);
static_assert(!can_check_compatibility<quantity<si::metre, uncertain<double>>, quantity<si::metre, uncertain<float>>>);

template<typename Val, typename Limit>
concept can_check_limits = requires(const Val& val, const Limit& limit) { certainly_within(val, limit, limit); };
static_assert(can_check_limits<quantity<si::metre, uncertain<double>>, quantity<si::centi<si::metre>, double>>);
static_assert(!can_check_limits<quantity<si::metre, double>, quantity<si::metre, double>>);
static_assert(!can_check_limits<quantity<si::metre, uncertain<double>>, quantity<si::second, double>>);

// the element type is constrained, so an unsupported one is rejected at instantiation rather
// than deep inside a propagation formula
template<typename T>
concept can_be_uncertain = requires { typename uncertain<T>; };
static_assert(can_be_uncertain<double>);
static_assert(can_be_uncertain<int>);
static_assert(!can_be_uncertain<std::string>);
// a complex element type is rejected because the propagation formulas are real-valued and the
// uncertainty precondition needs an ordering
static_assert(!can_be_uncertain<std::complex<double>>);
// a type the library refuses to store in a `quantity` cannot become a valid representation by
// being wrapped in `uncertain`
static_assert(!RepresentationOf<bool, quantity_tensor_order::scalar>);
static_assert(!can_be_uncertain<bool>);

// mixed-representation arithmetic converges on `uncertain`
static_assert(std::is_same_v<std::common_type_t<uncertain<float>, uncertain<double>>, uncertain<double>>);
static_assert(std::is_same_v<std::common_type_t<uncertain<double>, double>, uncertain<double>>);
static_assert(std::is_same_v<std::common_type_t<int, uncertain<double>>, uncertain<double>>);

using uncertain_length = quantity<si::metre, uncertain<double>>;
using exact_length = quantity<si::metre, double>;
static_assert(std::is_same_v<decltype(std::declval<uncertain_length>() * std::declval<uncertain_length>()),
                             quantity<square(si::metre), uncertain<double>>>);
static_assert(std::is_same_v<decltype(std::declval<uncertain_length>() + std::declval<exact_length>()),
                             quantity<si::metre, uncertain<double>>>);

// only constants defined with an uncertainty wrapper (`relative_uncertainty` or
// `uncertainty`) are measured constants
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(iau::newtonian_constant_of_gravitation)>);
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(si::si2019::speed_of_light_in_vacuum)>);
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(iau::nominal_solar_mass_parameter)>);
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(si::metre)>);

// CODATA 2018: G = 6.674 30(15) × 10⁻¹¹ m³ kg⁻¹ s⁻². The definition stores the published absolute
// uncertainty, and the relative form derives from it as an exact ratio of canonical magnitudes:
// u_r = 1.5e-15 / 6.6743e-11 = 15/66743 × 10⁻¹, so it can be compared exactly.
static_assert(get_relative_standard_uncertainty(iau::newtonian_constant_of_gravitation) ==
              mag_ratio<15, 66'743> * mag_power<10, -1>);

// the stored absolute form is returned verbatim
static_assert(get_standard_uncertainty(iau::newtonian_constant_of_gravitation) ==
              mag_ratio<15, 10> * mag_power<10, -15> * cubic(si::metre) / si::kilogram / square(si::second));

// `measurement_of` returns exactly 1 of the constant in an uncertainty-capable representation;
// the uncertainty is relational and materializes only when a conversion leaves units in which
// the constant cancels
constexpr quantity G_measured = measurement_of(iau::newtonian_constant_of_gravitation);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(G_measured),
                             quantity<iau::newtonian_constant_of_gravitation, uncertain<double>>>);
static_assert(G_measured.numerical_value_ref_in(G_measured.unit).central_value() == 1.0);
static_assert(G_measured.numerical_value_ref_in(G_measured.unit).standard_uncertainty() == 0.0);

constexpr quantity G_measured_float = measurement_of<float>(iau::newtonian_constant_of_gravitation);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(G_measured_float)::rep, uncertain<float>>);

// asking for the measurement of a constant that is exact by definition is a compile-time error
template<auto C>
concept can_be_measured = requires { measurement_of(C); };
static_assert(can_be_measured<iau::newtonian_constant_of_gravitation>);
static_assert(!can_be_measured<si::si2019::speed_of_light_in_vacuum>);
static_assert(!can_be_measured<si::metre>);

// likewise, there is no valid relative standard uncertainty for an exact constant
template<auto C>
concept has_relative_standard_uncertainty = requires { get_relative_standard_uncertainty(C); };
static_assert(has_relative_standard_uncertainty<iau::newtonian_constant_of_gravitation>);
static_assert(!has_relative_standard_uncertainty<si::si2019::speed_of_light_in_vacuum>);

// HEP measured constants carry the uncertainty published by their own CODATA release, so the same
// constant has a different one per namespace. The derived `u_r` is the exact ratio of the two
// published magnitudes; materializing it into a floating-point type need not reproduce a decimal
// literal bit for bit on every platform, so these are compared with `approx_equal`.
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::codata2018::electron_mass)>);
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::codata2022::electron_mass)>);
// CODATA 2018: 0.510 998 950 00(15) MeV/c²
static_assert(approx_equal(get_value<double>(get_relative_standard_uncertainty(hep::codata2018::electron_mass)) * one,
                           1.5e-10 / 0.51099895 * one));
// CODATA 2022: 0.510 998 950 69(16) MeV/c²
static_assert(approx_equal(get_value<double>(get_relative_standard_uncertainty(hep::codata2022::electron_mass)) * one,
                           1.6e-10 / 0.51099895069 * one));
// CODATA 2014: 0.510 998 9461(31) MeV/c²
static_assert(approx_equal(get_value<double>(get_relative_standard_uncertainty(hep::codata2014::electron_mass)) * one,
                           3.1e-9 / 0.5109989461 * one));

// the fine-structure constant is dimensionless, so its uncertainty is still ordinary metadata
// (CODATA 2022: 7.297 352 5643(11) × 10⁻³)
static_assert(
  approx_equal(get_value<double>(get_relative_standard_uncertainty(hep::codata2022::fine_structure_constant)) * one,
               1.1e-12 / 7.2973525643e-3 * one));

// k_B is exact since the 2019 SI redefinition, so the post-2019 releases carry no uncertainty while
// the pre-2019 one does
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::codata2014::boltzmann_constant)>);
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::codata2018::boltzmann_constant)>);

// μ₀ went the other way: exact by definition until the ampere was redefined through `e` in the
// 2019 SI, measured ever since
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::codata2014::permeability_of_vacuum)>);
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::codata2018::permeability_of_vacuum)>);
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::codata2022::permeability_of_vacuum)>);
// CODATA 2018: 1.256 637 062 12(19) × 10⁻⁶ N/A²; CODATA 2022: 1.256 637 061 27(20) × 10⁻⁶ N/A²
static_assert(
  approx_equal(get_value<double>(get_relative_standard_uncertainty(hep::codata2018::permeability_of_vacuum)) * one,
               1.9e-16 / 1.25663706212e-6 * one));
static_assert(
  approx_equal(get_value<double>(get_relative_standard_uncertainty(hep::codata2022::permeability_of_vacuum)) * one,
               2.0e-16 / 1.25663706127e-6 * one));

// The SI-expressed values track the same history. They are separate CODATA table entries from the
// HEP ones above: `hep` declares its own system of quantities, so those constants are not even the
// same type, and before 2019 the two forms of a constant could carry different published `u_r`.
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(codata::codata2014::magnetic_constant)>);
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(codata::codata2018::magnetic_constant)>);
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(codata::codata2022::magnetic_constant)>);
static_assert(approx_equal(get_value<double>(get_relative_standard_uncertainty(codata::codata2018::magnetic_constant)) *
                             one,
                           1.9e-16 / 1.25663706212e-6 * one));
static_assert(approx_equal(get_value<double>(get_relative_standard_uncertainty(codata::codata2022::magnetic_constant)) *
                             one,
                           2.0e-16 / 1.25663706127e-6 * one));

// The newest adjustment is `inline`, so the unqualified name is the current value. `si` keeps a
// deprecated `magnetic_constant` holding the pre-2019 exact value (not named here, since referring
// to it would trip the deprecation warning under `-Werror`).
static_assert(codata::magnetic_constant == codata::codata2022::magnetic_constant);
static_assert(codata::codata2018::magnetic_constant != codata::codata2022::magnetic_constant);
static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(codata::magnetic_constant)>);

// IAU imports G rather than duplicating it. This must stay a using-declaration: the planetary mass
// units divide by G, and `M_SUN -> M_EARTH` is exact only because the very same type cancels.
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(iau::newtonian_constant_of_gravitation),
                             MP_UNITS_NONCONST_TYPE(codata::newtonian_constant_of_gravitation)>);
static_assert(detail::conversion_relative_uncertainty(iau::solar_mass, iau::terrestrial_mass) == 0.0L);
// the unqualified name resolves through the inline namespace to the CODATA 2018 one
static_assert(hep::permeability_of_vacuum == hep::codata2018::permeability_of_vacuum);

// the constants that are exact by definition stay unannotated
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::speed_of_light_in_vacuum)>);
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::planck_constant)>);
static_assert(!MeasuredConstant<MP_UNITS_NONCONST_TYPE(hep::avogadro_constant)>);

// The derivation of a conversion factor's relative standard uncertainty is fully `consteval`,
// so its rules are pinned at compile time here. The fold into `uncertain` itself goes through
// `hypot` (not constexpr before C++26) and is covered by the runtime tests.
namespace conversion_uncertainty {

// u_r(solar_mass -> kg) is exactly G's contribution: (GM)ᴺ is exact, |−1| · u_r(G), where
// u_r(G) derives from the published absolute uncertainty as 1.5e-15 / 6.6743e-11
static_assert(approx_equal(detail::conversion_relative_uncertainty(iau::solar_mass, si::kilogram) * one,
                           1.5e-15L / 6.6743e-11L * one, 1e-6));

// a constant shared by both units cancels symbolically: (GM)☉ᴺ/G vs (GM)⊕ᴺ/G
static_assert(detail::conversion_relative_uncertainty(iau::solar_mass, iau::terrestrial_mass) == 0.0L);

// the direction of the conversion does not matter
static_assert(detail::conversion_relative_uncertainty(si::kilogram, iau::solar_mass) ==
              detail::conversion_relative_uncertainty(iau::solar_mass, si::kilogram));

// units free of measured constants convert exactly
static_assert(detail::conversion_relative_uncertainty(si::kilo<si::metre>, si::metre) == 0.0L);

// a fractional power scales the constant's contribution
static_assert(approx_equal(detail::conversion_relative_uncertainty(sqrt(iau::newtonian_constant_of_gravitation),
                                                                   sqrt(cubic(si::metre) / si::kilogram /
                                                                        square(si::second))) *
                             one,
                           0.5L * (1.5e-15L / 6.6743e-11L) * one, 1e-6));

// local constants exercising the tree-walk rules directly
inline constexpr struct measured_base final :
    named_constant<"tmb", mag<2> * si::metre, relative_uncertainty{mag_ratio<1, 1> * mag_power<10, -3>}> {
} measured_base;

// an unannotated constant defined in terms of a measured one inherits its uncertainty by recursion
inline constexpr struct unannotated_wrapper final : named_constant<"tuw", mag<3> * measured_base> {
} unannotated_wrapper;
static_assert(approx_equal(detail::conversion_relative_uncertainty(unannotated_wrapper, si::metre) * one, 1e-3L * one,
                           1e-6));

// an annotated constant is NOT recursed: its published uncertainty covers the whole value, so the
// nested measured constant must not be double-counted (5e-3, not hypot(5e-3, 1e-3))
inline constexpr struct annotated_wrapper final :
    named_constant<"taw", mag<3> * measured_base, relative_uncertainty{mag_ratio<5, 1> * mag_power<10, -3>}> {
} annotated_wrapper;
static_assert(approx_equal(detail::conversion_relative_uncertainty(annotated_wrapper, si::metre) * one, 5e-3L * one,
                           1e-6));

// independent measured constants combine in quadrature: u_r = √((1e-3)² + (5e-3)²) ≈ 5.0990e-3
inline constexpr struct another_measured final :
    named_constant<"tam", mag<7> * si::second, relative_uncertainty{mag_ratio<5, 1> * mag_power<10, -3>}> {
} another_measured;
static_assert(
  approx_equal(detail::conversion_relative_uncertainty(measured_base * another_measured, si::metre* si::second) * one,
               5.0990195e-3L * one, 1e-6));

// the same constant on both sides of a derived unit cancels within a single unit expression
static_assert(detail::conversion_relative_uncertainty(measured_base / measured_base, one) == 0.0L);

}  // namespace conversion_uncertainty

// A constant may declare its uncertainty in either the relative or the absolute form, whichever
// its source publishes, and each accessor derives the missing form on demand.
namespace uncertainty_wrappers {

// the absolute form derives the relative one for the RSU-declared constant above:
// u(x) = u_r · |x| = 1e-3 · 2 m = 2e-3 m
static_assert(utility::equivalent(get_standard_uncertainty(conversion_uncertainty::measured_base),
                                  mag_ratio<2, 1000>* si::metre));

// electron magnetic moment, CODATA 2022: −9.284 764 6917(29) × 10⁻²⁴ J/T; a negative-valued
// constant declared with the absolute form
inline constexpr struct electron_magnetic_moment final :
    named_constant<symbol_text{u8"μ_e", "mu_e"},
                   -mag_ratio<92'847'646'917, 10'000'000'000> * mag_power<10, -24> * si::joule / si::tesla,
                   uncertainty{mag_ratio<29, 10> * mag_power<10, -33> * si::joule / si::tesla}> {
} electron_magnetic_moment;

static_assert(MeasuredConstant<MP_UNITS_NONCONST_TYPE(electron_magnetic_moment)>);

// the declared uncertainty is returned verbatim and is positive by construction
static_assert(get_standard_uncertainty(electron_magnetic_moment) ==
              mag_ratio<29, 10> * mag_power<10, -33> * si::joule / si::tesla);

// `u_r = u(x)/|x|` is a magnitude, never negative (GUM/VIM), and derives as the exact ratio
// 2.9e-33 / 9.2847646917e-24 = 29/92'847'646'917
static_assert(get_relative_standard_uncertainty(electron_magnetic_moment) == mag_ratio<29, 92'847'646'917>);
static_assert(detail::magnitude_is_positive<get_relative_standard_uncertainty(electron_magnetic_moment)>);

// a negative-valued constant declared with the relative form derives a positive absolute one:
// u(x) = u_r · |x| = 1e-3 · 2 m = 2e-3 m
inline constexpr struct negative_measured final :
    named_constant<"tnm", -mag<2> * si::metre, relative_uncertainty{mag_ratio<1, 1> * mag_power<10, -3>}> {
} negative_measured;
static_assert(utility::equivalent(get_standard_uncertainty(negative_measured), mag_ratio<2, 1000>* si::metre));
static_assert(detail::magnitude_is_positive<get_relative_standard_uncertainty(negative_measured)>);

// the conversion engine folds the uncertainty of an absolute-form constant exactly as it does
// for a relative-form one
static_assert(approx_equal(detail::conversion_relative_uncertainty(electron_magnetic_moment, si::joule / si::tesla) *
                             one,
                           2.9e-33L / 9.2847646917e-24L * one, 1e-6));

// an uncertainty of a different dimension than the constant, or a non-positive one, is not a
// valid definition
template<auto U, auto SU>
concept valid_measured_constant = requires { named_constant<"test", U, uncertainty{SU}>{}; };
static_assert(valid_measured_constant<mag<2> * si::metre, mag_ratio<1, 1000> * si::metre>);
static_assert(!valid_measured_constant<mag<2> * si::metre, mag_ratio<1, 1000> * si::second>);
static_assert(!valid_measured_constant<mag<2> * si::metre, -mag_ratio<1, 1000> * si::metre>);
static_assert(valid_measured_constant<mag<2> * si::kilogram / si::mole, mag_ratio<1, 1000> * si::kilogram / si::mole>);
static_assert(
  !valid_measured_constant<mag<2> * si::kilogram / si::mole, mag_ratio<1, 1000> * si::kilogram / si::second>);
static_assert(valid_measured_constant<mag<2> * cubic(si::metre) / si::kilogram / square(si::second),
                                      mag_ratio<1, 1000> * cubic(si::metre) / si::kilogram / square(si::second)>);
// an uncertainty spelled in another unit of the same dimension is valid too
static_assert(valid_measured_constant<mag<2> * si::kilogram, mag_ratio<1, 1000> * si::gram>);
static_assert(valid_measured_constant<mag<2> * si::joule, mag_ratio<1, 1000> * si::newton * si::metre>);

// a CODATA table writes the value and its uncertainty in the same unit, which the definition
// recognizes without computing either canonical unit
static_assert(detail::same_unscaled_unit<decltype(mag<2> * si::kilogram / si::mole),
                                         decltype(mag_ratio<1, 1000> * si::kilogram / si::mole)>);
static_assert(
  detail::same_unscaled_unit<decltype(mag<2> * cubic(si::metre) / si::kilogram / square(si::second)),
                             decltype(mag_ratio<1, 1000> * cubic(si::metre) / si::kilogram / square(si::second))>);
static_assert(!detail::same_unscaled_unit<decltype(mag<2> * si::kilogram), decltype(mag_ratio<1, 1000> * si::gram)>);

}  // namespace uncertainty_wrappers

// A bounded origin decides on the central value at either end of its range: a value on the upper
// bound with an uncertainty is accepted, as one on the lower bound is.
namespace bounded_measurements {

using namespace mp_units::si::unit_symbols;

inline constexpr struct scale_zero final : absolute_point_origin<isq::mass, check_in_range{0. * kg, 1000. * kg}> {
} scale_zero;

using reading = quantity_point<isq::mass[kg], scale_zero, uncertain<double>>;

static_assert(reading::is_within_bounds(uncertain{0., 0.5} * kg, scale_zero));
static_assert(reading::is_within_bounds(uncertain{1000., 0.5} * kg, scale_zero));
static_assert(!reading::is_within_bounds(uncertain{-0.2, 0.5} * kg, scale_zero));
static_assert(!reading::is_within_bounds(uncertain{1000.1, 0.5} * kg, scale_zero));

}  // namespace bounded_measurements

// The correlation models. `independent` is the default and is what `uncertain<T>` has always been;
// `tracked` records the sources each value depends on.
namespace correlation_models {

using mp_units::utility::independent;
using mp_units::utility::measure;
using mp_units::utility::measure_correlated;
using mp_units::utility::source_id;
using mp_units::utility::source_overflow;
using mp_units::utility::tracked;

static_assert(std::same_as<uncertain<double>, uncertain<double, independent>>);
static_assert(sizeof(uncertain<double>) == 2 * sizeof(double));
// `standard_uncertainty()` keeps returning a reference for the default model, and computes it for `tracked`
static_assert(std::same_as<decltype(std::declval<const uncertain<double>&>().standard_uncertainty()), const double&>);
static_assert(
  std::same_as<decltype(std::declval<const uncertain<double, tracked<>>&>().standard_uncertainty()), double>);

static_assert(RepresentationOf<uncertain<double, tracked<>>, quantity_tensor_order::scalar>);
static_assert(RepresentationOf<uncertain<float, tracked<4>>, quantity_tensor_order::scalar>);

// `tracked` components are sensitivities, so the element type has to be floating-point
template<typename T, typename Model>
concept valid_uncertain = requires { typename uncertain<T, Model>; };
static_assert(valid_uncertain<int, independent>);
static_assert(!valid_uncertain<int, tracked<>>);
template<std::size_t N>
concept valid_capacity = requires { typename tracked<N>; };
static_assert(valid_capacity<1> && valid_capacity<255>);
static_assert(!valid_capacity<0> && !valid_capacity<256>);

// a tracked measurement needs an identity, so it is created by `measure()`, with an explicit
// `source_id` in constant evaluation
static_assert(!std::constructible_from<uncertain<double, tracked<>>, double, double>);
static_assert(!std::constructible_from<uncertain<double, tracked<>>, double, double, source_id>);
static_assert(std::convertible_to<double, uncertain<double, tracked<>>>);
template<typename Model, typename Id>
concept measurable_with_id = requires(Id id) { measure<Model>(1., 0.1, id); };
static_assert(measurable_with_id<tracked<>, source_id>);
static_assert(!measurable_with_id<tracked<>, double>);
static_assert(!measurable_with_id<tracked<>, int>);
static_assert(!measurable_with_id<independent, source_id>);

// the two models never meet implicitly: an independent value has no identity to be tracked by
// (`as_measurement` gives it one), and a tracked one would lose its record silently
static_assert(!std::convertible_to<uncertain<double>, uncertain<double, tracked<>>>);
static_assert(!std::constructible_from<uncertain<double, tracked<>>, uncertain<double>>);
static_assert(!std::convertible_to<uncertain<double, tracked<>>, uncertain<double>>);
static_assert(std::constructible_from<uncertain<double>, uncertain<double, tracked<>>>);

template<typename Lhs, typename Rhs>
concept addable = requires(const Lhs& lhs, const Rhs& rhs) { lhs + rhs; };
static_assert(!addable<uncertain<double>, uncertain<double, tracked<>>>);
static_assert(!addable<uncertain<double, tracked<>>, uncertain<double>>);
static_assert(!addable<quantity<si::metre, uncertain<double>>, quantity<si::metre, uncertain<double, tracked<>>>>);

// capacities widen implicitly; narrowing or changing the overflow policy is explicit
static_assert(std::convertible_to<uncertain<double, tracked<4>>, uncertain<double, tracked<8>>>);
static_assert(!std::convertible_to<uncertain<double, tracked<8>>, uncertain<double, tracked<4>>>);
static_assert(std::constructible_from<uncertain<double, tracked<4>>, uncertain<double, tracked<8>>>);
static_assert(
  !std::convertible_to<uncertain<double, tracked<8>>, uncertain<double, tracked<8, source_overflow::fold>>>);
static_assert(
  !std::convertible_to<uncertain<double, tracked<8, source_overflow::fold>>, uncertain<double, tracked<8>>>);
static_assert(
  std::same_as<decltype(std::declval<uncertain<double, tracked<4>>>() + std::declval<uncertain<double, tracked<8>>>()),
               uncertain<double, tracked<8>>>);
static_assert(std::same_as<std::common_type_t<uncertain<double, tracked<4>>, uncertain<double, tracked<8>>>,
                           uncertain<double, tracked<8>>>);
static_assert(std::same_as<std::common_type_t<uncertain<double, tracked<>>, double>, uncertain<double, tracked<>>>);
static_assert(std::same_as<std::common_type_t<uncertain<float, tracked<>>, uncertain<double, tracked<>>>,
                           uncertain<double, tracked<>>>);

// a measurement entering a calculation several times is counted once
static_assert([] {
  const auto reading = measure(10., 1., source_id{1});
  return (reading - reading).standard_uncertainty() == 0. && (reading * reading).standard_uncertainty() == 20. &&
         (reading / reading).standard_uncertainty() == 0. && (reading + reading).standard_uncertainty() == 2.;
}());

// a copy is the same measurement, not a new one
static_assert([] {
  const auto reading = measure(10., 1., source_id{1});
  // NOLINTNEXTLINE(performance-unnecessary-copy-initialization)
  const auto copy = reading;
  return (reading - copy).standard_uncertainty() == 0.;
}());

// an exact value carries no source
static_assert([] {
  const auto reading = measure(10., 1., source_id{1});
  return (reading + 5.).standard_uncertainty() == 1. && (reading * 3.).standard_uncertainty() == 3. &&
         (reading + 5.).components().size() == 1;
}());

// a value that overflowed its capacity still cancels against itself
static_assert([] {
  using folding = tracked<2, source_overflow::fold>;
  const auto first_part = measure<folding>(1., 0.1, source_id{1});
  const auto second_part = measure<folding>(2., 0.2, source_id{2});
  const auto third_part = measure<folding>(3., 0.3, source_id{3});
  const auto sum = first_part + second_part + third_part;
  return sum.components().size() == 2 && (sum - sum).standard_uncertainty() == 0.;
}());

// the covariance of a value with itself is its variance
static_assert([] {
  const auto reading = measure(10., 2., source_id{1});
  return covariance(reading, reading) == 4. && covariance(reading, -reading) == -4. &&
         covariance(reading, measure(1., 1., source_id{2})) == 0.;
}());

// the component of one measurement, and zero for a measurement the value doesn't depend on
static_assert([] {
  const auto base = measure(10., 0.1, source_id{1});
  const auto height = measure(5., 0.2, source_id{2});
  const auto area = base * height;
  return uncertainty_component(area, base) == 0.5 && uncertainty_component(area, height) == 2. &&
         uncertainty_component(area, measure(1., 1., source_id{3})) == 0. &&
         uncertainty_component(area, uncertain<double, tracked<>>(4.)) == 0.;
}());

// correlated inputs in constant evaluation: the covariance of the matrix is reproduced
static_assert([] {
  const auto inputs = measure_correlated(std::array{1., 2.}, std::array{std::array{4., 2.}, std::array{2., 10.}},
                                         std::array{source_id{2}, source_id{1}});
  return covariance(inputs[0], inputs[1]) == 2. && covariance(inputs[1], inputs[1]) == 10. &&
         inputs[0].standard_uncertainty() == 2.;
}());

// correlated inputs cannot hold more sources than a value has room for
template<typename Model, std::size_t K>
concept measurable_correlated =
  requires(const std::array<double, K>& values, const std::array<std::array<double, K>, K>& cov,
           const std::array<source_id, K>& ids) { measure_correlated<Model>(values, cov, ids); };
static_assert(measurable_correlated<tracked<2>, 2>);
static_assert(!measurable_correlated<tracked<1>, 2>);
static_assert(!measurable_correlated<independent, 2>);

// a value that exceeds its capacity is a contract violation unless folding is asked for
static_assert(std::same_as<tracked<>, tracked<8, source_overflow::contract>>);

// the measured-constant overload of the customization point is the one `tracked` provides
static_assert(detail::FoldsMeasuredConstantTerms<uncertain<double, tracked<>>>);
static_assert(!detail::FoldsConversionUncertainty<uncertain<double, tracked<>>>);
static_assert(detail::FoldsConversionUncertainty<uncertain<double>>);
static_assert(!detail::FoldsMeasuredConstantTerms<uncertain<double>>);

}  // namespace correlation_models

}  // namespace
