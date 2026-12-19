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

#include <mp-units/bits/diagnostic_annotations.h>
#include <mp-units/bits/diagnostics.h>

// The message functions of the `MP_UNITS_EXPLAIN` and `MP_UNITS_DISPLAY_AS` annotations, which
// only a compiler that supports diagnostic annotations calls. Such a compiler reports a message
// function that fails as an error, so each test here fails to compile when a function does.
#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS

#include <mp-units/framework.h>
#include <mp-units/overflow_policies.h>
#include <mp-units/systems/angular.h>
#include <mp-units/systems/astronomy.h>
#include <mp-units/systems/cgs.h>
#include <mp-units/systems/codata.h>
#include <mp-units/systems/hep.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/iec.h>
#include <mp-units/systems/imperial.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/isq_angle.h>
#include <mp-units/systems/iupac.h>
#include <mp-units/systems/natural.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/typographic.h>
#include <mp-units/systems/usc.h>
#include <mp-units/systems/yard_pound.h>
#include <mp-units/utility/cartesian_vector.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <meta>
#include <numbers>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#endif

namespace diagnostic_annotations_test {

using namespace mp_units;

// A constant with the value and the symbol of `mp_units::pi`, which is not that constant
inline constexpr struct twin_pi final : mag_constant<symbol_text{u8"π", "pi"}, std::numbers::pi_v<long double>> {
} twin_pi;

using pi_magnitude = std::remove_const_t<decltype(mag<detail::pi_c>)>;
using twin_pi_magnitude = std::remove_const_t<decltype(mag<twin_pi>)>;
using largest_power_of_two = std::remove_const_t<decltype(mag_power<2, std::numeric_limits<int>::max()>)>;
using two_magnitude = std::remove_const_t<decltype(mag<2>)>;
using minus_four_magnitude = std::remove_const_t<decltype(mag<-4>)>;
using half_magnitude = std::remove_const_t<decltype(mag_ratio<1, 2>)>;
using metre_t = std::remove_const_t<decltype(si::metre)>;

// measured constants whose factors are not valid
inline constexpr struct gauge_reference final : measured_source {
} gauge_reference;
inline constexpr struct twice_sourced_gain final :
    named_constant<"G_t", mag<2> * one, relative_uncertainty{mag_power<10, -3>}> {
} twice_sourced_gain;

// point origins
inline constexpr struct hot_origin final : relative_point_origin<si::absolute_zero + delta<si::kelvin>(2'000'000'000)> {
} hot_origin;
inline constexpr struct cold_origin final :
    relative_point_origin<si::absolute_zero - delta<si::kelvin>(2'000'000'000)> {
} cold_origin;
inline constexpr struct warm_origin final : relative_point_origin<si::absolute_zero + delta<si::kelvin>(3'000'000)> {
} warm_origin;
inline constexpr struct sea_level final : absolute_point_origin<isq::height> {
} sea_level;
inline constexpr struct ground_level final : absolute_point_origin<isq::height> {
} ground_level;
inline constexpr struct lab_zero final : absolute_point_origin<isq::thermodynamic_temperature> {
} lab_zero;
inline constexpr struct lab_degree final : named_unit<"K_lab", si::kelvin, lab_zero> {
} lab_degree;

using hot_origin_t = std::remove_const_t<decltype(hot_origin)>;
using cold_origin_t = std::remove_const_t<decltype(cold_origin)>;
using sea_level_t = std::remove_const_t<decltype(sea_level)>;

// representation types
struct no_negation {};
struct real_like {};
struct self_scaling {
  int value;
  template<UnitMagnitude M>
  friend constexpr self_scaling operator*(self_scaling operand, M)
  {
    return operand;
  }
};

// quantity specifications for the vector decompositions
QUANTITY_SPEC(track_velocity, isq::velocity);
QUANTITY_SPEC(along_track, isq::velocity, strict_kind);
QUANTITY_SPEC(cross_track, isq::velocity, strict_kind);
QUANTITY_SPEC(vertical, isq::velocity, strict_kind);
QUANTITY_SPEC(drift, isq::velocity);
QUANTITY_SPEC(heave, isq::velocity);
QUANTITY_SPEC(axial_force, isq::force, strict_kind);
QUANTITY_SPEC(lateral_force, isq::force, strict_kind);
QUANTITY_SPEC(undeclared_velocity, isq::velocity);
QUANTITY_SPEC(foreign_axes_velocity, isq::velocity);
QUANTITY_SPEC(whole_kind_axes_velocity, isq::velocity);
QUANTITY_SPEC(plain_axes_velocity, isq::velocity);

}  // namespace diagnostic_annotations_test

template<>
inline constexpr auto mp_units::measured_constant_factors<diagnostic_annotations_test::twice_sourced_gain> =
  std::array{mp_units::measured_constant_factor{diagnostic_annotations_test::gauge_reference, 0.6},
             mp_units::measured_constant_factor{diagnostic_annotations_test::gauge_reference, 0.8}};
template<>
struct mp_units::component_vectors<diagnostic_annotations_test::track_velocity> :
    mp_units::vector_axes<diagnostic_annotations_test::along_track, diagnostic_annotations_test::cross_track,
                          diagnostic_annotations_test::vertical> {};
template<>
struct mp_units::component_vectors<diagnostic_annotations_test::undeclared_velocity> {
  static constexpr std::size_t size = 3;
};
template<>
struct mp_units::component_vectors<diagnostic_annotations_test::foreign_axes_velocity> :
    mp_units::vector_axes<diagnostic_annotations_test::axial_force, diagnostic_annotations_test::lateral_force> {};
template<>
struct mp_units::component_vectors<diagnostic_annotations_test::whole_kind_axes_velocity> :
    mp_units::vector_axes<diagnostic_annotations_test::along_track, diagnostic_annotations_test::drift> {};
template<>
inline constexpr bool mp_units::treat_as_floating_point<diagnostic_annotations_test::real_like> = true;

namespace diagnostic_annotations_test {

/////////////// the pretty name of every entity of the systems ///////////////

template<typename T>
constexpr bool library_entity = Unit<T> || QuantitySpec<T> || Dimension<T> || Reference<T>;

// The namespaces of the systems, listed by hand: Clang's `members_of(^^mp_units)` misses the
// namespaces that a header reopens.
constexpr std::array system_namespaces = {
  ^^mp_units::angular, ^^mp_units::astronomy, ^^mp_units::cgs,      ^^mp_units::codata, ^^mp_units::hep,
  ^^mp_units::iau,     ^^mp_units::iec,       ^^mp_units::imperial, ^^mp_units::isq,    ^^mp_units::isq_angle,
  ^^mp_units::iupac,   ^^mp_units::natural,   ^^mp_units::non_si,   ^^mp_units::si,     ^^mp_units::typographic,
  ^^mp_units::usc,     ^^mp_units::yard_pound};

consteval bool skipped(std::meta::info space)
{
  return std::meta::is_namespace_alias(space) || !std::meta::has_identifier(space) ||
         std::meta::identifier_of(space) == "detail";
}

// Every namespace of the library that holds entities is in the list above.
consteval bool systems_listed()
{
  for (std::meta::info member : std::meta::members_of(^^mp_units, std::meta::access_context::unchecked()))
    if (std::meta::is_namespace(member) && !skipped(member) && std::meta::identifier_of(member) != "utility" &&
        std::meta::identifier_of(member) != "cpo" &&
        std::ranges::find(system_namespaces, member) == system_namespaces.end())
      return false;
  return true;
}
static_assert(systems_listed());

// The deprecated entities are checked as well.
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED

// The pretty name of an entity is not empty, and it is the qualified name of its type when the
// variable is named after the type, as in `inline constexpr struct metre ... {} metre;`. The type
// gives the scope, as a variable like `iec::traffic_intensity` is a copy of `isq::traffic_intensity`.
template<std::meta::info Var>
consteval bool pretty_name_correct()
{
  const std::string name = detail::pretty_name([:Var:]);
  const std::meta::info type = std::meta::remove_cvref(std::meta::type_of(Var));
  if (std::meta::has_identifier(type) && std::meta::identifier_of(type) == std::meta::identifier_of(Var))
    return name ==
           detail::strip_library_namespace(detail::scope_prefix(type)) + std::string(std::meta::identifier_of(type));
  return !name.empty();
}

// Checks the entities of the namespace, and those of its nested namespaces when `Nested` is true.
template<std::meta::info NS, bool Nested>
consteval bool pretty_names_correct()
{
  template for (constexpr std::meta::info member :
                std::define_static_array(std::meta::members_of(NS, std::meta::access_context::unchecked())))
  {
    if constexpr (std::meta::is_namespace(member)) {
      if constexpr (Nested && !skipped(member)) static_assert(pretty_names_correct<member, true>());
    } else if constexpr (std::meta::is_variable(member)) {
      if constexpr (library_entity<std::remove_cvref_t<typename[:std::meta::type_of(member):]>>)
        static_assert(pretty_name_correct<member>());
    }
  }
  return true;
}

template<std::size_t... Is>
consteval bool all_pretty_names_correct(std::index_sequence<Is...>)
{
  return pretty_names_correct<^^mp_units, false>() && (pretty_names_correct<system_namespaces[Is], true>() && ...);
}
static_assert(all_pretty_names_correct(std::make_index_sequence<system_namespaces.size()>{}));
MP_UNITS_DIAGNOSTIC_POP

// A specialization of a class template is named by the variable or the variable template that code uses.
static_assert(detail::pretty_name(si::kilogram) == "si::kilo<si::gram>");
static_assert(detail::pretty_name(si::milli<si::kelvin>) == "si::milli<si::kelvin>");
static_assert(detail::pretty_name(isq::luminous_flux) == "isq::luminous_flux");
static_assert(detail::pretty_name(isq::luminous_flux_of<isq::scotopic_vision>) ==
              "isq::luminous_flux_of<isq::scotopic_vision>");

/////////////// the functions of the `MP_UNITS_DISPLAY_AS` annotations ///////////////

consteval std::meta::info display_as_function(std::meta::info cls, bool inherited)
{
  for (std::meta::info entry : std::meta::annotations_of(cls))
    if (std::meta::remove_cvref(std::meta::type_of(entry)) == ^^std::meta::display_as) {
      const auto annotation = std::meta::extract<std::meta::display_as>(entry);
      if (annotation.inherited == inherited) return annotation.function;
    }
  return {};
}

// The annotation of `Cls` names a function template that takes the annotated type and returns text.
template<typename Cls, bool Inherited, typename T>
consteval bool displays_as_text()
{
  constexpr std::meta::info fn = display_as_function(^^Cls, Inherited);
  return std::meta::is_function_template(fn) && std::meta::can_substitute(fn, {^^T}) &&
         std::meta::dealias(std::meta::return_type_of(std::meta::substitute(fn, {^^T}))) ==
           std::meta::dealias(^^std::string);
}

template<typename Cls, bool Inherited, typename T>
consteval std::string displayed_as()
{
  return [:std::meta::substitute(display_as_function(^^Cls, Inherited), {^^T}):]();
}

using metre_t = std::remove_const_t<decltype(si::metre)>;
using length_t = std::remove_const_t<decltype(isq::length)>;
using dim_length_t = std::remove_const_t<decltype(isq::dim_length)>;
using height_reference = std::remove_const_t<decltype(isq::height[si::metre])>;
using height_quantity = quantity<isq::height[si::metre], int>;
using height_point = quantity_point<isq::height[si::metre], sea_level, int>;

static_assert(displays_as_text<detail::dimension_interface, true, dim_length_t>());
static_assert(displays_as_text<detail::quantity_spec_interface_base, true, length_t>());
static_assert(displays_as_text<detail::unit_interface, true, metre_t>());
static_assert(displays_as_text<height_reference, false, height_reference>());
static_assert(displays_as_text<height_quantity, false, height_quantity>());
static_assert(displays_as_text<height_point, false, height_point>());

static_assert(displayed_as<detail::dimension_interface, true, dim_length_t>() == "isq::dim_length");
static_assert(displayed_as<detail::quantity_spec_interface_base, true, length_t>() == "isq::length");
static_assert(displayed_as<detail::unit_interface, true, metre_t>() == "si::metre");
static_assert(displayed_as<height_reference, false, height_reference>() == "isq::height[si::metre]");

/////////////// one message for each `MP_UNITS_EXPLAIN` concept ///////////////

static_assert(!detail::MergeableMagnitudes<detail::merge_mode::product, pi_magnitude, twin_pi_magnitude>);
static_assert(detail::mergeable_magnitudes_message<detail::merge_mode::product, pi_magnitude, twin_pi_magnitude>() ==
              "two different magnitude constants share a value and a symbol");
static_assert(!detail::MergeableMagnitudes<detail::merge_mode::product, largest_power_of_two, two_magnitude>);
static_assert(
  detail::mergeable_magnitudes_message<detail::merge_mode::product, largest_power_of_two, two_magnitude>() ==
  "an exponent of the magnitude does not fit `int`");
static_assert(!detail::DistinctMagnitudeConstants<detail::merge_mode::product, pi_magnitude, twin_pi_magnitude>);
static_assert(
  detail::distinct_magnitude_constants_message<detail::merge_mode::product, pi_magnitude, twin_pi_magnitude>() ==
  "two different magnitude constants share a value and a symbol");
static_assert(!detail::MagnitudePowerDefined<1, 2, minus_four_magnitude>);
static_assert(detail::magnitude_power_defined_message<1, 2, minus_four_magnitude>() ==
              "an even root of a negative magnitude is not a real number");
static_assert(!detail::MagnitudePowerDefined<std::intmax_t{std::numeric_limits<int>::max()} + 1, 1, two_magnitude>);
static_assert(
  detail::magnitude_power_defined_message<std::intmax_t{std::numeric_limits<int>::max()} + 1, 1, two_magnitude>() ==
  "an exponent of the magnitude does not fit `int`");
static_assert(!detail::MagnitudeRepresentableIn<int, half_magnitude>);
static_assert(detail::magnitude_representable_in_message<int, half_magnitude>() ==
              "the magnitude is not representable in the requested type");
static_assert(!detail::ValidMeasuredConstantFactors<twice_sourced_gain>);
static_assert(detail::valid_measured_constant_factors_message<twice_sourced_gain>() ==
              "`measured_constant_factors<diagnostic_annotations_test::twice_sourced_gain>` must name distinct sources "
              "with weights in [-1, 1] and of a unit Euclidean norm, at most 16 once expanded");
static_assert(!detail::NonTruncatingRepConstruction<int, double>);
static_assert(detail::non_truncating_rep_construction_message<int, double>() ==
              "conversion from floating-point 'double' to non-floating-point 'int' is truncating; use a rounding "
              "policy such as 'truncated'");
static_assert(!detail::NonTruncatingRepAssignment<int, double>);
static_assert(detail::non_truncating_rep_assignment_message<int, double>() ==
              "assignment from floating-point 'double' to non-floating-point 'int' is truncating; use a floating-point "
              "representation type");
static_assert(!detail::NonTruncatingScaling<si::metre, si::kilo<si::metre>, int>);
static_assert(detail::non_truncating_scaling_message<si::metre, si::kilo<si::metre>, int>() ==
              "scaling from 'si::metre' to 'si::kilo<si::metre>' is truncating for 'int' representation type; use a "
              "rounding policy such as 'truncated' or a floating-point representation type");
static_assert(!detail::NonTruncatingConversion<si::metre, double, si::kilo<si::metre>, int>);
static_assert(detail::non_truncating_conversion_message<si::metre, double, si::kilo<si::metre>, int>() ==
              "conversion from 'si::metre' as 'double' to 'si::kilo<si::metre>' as 'int' is truncating; use a rounding "
              "policy such as 'truncated' or a floating-point representation type");
static_assert(!detail::NonTruncatingScalarScaling<double, int>);
static_assert(detail::non_truncating_scalar_scaling_message<double, int>() ==
              "scaling a non-floating-point 'int' quantity by a floating-point 'double' scalar is truncating; use a "
              "floating-point representation type");
static_assert(!detail::ImplicitFromNumberOperand<si::metre>);
static_assert(detail::implicit_from_number_operand_message<si::metre>() ==
              "'isq::length' is not a dimensionless quantity in unit 'one', which a raw number operand requires");
static_assert(!detail::QuantitySpecsOfTheSameKind<isq::length, isq::duration>);
static_assert(detail::quantity_specs_of_the_same_kind_message<isq::length, isq::duration>() ==
              "'isq::length' and 'isq::duration' are quantities of different kinds and have no common quantity");
static_assert(!detail::AxisQuantitiesConvertible<
              track_velocity[si::metre / si::second], utility::cartesian_vector<double>,
              quantity<along_track[si::metre / si::second]>, quantity<vertical[si::metre / si::second]>,
              quantity<cross_track[si::metre / si::second]>>);
static_assert(
  detail::axis_quantities_convertible_message<track_velocity[si::metre / si::second], utility::cartesian_vector<double>,
                                              quantity<along_track[si::metre / si::second]>,
                                              quantity<vertical[si::metre / si::second]>,
                                              quantity<cross_track[si::metre / si::second]>>() ==
  "not every argument converts to the component quantity of its position in "
  "'quantity<diagnostic_annotations_test::track_velocity[si::metre / si::second], utility::cartesian_vector<double>>'");
static_assert(!detail::CastableQuantitySpecs<isq::length, isq::duration>);
static_assert(detail::castable_quantity_specs_message<isq::length, isq::duration>() ==
              "'isq::length' cannot be cast to 'isq::duration'");
static_assert(!detail::OppositeQuantitySpecs<isq::length, isq::duration>);
static_assert(detail::opposite_quantity_specs_message<isq::length, isq::duration>() ==
              "'isq::length' is not opposite to 'isq::duration'");
static_assert(!detail::NegatableRep<no_negation>);
static_assert(detail::negatable_rep_message<no_negation>() ==
              "'diagnostic_annotations_test::no_negation' has no negative values");
static_assert(!detail::OriginOffsetRepresentable<hot_origin_t, cold_origin_t>);
static_assert(detail::origin_offset_representable_message<hot_origin_t, cold_origin_t>() ==
              "the offset of origin 'diagnostic_annotations_test::hot_origin' from "
              "'diagnostic_annotations_test::cold_origin' overflows the 'int' representation type");
static_assert(!detail::SameAbsoluteOriginAsPoint<sea_level_t, ground_level>);
static_assert(detail::origin_related_to_message<sea_level_t, ground_level>() ==
              "a point measured from 'diagnostic_annotations_test::ground_level' has no quantity from the unrelated "
              "origin 'diagnostic_annotations_test::sea_level'");
static_assert(!detail::OffsetFits<quantity<si::milli<si::kelvin>, int>, warm_origin, si::absolute_zero>);
static_assert(detail::offset_fits_message<quantity<si::milli<si::kelvin>, int>, warm_origin, si::absolute_zero>() ==
              "the offset of origin 'diagnostic_annotations_test::warm_origin' from 'si::absolute_zero', expressed in "
              "'si::milli<si::kelvin>', overflows the 'int' representation type");
static_assert(!detail::PointsShareAbsoluteOrigin<quantity_point<isq::height[si::metre], sea_level>,
                                                 quantity_point<isq::height[si::metre], ground_level>>);
static_assert(detail::points_share_absolute_origin_message<quantity_point<isq::height[si::metre], sea_level>,
                                                           quantity_point<isq::height[si::metre], ground_level>>() ==
              "points measured from 'diagnostic_annotations_test::ground_level' and from "
              "'diagnostic_annotations_test::sea_level' are unrelated, as the origins have no common absolute origin");
static_assert(!detail::ReferenceOfOrigin<si::second, sea_level>);
static_assert(detail::reference_of_origin_message<si::second, sea_level>() ==
              "a quantity of 'isq::duration' cannot be added to or subtracted from a point of 'isq::height'");
static_assert(!detail::MeasuredFromNaturalOrigin<si::degree_Celsius, si::absolute_zero>);
static_assert(detail::measured_from_natural_origin_message<si::degree_Celsius, si::absolute_zero>() ==
              "'delta_from_zero()' needs a point measured from the natural origin, not from 'si::absolute_zero'");
static_assert(!detail::UnitOriginReachable<si::degree_Celsius, si::ice_point, lab_degree>);
static_assert(!detail::UnitOriginRelated<lab_degree, lab_zero, si::kelvin>);
static_assert(detail::unit_origin_related_message<si::degree_Celsius, si::ice_point, lab_degree>() ==
              "the origin 'diagnostic_annotations_test::lab_zero' of unit 'diagnostic_annotations_test::lab_degree' is "
              "unrelated to the origin 'si::ice_point' of the point");
static_assert(!detail::MeasuredFromUnitOrigin<si::degree_Celsius, si::absolute_zero>);
static_assert(detail::measured_from_unit_origin_message<si::degree_Celsius, si::absolute_zero>() ==
              "'numerical_value_in' needs a point measured from the default origin of its unit, not from "
              "'si::absolute_zero'");
static_assert(
  !detail::QuantitySpecArguments<isq::length, quantity_tensor_order::vector, quantity_tensor_order::scalar>);
static_assert(detail::quantity_spec_arguments_message<isq::length, quantity_tensor_order::vector,
                                                      quantity_tensor_order::scalar>() ==
              "a quantity specification takes at most one value of each property type");
static_assert(!detail::QuantitySpecExplicitlyConvertible<isq::length, isq::duration>);
static_assert(detail::quantity_spec_explicitly_convertible_message<isq::length, isq::duration>() ==
              "a quantity of 'isq::length' is not convertible to 'isq::duration'");
static_assert(!detail::ConvertibleFromNumber<isq::length>);
static_assert(detail::convertible_from_number_message<isq::length>() ==
              "'isq::length' is not dimensionless, so it cannot be made from a raw number");
static_assert(!detail::RealScalarQuantitySpec<isq::velocity>);
static_assert(detail::real_scalar_quantity_spec_message<isq::velocity>() ==
              "'isq::velocity' is not a real scalar quantity, so it has no sign to mark");
static_assert(!detail::QuantitySpecIsAKind<isq::length>);
static_assert(
  detail::quantity_spec_is_a_kind_message<isq::length>() ==
  "a unit is defined for a quantity kind, so it takes 'kind_of<isq::length>' rather than the quantity itself");
static_assert(!detail::NamedUnitArgument<42>);
static_assert(detail::named_unit_argument_message<42>() ==
              "'int' is neither a unit, a quantity kind, a point origin nor 'no_space_before_unit_symbol'");
static_assert(!detail::AtMostOnePointOrigin<kind_of<isq::length>, sea_level, ground_level>);
static_assert(detail::at_most_one_point_origin_message<kind_of<isq::length>, sea_level, ground_level>() ==
              "a unit takes at most one point origin");
static_assert(
  !detail::AtMostOneNoSpaceTag<kind_of<isq::length>, no_space_before_unit_symbol, no_space_before_unit_symbol>);
static_assert(detail::at_most_one_no_space_tag_message<kind_of<isq::length>, no_space_before_unit_symbol,
                                                       no_space_before_unit_symbol>() ==
              "'no_space_before_unit_symbol' is given more than once");
static_assert(!detail::PropertiesComeLast<no_space_before_unit_symbol, kind_of<isq::length>>);
static_assert(detail::properties_come_last_message<no_space_before_unit_symbol, kind_of<isq::length>>() ==
              "a point origin and 'no_space_before_unit_symbol' come after the unit and the quantity kind");
static_assert(!detail::UnitKindConvertible<metre_t, isq::duration>);
static_assert(detail::unit_kind_convertible_message<metre_t, isq::duration>() ==
              "unit 'si::metre' is associated with quantity of kind 'isq::length' which is not convertible to the "
              "'isq::duration' quantity");
static_assert(!detail::UnitsOfCompatibleQuantities<si::metre, si::second>);
static_assert(
  detail::units_of_compatible_quantities_message<si::metre, si::second>() ==
  "'si::metre' and 'si::second' units are of quantities of incompatible kinds ('isq::length' and 'isq::duration')");
static_assert(!detail::ConvertibleUnits<si::metre, si::second>);
static_assert(detail::convertible_units_message<si::metre, si::second>() ==
              "units 'si::metre' and 'si::second' are not convertible because they are defined in terms of different "
              "reference units ('si::metre' and 'si::second')");
static_assert(!detail::ScalingDoesNotOverflow<si::kilo<si::metre>, si::milli<si::metre>, std::int8_t>);
static_assert(detail::scaling_does_not_overflow_message<si::kilo<si::metre>, si::milli<si::metre>, std::int8_t>() ==
              "the result of scaling 'si::kilo<si::metre>' to 'si::milli<si::metre>' overflows the 'signed char' "
              "representation type; use a representation type with a wider range");
static_assert(
  !detail::ScalingFactorApplicable<mag<detail::pi_c> * si::metre, si::metre, utility::cartesian_vector<int>>);
static_assert(detail::scaling_factor_applicable_message<mag<detail::pi_c> * si::metre, si::metre,
                                                        utility::cartesian_vector<int>>() ==
              "scaling '(π si::metre)' to 'si::metre' takes an irrational factor, which an integral "
              "'utility::cartesian_vector<int>' that does not convert to its element type cannot be scaled by; use a "
              "floating-point element type instead");
static_assert(
  !detail::RoundingHasRealScalars<rounded_t, utility::cartesian_vector<double>, utility::cartesian_vector<int>>);
static_assert(
  detail::rounding_has_real_scalars_message<rounded_t, utility::cartesian_vector<double>,
                                            utility::cartesian_vector<int>>() ==
  "rounding policies other than 'truncated' need to compare against a rounding boundary, which requires real scalar "
  "representation types (here: 'utility::cartesian_vector<double>' to 'utility::cartesian_vector<int>')");
static_assert(!detail::RoundingHasStandardFloatingPoint<rounded_t, real_like, int>);
static_assert(detail::rounding_has_standard_floating_point_message<rounded_t, real_like, int>() ==
              "rounding a floating-point 'diagnostic_annotations_test::real_like' to an integral 'int' requires a "
              "standard floating-point source type");
static_assert(!detail::RoundingHasIntegralDestination<rounded_t, double>);
static_assert(detail::rounding_has_integral_destination_message<rounded_t, double>() ==
              "a floating-point 'double' destination keeps the fractional part, so only the 'truncated' policy applies "
              "to it; use 'floor', 'ceil', or 'round' to round to a whole number of a unit");
static_assert(!detail::RoundingModeReachesRep<rounded_t, self_scaling>);
static_assert(detail::rounding_mode_reaches_rep_message<rounded_t, self_scaling>() ==
              "'diagnostic_annotations_test::self_scaling' scales itself through 'operator*(T, UnitMagnitude)', which "
              "is given no rounding mode, so only the 'truncated' policy applies to it");
static_assert(!detail::ValueCastKeepsQuantitySpec<isq::length, isq::height>);
static_assert(detail::value_cast_keeps_quantity_spec_message<isq::length, isq::height>() ==
              "'value_cast' changes only the unit and the representation type, not the quantity type ('isq::length' to "
              "'isq::height')");
static_assert(!detail::AtLeastTwoAxes<along_track>);
static_assert(detail::at_least_two_axes_message<along_track>() ==
              "a vector decomposition needs at least two component axes");
static_assert(!detail::VectorAxes<along_track, isq::speed>);
static_assert(detail::vector_axes_message<along_track, isq::speed>() ==
              "every component axis must be a vector quantity");
static_assert(!detail::NoQuantityKindAxes<along_track, kind_of<isq::length>>);
static_assert(detail::no_quantity_kind_axes_message<along_track, kind_of<isq::length>>() ==
              "a component axis cannot be a kind_of<> quantity kind");
static_assert(!detail::AxesShareHierarchyRoot<along_track, axial_force>);
static_assert(detail::axes_share_hierarchy_root_message<along_track, axial_force>() ==
              "all component axes must share a common hierarchy root (be the same kind of quantity)");
static_assert(!detail::AxesOfDistinctKinds<drift, heave>);
static_assert(detail::axes_of_distinct_kinds_message<drift, heave>() ==
              "component axes must be distinct kinds (declare each with strict_kind)");
static_assert(!detail::DeclaredAsVectorAxes<undeclared_velocity>);
static_assert(detail::declared_as_vector_axes_message<undeclared_velocity>() ==
              "component_vectors must inherit from a vector_axes specialization");
static_assert(!detail::ElementAccessible<double>);
static_assert(detail::element_accessible_message<double>() ==
              "the representation type is not element-accessible (needs get<I> or operator[])");
static_assert(!detail::AxesShareWholeRoot<foreign_axes_velocity>);
static_assert(detail::axes_share_whole_root_message<foreign_axes_velocity>() ==
              "every component axis must share the whole's hierarchy root");
static_assert(!detail::AxesDistinctFromWholeKind<whole_kind_axes_velocity>);
static_assert(detail::axes_distinct_from_whole_kind_message<whole_kind_axes_velocity>() ==
              "every component axis must be a different kind than the whole (declare it with strict_kind)");
static_assert(!detail::StaticExtent<std::vector<double>>);
static_assert(detail::static_extent_message<std::vector<double>>() ==
              "the representation must state its length at compile time through std::tuple_size");
static_assert(!detail::AxesMatchExtent<track_velocity, std::array<double, 2>>);
static_assert(detail::axes_match_extent_message<track_velocity, std::array<double, 2>>() ==
              "the number of declared axes must equal the length of the representation");
static_assert(!detail::ClampBoundsIncluded<exclusive_bound<quantity<si::metre, int>>, quantity<si::metre, int>>);
static_assert(
  detail::clamp_bounds_included_message<exclusive_bound<quantity<si::metre, int>>, quantity<si::metre, int>>() ==
  "clamp_to_range cannot clamp to an excluded bound");
static_assert(!detail::WrapMinIncluded<exclusive_bound<quantity<si::metre, int>>>);
static_assert(detail::wrap_min_included_message<exclusive_bound<quantity<si::metre, int>>>() ==
              "wrap_to_range cannot exclude its min, which a wrapped value can take");
static_assert(!detail::ReflectBoundsIncluded<quantity<si::metre, int>, exclusive_bound<quantity<si::metre, int>>>);
static_assert(
  detail::reflect_bounds_included_message<quantity<si::metre, int>, exclusive_bound<quantity<si::metre, int>>>() ==
  "reflect_in_range cannot reflect at an excluded bound");

}  // namespace diagnostic_annotations_test

#endif  // MP_UNITS_DIAGNOSTIC_ANNOTATIONS
