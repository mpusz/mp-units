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
#include <mp-units/bits/config.h>
#include <mp-units/bits/diagnostics.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/usc.h>
#include <mp-units/utility/constrained.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <bit>
#include <concepts>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <utility>
#if MP_UNITS_HOSTED
#include <chrono>
#endif
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using namespace mp_units::usc::unit_symbols;

#if MP_UNITS_HOSTED
using namespace std::chrono_literals;
using sys_seconds = std::chrono::time_point<std::chrono::system_clock, std::chrono::seconds>;
#endif

inline constexpr struct zeroth_length final : absolute_point_origin<isq::length> {
} zeroth_length;

inline constexpr struct mean_sea_level final : absolute_point_origin<isq::altitude> {
} mean_sea_level;

inline constexpr auto my_mean_sea_level = mean_sea_level;

inline constexpr struct same_mean_sea_level final : relative_point_origin<mean_sea_level + 0 * isq::height[m]> {
} same_mean_sea_level;

inline constexpr struct ground_level final : relative_point_origin<mean_sea_level + 42 * isq::height[m]> {
} ground_level;

inline constexpr auto my_ground_level = ground_level;

inline constexpr struct same_ground_level1 final : relative_point_origin<mean_sea_level + 42 * isq::height[m]> {
} same_ground_level1;

inline constexpr struct same_ground_level2 final : relative_point_origin<my_mean_sea_level + 42 * isq::height[m]> {
} same_ground_level2;

inline constexpr struct tower_peak final : relative_point_origin<ground_level + 42 * isq::height[m]> {
} tower_peak;

inline constexpr struct other_ground_level final : relative_point_origin<mean_sea_level + 123 * isq::height[m]> {
} other_ground_level;

inline constexpr struct other_absolute_level final : absolute_point_origin<isq::altitude> {
} other_absolute_level;

inline constexpr struct zeroth_dimensionless final : absolute_point_origin<dimensionless> {
} zeroth_dimensionless;

inline constexpr struct my_celsius_point final : relative_point_origin<point<si::degree_Celsius>(21)> {
} my_celsius_point;

QUANTITY_SPEC(special_height, isq::height);


//////////////////
// point origins
//////////////////

static_assert(si::absolute_zero != si::ice_point);

static_assert(my_mean_sea_level == mean_sea_level);
static_assert(my_mean_sea_level == same_mean_sea_level);

static_assert(my_ground_level == ground_level);
static_assert(same_ground_level1 == ground_level);
static_assert(same_ground_level2 == my_ground_level);

static_assert(mean_sea_level != zeroth_length);
static_assert(mean_sea_level != other_absolute_level);
static_assert(my_mean_sea_level != other_absolute_level);
static_assert(ground_level != other_ground_level);

template<auto QS>
struct absolute_po_ final : absolute_point_origin<QS> {};
template<auto QS>
constexpr absolute_po_<QS> absolute_po;

template<auto QP>
struct relative_po_ final : relative_point_origin<QP> {};
template<auto QP>
constexpr relative_po_<QP> relative_po;

static_assert(relative_po<absolute_po<isq::length> + isq::height(42 * m)>._quantity_spec_ == isq::height);
static_assert(relative_po<absolute_po<kind_of<isq::length>> + isq::height(42 * m)>._quantity_spec_ == isq::height);
static_assert(relative_po<absolute_po<isq::height> + 42 * m>._quantity_spec_ == isq::height);

inline constexpr struct my_kelvin final : named_unit<"my_K", mag<10> * si::kelvin> {
} my_kelvin;

static_assert(default_point_origin(si::kelvin) == si::absolute_zero);
static_assert(default_point_origin(si::milli<si::kelvin>) == si::absolute_zero);
static_assert(default_point_origin(mag<10> * si::kelvin) == si::absolute_zero);
static_assert(default_point_origin(my_kelvin) == si::absolute_zero);

static_assert(default_point_origin(si::degree_Celsius) == si::ice_point);
static_assert(default_point_origin(mag<10> * si::degree_Celsius) == si::ice_point);

static_assert(default_point_origin(si::metre) == natural_point_origin<kind_of<isq::length>>);
static_assert(default_point_origin(si::kelvin / si::second) ==
              natural_point_origin<kind_of<isq::thermodynamic_temperature / isq::duration>>);
static_assert(default_point_origin(si::degree_Celsius / si::second) ==
              natural_point_origin<kind_of<isq::thermodynamic_temperature / isq::duration>>);

static_assert(natural_point_origin<isq::length / isq::duration> == natural_point_origin<isq::speed>);
static_assert(natural_point_origin<inverse(isq::period_duration)> == natural_point_origin<isq::frequency>);
static_assert(natural_point_origin<kind_of<isq::length>> == natural_point_origin<isq::height>);
static_assert(natural_point_origin<kind_of<inverse(isq::duration)>> == natural_point_origin<isq::frequency>);

static_assert(natural_point_origin<isq::length> != natural_point_origin<isq::height>);
static_assert(natural_point_origin<isq::width> != natural_point_origin<isq::height>);
static_assert(natural_point_origin<inverse(isq::duration)> != natural_point_origin<isq::frequency>);

/////////////////////
// class invariants
/////////////////////

static_assert(sizeof(quantity_point<si::metre, mean_sea_level>) == sizeof(double));
static_assert(sizeof(quantity_point<isq::height[m], mean_sea_level>) == sizeof(double));
static_assert(sizeof(quantity_point<si::metre, ground_level, short>) == sizeof(short));
static_assert(sizeof(quantity_point<isq::height[m], ground_level, short>) == sizeof(short));

template<template<auto, auto, typename> typename QP>
concept invalid_types = requires {
  // unit of a different dimension
  requires !requires { typename QP<si::second, mean_sea_level, int>; };
  requires !requires { typename QP<si::second, ground_level, int>; };
  // incompatible quantity_spec in the origin and quantity_point
  requires !requires { typename QP<isq::width[m], mean_sea_level, int>; };
  requires !requires { typename QP<isq::width[m], ground_level, int>; };
  requires !requires { typename QP<isq::length[m], mean_sea_level, int>; };
  requires !requires { typename QP<isq::length[m], ground_level, int>; };
  requires !requires { typename QP<isq::length[m], natural_point_origin<isq::height>, int>; };
  requires !requires { typename QP<isq::width[m], natural_point_origin<isq::height>, int>; };
  // quantity used as Rep
  requires !requires { typename QP<si::metre, mean_sea_level, quantity<si::metre, int>>; };
  // quantity point used as Rep
  requires !requires { typename QP<si::metre, mean_sea_level, quantity_point<si::metre, mean_sea_level>>; };
  // reordered arguments
  requires !requires { typename QP<mean_sea_level, si::metre, double>; };
  // quantity_spec used as origin
  requires !requires { typename QP<si::metre, isq::length, int>; };
  // quantity_spec used as a reference
  requires !requires { typename QP<isq::length, mean_sea_level, int>; };
  // dimension used as a reference
  requires !requires { typename QP<isq::dim_length, mean_sea_level, int>; };
  // bool used as a representation type
  requires !requires { typename QP<si::metre, mean_sea_level, bool>; };
};
static_assert(invalid_types<quantity_point>);

template<template<auto, auto, typename> typename QP>
concept valid_types = requires {
  typename QP<si::metre, mean_sea_level, int>;
  typename QP<isq::height[m], mean_sea_level, int>;
  typename QP<special_height[m], mean_sea_level, int>;
  typename QP<si::metre, ground_level, int>;
  typename QP<isq::height[m], ground_level, int>;
  typename QP<special_height[m], ground_level, int>;
  typename QP<isq::height[m], natural_point_origin<isq::length>, int>;
  typename QP<isq::height[m], natural_point_origin<kind_of<isq::length>>, int>;
  typename QP<si::metre, natural_point_origin<isq::height>, int>;
};
static_assert(valid_types<quantity_point>);

static_assert(std::is_trivially_default_constructible_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_trivially_copy_constructible_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_trivially_move_constructible_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_trivially_copy_assignable_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_trivially_move_assignable_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_trivially_destructible_v<quantity_point<si::metre, mean_sea_level>>);

static_assert(std::is_nothrow_default_constructible_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_nothrow_copy_constructible_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_nothrow_move_constructible_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_nothrow_copy_assignable_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_nothrow_move_assignable_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_nothrow_destructible_v<quantity_point<si::metre, mean_sea_level>>);

static_assert(std::is_trivially_copyable_v<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::is_standard_layout_v<quantity_point<si::metre, mean_sea_level>>);

static_assert(std::default_initializable<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::move_constructible<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::copy_constructible<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::equality_comparable<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::totally_ordered<quantity_point<si::metre, mean_sea_level>>);
static_assert(std::regular<quantity_point<si::metre, mean_sea_level>>);

static_assert(std::three_way_comparable<quantity_point<si::metre, mean_sea_level>>);


//////////////////
// member values
//////////////////

static_assert(quantity_point<si::metre>::reference == si::metre);
static_assert(quantity_point<si::metre>::quantity_spec == kind_of<isq::length>);
static_assert(quantity_point<si::metre>::dimension == isq::dim_length);
static_assert(quantity_point<si::metre>::unit == si::metre);
static_assert(is_of_type<quantity_point<si::metre>::point_origin, natural_point_origin_<kind_of<isq::length>>>);
static_assert(
  is_of_type<quantity_point<si::metre>::absolute_point_origin, natural_point_origin_<kind_of<isq::length>>>);
static_assert(unit_for<quantity_point<si::metre>> == si::metre);
static_assert(reference_for<quantity_point<si::metre>> == si::metre);

static_assert(quantity_point<isq::height[m]>::reference == isq::height[m]);
static_assert(quantity_point<isq::height[m]>::quantity_spec == isq::height);
static_assert(quantity_point<isq::height[m]>::dimension == isq::dim_length);
static_assert(quantity_point<isq::height[m]>::unit == si::metre);
static_assert(is_of_type<quantity_point<isq::height[m]>::point_origin, natural_point_origin_<isq::height>>);
static_assert(is_of_type<quantity_point<isq::height[m]>::absolute_point_origin, natural_point_origin_<isq::height>>);
static_assert(unit_for<quantity_point<isq::height[m]>> == si::metre);
static_assert(reference_for<quantity_point<isq::height[m]>> == isq::height[m]);

static_assert(quantity_point<si::metre, mean_sea_level>::reference == si::metre);
static_assert(quantity_point<si::metre, mean_sea_level>::quantity_spec == kind_of<isq::length>);
static_assert(quantity_point<si::metre, mean_sea_level>::dimension == isq::dim_length);
static_assert(quantity_point<si::metre, mean_sea_level>::unit == si::metre);
static_assert(is_of_type<quantity_point<si::metre, mean_sea_level>::point_origin, struct mean_sea_level>);
static_assert(is_of_type<quantity_point<si::metre, mean_sea_level>::absolute_point_origin, struct mean_sea_level>);
static_assert(unit_for<quantity_point<si::metre, mean_sea_level>> == si::metre);
static_assert(reference_for<quantity_point<si::metre, mean_sea_level>> == si::metre);

static_assert(quantity_point<isq::height[m], mean_sea_level>::reference == isq::height[m]);
static_assert(quantity_point<isq::height[m], mean_sea_level>::quantity_spec == isq::height);
static_assert(quantity_point<isq::height[m], mean_sea_level>::dimension == isq::dim_length);
static_assert(quantity_point<isq::height[m], mean_sea_level>::unit == si::metre);
static_assert(is_of_type<quantity_point<isq::height[m], mean_sea_level>::point_origin, struct mean_sea_level>);
static_assert(is_of_type<quantity_point<isq::height[m], mean_sea_level>::absolute_point_origin, struct mean_sea_level>);
static_assert(unit_for<quantity_point<isq::height[m], mean_sea_level>> == si::metre);
static_assert(reference_for<quantity_point<isq::height[m], mean_sea_level>> == isq::height[m]);

static_assert(quantity_point<isq::height[m], ground_level>::reference == isq::height[m]);
static_assert(quantity_point<isq::height[m], ground_level>::quantity_spec == isq::height);
static_assert(quantity_point<isq::height[m], ground_level>::dimension == isq::dim_length);
static_assert(quantity_point<isq::height[m], ground_level>::unit == si::metre);
static_assert(is_of_type<quantity_point<isq::height[m], ground_level>::point_origin, struct ground_level>);
static_assert(is_of_type<quantity_point<isq::height[m], ground_level>::absolute_point_origin, struct mean_sea_level>);
static_assert(unit_for<quantity_point<isq::height[m], ground_level>> == si::metre);
static_assert(reference_for<quantity_point<isq::height[m], ground_level>> == isq::height[m]);

static_assert(quantity_point<isq::height[m], tower_peak>::reference == isq::height[m]);
static_assert(quantity_point<isq::height[m], tower_peak>::quantity_spec == isq::height);
static_assert(quantity_point<isq::height[m], tower_peak>::dimension == isq::dim_length);
static_assert(quantity_point<isq::height[m], tower_peak>::unit == si::metre);
static_assert(is_of_type<quantity_point<isq::height[m], tower_peak>::point_origin, struct tower_peak>);
static_assert(is_of_type<quantity_point<isq::height[m], tower_peak>::absolute_point_origin, struct mean_sea_level>);
static_assert(unit_for<quantity_point<isq::height[m], tower_peak>> == si::metre);
static_assert(reference_for<quantity_point<isq::height[m], tower_peak>> == isq::height[m]);

static_assert(quantity_point<si::kelvin, si::absolute_zero>::reference == si::kelvin);
static_assert(quantity_point<si::kelvin, si::absolute_zero>::quantity_spec == kind_of<isq::thermodynamic_temperature>);
static_assert(quantity_point<si::kelvin, si::absolute_zero>::dimension == isq::dim_thermodynamic_temperature);
static_assert(quantity_point<si::kelvin, si::absolute_zero>::unit == si::kelvin);
static_assert(is_of_type<quantity_point<si::kelvin, si::absolute_zero>::point_origin, struct si::absolute_zero>);
static_assert(
  is_of_type<quantity_point<si::kelvin, si::absolute_zero>::absolute_point_origin, struct si::absolute_zero>);
static_assert(unit_for<quantity_point<si::kelvin, si::absolute_zero>> == si::kelvin);
static_assert(reference_for<quantity_point<si::kelvin, si::absolute_zero>> == si::kelvin);

static_assert(quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>::reference ==
              isq::thermodynamic_temperature[si::kelvin]);
static_assert(quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>::quantity_spec ==
              isq::thermodynamic_temperature);
static_assert(quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>::dimension ==
              isq::dim_thermodynamic_temperature);
static_assert(quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>::unit == si::kelvin);
static_assert(is_of_type<quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>::point_origin,
                         struct si::absolute_zero>);
static_assert(
  is_of_type<quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>::absolute_point_origin,
             struct si::absolute_zero>);
static_assert(unit_for<quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>> == si::kelvin);
static_assert(reference_for<quantity_point<isq::thermodynamic_temperature[si::kelvin], si::absolute_zero>> ==
              isq::thermodynamic_temperature[si::kelvin]);

static_assert(quantity_point<si::degree_Celsius, si::ice_point>::reference == si::degree_Celsius);
static_assert(quantity_point<si::degree_Celsius, si::ice_point>::quantity_spec ==
              kind_of<isq::thermodynamic_temperature>);
static_assert(quantity_point<si::degree_Celsius, si::ice_point>::dimension == isq::dim_thermodynamic_temperature);
static_assert(quantity_point<si::degree_Celsius, si::ice_point>::unit == si::degree_Celsius);
static_assert(is_of_type<quantity_point<si::degree_Celsius, si::ice_point>::point_origin, struct si::ice_point>);
static_assert(
  is_of_type<quantity_point<si::degree_Celsius, si::ice_point>::absolute_point_origin, struct si::absolute_zero>);
static_assert(unit_for<quantity_point<si::degree_Celsius, si::ice_point>> == si::degree_Celsius);
static_assert(reference_for<quantity_point<si::degree_Celsius, si::ice_point>> == si::degree_Celsius);

static_assert(quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>::reference ==
              isq::thermodynamic_temperature[si::degree_Celsius]);
static_assert(quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>::quantity_spec ==
              isq::thermodynamic_temperature);
static_assert(quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>::dimension ==
              isq::dim_thermodynamic_temperature);
static_assert(quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>::unit ==
              si::degree_Celsius);
static_assert(
  is_of_type<quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>::point_origin,
             struct si::ice_point>);
static_assert(
  is_of_type<quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>::absolute_point_origin,
             struct si::absolute_zero>);
static_assert(unit_for<quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>> ==
              si::degree_Celsius);
static_assert(reference_for<quantity_point<isq::thermodynamic_temperature[si::degree_Celsius], si::ice_point>> ==
              isq::thermodynamic_temperature[si::degree_Celsius]);


//////////////////
// member types
//////////////////

static_assert(std::is_same_v<quantity_point<si::metre, mean_sea_level>::rep, double>);
static_assert(std::is_same_v<quantity_point<si::metre, mean_sea_level>::quantity_type, quantity<si::metre>>);

static_assert(std::is_same_v<quantity_point<si::metre, mean_sea_level, int>::rep, int>);
static_assert(std::is_same_v<quantity_point<si::metre, mean_sea_level, int>::quantity_type, quantity<si::metre, int>>);

static_assert(std::is_same_v<quantity_point<isq::height[m], mean_sea_level>::rep, double>);
static_assert(std::is_same_v<quantity_point<isq::height[m], mean_sea_level>::quantity_type, quantity<isq::height[m]>>);

static_assert(std::is_same_v<quantity_point<isq::height[m], mean_sea_level, int>::rep, int>);
static_assert(
  std::is_same_v<quantity_point<isq::height[m], mean_sea_level, int>::quantity_type, quantity<isq::height[m], int>>);


////////////////////////////
// static member functions
////////////////////////////

static_assert(quantity_point<isq::height[m], mean_sea_level>::min().delta_from(mean_sea_level).numerical_value_in(m) ==
              std::numeric_limits<double>::lowest());
static_assert(quantity_point<isq::height[m], mean_sea_level>::max().delta_from(mean_sea_level).numerical_value_in(m) ==
              std::numeric_limits<double>::max());

static_assert(quantity_point<isq::height[m], ground_level, int>::min().delta_from(ground_level).numerical_value_in(m) ==
              std::numeric_limits<int>::lowest());
static_assert(quantity_point<isq::height[m], ground_level, int>::max().delta_from(ground_level).numerical_value_in(m) ==
              std::numeric_limits<int>::max());

// zero() and delta_from_zero() — only available when PO == default_point_origin(R)
static_assert(quantity_point<isq::height[m]>::zero().delta_from_zero() == 0 * isq::height[m]);

// `quantity_from` and `quantity_from_zero` remain as deprecated names of `delta_from` and `delta_from_zero`
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(point<m>(42).quantity_from_zero() == 42 * m);
static_assert(point<m>(42).quantity_from(point<m>(40)) == 2 * m);
static_assert((mean_sea_level + 42 * m).quantity_from(mean_sea_level) == 42 * m);
MP_UNITS_DIAGNOSTIC_POP
static_assert(quantity_point<isq::height[m]>::zero() == quantity_point<isq::height[m]>{0 * isq::height[m]});
static_assert(quantity_point<m>::zero().delta_from_zero() == 0 * m);
static_assert(quantity_point<deg_C>::zero().delta_from_zero() == delta<deg_C>(0));
static_assert(quantity_point<K>::zero().delta_from_zero() == delta<K>(0));

// A point can't be compared against `zero`: its numerical value depends on the origin, so the
// same temperature is below 0 °C and above 0 K. `zero` doesn't initialize a point either.
template<typename QP>
concept zero_comparable_point =
  requires(QP qp) { requires requires { qp == zero; } || requires { qp < zero; } || requires { qp <=> zero; }; };
static_assert(!zero_comparable_point<quantity_point<isq::height[m]>>);
static_assert(!zero_comparable_point<quantity_point<deg_C>>);
static_assert(!zero_comparable_point<quantity_point<isq::height[m], mean_sea_level>>);
static_assert(!std::convertible_to<zero_t, quantity_point<isq::height[m]>>);
static_assert(!std::constructible_from<quantity_point<isq::height[m]>, zero_t>);


//////////////////////////////
// construction from a value
//////////////////////////////

// there is no construction from a value
static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, double>);
static_assert(!std::convertible_to<double, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m], ground_level, int>, int>);
static_assert(!std::convertible_to<int, quantity_point<isq::height[m], ground_level, int>>);

static_assert(!std::constructible_from<quantity_point<dimensionless[percent], zeroth_dimensionless>, double>);
static_assert(!std::convertible_to<double, quantity_point<dimensionless[percent], zeroth_dimensionless>>);

static_assert(!std::constructible_from<quantity_point<dimensionless[percent], zeroth_dimensionless, int>, int>);
static_assert(!std::convertible_to<int, quantity_point<dimensionless[percent], zeroth_dimensionless, int>>);
static_assert(!std::constructible_from<quantity_point<dimensionless[one], zeroth_dimensionless>, double>);
static_assert(!std::convertible_to<double, quantity_point<dimensionless[one], zeroth_dimensionless>>);
static_assert(!std::constructible_from<quantity_point<dimensionless[one], zeroth_dimensionless, int>, int>);
static_assert(!std::convertible_to<int, quantity_point<dimensionless[one], zeroth_dimensionless, int>>);


/////////////////////////////////
// construction from a quantity
/////////////////////////////////

// -----------------------------
// implicit zeroth point origins
// -----------------------------

static_assert(std::constructible_from<quantity_point<si::metre>, quantity<si::metre>>);
static_assert(!std::convertible_to<quantity<si::metre>, quantity_point<si::metre>>);

static_assert(std::constructible_from<quantity_point<isq::height[m]>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::height[m]>, quantity_point<isq::height[m]>>);

static_assert(std::constructible_from<quantity_point<isq::height[m]>, quantity<si::metre>>);
static_assert(!std::convertible_to<quantity<si::metre>, quantity_point<isq::height[m]>>);

static_assert(std::constructible_from<quantity_point<si::metre>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::height[m]>, quantity_point<si::metre>>);

static_assert(std::constructible_from<quantity_point<m / s>, quantity<isq::speed[m / s]>>);
static_assert(!std::convertible_to<quantity<isq::speed[m / s]>, quantity_point<m / s>>);

static_assert(std::constructible_from<quantity_point<isq::speed[m / s]>, quantity<m / s>>);
static_assert(!std::convertible_to<quantity<m / s>, quantity_point<isq::speed[m / s]>>);

static_assert(std::constructible_from<quantity_point<isq::length[m] / isq::duration[s]>, quantity<isq::speed[m / s]>>);
static_assert(!std::convertible_to<quantity<isq::speed[m / s]>, quantity_point<isq::length[m] / isq::duration[s]>>);

static_assert(std::constructible_from<quantity_point<isq::speed[m / s]>, quantity<isq::length[m] / isq::duration[s]>>);
static_assert(!std::convertible_to<quantity<isq::length[m] / isq::duration[s]>, quantity_point<isq::speed[m / s]>>);

static_assert(std::constructible_from<quantity_point<isq::speed[m / s]>, quantity<m / s>>);
static_assert(!std::convertible_to<quantity<m / s>, quantity_point<isq::speed[m / s]>>);

static_assert(std::constructible_from<quantity_point<dimensionless[one]>, quantity<dimensionless[one]>>);
static_assert(!std::convertible_to<quantity<dimensionless[one]>, quantity_point<dimensionless[one]>>);

// different dimensions
static_assert(!std::constructible_from<quantity_point<isq::height[m]>, quantity<si::second>>);
static_assert(!std::convertible_to<quantity<si::second>, quantity_point<isq::height[m]>>);

// convertible but different quantity_specs
static_assert(std::constructible_from<quantity_point<isq::length[m]>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::height[m]>, quantity_point<isq::length[m]>>);

static_assert(std::constructible_from<quantity_point<isq::height[m]>, quantity<special_height[m]>>);
static_assert(!std::convertible_to<quantity<special_height[m]>, quantity_point<isq::height[m]>>);

// quantity_specs with detail::find_common_quantity_spec
static_assert(!std::constructible_from<quantity_point<isq::width[m]>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::height[m]>, quantity_point<isq::width[m]>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m]>, quantity<isq::width[m]>>);
static_assert(!std::convertible_to<quantity<isq::width[m]>, quantity_point<isq::height[m]>>);

// non-convertible quantity_specs
static_assert(!std::constructible_from<quantity_point<isq::height[m]>, quantity<isq::length[m]>>);
static_assert(!std::convertible_to<quantity<isq::length[m]>, quantity_point<isq::height[m]>>);

static_assert(!std::constructible_from<quantity_point<special_height[m]>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<special_height[m]>, quantity_point<isq::height[m]>>);

#if MP_UNITS_HOSTED
// quantity-like
static_assert(!std::constructible_from<quantity_point<si::second>, std::chrono::seconds>);
static_assert(!std::convertible_to<std::chrono::seconds, quantity_point<si::second>>);

static_assert(!std::constructible_from<quantity_point<isq::duration[s]>, std::chrono::seconds>);
static_assert(!std::convertible_to<std::chrono::seconds, quantity_point<isq::duration[s]>>);

static_assert(!std::constructible_from<quantity_point<isq::period_duration[s]>, std::chrono::seconds>);
static_assert(!std::convertible_to<std::chrono::seconds, quantity_point<isq::period_duration[s]>>);
#endif

// ----------------------
// explicit point origins
// ----------------------

static_assert(!std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity<si::metre>>);
static_assert(!std::convertible_to<quantity<si::metre>, quantity_point<si::metre, mean_sea_level>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::height[m]>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity<si::metre>>);
static_assert(!std::convertible_to<quantity<si::metre>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(!std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::height[m]>, quantity_point<si::metre, mean_sea_level>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity<special_height[m]>>);
static_assert(!std::convertible_to<quantity<special_height[m]>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(
  !std::constructible_from<quantity_point<dimensionless[one], zeroth_dimensionless>, quantity<dimensionless[one]>>);
static_assert(
  !std::convertible_to<quantity<dimensionless[one]>, quantity_point<dimensionless[one], zeroth_dimensionless>>);

// quantity_specs with detail::find_common_quantity_spec
static_assert(!std::constructible_from<quantity_point<isq::width[m], zeroth_length>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::height[m]>, quantity_point<isq::width[m], zeroth_length>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m], zeroth_length>, quantity<isq::width[m]>>);
static_assert(!std::convertible_to<quantity<isq::width[m]>, quantity_point<isq::height[m], zeroth_length>>);

// different dimensions
static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity<si::second>>);
static_assert(!std::convertible_to<quantity<si::second>, quantity_point<isq::height[m], mean_sea_level>>);

// non-convertible quantity_specs
static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity<isq::length[m]>>);
static_assert(!std::convertible_to<quantity<isq::length[m]>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(!std::constructible_from<quantity_point<special_height[m], mean_sea_level>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<special_height[m]>, quantity_point<isq::height[m], mean_sea_level>>);

// not-compatible origin
static_assert(!std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity<isq::length[m]>>);
static_assert(!std::convertible_to<quantity<isq::length[m]>, quantity_point<si::metre, mean_sea_level>>);

#if MP_UNITS_HOSTED
// quantity-like
static_assert(!std::constructible_from<quantity_point<si::second, chrono_point_origin<std::chrono::system_clock>>,
                                       std::chrono::seconds>);
static_assert(!std::convertible_to<std::chrono::seconds,
                                   quantity_point<si::second, chrono_point_origin<std::chrono::system_clock>>>);

static_assert(!std::constructible_from<quantity_point<isq::duration[s], chrono_point_origin<std::chrono::system_clock>>,
                                       std::chrono::seconds>);
static_assert(!std::convertible_to<std::chrono::seconds,
                                   quantity_point<isq::duration[s], chrono_point_origin<std::chrono::system_clock>>>);

static_assert(
  !std::constructible_from<quantity_point<isq::period_duration[s], chrono_point_origin<std::chrono::system_clock>>,
                           std::chrono::seconds>);
static_assert(
  !std::convertible_to<std::chrono::seconds,
                       quantity_point<isq::period_duration[s], chrono_point_origin<std::chrono::system_clock>>>);
#endif


///////////////////////////////////////
// construction from a quantity point
///////////////////////////////////////

// implicit origin
static_assert(std::constructible_from<quantity_point<si::metre>, quantity_point<si::metre>>);
static_assert(std::convertible_to<quantity_point<si::metre>, quantity_point<si::metre>>);
static_assert(std::constructible_from<quantity_point<isq::height[m]>, quantity_point<isq::height[m]>>);
static_assert(std::convertible_to<quantity_point<isq::height[m]>, quantity_point<isq::height[m]>>);

static_assert(std::constructible_from<quantity_point<si::metre>, quantity_point<isq::height[m]>>);
static_assert(std::convertible_to<quantity_point<isq::height[m]>, quantity_point<si::metre>>);
static_assert(std::constructible_from<quantity_point<isq::height[m]>, quantity_point<si::metre>>);
static_assert(std::convertible_to<quantity_point<si::metre>, quantity_point<isq::height[m]>>);

static_assert(
  std::constructible_from<quantity_point<isq::length[m] / isq::duration[s]>, quantity_point<isq::speed[m / s]>>);
static_assert(
  std::convertible_to<quantity_point<isq::speed[m / s]>, quantity_point<isq::length[m] / isq::duration[s]>>);

static_assert(std::constructible_from<quantity_point<m / s>, quantity_point<isq::speed[m / s]>>);
static_assert(std::convertible_to<quantity_point<isq::speed[m / s]>, quantity_point<m / s>>);

static_assert(std::constructible_from<quantity_point<m / s>, quantity_point<isq::length[m] / isq::duration[s]>>);
static_assert(std::convertible_to<quantity_point<isq::length[m] / isq::duration[s]>, quantity_point<m / s>>);

// convertible but different quantity_specs
static_assert(!std::constructible_from<quantity_point<isq::length[m]>, quantity_point<isq::height[m]>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m]>, quantity_point<isq::length[m]>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m]>, quantity_point<special_height[m]>>);
static_assert(!std::convertible_to<quantity_point<special_height[m]>, quantity_point<isq::height[m]>>);

// quantity_specs with detail::find_common_quantity_spec
static_assert(!std::constructible_from<quantity_point<isq::width[m]>, quantity_point<isq::height[m]>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m]>, quantity_point<isq::width[m]>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m]>, quantity_point<isq::width[m]>>);
static_assert(!std::convertible_to<quantity_point<isq::width[m]>, quantity_point<isq::height[m]>>);

// non-convertible quantity_specs
static_assert(!std::constructible_from<quantity_point<isq::height[m]>, quantity_point<isq::length[m]>>);
static_assert(!std::convertible_to<quantity_point<isq::length[m]>, quantity_point<isq::height[m]>>);

static_assert(!std::constructible_from<quantity_point<special_height[m]>, quantity_point<isq::height[m]>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m]>, quantity_point<special_height[m]>>);

// another origin of the frame doesn't make siblings convertible: the displacement of the origins is a
// length, but the width itself never becomes a height
inline constexpr struct zeroth_length_plus_one final : relative_point_origin<zeroth_length + 1 * isq::length[m]> {
} zeroth_length_plus_one;
static_assert(!std::constructible_from<quantity_point<isq::height[m], zeroth_length_plus_one>,
                                       quantity_point<isq::width[m], zeroth_length>>);
static_assert(!std::constructible_from<quantity_point<isq::height[m], zeroth_length>,
                                       quantity_point<isq::width[m], zeroth_length_plus_one>>);
static_assert(!std::constructible_from<quantity_point<isq::height[m], zeroth_length>,
                                       quantity_point<isq::width[m], zeroth_length>>);
static_assert(std::constructible_from<quantity_point<isq::length[m], zeroth_length_plus_one>,
                                      quantity_point<isq::width[m], zeroth_length>>);
static_assert(std::constructible_from<quantity_point<isq::height[m], zeroth_length_plus_one>,
                                      quantity_point<isq::length[m], zeroth_length>>);

// mixed origins
static_assert(!std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity_point<si::metre>>);
static_assert(!std::convertible_to<quantity_point<si::metre>, quantity_point<si::metre, mean_sea_level>>);
static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity_point<isq::height[m]>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m]>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(!std::constructible_from<quantity_point<si::metre>, quantity_point<si::metre, mean_sea_level>>);
static_assert(!std::convertible_to<quantity_point<si::metre, mean_sea_level>, quantity_point<si::metre>>);
static_assert(!std::constructible_from<quantity_point<isq::height[m]>, quantity_point<isq::height[m], mean_sea_level>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], mean_sea_level>, quantity_point<isq::height[m]>>);

// same explicit origins
static_assert(
  std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity_point<si::metre, mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<si::metre, mean_sea_level>, quantity_point<si::metre, mean_sea_level>>);

static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                      quantity_point<isq::height[m], mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], mean_sea_level>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(std::constructible_from<quantity_point<isq::height[km], mean_sea_level>,
                                      quantity_point<isq::height[m], mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], mean_sea_level>, quantity_point<isq::height[km], mean_sea_level>>);

static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                      quantity_point<isq::height[km], mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[km], mean_sea_level>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(
  std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity_point<isq::height[m], mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], mean_sea_level>, quantity_point<si::metre, mean_sea_level>>);

static_assert(
  std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity_point<si::metre, mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<si::metre, mean_sea_level>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                      quantity_point<special_height[m], mean_sea_level>>);
static_assert(std::convertible_to<quantity_point<special_height[m], mean_sea_level>,
                                  quantity_point<isq::height[m], mean_sea_level>>);

static_assert(
  std::constructible_from<quantity_point<si::metre, ground_level>, quantity_point<si::metre, ground_level>>);
static_assert(std::convertible_to<quantity_point<si::metre, ground_level>, quantity_point<si::metre, ground_level>>);

static_assert(
  std::constructible_from<quantity_point<isq::height[m], ground_level>, quantity_point<isq::height[m], ground_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], ground_level>, quantity_point<isq::height[m], ground_level>>);

static_assert(std::constructible_from<quantity_point<isq::height[km], ground_level>,
                                      quantity_point<isq::height[m], mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], ground_level>, quantity_point<isq::height[km], mean_sea_level>>);

static_assert(
  std::constructible_from<quantity_point<isq::height[m], ground_level>, quantity_point<isq::height[km], ground_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[km], ground_level>, quantity_point<isq::height[m], ground_level>>);

static_assert(
  std::constructible_from<quantity_point<si::metre, ground_level>, quantity_point<isq::height[m], ground_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], ground_level>, quantity_point<si::metre, ground_level>>);

static_assert(
  std::constructible_from<quantity_point<isq::height[m], ground_level>, quantity_point<si::metre, ground_level>>);
static_assert(
  std::convertible_to<quantity_point<si::metre, ground_level>, quantity_point<isq::height[m], ground_level>>);

static_assert(std::constructible_from<quantity_point<isq::height[m], ground_level>,
                                      quantity_point<special_height[m], ground_level>>);
static_assert(
  std::convertible_to<quantity_point<special_height[m], ground_level>, quantity_point<isq::height[m], ground_level>>);

static_assert(
  std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity_point<si::metre, ground_level>>);
static_assert(std::convertible_to<quantity_point<si::metre, ground_level>, quantity_point<si::metre, mean_sea_level>>);

static_assert(
  std::constructible_from<quantity_point<si::metre, ground_level>, quantity_point<si::metre, mean_sea_level>>);
static_assert(std::convertible_to<quantity_point<si::metre, mean_sea_level>, quantity_point<si::metre, ground_level>>);

static_assert(
  std::constructible_from<quantity_point<si::metre, ground_level>, quantity_point<si::metre, other_ground_level>>);
static_assert(
  std::convertible_to<quantity_point<si::metre, other_ground_level>, quantity_point<si::metre, ground_level>>);

static_assert(std::constructible_from<quantity_point<dimensionless[one], zeroth_dimensionless>,
                                      quantity_point<dimensionless[one], zeroth_dimensionless>>);
static_assert(std::convertible_to<quantity_point<dimensionless[one], zeroth_dimensionless>,
                                  quantity_point<dimensionless[one], zeroth_dimensionless>>);

static_assert(std::constructible_from<quantity_point<dimensionless[one], zeroth_dimensionless>,
                                      quantity_point<dimensionless[percent], zeroth_dimensionless>>);
static_assert(std::convertible_to<quantity_point<dimensionless[percent], zeroth_dimensionless>,
                                  quantity_point<dimensionless[one], zeroth_dimensionless>>);

static_assert(std::constructible_from<quantity_point<dimensionless[percent], zeroth_dimensionless>,
                                      quantity_point<dimensionless[one], zeroth_dimensionless>>);
static_assert(std::convertible_to<quantity_point<dimensionless[one], zeroth_dimensionless>,
                                  quantity_point<dimensionless[percent], zeroth_dimensionless>>);

static_assert(std::constructible_from<quantity_point<isq::length[m], zeroth_length>,
                                      quantity_point<isq::height[m], zeroth_length>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], zeroth_length>, quantity_point<isq::length[m], zeroth_length>>);

// quantity_specs with detail::find_common_quantity_spec
static_assert(!std::constructible_from<quantity_point<isq::width[m], zeroth_length>,
                                       quantity_point<isq::height[m], zeroth_length>>);
static_assert(
  !std::convertible_to<quantity_point<isq::height[m], zeroth_length>, quantity_point<isq::width[m], zeroth_length>>);

static_assert(!std::constructible_from<quantity_point<isq::height[m], zeroth_length>,
                                       quantity_point<isq::width[m], zeroth_length>>);
static_assert(
  !std::convertible_to<quantity_point<isq::width[m], zeroth_length>, quantity_point<isq::height[m], zeroth_length>>);

// different dimensions
static_assert(
  !std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity_point<si::kelvin, si::ice_point>>);
static_assert(
  !std::convertible_to<quantity_point<si::kelvin, si::ice_point>, quantity_point<isq::height[m], mean_sea_level>>);

// non-convertible quantity_specs
static_assert(std::constructible_from<quantity_point<special_height[m], mean_sea_level>,
                                      quantity_point<isq::height[m], mean_sea_level>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], mean_sea_level>,
                                   quantity_point<special_height[m], mean_sea_level>>);

// implicit conversion from another quantity point only if non-truncating
// int -> double OK
static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                      quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(std::convertible_to<quantity_point<isq::height[m], mean_sea_level, int>,
                                  quantity_point<isq::height[m], mean_sea_level>>);

// truncating double -> int not allowed
static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level, int>,
                                       quantity_point<isq::height[m], mean_sea_level>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], mean_sea_level>,
                                   quantity_point<isq::height[m], mean_sea_level, int>>);

// kilometre<int> -> metre<int> OK
static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level, int>,
                                      quantity_point<isq::height[km], mean_sea_level, int>>);
static_assert(std::convertible_to<quantity_point<isq::height[km], mean_sea_level, int>,
                                  quantity_point<isq::height[m], mean_sea_level, int>>);

// truncating metre<int> -> kilometre<int> not allowed
static_assert(!std::constructible_from<quantity_point<isq::height[km], mean_sea_level, int>,
                                       quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], mean_sea_level, int>,
                                   quantity_point<isq::height[km], mean_sea_level, int>>);

// converting to double always OK
static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                      quantity_point<isq::height[km], mean_sea_level, int>>);
static_assert(std::convertible_to<quantity_point<isq::height[km], mean_sea_level, int>,
                                  quantity_point<isq::height[m], mean_sea_level>>);
static_assert(std::constructible_from<quantity_point<isq::height[km], mean_sea_level>,
                                      quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(std::convertible_to<quantity_point<isq::height[m], mean_sea_level, int>,
                                  quantity_point<isq::height[km], mean_sea_level>>);

// same but not a default origin
static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                      quantity_point<isq::height[m], mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], mean_sea_level>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(
  std::constructible_from<quantity_point<si::metre, mean_sea_level>, quantity_point<isq::height[m], mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<isq::height[m], mean_sea_level>, quantity_point<si::metre, mean_sea_level>>);

static_assert(
  std::constructible_from<quantity_point<isq::height[m], mean_sea_level>, quantity_point<si::metre, mean_sea_level>>);
static_assert(
  std::convertible_to<quantity_point<si::metre, mean_sea_level>, quantity_point<isq::height[m], mean_sea_level>>);

static_assert(std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                      quantity_point<special_height[m], mean_sea_level>>);
static_assert(std::convertible_to<quantity_point<special_height[m], mean_sea_level>,
                                  quantity_point<isq::height[m], mean_sea_level>>);

static_assert(std::constructible_from<quantity_point<special_height[m], mean_sea_level>,
                                      quantity_point<isq::height[m], mean_sea_level>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], mean_sea_level>,
                                   quantity_point<special_height[m], mean_sea_level>>);

// different origins
static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level>,
                                       quantity_point<isq::height[m], other_absolute_level>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], other_absolute_level>,
                                   quantity_point<isq::height[m], mean_sea_level>>);
static_assert(!std::constructible_from<quantity_point<isq::height[m], ground_level>,
                                       quantity_point<isq::height[m], other_absolute_level>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], other_absolute_level>,
                                   quantity_point<isq::height[m], ground_level>>);
static_assert(!std::constructible_from<quantity_point<isq::height[m], other_absolute_level>,
                                       quantity_point<isq::height[m], ground_level>>);
static_assert(!std::convertible_to<quantity_point<isq::height[m], ground_level>,
                                   quantity_point<isq::height[m], other_absolute_level>>);

#if MP_UNITS_HOSTED
// quantity-point-like
static_assert(
  std::constructible_from<quantity_point<isq::time[s], chrono_point_origin<std::chrono::system_clock>>, sys_seconds>);
static_assert(
  std::convertible_to<sys_seconds, quantity_point<isq::time[s], chrono_point_origin<std::chrono::system_clock>>>);

// incompatible origin
static_assert(
  !std::constructible_from<quantity_point<isq::time[s], chrono_point_origin<std::chrono::steady_clock>>, sys_seconds>);
static_assert(
  !std::convertible_to<sys_seconds, quantity_point<isq::time[s], chrono_point_origin<std::chrono::steady_clock>>>);
#endif


//////////////////////////////////
// obtaining a relative quantity
//////////////////////////////////

static_assert(quantity_point{42 * m}.delta_from_zero() == 42 * m);
static_assert(quantity_point{isq::height(42 * m)}.delta_from_zero() == 42 * m);
static_assert(quantity_point{delta<deg_C>(20)}.delta_from_zero() == delta<deg_C>(20));
static_assert(quantity_point{delta<deg_C>(20.)}.in(deg_F).delta_from_zero() == delta<deg_F>(68));
static_assert(point<deg_C>(20).delta_from_zero() == delta<deg_C>(20));
static_assert(point<deg_C>(20.).in(deg_F).delta_from_zero() == delta<deg_F>(68));

// numerical_value_in(U) - inverse of point<U>(value), available only at the default origin
static_assert(quantity_point{42 * m}.numerical_value_in(m) == 42);
static_assert(quantity_point{42. * m}.numerical_value_in(km) == 0.042);
static_assert(quantity_point{isq::height(42 * m)}.numerical_value_in(m) == 42);
static_assert(point<deg_C>(20.).numerical_value_in(deg_C) == 20.);
static_assert(point<deg_C>(20.).numerical_value_in(deg_F) == 68.);
// re-anchoring across offset units: a 20 degC point reads 293.15 K, not 20 K
static_assert(point<deg_C>(20.).numerical_value_in(K) == 293.15);
static_assert(point<K>(300.).numerical_value_in(K) == 300.);
static_assert(point<K>(300.).numerical_value_in(deg_C) == 26.85);
// numerical_value_in(U, policy) - value-truncating variants (integer rep, non-exact scaling)
static_assert(point<m>(2500).numerical_value_in(km, truncated) == 2);
static_assert(point<m>(2500).numerical_value_in(km, rounded) == 2);  // tie rounds to even
static_assert(point<m>(2501).numerical_value_in(km, rounded) == 3);
static_assert(point<m>(2500).numerical_value_in(km, rounded_up) == 3);
static_assert(point<m>(2999).numerical_value_in(km, rounded_down) == 2);
// numerical_value_in<Rep>(U) and numerical_value_in<Rep>(U, policy): the same, in another representation
static_assert(point<m>(2).numerical_value_in<double>(m) == 2.);
static_assert(point<deg_C>(20).numerical_value_in<double>(K) == 293.15);
static_assert(point<m>(2500).numerical_value_in<long>(km, rounded) == 2);

template<typename AtCustomOrigin = quantity_point<si::metre, mean_sea_level, int>,
         typename AtDefaultOrigin = quantity_point<si::metre, natural_point_origin<kind_of<isq::length>>, int>>
concept invalid_point_numerical_value_in =
  requires(AtCustomOrigin at_custom_origin, AtDefaultOrigin at_default_origin) {
    requires !requires {
      at_custom_origin.template numerical_value_in<double>(m);
    };  // no unique number at a custom origin
    requires !requires { at_default_origin.template numerical_value_in<int>(km); };  // scaling down truncates
  };
static_assert(invalid_point_numerical_value_in<>);

// numerical_value_in round-trips construction
static_assert(point<deg_C>(point<deg_C>(20.5).numerical_value_in(deg_C)) == point<deg_C>(20.5));

static_assert((mean_sea_level + 42 * m).delta_from(mean_sea_level) == 42 * m);
static_assert((ground_level + 42 * m).delta_from(mean_sea_level) == 84 * m);
static_assert((tower_peak + 42 * m).delta_from(mean_sea_level) == 126 * m);

static_assert((mean_sea_level + 42 * m).delta_from(mean_sea_level) == 42 * m);
static_assert((mean_sea_level + isq::height(42 * m)).delta_from(mean_sea_level) == 42 * m);

static_assert((zeroth_dimensionless + 1 * one).delta_from(zeroth_dimensionless) == 1 * one);
static_assert((zeroth_dimensionless + dimensionless(1 * one)).delta_from(zeroth_dimensionless) == 1 * one);

static_assert((mean_sea_level + 42 * m).delta_from(mean_sea_level) == 42 * m);
static_assert((ground_level + 42 * m).delta_from(ground_level) == 42 * m);
static_assert((tower_peak + 42 * m).delta_from(tower_peak) == 42 * m);

static_assert(quantity_point<isq::height[m], mean_sea_level>(ground_level + 42 * m).delta_from(mean_sea_level) ==
              84 * m);
static_assert(quantity_point<isq::height[m], mean_sea_level>(tower_peak + 42 * m).delta_from(mean_sea_level) ==
              126 * m);

static_assert(quantity_point<isq::height[m], ground_level>(mean_sea_level + 84 * m).delta_from(ground_level) == 42 * m);
static_assert(quantity_point<isq::height[m], ground_level>(tower_peak + 42 * m).delta_from(ground_level) == 84 * m);

static_assert(quantity_point<isq::height[m], tower_peak>(mean_sea_level + 42 * m).delta_from(tower_peak) == -42 * m);
static_assert(quantity_point<isq::height[m], tower_peak>(ground_level + 84 * m).delta_from(tower_peak) == 42 * m);

static_assert((mean_sea_level + 42 * m).point_for(mean_sea_level).delta_from(mean_sea_level) == 42 * m);
static_assert((ground_level + 42 * m).point_for(mean_sea_level).delta_from(mean_sea_level) == 84 * m);
static_assert((tower_peak + 42 * m).point_for(mean_sea_level).delta_from(mean_sea_level) == 126 * m);

static_assert((ground_level + 84 * m).point_for(ground_level).delta_from(ground_level) == 84 * m);
static_assert((mean_sea_level + 84 * m).point_for(ground_level).delta_from(ground_level) == 42 * m);
static_assert((tower_peak + 42 * m).point_for(ground_level).delta_from(ground_level) == 84 * m);

static_assert((tower_peak + 42 * m).point_for(tower_peak).delta_from(tower_peak) == 42 * m);
static_assert((mean_sea_level + 42 * m).point_for(tower_peak).delta_from(tower_peak) == -42 * m);
static_assert((ground_level + 84 * m).point_for(tower_peak).delta_from(tower_peak) == 42 * m);

static_assert(is_of_type<(ground_level + isq::height(short{42} * m)).point_for(mean_sea_level),
                         quantity_point<isq::height[m], mean_sea_level, int>>);


///////////////////////////////////
// converting to a different unit
///////////////////////////////////

static_assert((mean_sea_level + 2. * km).in(km).delta_from(mean_sea_level).numerical_value_in(km) == 2.);
static_assert((mean_sea_level + 2. * km).in(m).delta_from(mean_sea_level).numerical_value_in(m) == 2000.);
static_assert((mean_sea_level + 2000. * m).in(km).delta_from(mean_sea_level).numerical_value_in(km) == 2.);
static_assert((ground_level + 2. * km).in(km).delta_from(ground_level).numerical_value_in(km) == 2.);
static_assert((ground_level + 2. * km).in(m).delta_from(ground_level).numerical_value_in(m) == 2000.);
static_assert((ground_level + 2000. * m).in(km).delta_from(ground_level).numerical_value_in(km) == 2.);
static_assert((tower_peak + 2. * km).in(km).delta_from(tower_peak).numerical_value_in(km) == 2.);
static_assert((tower_peak + 2. * km).in(m).delta_from(tower_peak).numerical_value_in(m) == 2000.);
static_assert((tower_peak + 2000. * m).in(km).delta_from(tower_peak).numerical_value_in(km) == 2.);

static_assert(is_of_type<(mean_sea_level + 2 * km).in(m), quantity_point<m, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 2 * km).in<double>(), quantity_point<km, mean_sea_level>>);
static_assert(is_of_type<(mean_sea_level + 2 * km).in<double>(m), quantity_point<m, mean_sea_level>>);

// an explicitly requested representation doesn't warn under `-Wconversion`, as `value_cast` doesn't
// (`quantity_test.cpp` is built without that warning, so the `quantity` overload is checked here)
static_assert((std::int64_t{2} * km).in<double>() == 2. * km);
static_assert((2. * km).in<float>() == 2.f * km);
static_assert((mean_sea_level + std::int64_t{2} * km).in<double>() == mean_sea_level + 2. * km);

static_assert(is_of_type<(mean_sea_level + 2500. * m).in(km, truncated), quantity_point<km, mean_sea_level>>);
static_assert(is_of_type<(mean_sea_level + 2500. * m).in<int>(truncated), quantity_point<m, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 2500. * m).in<int>(km, truncated), quantity_point<km, mean_sea_level, int>>);

// rounding policies for quantity points
static_assert((mean_sea_level + 2500 * m).in(km, truncated).delta_from(mean_sea_level).numerical_value_in(km) == 2);
static_assert((mean_sea_level + 2501 * m).in(km, rounded).delta_from(mean_sea_level).numerical_value_in(km) == 3);
static_assert((mean_sea_level + 2500 * m).in(km, rounded_up).delta_from(mean_sea_level).numerical_value_in(km) == 3);
static_assert((mean_sea_level - 2500 * m).in(km, truncated).delta_from(mean_sea_level).numerical_value_in(km) == -2);
static_assert((mean_sea_level - 2500 * m).in(km, rounded_down).delta_from(mean_sea_level).numerical_value_in(km) == -3);

// Cross-origin conversions apply the policy to the origin offset as well. A 20 degC point is
// 293.15 K, so the policy decides between 293 K and 294 K for an integral representation.
static_assert(point<deg_C>(20).in(K, truncated).numerical_value_in(K) == 293);
static_assert(point<deg_C>(20).in(K, rounded).numerical_value_in(K) == 293);
static_assert(point<deg_C>(20).in(K, rounded_down).numerical_value_in(K) == 293);
static_assert(point<deg_C>(20).in(K, rounded_up).numerical_value_in(K) == 294);

// deprecated forcing conversions remain available for the transition period
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(is_of_type<(mean_sea_level + 2500. * m).force_in(km), quantity_point<km, mean_sea_level>>);
static_assert(point<m>(2500).force_numerical_value_in(km) == 2);
MP_UNITS_DIAGNOSTIC_POP

// in(unit) for offset units at default origin: switches to unit._point_origin_
static_assert(is_of_type<point<deg_C>(20.).in(deg_F), quantity_point<deg_F, usc::fahrenheit_zero>>);
static_assert(is_of_type<point<deg_C>(20.).in(K), quantity_point<K, si::absolute_zero>>);
static_assert(is_of_type<point<K>(300.).in(deg_C), quantity_point<deg_C, si::ice_point>>);

// consistency: same physical point, different representation
static_assert(point<deg_C>(20.).in(K).delta_from_zero() == point<deg_C>(20.).delta_from(si::absolute_zero).in(K));
static_assert(point<K>(300.).in(deg_C).delta_from_zero() == point<K>(300.).delta_from(si::ice_point).in(deg_C));

// in(unit) for custom-origin points: preserves origin (no switching)
static_assert(is_of_type<quantity_point<deg_C, my_celsius_point>{}.in(deg_F), quantity_point<deg_F, my_celsius_point>>);
static_assert(is_of_type<quantity_point<deg_C, my_celsius_point>{}.in(K), quantity_point<K, my_celsius_point>>);

// in(unit) to a unit without a named origin: switches to the natural origin of the quantity
inline constexpr struct minus_ten_volts final : relative_point_origin<point<si::volt>(-10)> {
} minus_ten_volts;
inline constexpr struct offset_volt final : named_unit<"oV", si::volt, minus_ten_volts> {
} offset_volt;

static_assert(
  is_of_type<point<offset_volt>(4).in(si::volt), quantity_point<si::volt, default_point_origin(si::volt), int>>);
static_assert(point<offset_volt>(4).in(si::volt).delta_from_zero() == -6 * si::volt);
static_assert(point<offset_volt>(4).in(si::milli<si::volt>).delta_from_zero() == -6000 * si::milli<si::volt>);
static_assert(point<offset_volt>(4).numerical_value_in(si::volt) == -6);
static_assert(is_of_type<point<si::volt>(-6).in(offset_volt), quantity_point<offset_volt, minus_ten_volts, int>>);
static_assert(point<si::volt>(-6).in(offset_volt).delta_from_zero() == delta<offset_volt>(4));

// in(unit) keeps an origin from which the new unit's default origin can't be reached
inline constexpr struct ground_potential final : absolute_point_origin<isq::voltage> {
} ground_potential;
inline constexpr struct ground_volt final : named_unit<"gV", si::volt, ground_potential> {
} ground_volt;

static_assert(is_of_type<point<ground_volt>(4).in(si::volt), quantity_point<si::volt, ground_potential, int>>);

// an origin offset that is a whole number of the new unit converts without a rounding policy, also when the
// origin is stored in a finer unit
inline constexpr struct minus_ten_volts_in_mV final : relative_point_origin<point<si::milli<si::volt>>(-10'000)> {
} minus_ten_volts_in_mV;
inline constexpr struct offset_volt_mV final : named_unit<"oVm", si::volt, minus_ten_volts_in_mV> {
} offset_volt_mV;

static_assert(
  is_of_type<point<offset_volt_mV>(4).in(si::volt), quantity_point<si::volt, default_point_origin(si::volt), int>>);
static_assert(point<offset_volt_mV>(4).in(si::volt).delta_from_zero() == -6 * si::volt);
static_assert(point<offset_volt_mV>(4).numerical_value_in(si::volt) == -6);

inline constexpr struct minus_ten_and_a_half_volts final : relative_point_origin<point<si::milli<si::volt>>(-10'500)> {
} minus_ten_and_a_half_volts;
inline constexpr struct offset_volt_half final : named_unit<"oVh", si::volt, minus_ten_and_a_half_volts> {
} offset_volt_half;

static_assert(point<offset_volt_half>(4).in(si::milli<si::volt>).delta_from_zero() == -6'500 * si::milli<si::volt>);
static_assert(point<offset_volt_half>(4).in(si::volt, truncated).delta_from_zero() == -6 * si::volt);
static_assert(point<offset_volt_half>(4.).in(si::volt).delta_from_zero() == -6.5 * si::volt);

// an integral conversion whose move to the new origin truncates needs a rounding policy, as 20 °C is 293.15 K;
// a unit that names its own origin accepts no point of an unrelated absolute origin
template<auto QP, auto U>
concept point_converts_to = requires { QP.in(U); };

template<auto QP, auto U>
concept point_readable_in = requires { QP.numerical_value_in(U); };

static_assert(!point_converts_to<point<deg_C>(20), K>);
static_assert(point_converts_to<point<deg_C>(20), si::milli<K>>);
static_assert(point<deg_C>(20).in(si::milli<K>).numerical_value_in(si::milli<K>) == 293'150);
static_assert(!point_readable_in<point<deg_C>(20), K>);
static_assert(!point_converts_to<point<offset_volt_half>(4), si::volt>);
static_assert(!point_readable_in<point<offset_volt_half>(4), si::volt>);
static_assert(!point_converts_to<point<ground_volt>(4), offset_volt>);
static_assert(!point_readable_in<point<ground_volt>(4), si::volt>);

// an integral point measured from a floating-point origin converts as the sum of the two does
inline constexpr struct minus_ten_volts_double final : relative_point_origin<point<si::milli<si::volt>>(-10'000.)> {
} minus_ten_volts_double;
inline constexpr struct offset_volt_double final : named_unit<"oVd", si::volt, minus_ten_volts_double> {
} offset_volt_double;

static_assert(is_of_type<point<offset_volt_double>(4).in(si::volt),
                         quantity_point<si::volt, default_point_origin(si::volt), double>>);
static_assert(point<offset_volt_double>(4).in(si::volt).delta_from_zero() == -6. * si::volt);

// an origin offset that is a whole number of the new unit converts without a rounding policy, also when the
// new unit is not an integer multiple of the unit the offset is stored in
inline constexpr struct two_thirds_volt final : named_unit<"V23", mag_ratio<2, 3> * si::volt> {
} two_thirds_volt;
inline constexpr struct minus_two_volts final : relative_point_origin<point<two_thirds_volt>(-3)> {
} minus_two_volts;
inline constexpr struct offset_volt_two final : named_unit<"oV2", si::volt, minus_two_volts> {
} offset_volt_two;

static_assert(point<offset_volt_two>(4).in(si::volt).delta_from_zero() == 2 * si::volt);

template<template<auto, auto, typename> typename QP>
concept invalid_unit_conversion = requires {
  requires !requires { QP<isq::height[m], mean_sea_level, int>(2000 * m).in(km); };  // truncating conversion
  requires !requires { QP<isq::height[m], mean_sea_level, int>(2 * m).in(s); };      // invalid unit
};
static_assert(invalid_unit_conversion<quantity_point>);

// numerical_value_in is available only at the default point origin; a custom origin has no unique
// numerical representation, so the raw value must be requested from an explicit origin instead.
template<auto Origin>
concept invalid_numerical_value_extraction = requires {
  requires !requires { (Origin + 2 * m).numerical_value_in(m); };
  requires !requires { (Origin + 2 * m).numerical_value_in(m, truncated); };
  // the explicit-origin path remains available
  requires requires { (Origin + 2 * m).delta_from(Origin).numerical_value_in(m); };
};
static_assert(invalid_numerical_value_extraction<mean_sea_level>);


/////////
// CTAD
/////////

static_assert(std::is_same_v<decltype(quantity_point{123 * m})::rep, int>);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{123 * m}.point_origin),
                             natural_point_origin_<kind_of<isq::length>>>);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{123 * m}.absolute_point_origin),
                             natural_point_origin_<kind_of<isq::length>>>);
static_assert(quantity_point{123 * m}.unit == si::metre);
static_assert(quantity_point{123 * m}.quantity_spec == kind_of<isq::length>);

static_assert(std::is_same_v<decltype(quantity_point{isq::height(123 * m)})::rep, int>);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{isq::height(123 * m)}.point_origin),
                             natural_point_origin_<isq::height>>);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{isq::height(123 * m)}.absolute_point_origin),
                             natural_point_origin_<isq::height>>);
static_assert(quantity_point{isq::height(123 * m)}.unit == si::metre);
static_assert(quantity_point{isq::height(123 * m)}.quantity_spec == isq::height);

static_assert(std::is_same_v<decltype(quantity_point{delta<deg_C>(20)})::rep, int>);
static_assert(
  std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{delta<deg_C>(20)}.point_origin), struct si::ice_point>);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{delta<deg_C>(20)}.absolute_point_origin),
                             struct si::absolute_zero>);
static_assert(quantity_point{delta<deg_C>(20)}.unit == si::degree_Celsius);
static_assert(quantity_point{delta<deg_C>(20)}.quantity_spec == kind_of<isq::thermodynamic_temperature>);

#if MP_UNITS_HOSTED
using namespace std::chrono_literals;
static_assert(std::is_same_v<decltype(quantity_point{sys_seconds{123s}})::rep, std::chrono::seconds::rep>);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{sys_seconds{123s}}.point_origin),
                             chrono_point_origin_<std::chrono::system_clock>>);
static_assert(std::is_same_v<MP_UNITS_NONCONST_TYPE(quantity_point{sys_seconds{123s}}.absolute_point_origin),
                             chrono_point_origin_<std::chrono::system_clock>>);
static_assert(quantity_point{sys_seconds{24h}}.unit == si::second);
static_assert(quantity_point{sys_seconds{24h}}.quantity_spec == kind_of<isq::time>);
static_assert(unit_for<decltype(quantity_point{sys_seconds{24h}})> == si::second);
static_assert(reference_for<decltype(quantity_point{sys_seconds{24h}})> == si::second);
static_assert(std::is_same_v<rep_for<decltype(quantity_point{sys_seconds{123s}})>, std::chrono::seconds::rep>);
#endif


////////////
// getters
////////////

constexpr quantity_point mean_sea_level_qp = mean_sea_level + 1 * m;
constexpr quantity_point my_mean_sea_level_qp = my_mean_sea_level + 1 * m;
constexpr quantity_point ground_level_qp = ground_level + 1 * m;
constexpr quantity_point my_ground_level_qp = my_ground_level + 1 * m;
constexpr quantity_point same_ground_level1_qp = same_ground_level1 + 1 * m;
constexpr quantity_point same_ground_level2_qp = same_ground_level2 + 1 * m;

static_assert(mean_sea_level_qp.quantity_ref_from(mean_sea_level) == 1 * m);
static_assert(mean_sea_level_qp.quantity_ref_from(my_mean_sea_level) == 1 * m);
static_assert(my_mean_sea_level_qp.quantity_ref_from(my_mean_sea_level) == 1 * m);
static_assert(my_mean_sea_level_qp.quantity_ref_from(mean_sea_level) == 1 * m);

static_assert(ground_level_qp.quantity_ref_from(ground_level) == 1 * m);
static_assert(ground_level_qp.quantity_ref_from(my_ground_level) == 1 * m);
static_assert(ground_level_qp.quantity_ref_from(same_ground_level1) == 1 * m);
static_assert(ground_level_qp.quantity_ref_from(same_ground_level2) == 1 * m);
static_assert(my_ground_level_qp.quantity_ref_from(my_ground_level) == 1 * m);
static_assert(my_ground_level_qp.quantity_ref_from(ground_level) == 1 * m);
static_assert(my_ground_level_qp.quantity_ref_from(same_ground_level1) == 1 * m);
static_assert(my_ground_level_qp.quantity_ref_from(same_ground_level2) == 1 * m);
static_assert(same_ground_level1_qp.quantity_ref_from(my_ground_level) == 1 * m);
static_assert(same_ground_level1_qp.quantity_ref_from(ground_level) == 1 * m);
static_assert(same_ground_level1_qp.quantity_ref_from(same_ground_level1) == 1 * m);
static_assert(same_ground_level1_qp.quantity_ref_from(same_ground_level2) == 1 * m);
static_assert(same_ground_level2_qp.quantity_ref_from(my_ground_level) == 1 * m);
static_assert(same_ground_level2_qp.quantity_ref_from(ground_level) == 1 * m);
static_assert(same_ground_level2_qp.quantity_ref_from(same_ground_level1) == 1 * m);
static_assert(same_ground_level2_qp.quantity_ref_from(same_ground_level2) == 1 * m);


////////////////////////
// assignment operator
////////////////////////

static_assert(([]() {
                const quantity_point l1{mean_sea_level + 1 * m};
                quantity_point l2{mean_sea_level + 2 * m};
                return l2 = l1;
              }())
                .delta_from(mean_sea_level) == 1 * m);
static_assert(([]() {
                const quantity_point l1{mean_sea_level + 1 * m};
                quantity_point l2{mean_sea_level + 2 * m};
                return l2 = l1;
              }())
                .delta_from(mean_sea_level) == 1 * m);
static_assert(([]() {
                quantity_point l1{mean_sea_level + 1 * m}, l2{mean_sea_level + 2 * m};
                return l2 = std::move(l1);  // NOLINT(*-move-const-arg)
              }())
                .delta_from(mean_sea_level) == 1 * m);


////////////////////
// unary operators
////////////////////

static_assert([](auto v) {
  auto vv = v++;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(v, vv);
}(mean_sea_level + 123 * m) == std::pair(mean_sea_level + 124 * m, quantity_point(mean_sea_level + 123 * m)));
static_assert([](auto v) {
  auto vv = ++v;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(v, vv);
}(mean_sea_level + 123 * m) == std::pair(mean_sea_level + 124 * m, mean_sea_level + 124 * m));
static_assert([](auto v) {
  auto vv = v--;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(v, vv);
}(mean_sea_level + 123 * m) == std::pair(mean_sea_level + 122 * m, mean_sea_level + 123 * m));
static_assert([](auto v) {
  auto vv = --v;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(v, vv);
}(mean_sea_level + 123 * m) == std::pair(mean_sea_level + 122 * m, mean_sea_level + 122 * m));


////////////////////////
// compound assignment
////////////////////////

// same type
static_assert(
  [qp = mean_sea_level + 1 * m]() mutable { return qp += 1 * m; }().delta_from(mean_sea_level).numerical_value_in(m) ==
  2);
static_assert(
  [qp = mean_sea_level + 2 * m]() mutable { return qp -= 1 * m; }().delta_from(mean_sea_level).numerical_value_in(m) ==
  1);

// different types
static_assert([qp = mean_sea_level + 2.5 * m]() mutable { return qp += 3 * m; }()
                .delta_from(mean_sea_level)
                .numerical_value_in(m) == 5.5);
static_assert([qp = mean_sea_level + 123 * m]() mutable { return qp += 1 * km; }()
                .delta_from(mean_sea_level)
                .numerical_value_in(m) == 1123);
static_assert([qp = mean_sea_level + 1. * km]() mutable { return qp += 500 * m; }()
                .delta_from(mean_sea_level)
                .numerical_value_in(km) == 1.5);
static_assert([qp = mean_sea_level + 5.5 * m]() mutable { return qp -= 3 * m; }()
                .delta_from(mean_sea_level)
                .numerical_value_in(m) == 2.5);
static_assert([qp = mean_sea_level + 1123 * m]() mutable { return qp -= 1 * km; }()
                .delta_from(mean_sea_level)
                .numerical_value_in(m) == 123);


template<template<auto, auto, typename> typename QP>
concept invalid_compound_assignments = requires() {
  // truncating not allowed
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l += 2.5 * m; };
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l -= 2.5 * m; };
  requires !requires(QP<isq::height[km], mean_sea_level, int> l) { l += 2 * isq::height[m]; };
  requires !requires(QP<isq::height[km], mean_sea_level, int> l) { l -= 2 * isq::height[m]; };

  // only quantities can be added or subtracted
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l += 2; };
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l -= 2; };

  // no unit constants
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l += m; };
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l -= m; };

  // only quantities implicitly convertible to the point's quantity
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l += 2 * isq::length[m]; };
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l -= 2 * isq::length[m]; };
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l += 2 * isq::width[m]; };
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l += 2 * s; };

  // points cannot be scaled
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l *= 2; };
  requires !requires(QP<isq::height[m], mean_sea_level, int> l) { l /= 2; };
};
static_assert(invalid_compound_assignments<quantity_point>);

template<auto Origin, auto OtherOrigin>
concept invalid_origin_queries = requires {
  requires !requires { (Origin + 2 * isq::height[m]).delta_from_zero(); };  // not the natural origin
  requires !requires { quantity_point<isq::height[m], Origin>::zero(); };
  requires !requires { (Origin + 2 * isq::height[m]).delta_from(OtherOrigin); };  // unrelated origin
  requires !requires { (Origin + 2 * isq::height[m]).delta_from(zeroth_length); };
};
static_assert(invalid_origin_queries<mean_sea_level, other_absolute_level>);

template<auto QP>
concept invalid_point_scaling = requires {
  requires !requires { QP * 2; };
  requires !requires { 2 * QP; };
  requires !requires { QP / 2; };
  requires !requires { QP * QP; };
  requires !requires { QP / QP; };
};
static_assert(invalid_point_scaling<mean_sea_level + 2 * isq::height[m]>);


////////////////////
// binary operators
////////////////////

template<template<auto, auto, typename> typename QP, auto Origin, auto OtherOrigin>
concept invalid_binary_operations = requires {
  // can't add two quantity points
  requires !requires {
    QP<isq::height[m], mean_sea_level, int>(1 * m) + QP<isq::height[m], mean_sea_level, int>(1 * m);
  };
  requires !requires { mean_sea_level + QP<isq::height[m], mean_sea_level, int>(1 * m); };
  requires !requires { QP<isq::height[m], mean_sea_level, int>(1 * m) + mean_sea_level; };
  requires !requires { Origin + Origin; };

  // can't add more generic quantity (violates point_origin quantity_spec)
  requires !requires { QP<si::metre, mean_sea_level, int>(1 * m) + isq::length(1 * m); };
  requires !requires { isq::length(1 * m) + QP<si::metre, mean_sea_level, int>(1 * m); };
  requires !requires { QP<isq::height[m], mean_sea_level, int>(1 * m) + isq::length(1 * m); };
  requires !requires { isq::length(1 * m) + QP<isq::height[m], mean_sea_level, int>(1 * m); };
  requires !requires { QP<si::metre, natural_point_origin<isq::height>, int>(1 * m) + isq::length(1 * m); };
  requires !requires { isq::length(1 * m) + QP<si::metre, natural_point_origin<isq::height>, int>(1 * m); };
  requires !requires { QP<isq::height[m], natural_point_origin<isq::height>, int>(1 * m) + isq::length(1 * m); };
  requires !requires { isq::length(1 * m) + QP<isq::height[m], natural_point_origin<isq::height>, int>(1 * m); };
  requires !requires { Origin + isq::length(1 * m); };
  requires !requires { isq::length(1 * m) + Origin; };

  // can't subtract more generic quantity (violates point_origin quantity_spec)
  requires !requires { QP<si::metre, mean_sea_level, int>(1 * m) - isq::length(1 * m); };
  requires !requires { QP<isq::height[m], mean_sea_level, int>(1 * m) - isq::length(1 * m); };
  requires !requires { QP<si::metre, natural_point_origin<isq::height>, int>(1 * m) - isq::length(1 * m); };
  requires !requires { QP<isq::height[m], natural_point_origin<isq::height>, int>(1 * m) - isq::length(1 * m); };
  requires !requires {
    QP<isq::height[m] / isq::duration[s], natural_point_origin<isq::height / isq::duration>, int>(
      10 * isq::height[m] / (2 * isq::duration[s])) +
      5 * isq::speed[m / s];
  };
  requires !requires {
    5 * isq::speed[m / s] +
      QP<isq::height[m] / isq::duration[s], natural_point_origin<isq::height / isq::duration>, int>(
        10 * isq::height[m] / (2 * isq::duration[s]));
  };
  requires !requires {
    QP<isq::height[m] / isq::duration[s], natural_point_origin<isq::height / isq::duration>, int>(
      10 * isq::height[m] / (2 * isq::duration[s])) -
      5 * isq::speed[m / s];
  };
  requires !requires { Origin - isq::length(1 * m); };

  // quantity point can't be subtracted from a quantity
  requires !requires { 1 * m - QP<si::metre, mean_sea_level, int>(1 * m); };
  requires !requires { 1 * m - Origin; };

  // no crossdimensional addition and subtraction
  requires !requires { QP<si::metre, mean_sea_level, int>(1 * m) + 1 * s; };
  requires !requires { QP<si::metre, mean_sea_level, int>(1 * m) - 1 * s; };
  requires !requires { Origin + 1 * s; };
  requires !requires { Origin - 1 * s; };

  // can't subtract two quantity points of incompatible origins
  requires !requires {
    QP<isq::height[m], mean_sea_level, int>(1 * m) - QP<isq::height[m], other_absolute_level, int>(1 * m);
  };
  requires !requires {
    QP<isq::height[m], other_absolute_level, int>(1 * m) - QP<isq::height[m], mean_sea_level, int>(1 * m);
  };
  requires !requires { mean_sea_level - QP<isq::height[m], other_absolute_level, int>(1 * m); };
  requires !requires { QP<isq::height[m], mean_sea_level, int>(1 * m) - other_absolute_level; };
  requires !requires { QP<isq::height[m], mean_sea_level, int>(1 * m) - quantity_point{1 * m}; };
  requires !requires { quantity_point{1 * m} - QP<isq::height[m], mean_sea_level, int>(1 * m); };
  requires !requires {
    QP<isq::width[m], natural_point_origin<isq::width>, int>(1 * m) - quantity_point{isq::height(1 * m)};
  };
  requires !requires {
    quantity_point{isq::height(1 * m)} - QP<isq::width[m], natural_point_origin<isq::width>, int>(1 * m);
  };
  requires !requires {
    QP<isq::width[m], natural_point_origin<isq::width>, int>(1 * m) - quantity_point{isq::length(1 * m)};
  };
  requires !requires {
    quantity_point{isq::length(1 * m)} - QP<isq::width[m], natural_point_origin<isq::width>, int>(1 * m);
  };
  requires !requires {
    quantity_point{10 * isq::height[m] / (2 * isq::duration[s])} -
      QP<isq::speed[m / s], natural_point_origin<isq::speed>, int>(5 * isq::speed[m / s]);
  };
  requires !requires {
    QP<isq::speed[m / s], natural_point_origin<isq::speed>, int>(5 * isq::speed[m / s]) -
      quantity_point{10 * isq::height[m] / (2 * isq::duration[s])};
  };

  // cant'subtract two unrelated points
  requires !requires { Origin - OtherOrigin; };

  // cant'subtract the same point as we do not know the unit for the resulting quantity
  requires !requires { Origin - Origin; };

  // unit constants
  requires !requires { QP<si::metre, mean_sea_level, int>(1) + m; };
  requires !requires { QP<si::metre, mean_sea_level, int>(1) - m; };
  requires !requires { Origin + m; };
  requires !requires { Origin - m; };
  requires !requires { m + QP<si::metre, mean_sea_level, int>(1); };
  requires !requires { m - QP<si::metre, mean_sea_level, int>(1); };
  requires !requires { m + Origin; };
  requires !requires { m - Origin; };
};
static_assert(invalid_binary_operations<quantity_point, mean_sea_level, other_absolute_level>);

// same representation type
static_assert(is_of_type<(mean_sea_level + 1 * m) + 1 * m, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) + 1 * km, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) + 1 * m, quantity_point<si::metre, mean_sea_level, int>>);

static_assert(
  is_of_type<(mean_sea_level + 1 * m) + isq::height(1 * m), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + 1 * m) + isq::height(1 * km), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + 1 * km) + isq::height(1 * m), quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * m)) + 1 * m, quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * m)) + 1 * km, quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * km)) + 1 * m, quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(is_of_type<(mean_sea_level + isq::height(1 * m)) + isq::height(1 * m),
                         quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + isq::height(1 * m)) + isq::height(1 * km),
                         quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + isq::height(1 * km)) + isq::height(1 * m),
                         quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(is_of_type<1 * m + (mean_sea_level + 1 * m), quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<1 * m + (mean_sea_level + 1 * km), quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<1 * km + (mean_sea_level + 1 * m), quantity_point<si::metre, mean_sea_level, int>>);

static_assert(
  is_of_type<1 * m + (mean_sea_level + isq::height(1 * m)), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<1 * m + (mean_sea_level + isq::height(1 * km)), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<1 * km + (mean_sea_level + isq::height(1 * m)), quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(
  is_of_type<isq::height(1 * m) + (mean_sea_level + 1 * m), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<isq::height(1 * m) + (mean_sea_level + 1 * km), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<isq::height(1 * km) + (mean_sea_level + 1 * m), quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(is_of_type<isq::height(1 * m) + (mean_sea_level + isq::height(1 * m)),
                         quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(is_of_type<isq::height(1 * m) + (mean_sea_level + isq::height(1 * km)),
                         quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(is_of_type<isq::height(1 * km) + (mean_sea_level + isq::height(1 * m)),
                         quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(is_of_type<mean_sea_level + 1 * m, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<mean_sea_level + 1 * km, quantity_point<si::kilo<si::metre>, mean_sea_level, int>>);
static_assert(is_of_type<mean_sea_level + isq::height(1 * m), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<mean_sea_level + special_height(1 * m), quantity_point<special_height[si::metre], mean_sea_level, int>>);
static_assert(is_of_type<mean_sea_level + special_height(1 * km),
                         quantity_point<special_height[si::kilo<si::metre>], mean_sea_level, int>>);
static_assert(is_of_type<1 * m + mean_sea_level, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<1 * km + mean_sea_level, quantity_point<si::kilo<si::metre>, mean_sea_level, int>>);
static_assert(is_of_type<isq::height(1 * m) + mean_sea_level, quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<special_height(1 * m) + mean_sea_level, quantity_point<special_height[si::metre], mean_sea_level, int>>);
static_assert(is_of_type<special_height(1 * km) + mean_sea_level,
                         quantity_point<special_height[si::kilo<si::metre>], mean_sea_level, int>>);

static_assert(is_of_type<ground_level + 1 * m, quantity_point<si::metre, ground_level, int>>);
static_assert(is_of_type<ground_level + 1 * km, quantity_point<si::kilo<si::metre>, ground_level, int>>);
static_assert(is_of_type<1 * m + ground_level, quantity_point<si::metre, ground_level, int>>);
static_assert(is_of_type<1 * km + ground_level, quantity_point<si::kilo<si::metre>, ground_level, int>>);

static_assert(is_of_type<(mean_sea_level + 1 * m) - 1 * m, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) - 1 * m, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - 1 * km, quantity_point<si::metre, mean_sea_level, int>>);

static_assert(
  is_of_type<(mean_sea_level + 1 * m) - isq::height(1 * m), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + 1 * m) - isq::height(1 * km), quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + 1 * km) - isq::height(1 * m), quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * m)) - 1 * m, quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * m)) - 1 * km, quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * km)) - 1 * m, quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(is_of_type<(mean_sea_level + isq::height(1 * m)) - isq::height(1 * m),
                         quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + isq::height(1 * m)) - isq::height(1 * km),
                         quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + isq::height(1 * km)) - isq::height(1 * m),
                         quantity_point<isq::height[m], mean_sea_level, int>>);

static_assert(is_of_type<mean_sea_level - 1 * m, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<mean_sea_level - 1 * km, quantity_point<si::kilo<si::metre>, mean_sea_level, int>>);
static_assert(
  is_of_type<mean_sea_level - special_height(1 * m), quantity_point<special_height[si::metre], mean_sea_level, int>>);
static_assert(is_of_type<mean_sea_level - special_height(1 * km),
                         quantity_point<special_height[si::kilo<si::metre>], mean_sea_level, int>>);

static_assert(is_of_type<ground_level - 1 * m, quantity_point<si::metre, ground_level, int>>);
static_assert(is_of_type<ground_level - 1 * km, quantity_point<si::kilo<si::metre>, ground_level, int>>);

static_assert(is_of_type<(mean_sea_level + 1 * m) - (mean_sea_level + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) - (mean_sea_level + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - (mean_sea_level + 1 * km), quantity<si::metre, int>>);

static_assert(
  is_of_type<(mean_sea_level + 1 * m) - (mean_sea_level + isq::height(1 * m)), quantity<isq::height[m], int>>);
static_assert(
  is_of_type<(mean_sea_level + 1 * m) - (mean_sea_level + isq::height(1 * km)), quantity<isq::height[m], int>>);
static_assert(
  is_of_type<(mean_sea_level + 1 * km) - (mean_sea_level + isq::height(1 * m)), quantity<isq::height[m], int>>);

static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * m)) - (mean_sea_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * m)) - (mean_sea_level + 1 * km), quantity<isq::height[m], int>>);
static_assert(
  is_of_type<(mean_sea_level + isq::height(1 * km)) - (mean_sea_level + 1 * m), quantity<isq::height[m], int>>);

static_assert(is_of_type<(mean_sea_level + isq::height(1 * m)) - (mean_sea_level + isq::height(1 * m)),
                         quantity<isq::height[m], int>>);
static_assert(is_of_type<(mean_sea_level + isq::height(1 * m)) - (mean_sea_level + isq::height(1 * km)),
                         quantity<isq::height[m], int>>);
static_assert(is_of_type<(mean_sea_level + isq::height(1 * km)) - (mean_sea_level + isq::height(1 * m)),
                         quantity<isq::height[m], int>>);

static_assert(is_of_type<(mean_sea_level + 1 * m) - (mean_sea_level + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<(ground_level + 1 * m) - (ground_level + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<(tower_peak + 1 * m) - (tower_peak + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - (ground_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(ground_level + 1 * m) - (mean_sea_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(tower_peak + 1 * m) - (ground_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(ground_level + 1 * m) - (tower_peak + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(tower_peak + 1 * m) - (mean_sea_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - (tower_peak + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(other_ground_level + 1 * m) - (ground_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(ground_level + 1 * m) - (other_ground_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(other_ground_level + 1 * m) - (tower_peak + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<(tower_peak + 1 * m) - (other_ground_level + 1 * m), quantity<isq::height[m], int>>);

static_assert(is_of_type<mean_sea_level - (mean_sea_level + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<mean_sea_level - (mean_sea_level + 1 * km), quantity<si::kilo<si::metre>, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - mean_sea_level, quantity<si::metre, int>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) - mean_sea_level, quantity<si::kilo<si::metre>, int>>);

static_assert(is_of_type<ground_level - (ground_level + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<ground_level - (ground_level + 1 * km), quantity<si::kilo<si::metre>, int>>);
static_assert(is_of_type<(ground_level + 1 * m) - ground_level, quantity<si::metre, int>>);
static_assert(is_of_type<(ground_level + 1 * km) - ground_level, quantity<si::kilo<si::metre>, int>>);

static_assert(is_of_type<mean_sea_level - (ground_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<mean_sea_level - (ground_level + 1 * km), quantity<isq::height[m], int>>);
static_assert(is_of_type<(ground_level + 1 * m) - mean_sea_level, quantity<isq::height[m], int>>);
static_assert(is_of_type<(ground_level + 1 * km) - mean_sea_level, quantity<isq::height[m], int>>);

static_assert(is_of_type<ground_level - (mean_sea_level + 1 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<ground_level - (mean_sea_level + 1 * km), quantity<isq::height[m], int>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - ground_level, quantity<isq::height[m], int>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) - ground_level, quantity<isq::height[m], int>>);

static_assert(is_of_type<ground_level - ground_level, quantity<isq::height[m], int>>);
static_assert(is_of_type<mean_sea_level - ground_level, quantity<isq::height[m], int>>);
static_assert(is_of_type<ground_level - mean_sea_level, quantity<isq::height[m], int>>);
static_assert(is_of_type<ground_level - tower_peak, quantity<isq::height[m], int>>);
static_assert(is_of_type<tower_peak - ground_level, quantity<isq::height[m], int>>);

static_assert(is_of_type<(1 * m + mean_sea_level) - (1 * m + ground_level), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + ground_level) - (1 * m + mean_sea_level), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + tower_peak) - (1 * m + ground_level), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + ground_level) - (1 * m + tower_peak), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + tower_peak) - (1 * m + mean_sea_level), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + mean_sea_level) - (1 * m + tower_peak), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + other_ground_level) - (1 * m + ground_level), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + ground_level) - (1 * m + other_ground_level), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + other_ground_level) - (1 * m + tower_peak), quantity<isq::height[m], int>>);
static_assert(is_of_type<(1 * m + tower_peak) - (1 * m + other_ground_level), quantity<isq::height[m], int>>);

// origin displacement is re-expressed in its coarsest exact unit (a sub-multiple of the coherent
// unit) rather than in the unit the origin happens to be stored in. This keeps point differences
// from being forced down to needlessly fine units (see GH #714).
// `si::ice_point` is stored as `273150 mK`, but its displacement from `si::absolute_zero` is exactly
// `5463 / 20` K, so it is reported in `1/20 K` instead of `mK`.
static_assert(si::ice_point - si::absolute_zero == delta<si::milli<si::kelvin>>(273'150));
static_assert((si::ice_point - si::absolute_zero).unit == mag_ratio<1, 20> * si::kelvin);
static_assert((si::ice_point - si::absolute_zero).numerical_value_in(mag_ratio<1, 20> * si::kelvin) == 5463);
static_assert((usc::fahrenheit_zero - si::ice_point).unit == mag_ratio<1, 9> * si::kelvin);
// the differences of the zeros of the temperature scales use their most efficient units (#714), and a point
// minus an origin is the same as the point minus the point at zero from that origin
static_assert((point<deg_C>(0) - point<K>(0)).unit == mag_ratio<1, 20> * si::kelvin);
static_assert((point<deg_C>(0) - point<K>(0)).numerical_value_in(mag_ratio<1, 20> * si::kelvin) == 5463);
static_assert((point<deg_C>(0) - si::absolute_zero).unit == mag_ratio<1, 20> * si::kelvin);
static_assert((point<deg_C>(0) - point<deg_F>(0)).unit == mag_ratio<1, 9> * si::kelvin);
static_assert((point<deg_C>(0) - point<deg_F>(0)).numerical_value_in(mag_ratio<1, 9> * si::kelvin) == 160);
static_assert((point<deg_C>(0) - usc::fahrenheit_zero).unit == mag_ratio<1, 9> * si::kelvin);
static_assert((point<deg_F>(0) - point<K>(0)).unit == mag_ratio<1, 180> * si::kelvin);
static_assert((point<deg_F>(0) - point<K>(0)).numerical_value_in(mag_ratio<1, 180> * si::kelvin) == 45967);
static_assert((point<deg_F>(0) - si::absolute_zero).unit == mag_ratio<1, 180> * si::kelvin);
static_assert((point<deg_F>(0) - point<deg_C>(0)).unit == mag_ratio<1, 9> * si::kelvin);
static_assert((point<deg_F>(0) - si::ice_point).unit == mag_ratio<1, 9> * si::kelvin);
static_assert((point<deg_F>(0) - si::ice_point).numerical_value_in(mag_ratio<1, 9> * si::kelvin) == -160);
// an origin offset is measured along the definitions of the origins, from the nearest origin they share, so the
// `mK` the ice point is stored in takes no part between two origins defined relative to it
inline constexpr struct one_fahrenheit_up final : relative_point_origin<si::ice_point + delta<deg_F>(1)> {
} one_fahrenheit_up;
inline constexpr struct three_fahrenheit_up final : relative_point_origin<one_fahrenheit_up + delta<deg_F>(2)> {
} three_fahrenheit_up;
static_assert((one_fahrenheit_up - si::ice_point).unit == deg_F);
static_assert((three_fahrenheit_up - si::ice_point).unit == deg_F);
static_assert((three_fahrenheit_up - si::ice_point).numerical_value_in(deg_F) == 3);
static_assert((three_fahrenheit_up - one_fahrenheit_up).unit == deg_F);
static_assert(((si::ice_point + delta<deg_F>(10)) - one_fahrenheit_up).unit == deg_F);
static_assert(((si::ice_point + delta<deg_F>(10)) - one_fahrenheit_up).numerical_value_in(deg_F) == 9);
static_assert(((three_fahrenheit_up + delta<deg_F>(1)) - (one_fahrenheit_up + delta<deg_F>(1))).unit == deg_F);
// each stored delta on the path is re-expressed before the deltas are added, so a large integral offset
// is not summed in the finest unit on the path, where it would overflow
inline constexpr struct hot_level final :
    relative_point_origin<si::absolute_zero + delta<si::milli<si::kelvin>>(1'000'000'000)> {
} hot_level;
inline constexpr struct hot_fahrenheit_level final : relative_point_origin<hot_level + delta<deg_F>(1)> {
} hot_fahrenheit_level;
static_assert(utility::equivalent((hot_fahrenheit_level - si::absolute_zero).unit, mag_ratio<1, 9>* si::kelvin));
static_assert((hot_fahrenheit_level - si::absolute_zero).numerical_value_in(mag_ratio<1, 9> * si::kelvin) == 9'000'005);
// so a point measured from an origin relative to the ice point converts to a point of the ice point
inline constexpr struct five_degrees final : relative_point_origin<point<deg_C>(5)> {
} five_degrees;
static_assert(((five_degrees + delta<deg_C>(20)) - si::ice_point).unit == deg_C);
static_assert(std::convertible_to<quantity_point<deg_C, five_degrees, int>, quantity_point<deg_C, si::ice_point, int>>);
static_assert(quantity_point<deg_C, si::ice_point, int>(five_degrees + delta<deg_C>(20)).delta_from_zero() ==
              delta<deg_C>(25));
// a displacement that is already an integer number of the coherent unit keeps that unit untouched
static_assert(is_of_type<mean_sea_level - ground_level, quantity<isq::height[m], int>>);
static_assert((mean_sea_level - ground_level).numerical_value_in(m) == -42);
// a displacement stored in a named unit that already is the coarsest one keeps that named unit
// instead of the scaled unit of the same magnitude (`cm` rather than `(1/100 m)`)
inline constexpr struct rhine_reference final : relative_point_origin<mean_sea_level - 27 * cm> {
} rhine_reference;
static_assert(is_of_type<rhine_reference - mean_sea_level, quantity<si::centi<si::metre>, int>>);
static_assert((rhine_reference - mean_sea_level).numerical_value_in(cm) == -27);
static_assert(((mean_sea_level + 330 * m) - (rhine_reference + 300 * m)).unit == si::centi<si::metre>);
static_assert(((mean_sea_level + 330 * m) - (rhine_reference + 300 * m)).numerical_value_in(cm) == 3027);
// a displacement stored in a unit coarser than the reference unit of its canonical form keeps it (`km`
// rather than `m`, and `V` rather than the gram-based reference unit of a volt)
inline constexpr struct three_km_level final : relative_point_origin<mean_sea_level + 3 * km> {
} three_km_level;
static_assert(is_of_type<three_km_level - mean_sea_level, quantity<si::kilo<si::metre>, int>>);
static_assert((three_km_level - mean_sea_level).numerical_value_in(km) == 3);
inline constexpr struct zero_potential final : absolute_point_origin<isq::electric_potential> {
} zero_potential;
inline constexpr struct five_volt_level final : relative_point_origin<zero_potential + 5 * V> {
} five_volt_level;
static_assert((five_volt_level - zero_potential).unit == V);
static_assert((five_volt_level - zero_potential).numerical_value_in(V) == 5);
// a point converts to a point of another origin only when its delta from that origin converts, and that
// delta has the common unit and representation type of the point and of the displacement of the origins
inline constexpr struct half_metre_level final : relative_point_origin<mean_sea_level + 0.5 * isq::height[m]> {
} half_metre_level;
static_assert(!std::constructible_from<quantity_point<isq::height[m], mean_sea_level, int>,
                                       quantity_point<isq::height[m], half_metre_level, int>>);
static_assert(std::convertible_to<quantity_point<isq::height[m], half_metre_level, int>,
                                  quantity_point<isq::height[m], mean_sea_level, double>>);
static_assert(!std::constructible_from<quantity_point<si::kelvin, si::absolute_zero, int>,
                                       quantity_point<si::degree_Celsius, si::ice_point, int>>);
static_assert(std::convertible_to<quantity_point<si::degree_Celsius, si::ice_point, int>,
                                  quantity_point<si::kelvin, si::absolute_zero, double>>);
// whether the conversion is implicit depends on the specification of the point, not of the displacement
inline constexpr struct dead_sea_level final : relative_point_origin<mean_sea_level + (-430) * isq::altitude[m]> {
} dead_sea_level;
static_assert(std::convertible_to<quantity_point<isq::height[m], dead_sea_level, int>,
                                  quantity_point<isq::height[m], mean_sea_level, int>>);
static_assert(quantity_point<isq::height[m], mean_sea_level, int>(
                quantity_point<isq::height[m], dead_sea_level, int>(500 * isq::height[m], dead_sea_level))
                .delta_from(mean_sea_level) == 70 * isq::height[m]);
// a displacement whose coarsest exact unit is not a multiple of its own unit keeps its own unit, so that a
// difference of two inch points across it stays in inches (`127 mm` would make it `1/5000 m`)
inline constexpr struct five_inch_level final : relative_point_origin<mean_sea_level + 5 * in> {
} five_inch_level;
static_assert((five_inch_level - mean_sea_level).unit == in);
static_assert(((five_inch_level + 1 * in) - (mean_sea_level + 1 * in)).unit == in);
static_assert(((five_inch_level + 1 * in) - (mean_sea_level + 1 * in)).numerical_value_in(in) == 5);
// a displacement in a unit scaled by an irrational factor has no exact integral unit, so it is kept as stored
inline constexpr struct zero_angle final : absolute_point_origin<isq::angular_measure> {
} zero_angle;
inline constexpr struct right_angle final : relative_point_origin<zero_angle + 90 * non_si::degree> {
} right_angle;
static_assert((right_angle - zero_angle).unit == non_si::degree);
static_assert((right_angle - zero_angle).numerical_value_in(non_si::degree) == 90);
// an origin offset is computed exactly: a value that its representation type can't hold makes the expression
// ill-formed instead of wrapping, and one that it can hold is right even where a step of the library's
// arithmetic would leave that type
inline constexpr struct billion_inch_level final : relative_point_origin<mean_sea_level + 1'000'000'000 * in> {
} billion_inch_level;
inline constexpr struct billion_inch_cm_level final : relative_point_origin<billion_inch_level + 1 * cm> {
} billion_inch_cm_level;
inline constexpr struct half_billion_inch_level final : relative_point_origin<mean_sea_level + 500'000'000 * in> {
} half_billion_inch_level;
inline constexpr struct half_billion_inch_cm_level final : relative_point_origin<half_billion_inch_level + 1 * cm> {
} half_billion_inch_cm_level;
static_assert((billion_inch_level - mean_sea_level).numerical_value_in(in) == 1'000'000'000);
template<auto Origin, auto OtherOrigin>
concept unrepresentable_origin_offset_from = !requires { Origin - OtherOrigin; };
template<auto Origin, auto OtherOrigin>
concept unrepresentable_origin_offset = requires {
  requires !requires { Origin - OtherOrigin; };
  requires !requires { OtherOrigin - Origin; };
};
// `1'000'000'000 in + 1 cm` is `2'540'000'001 cm`
static_assert(unrepresentable_origin_offset<billion_inch_cm_level, mean_sea_level>);
// `500'000'000 in + 1 cm` is `1'270'000'001 cm`, although its value in the `1/5000 m` of `in` and `cm` is not an `int`
static_assert(std::same_as<decltype(half_billion_inch_cm_level - mean_sea_level)::rep, int>);
static_assert(utility::equivalent((half_billion_inch_cm_level - mean_sea_level).unit, cm));
static_assert((half_billion_inch_cm_level - mean_sea_level).numerical_value_in(cm) == 1'270'000'001);
static_assert((mean_sea_level - half_billion_inch_cm_level).numerical_value_in(cm) == -1'270'000'001);
// the offset is converted to the unit of a point difference, whose representation type has to hold it there too
inline constexpr struct two_thousand_km_level final : relative_point_origin<mean_sea_level + 2'000 * km> {
} two_thousand_km_level;
inline constexpr struct three_thousand_km_level final : relative_point_origin<mean_sea_level + 3'000 * km> {
} three_thousand_km_level;
static_assert((quantity_point<isq::altitude[mm], two_thousand_km_level, int>{} -
               quantity_point<isq::altitude[mm], mean_sea_level, int>{})
                .numerical_value_in(mm) == 2'000'000'000);
static_assert((quantity_point<isq::altitude[m], three_thousand_km_level, int>{} -
               quantity_point<isq::altitude[m], mean_sea_level, int>{})
                .numerical_value_in(m) == 3'000'000);
static_assert((quantity_point<isq::altitude[mm], three_thousand_km_level, std::int64_t>{} - mean_sea_level)
                .numerical_value_in(mm) == 3'000'000'000);
template<typename QP, auto OtherOrigin>
concept unrepresentable_point_offset =
  requires(const QP& qp, const quantity_point<QP::reference, OtherOrigin, typename QP::rep>& other) {
    requires !requires { qp - other; };
    requires !requires { other - qp; };
    requires !requires { qp - OtherOrigin; };
    requires !requires { OtherOrigin - qp; };
    requires !requires { qp.delta_from(OtherOrigin); };
    requires !requires { qp.delta_from(other); };
    requires !requires { qp.point_for(OtherOrigin); };
    requires !requires { qp == other; };
    requires !std::constructible_from<quantity_point<QP::reference, OtherOrigin, typename QP::rep>, QP>;
  };
// `3'000 km` is `3'000'000'000 mm`
static_assert(
  unrepresentable_point_offset<quantity_point<isq::altitude[mm], three_thousand_km_level, int>, mean_sea_level>);
static_assert(unrepresentable_point_offset<
              quantity_point<isq::altitude[mm], three_thousand_km_level, utility::constrained<int>>, mean_sea_level>);
// origins are compared by their exact offsets: `1 mm + 4'294'967 m` is `-295 mm` in a 32-bit `int` of `mm`
inline constexpr struct one_mm_level final : relative_point_origin<mean_sea_level + 1 * mm> {
} one_mm_level;
inline constexpr struct four_thousand_km_level final : relative_point_origin<one_mm_level + 4'294'967 * m> {
} four_thousand_km_level;
inline constexpr struct below_sea_level final : relative_point_origin<mean_sea_level + (-295) * mm> {
} below_sea_level;
inline constexpr struct four_thousand_km_level_in_mm final :
    relative_point_origin<mean_sea_level + std::int64_t{4'294'967'001} * mm> {
} four_thousand_km_level_in_mm;
static_assert(four_thousand_km_level != below_sea_level);
static_assert(four_thousand_km_level == four_thousand_km_level_in_mm);
// the deprecated `quantity_from` is constrained like `delta_from`
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
template<typename QP, auto OtherOrigin>
concept unrepresentable_point_offset_from =
  requires(const QP& qp, const quantity_point<QP::reference, OtherOrigin, typename QP::rep>& other) {
    requires !requires { qp.quantity_from(other); };
  };
static_assert(
  unrepresentable_point_offset_from<quantity_point<isq::altitude[mm], three_thousand_km_level, int>, mean_sea_level>);
MP_UNITS_DIAGNOSTIC_POP
// the exact sum is formed in the order of the deltas, so `5e18 m + 5e18 m - 5e18 m` is rejected although it is
// `5e18 m`, and the origins still compare equal by their stored deltas
inline constexpr struct far_below_level final :
    relative_point_origin<mean_sea_level + std::int64_t{-5'000'000'000'000'000'000} * m> {
} far_below_level;
inline constexpr struct back_at_sea_level final :
    relative_point_origin<far_below_level + std::int64_t{5'000'000'000'000'000'000} * m> {
} back_at_sea_level;
inline constexpr struct far_above_level final :
    relative_point_origin<back_at_sea_level + std::int64_t{5'000'000'000'000'000'000} * m> {
} far_above_level;
inline constexpr struct far_above_level_direct final :
    relative_point_origin<mean_sea_level + std::int64_t{5'000'000'000'000'000'000} * m> {
} far_above_level_direct;
static_assert(unrepresentable_origin_offset<far_above_level, mean_sea_level>);
static_assert(far_above_level == far_above_level_direct);
// origins whose offsets leave `std::intmax_t` are compared by their stored deltas
inline constexpr struct beyond_intmax_level final :
    relative_point_origin<mean_sea_level + std::uint64_t{10'000'000'000'000'000'000u} * m> {
} beyond_intmax_level;
inline constexpr struct beyond_intmax_level2 final :
    relative_point_origin<mean_sea_level + std::uint64_t{10'000'000'000'000'000'000u} * m> {
} beyond_intmax_level2;
static_assert(beyond_intmax_level == beyond_intmax_level2);
// a point difference whose offset leaves `std::intmax_t` is rejected by a constraint, not a hard error in `==`
inline constexpr struct far_km_level final :
    relative_point_origin<mean_sea_level + std::int64_t{10'000'000'000'000'000} * km> {
} far_km_level;
inline constexpr struct far_km_level_in_m final :
    relative_point_origin<quantity_point<isq::altitude[m], far_km_level, std::int64_t>{std::int64_t{0} * m,
                                                                                       far_km_level}> {
} far_km_level_in_m;
inline constexpr struct far_km_level_direct final :
    relative_point_origin<mean_sea_level + std::int64_t{10'000'000'000'000'000} * km> {
} far_km_level_direct;
static_assert(unrepresentable_point_offset<quantity_point<isq::altitude[km], far_km_level_in_m, std::int64_t>,
                                           far_km_level_direct>);
// zero offsets are equal whatever the ratio of their units
inline constexpr struct zero_degree_angle final :
    relative_point_origin<quantity_point<isq::angular_measure[non_si::degree], zero_angle, int>{0 * non_si::degree,
                                                                                                zero_angle}> {
} zero_degree_angle;
inline constexpr struct zero_radian_angle final :
    relative_point_origin<quantity_point<isq::angular_measure[si::radian], zero_angle, int>{0 * si::radian,
                                                                                            zero_angle}> {
} zero_radian_angle;
static_assert(zero_degree_angle == zero_radian_angle);
// a negative offset doesn't fit an unsigned representation type
inline constexpr struct ten_m_level final :
    relative_point_origin<quantity_point<isq::altitude[m], mean_sea_level, unsigned>{10u * m, mean_sea_level}> {
} ten_m_level;
inline constexpr struct twenty_m_level final :
    relative_point_origin<quantity_point<isq::altitude[m], mean_sea_level, unsigned>{20u * m, mean_sea_level}> {
} twenty_m_level;
static_assert((twenty_m_level - ten_m_level).numerical_value_in(m) == 10u);
static_assert(unrepresentable_origin_offset_from<ten_m_level, twenty_m_level>);
// an origin defined relative to another has the offset it stores, in its origin displacement unit, negated
// there when subtracted, and a negation or a value that leaves `std::intmax_t` is rejected by the constraint
inline constexpr struct lowest_mm_level final :
    relative_point_origin<mean_sea_level + std::numeric_limits<int>::min() * mm> {
} lowest_mm_level;
static_assert(std::same_as<decltype(mean_sea_level - lowest_mm_level)::rep, int>);
static_assert(utility::equivalent((mean_sea_level - lowest_mm_level).unit, mag_ratio<1, 125>* m));
static_assert((mean_sea_level - lowest_mm_level).numerical_value_in(mag_ratio<1, 125> * m) == 1 << 28);
inline constexpr struct lowest_m_level final :
    relative_point_origin<mean_sea_level + std::numeric_limits<int>::min() * m> {
} lowest_m_level;
static_assert((lowest_m_level - mean_sea_level).numerical_value_in(m) == std::numeric_limits<int>::min());
static_assert(unrepresentable_origin_offset_from<mean_sea_level, lowest_m_level>);
inline constexpr struct beyond_intmax_child_level final :
    relative_point_origin<mean_sea_level + (std::uint64_t{1} << 63) * m> {
} beyond_intmax_child_level;
static_assert(unrepresentable_origin_offset<beyond_intmax_child_level, mean_sea_level>);
inline constexpr struct one_m_unsigned_level final : relative_point_origin<mean_sea_level + 1000u * mm> {
} one_m_unsigned_level;
static_assert(unrepresentable_origin_offset_from<mean_sea_level, one_m_unsigned_level>);
// a floating-point delta compares the stored points, which round as the library's arithmetic does
inline constexpr struct far_double_level final : relative_point_origin<mean_sea_level + 1e17 * m> {
} far_double_level;
inline constexpr struct far_double_level_plus_one final : relative_point_origin<far_double_level + 1. * m> {
} far_double_level_plus_one;
static_assert(far_double_level_plus_one == far_double_level);
// a negated floating-point zero keeps its sign
inline constexpr struct zero_double_level final : relative_point_origin<mean_sea_level + 0. * m> {
} zero_double_level;
static_assert(std::bit_cast<std::uint64_t>((mean_sea_level - zero_double_level).numerical_value_in(m)) >> 63 == 1);
// a zero displacement between distinct origins has no magnitude to seed a unit, so it is left as stored
static_assert(is_of_type<ground_level - same_ground_level1, quantity<isq::height[m], int>>);
static_assert((ground_level - same_ground_level1).numerical_value_in(m) == 0);
// the motivating compound expression now produces the most efficient underlying value
inline constexpr auto celsius_fahrenheit_sum = (point<si::degree_Celsius>(0) - point<si::kelvin>(0)) +
                                               (point<usc::degree_Fahrenheit>(0) - point<si::degree_Celsius>(0));
static_assert(celsius_fahrenheit_sum.numerical_value_in(celsius_fahrenheit_sum.unit) == 45967);
// the delta side of GH #714: `0 deg_C - 0 K` is `0 ℃`. An offset unit and its reference unit have the
// offset unit as their common unit, both in arithmetic and in `std::common_type`
static_assert(is_of_type<delta<deg_C>(1) - delta<K>(1), quantity<deg_C, int>>);
static_assert(is_of_type<delta<K>(1) + delta<deg_C>(1), quantity<deg_C, int>>);
static_assert(std::is_same_v<std::common_type_t<quantity<deg_C, int>, quantity<K, int>>, quantity<deg_C, int>>);
static_assert(std::is_same_v<std::common_type_t<quantity<K, int>, quantity<deg_C, int>>, quantity<deg_C, int>>);
// two offset units, neither of which divides the other, have a `common_unit`
static_assert(is_of_type<delta<deg_C>(1) - delta<deg_F>(1),
                         quantity<common_unit<struct usc::degree_Fahrenheit, struct si::degree_Celsius>{}, int>>);
static_assert(std::is_same_v<std::common_type_t<quantity<deg_F, int>, quantity<deg_C, int>>,
                             quantity<common_unit<struct usc::degree_Fahrenheit, struct si::degree_Celsius>{}, int>>);


// check for integral types promotion
static_assert(std::is_same_v<decltype(((mean_sea_level + std::uint8_t{0} * m) + std::uint8_t{0} * m)
                                        .delta_from(mean_sea_level)
                                        .numerical_value_in(m)),
                             int>);
static_assert(std::is_same_v<decltype((std::uint8_t{0} * m + (mean_sea_level + std::uint8_t{0} * m))
                                        .delta_from(mean_sea_level)
                                        .numerical_value_in(m)),
                             int>);
static_assert(std::is_same_v<decltype(((mean_sea_level + std::uint8_t{0} * m) - std::uint8_t{0} * m)
                                        .delta_from(mean_sea_level)
                                        .numerical_value_in(m)),
                             int>);
static_assert(std::is_same_v<decltype(((mean_sea_level + std::uint8_t{0} * m) - (mean_sea_level + std::uint8_t{0} * m))
                                        .numerical_value_in(m)),
                             int>);
static_assert(
  ((mean_sea_level + std::uint8_t{128} * m) + std::uint8_t{128} * m).delta_from(mean_sea_level).numerical_value_in(m) ==
  std::uint8_t{128} + std::uint8_t{128});
static_assert(
  (std::uint8_t{128} * m + (mean_sea_level + std::uint8_t{128} * m)).delta_from(mean_sea_level).numerical_value_in(m) ==
  std::uint8_t{128} + std::uint8_t{128});
static_assert(
  ((mean_sea_level + std::uint8_t{0} * m) - std::uint8_t{1} * m).delta_from(mean_sea_level).numerical_value_in(m) ==
  std::uint8_t{0} - std::uint8_t{1});
static_assert(((mean_sea_level + std::uint8_t{0} * m) - (mean_sea_level + std::uint8_t{1} * m)).numerical_value_in(m) ==
              std::uint8_t{0} - std::uint8_t{1});

// different representation types
static_assert(is_of_type<(mean_sea_level + 1. * m) + 1 * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1. * m + (mean_sea_level + 1 * m), quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) + 1. * km, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1 * m + (mean_sea_level + 1. * km), quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) + 1. * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1 * km + (mean_sea_level + 1. * m), quantity_point<si::metre, mean_sea_level, double>>);

static_assert(is_of_type<(mean_sea_level + 1 * m) - 1. * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * km) - 1 * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * m) - 1 * km, quantity_point<si::metre, mean_sea_level, double>>);

// different units
static_assert(is_of_type<(mean_sea_level + 1 * m) + 1 * km, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<1 * m + (mean_sea_level + 1 * km), quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1. * m) + 1 * km, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1. * m + (mean_sea_level + 1 * km), quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) + 1. * km, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1 * m + (mean_sea_level + 1. * km), quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * m) + 1. * km, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1. * m + (mean_sea_level + 1. * km), quantity_point<si::metre, mean_sea_level, double>>);

static_assert(is_of_type<(mean_sea_level + 1 * km) + 1 * m, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<1 * km + (mean_sea_level + 1 * m), quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1. * km) + 1 * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1. * km + (mean_sea_level + 1 * m), quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) + 1. * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1 * km + (mean_sea_level + 1. * m), quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * km) + 1. * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<1. * km + (mean_sea_level + 1. * m), quantity_point<si::metre, mean_sea_level, double>>);

static_assert(is_of_type<(mean_sea_level + 1 * m) - 1 * km, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1. * m) - 1 * km, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - 1. * km, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * m) - 1. * km, quantity_point<si::metre, mean_sea_level, double>>);

static_assert(is_of_type<(mean_sea_level + 1 * km) - 1 * m, quantity_point<si::metre, mean_sea_level, int>>);
static_assert(is_of_type<(mean_sea_level + 1. * km) - 1 * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) - 1. * m, quantity_point<si::metre, mean_sea_level, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * km) - 1. * m, quantity_point<si::metre, mean_sea_level, double>>);

static_assert(is_of_type<(mean_sea_level + 1 * m) - (mean_sea_level + 1 * km), quantity<si::metre, int>>);
static_assert(is_of_type<(mean_sea_level + 1. * m) - (mean_sea_level + 1 * km), quantity<si::metre, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * m) - (mean_sea_level + 1. * km), quantity<si::metre, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * m) - (mean_sea_level + 1. * km), quantity<si::metre, double>>);

static_assert(is_of_type<(mean_sea_level + 1 * km) - (mean_sea_level + 1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<(mean_sea_level + 1. * km) - (mean_sea_level + 1 * m), quantity<si::metre, double>>);
static_assert(is_of_type<(mean_sea_level + 1 * km) - (mean_sea_level + 1. * m), quantity<si::metre, double>>);
static_assert(is_of_type<(mean_sea_level + 1. * km) - (mean_sea_level + 1. * m), quantity<si::metre, double>>);


static_assert(((mean_sea_level + 1 * m) + 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 2);
static_assert((1 * m + (mean_sea_level + 1 * m)).delta_from(mean_sea_level).numerical_value_in(m) == 2);
static_assert(((mean_sea_level + 1 * m) + 1 * km).delta_from(mean_sea_level).numerical_value_in(m) == 1001);
static_assert((1 * m + (mean_sea_level + 1 * km)).delta_from(mean_sea_level).numerical_value_in(m) == 1001);
static_assert(((mean_sea_level + 1 * km) + 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 1001);
static_assert((1 * km + (mean_sea_level + 1 * m)).delta_from(mean_sea_level).numerical_value_in(m) == 1001);
static_assert(((mean_sea_level + 2 * m) - 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 1);
static_assert(((mean_sea_level + 1 * km) - 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 999);

static_assert(((mean_sea_level + 1.5 * m) + 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 2.5);
static_assert((1.5 * m + (mean_sea_level + 1 * m)).delta_from(mean_sea_level).numerical_value_in(m) == 2.5);
static_assert(((mean_sea_level + 1.5 * m) + 1 * km).delta_from(mean_sea_level).numerical_value_in(m) == 1001.5);
static_assert((1.5 * m + (mean_sea_level + 1 * km)).delta_from(mean_sea_level).numerical_value_in(m) == 1001.5);
static_assert(((mean_sea_level + 1.5 * km) + 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 1501);
static_assert((1.5 * km + (mean_sea_level + 1 * m)).delta_from(mean_sea_level).numerical_value_in(m) == 1501);
static_assert(((mean_sea_level + 2.5 * m) - 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 1.5);
static_assert(((mean_sea_level + 1.5 * km) - 1 * m).delta_from(mean_sea_level).numerical_value_in(m) == 1499);

static_assert(((mean_sea_level + 1 * m) + 1.5 * m).delta_from(mean_sea_level).numerical_value_in(m) == 2.5);
static_assert((1 * m + (mean_sea_level + 1.5 * m)).delta_from(mean_sea_level).numerical_value_in(m) == 2.5);
static_assert(((mean_sea_level + 1 * m) + 1.5 * km).delta_from(mean_sea_level).numerical_value_in(m) == 1501);
static_assert((1 * m + (mean_sea_level + 1.5 * km)).delta_from(mean_sea_level).numerical_value_in(m) == 1501);
static_assert(((mean_sea_level + 1 * km) + 1.5 * m).delta_from(mean_sea_level).numerical_value_in(m) == 1001.5);
static_assert((1 * km + (mean_sea_level + 1.5 * m)).delta_from(mean_sea_level).numerical_value_in(m) == 1001.5);
static_assert(((mean_sea_level + 2 * m) - 1.5 * m).delta_from(mean_sea_level).numerical_value_in(m) == 0.5);
static_assert(((mean_sea_level + 1 * km) - 1.5 * m).delta_from(mean_sea_level).numerical_value_in(m) == 998.5);

static_assert(((mean_sea_level + 2 * m) - (mean_sea_level + 1 * m)).numerical_value_in(m) == 1);
static_assert(((mean_sea_level + 1 * km) - (mean_sea_level + 1 * m)).numerical_value_in(m) == 999);
static_assert(((mean_sea_level + 2.5 * m) - (mean_sea_level + 1 * m)).numerical_value_in(m) == 1.5);
static_assert(((mean_sea_level + 1.5 * km) - (mean_sea_level + 1 * m)).numerical_value_in(m) == 1499);
static_assert(((mean_sea_level + 2 * m) - (mean_sea_level + 1.5 * m)).numerical_value_in(m) == 0.5);
static_assert(((mean_sea_level + 1 * km) - (mean_sea_level + 1.5 * m)).numerical_value_in(m) == 998.5);

static_assert((mean_sea_level + 42 * m) - (ground_level + 42 * m) == -42 * m);
static_assert((ground_level + 42 * m) - (mean_sea_level + 42 * m) == 42 * m);
static_assert((tower_peak + 42 * m) - (ground_level + 42 * m) == 42 * m);
static_assert((ground_level + 42 * m) - (tower_peak + 42 * m) == -42 * m);
static_assert((tower_peak + 42 * m) - (mean_sea_level + 42 * m) == 84 * m);
static_assert((mean_sea_level + 42 * m) - (tower_peak + 42 * m) == -84 * m);
static_assert((other_ground_level + 42 * m) - (ground_level + 42 * m) == 81 * m);
static_assert((ground_level + 42 * m) - (other_ground_level + 42 * m) == -81 * m);
static_assert((other_ground_level + 42 * m) - (tower_peak + 42 * m) == 39 * m);
static_assert((tower_peak + 42 * m) - (other_ground_level + 42 * m) == -39 * m);

static_assert((mean_sea_level + 42 * m).delta_from(ground_level + 42 * m) == -42 * m);
static_assert((ground_level + 42 * m).delta_from(mean_sea_level + 42 * m) == 42 * m);
static_assert((tower_peak + 42 * m).delta_from(ground_level + 42 * m) == 42 * m);
static_assert((ground_level + 42 * m).delta_from(tower_peak + 42 * m) == -42 * m);
static_assert((tower_peak + 42 * m).delta_from(mean_sea_level + 42 * m) == 84 * m);
static_assert((mean_sea_level + 42 * m).delta_from(tower_peak + 42 * m) == -84 * m);
static_assert((other_ground_level + 42 * m).delta_from(ground_level + 42 * m) == 81 * m);
static_assert((ground_level + 42 * m).delta_from(other_ground_level + 42 * m) == -81 * m);
static_assert((other_ground_level + 42 * m).delta_from(tower_peak + 42 * m) == 39 * m);
static_assert((tower_peak + 42 * m).delta_from(other_ground_level + 42 * m) == -39 * m);

static_assert((mean_sea_level + 42 * m).delta_from(mean_sea_level) == 42 * m);
static_assert((42 * m + mean_sea_level).delta_from(mean_sea_level) == 42 * m);
static_assert((mean_sea_level - 42 * m).delta_from(mean_sea_level) == -42 * m);
static_assert((ground_level + 42 * m).delta_from(ground_level) == 42 * m);
static_assert((42 * m + ground_level).delta_from(ground_level) == 42 * m);
static_assert((ground_level - 42 * m).delta_from(ground_level) == -42 * m);
static_assert((tower_peak + 42 * m).delta_from(tower_peak) == 42 * m);
static_assert((42 * m + tower_peak).delta_from(tower_peak) == 42 * m);
static_assert((tower_peak - 42 * m).delta_from(tower_peak) == -42 * m);

static_assert((mean_sea_level + 42 * m) - ground_level == 0 * m);
static_assert((ground_level + 42 * m) - mean_sea_level == 84 * m);
static_assert((tower_peak + 42 * m) - ground_level == 84 * m);
static_assert((ground_level + 42 * m) - tower_peak == 0 * m);
static_assert((tower_peak + 42 * m) - mean_sea_level == 126 * m);
static_assert((mean_sea_level + 42 * m) - tower_peak == -42 * m);
static_assert((other_ground_level + 42 * m) - ground_level == 123 * m);
static_assert((ground_level + 42 * m) - other_ground_level == -39 * m);
static_assert((other_ground_level + 42 * m) - tower_peak == 81 * m);
static_assert((tower_peak + 42 * m) - other_ground_level == 3 * m);

static_assert((mean_sea_level + 42 * m).delta_from(ground_level) == 0 * m);
static_assert((ground_level + 42 * m).delta_from(mean_sea_level) == 84 * m);
static_assert((tower_peak + 42 * m).delta_from(ground_level) == 84 * m);
static_assert((ground_level + 42 * m).delta_from(tower_peak) == 0 * m);
static_assert((tower_peak + 42 * m).delta_from(mean_sea_level) == 126 * m);
static_assert((mean_sea_level + 42 * m).delta_from(tower_peak) == -42 * m);
static_assert((other_ground_level + 42 * m).delta_from(ground_level) == 123 * m);
static_assert((ground_level + 42 * m).delta_from(other_ground_level) == -39 * m);
static_assert((other_ground_level + 42 * m).delta_from(tower_peak) == 81 * m);
static_assert((tower_peak + 42 * m).delta_from(other_ground_level) == 3 * m);

static_assert(mean_sea_level - (ground_level + 42 * m) == -84 * m);
static_assert(ground_level - (mean_sea_level + 42 * m) == 0 * m);
static_assert(tower_peak - (ground_level + 42 * m) == 0 * m);
static_assert(ground_level - (tower_peak + 42 * m) == -84 * m);
static_assert(tower_peak - (mean_sea_level + 42 * m) == 42 * m);
static_assert(mean_sea_level - (tower_peak + 42 * m) == -126 * m);
static_assert(other_ground_level - (ground_level + 42 * m) == 39 * m);
static_assert(ground_level - (other_ground_level + 42 * m) == -123 * m);
static_assert(other_ground_level - (tower_peak + 42 * m) == -3 * m);
static_assert(tower_peak - (other_ground_level + 42 * m) == -81 * m);

static_assert(mean_sea_level - ground_level == -42 * m);
static_assert(ground_level - mean_sea_level == 42 * m);
static_assert(tower_peak - ground_level == 42 * m);
static_assert(ground_level - tower_peak == -42 * m);
static_assert(tower_peak - mean_sea_level == 84 * m);
static_assert(mean_sea_level - tower_peak == -84 * m);
static_assert(other_ground_level - ground_level == 81 * m);
static_assert(ground_level - other_ground_level == -81 * m);
static_assert(other_ground_level - tower_peak == 39 * m);
static_assert(tower_peak - other_ground_level == -39 * m);

inline constexpr struct zero_m_per_s final : absolute_point_origin<kind_of<isq::speed>> {
} zero_m_per_s;

// commutativity and associativity
static_assert(((zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) + 5 * isq::speed[m / s])
                .delta_from(zero_m_per_s) == 10 * isq::speed[m / s]);
static_assert((10 * isq::height[m] / (2 * isq::duration[s]) + (zero_m_per_s + 5 * isq::speed[m / s]))
                .delta_from(zero_m_per_s) == 10 * isq::speed[m / s]);
static_assert(((zero_m_per_s + 5 * isq::speed[m / s]) + 10 * isq::height[m] / (2 * isq::duration[s]))
                .delta_from(zero_m_per_s) == 10 * isq::speed[m / s]);
static_assert((5 * isq::speed[m / s] + (zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])))
                .delta_from(zero_m_per_s) == 10 * isq::speed[m / s]);
static_assert(((zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) - 5 * isq::speed[m / s])
                .delta_from(zero_m_per_s) == 0 * isq::speed[m / s]);
static_assert(((zero_m_per_s + 5 * isq::speed[m / s]) - 10 * isq::height[m] / (2 * isq::duration[s]))
                .delta_from(zero_m_per_s) == 0 * isq::speed[m / s]);
static_assert((zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) - (zero_m_per_s + 5 * isq::speed[m / s]) ==
              0 * isq::speed[m / s]);
static_assert((zero_m_per_s + 5 * isq::speed[m / s]) - (zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) ==
              0 * isq::speed[m / s]);

static_assert(is_of_type<(zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) + 5 * isq::speed[m / s],
                         quantity_point<isq::speed[m / s], zero_m_per_s, int>>);
static_assert(is_of_type<10 * isq::height[m] / (2 * isq::duration[s]) + (zero_m_per_s + 5 * isq::speed[m / s]),
                         quantity_point<isq::speed[m / s], zero_m_per_s, int>>);
static_assert(is_of_type<(zero_m_per_s + 5 * isq::speed[m / s]) + 10 * isq::height[m] / (2 * isq::duration[s]),
                         quantity_point<isq::speed[m / s], zero_m_per_s, int>>);
static_assert(is_of_type<5 * isq::speed[m / s] + (zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])),
                         quantity_point<isq::speed[m / s], zero_m_per_s, int>>);
static_assert(is_of_type<(zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) - 5 * isq::speed[m / s],
                         quantity_point<isq::speed[m / s], zero_m_per_s, int>>);
static_assert(is_of_type<(zero_m_per_s + 5 * isq::speed[m / s]) - 10 * isq::height[m] / (2 * isq::duration[s]),
                         quantity_point<isq::speed[m / s], zero_m_per_s, int>>);
static_assert(
  is_of_type<(zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) - (zero_m_per_s + 5 * isq::speed[m / s]),
             quantity<isq::speed[m / s], int>>);
static_assert(
  is_of_type<(zero_m_per_s + 5 * isq::speed[m / s]) - (zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])),
             quantity<isq::speed[m / s], int>>);

static_assert(is_of_type<(zero_m_per_s + 10 * isq::height[m] / (2 * isq::duration[s])) +
                           (10 * isq::height[m] / (2 * isq::duration[s])),
                         quantity_point<(isq::height / isq::duration)[m / s], zero_m_per_s, int>>);

static_assert((quantity_point{5 * isq::speed[m / s]} + 10 * isq::length[m] / (2 * isq::duration[s]))
                .delta_from_zero() == 10 * isq::speed[m / s]);
static_assert((10 * isq::length[m] / (2 * isq::duration[s]) + quantity_point{5 * isq::speed[m / s]})
                .delta_from_zero() == 10 * isq::speed[m / s]);
static_assert((quantity_point{5 * isq::speed[m / s]} - 10 * isq::length[m] / (2 * isq::duration[s]))
                .delta_from_zero() == 0 * isq::speed[m / s]);

static_assert((quantity_point{10 * isq::length[m] / (2 * isq::duration[s])} + 5 * isq::speed[m / s])
                .delta_from_zero() == 10 * isq::speed[m / s]);
static_assert((5 * isq::speed[m / s] + quantity_point{10 * isq::length[m] / (2 * isq::duration[s])})
                .delta_from_zero() == 10 * isq::speed[m / s]);
static_assert((quantity_point{10 * isq::length[m] / (2 * isq::duration[s])} - 5 * isq::speed[m / s])
                .delta_from_zero() == 0 * isq::speed[m / s]);

static_assert((quantity_point{5 * isq::speed[m / s]} + 10 * isq::height[m] / (2 * isq::duration[s]))
                .delta_from_zero() == 10 * isq::speed[m / s]);
static_assert((10 * isq::height[m] / (2 * isq::duration[s]) + quantity_point{5 * isq::speed[m / s]})
                .delta_from_zero() == 10 * isq::speed[m / s]);
static_assert((quantity_point{5 * isq::speed[m / s]} - 10 * isq::height[m] / (2 * isq::duration[s]))
                .delta_from_zero() == 0 * isq::speed[m / s]);

static_assert(is_of_type<quantity_point{10 * isq::length[m] / (2 * isq::duration[s])} + 5 * isq::speed[m / s],
                         quantity_point<isq::speed[m / s], natural_point_origin<isq::speed>, int>>);
static_assert(is_of_type<10 * isq::height[m] / (2 * isq::duration[s]) + quantity_point{5 * isq::speed[m / s]},
                         quantity_point<isq::speed[m / s], natural_point_origin<isq::speed>, int>>);
static_assert(is_of_type<quantity_point{5 * isq::speed[m / s]} + 10 * isq::height[m] / (2 * isq::duration[s]),
                         quantity_point<isq::speed[m / s], natural_point_origin<isq::speed>, int>>);
static_assert(is_of_type<5 * isq::speed[m / s] + quantity_point{10 * isq::length[m] / (2 * isq::duration[s])},
                         quantity_point<isq::speed[m / s], natural_point_origin<isq::speed>, int>>);
static_assert(is_of_type<quantity_point{10 * isq::length[m] / (2 * isq::duration[s])} - 5 * isq::speed[m / s],
                         quantity_point<isq::speed[m / s], natural_point_origin<isq::speed>, int>>);
static_assert(is_of_type<quantity_point{5 * isq::speed[m / s]} - 10 * isq::height[m] / (2 * isq::duration[s]),
                         quantity_point<isq::speed[m / s], natural_point_origin<isq::speed>, int>>);
static_assert(
  is_of_type<quantity_point{10 * isq::length[m] / (2 * isq::duration[s])} - quantity_point{5 * isq::speed[m / s]},
             quantity<isq::speed[m / s], int>>);
static_assert(
  is_of_type<quantity_point{5 * isq::speed[m / s]} - quantity_point{10 * isq::length[m] / (2 * isq::duration[s])},
             quantity<isq::speed[m / s], int>>);

static_assert(
  is_of_type<
    quantity_point{10 * isq::height[m] / (2 * isq::duration[s])} + (10 * isq::height[m] / (2 * isq::duration[s])),
    quantity_point<(isq::height / isq::duration)[m / s], natural_point_origin<isq::height / isq::duration>, int>>);

inline constexpr struct zero_Hz final : absolute_point_origin<kind_of<isq::frequency>> {
} zero_Hz;

static_assert(((zero_Hz + 10 / (2 * isq::period_duration[s])) + 5 * isq::frequency[Hz]).delta_from(zero_Hz) ==
              10 * isq::frequency[Hz]);
static_assert((10 / (2 * isq::period_duration[s]) + (zero_Hz + 5 * isq::frequency[Hz])).delta_from(zero_Hz) ==
              10 * isq::frequency[Hz]);
static_assert(((zero_Hz + 5 * isq::frequency[Hz]) + 10 / (2 * isq::period_duration[s])).delta_from(zero_Hz) ==
              10 * isq::frequency[Hz]);
static_assert((5 * isq::frequency[Hz] + (zero_Hz + 10 / (2 * isq::period_duration[s]))).delta_from(zero_Hz) ==
              10 * isq::frequency[Hz]);
static_assert(((zero_Hz + 10 / (2 * isq::period_duration[s])) - 5 * isq::frequency[Hz]).delta_from(zero_Hz) ==
              0 * isq::frequency[Hz]);
static_assert(((zero_Hz + 5 * isq::frequency[Hz]) - 10 / (2 * isq::period_duration[s])).delta_from(zero_Hz) ==
              0 * isq::frequency[Hz]);
static_assert((zero_Hz + 10 / (2 * isq::period_duration[s])) - (zero_Hz + 5 * isq::frequency[Hz]) ==
              0 * isq::frequency[Hz]);
static_assert((zero_Hz + 5 * isq::frequency[Hz]) - (zero_Hz + 10 / (2 * isq::period_duration[s])) ==
              0 * isq::frequency[Hz]);

static_assert(is_of_type<(zero_Hz + 10 / (2 * isq::period_duration[s])) + 5 * isq::frequency[Hz],
                         quantity_point<isq::frequency[Hz], zero_Hz, int>>);
static_assert(is_of_type<10 / (2 * isq::period_duration[s]) + (zero_Hz + 5 * isq::frequency[Hz]),
                         quantity_point<isq::frequency[Hz], zero_Hz, int>>);
static_assert(is_of_type<(zero_Hz + 5 * isq::frequency[Hz]) + 10 / (2 * isq::period_duration[s]),
                         quantity_point<isq::frequency[Hz], zero_Hz, int>>);
static_assert(is_of_type<5 * isq::frequency[Hz] + (zero_Hz + 10 / (2 * isq::period_duration[s])),
                         quantity_point<isq::frequency[Hz], zero_Hz, int>>);
static_assert(is_of_type<(zero_Hz + 10 / (2 * isq::period_duration[s])) - 5 * isq::frequency[Hz],
                         quantity_point<isq::frequency[Hz], zero_Hz, int>>);
static_assert(is_of_type<(zero_Hz + 5 * isq::frequency[Hz]) - 10 / (2 * isq::period_duration[s]),
                         quantity_point<isq::frequency[Hz], zero_Hz, int>>);
static_assert(is_of_type<(zero_Hz + 10 / (2 * isq::period_duration[s])) - (zero_Hz + 5 * isq::frequency[Hz]),
                         quantity<isq::frequency[Hz], int>>);
static_assert(is_of_type<(zero_Hz + 5 * isq::frequency[Hz]) - (zero_Hz + 10 / (2 * isq::period_duration[s])),
                         quantity<isq::frequency[Hz], int>>);

static_assert((quantity_point{10 / (2 * isq::period_duration[s])} + 5 * isq::frequency[Hz]).delta_from_zero() ==
              10 * isq::frequency[Hz]);
static_assert((10 / (2 * isq::period_duration[s]) + quantity_point{zero_Hz + 5 * isq::frequency[Hz]})
                .delta_from(zero_Hz) == 10 * isq::frequency[Hz]);
static_assert((quantity_point{5 * isq::frequency[Hz]} + 10 / (2 * isq::period_duration[s])).delta_from_zero() ==
              10 * isq::frequency[Hz]);
static_assert((5 * isq::frequency[Hz] + quantity_point{10 / (2 * isq::period_duration[s])}).delta_from_zero() ==
              10 * isq::frequency[Hz]);
static_assert((quantity_point{10 / (2 * isq::period_duration[s])} - 5 * isq::frequency[Hz]).delta_from_zero() ==
              0 * isq::frequency[Hz]);
static_assert((quantity_point{5 * isq::frequency[Hz]} - 10 / (2 * isq::period_duration[s])).delta_from_zero() ==
              0 * isq::frequency[Hz]);
static_assert(quantity_point{10 / (2 * isq::period_duration[s])} - quantity_point{5 * isq::frequency[Hz]} ==
              0 * isq::frequency[Hz]);
static_assert(quantity_point{5 * isq::frequency[Hz]} - quantity_point{10 / (2 * isq::period_duration[s])} ==
              0 * isq::frequency[Hz]);

static_assert(is_of_type<quantity_point{10 / (2 * isq::period_duration[s])} + 5 * isq::frequency[Hz],
                         quantity_point<isq::frequency[Hz], natural_point_origin<isq::frequency>, int>>);
static_assert(is_of_type<10 / (2 * isq::period_duration[s]) + quantity_point{5 * isq::frequency[Hz]},
                         quantity_point<isq::frequency[Hz], natural_point_origin<isq::frequency>, int>>);
static_assert(is_of_type<quantity_point{5 * isq::frequency[Hz]} + 10 / (2 * isq::period_duration[s]),
                         quantity_point<isq::frequency[Hz], natural_point_origin<isq::frequency>, int>>);
static_assert(is_of_type<5 * isq::frequency[Hz] + quantity_point{10 / (2 * isq::period_duration[s])},
                         quantity_point<isq::frequency[Hz], natural_point_origin<isq::frequency>, int>>);
static_assert(is_of_type<quantity_point{10 / (2 * isq::period_duration[s])} - 5 * isq::frequency[Hz],
                         quantity_point<isq::frequency[Hz], natural_point_origin<isq::frequency>, int>>);
static_assert(is_of_type<quantity_point{5 * isq::frequency[Hz]} - 10 / (2 * isq::period_duration[s]),
                         quantity_point<isq::frequency[Hz], natural_point_origin<isq::frequency>, int>>);
static_assert(is_of_type<quantity_point{10 / (2 * isq::period_duration[s])} - quantity_point{5 * isq::frequency[Hz]},
                         quantity<isq::frequency[Hz], int>>);
static_assert(is_of_type<quantity_point{5 * isq::frequency[Hz]} - quantity_point{10 / (2 * isq::period_duration[s])},
                         quantity<isq::frequency[Hz], int>>);

// Different named dimensions
template<typename... Ts>
consteval bool invalid_addition(Ts... ts)
{
  return !requires { (... + ts); };
}

template<typename... Ts>
consteval bool invalid_subtraction(Ts... ts)
{
  return !requires { (... - ts); };
}

inline constexpr struct zero_Bq final : absolute_point_origin<kind_of<isq::activity>> {
} zero_Bq;

static_assert(invalid_addition(zero_Bq + 5 * isq::activity[Bq], 5 * isq::frequency[Hz]));
static_assert(invalid_addition(5 * isq::activity[Bq], zero_Hz + 5 * isq::frequency[Hz]));
static_assert(invalid_subtraction(zero_Bq + 5 * isq::activity[Bq], 5 * isq::frequency[Hz]));
static_assert(invalid_subtraction(zero_Bq + 5 * isq::activity[Bq], zero_Hz + 5 * isq::frequency[Hz]));

static_assert(invalid_addition(zero_Bq + 5 * isq::activity[Bq], 10 / (2 * isq::duration[s]), 5 * isq::frequency[Hz]));
static_assert(invalid_addition(5 * isq::activity[Bq], zero_Hz + 10 / (2 * isq::period_duration[s]),
                               5 * isq::frequency[Hz]));
static_assert(invalid_addition(5 * isq::activity[Bq], 10 / (2 * isq::duration[s]), zero_Hz + 5 * isq::frequency[Hz]));
static_assert(invalid_subtraction(zero_Bq + 5 * isq::activity[Bq], 10 / (2 * isq::duration[s]),
                                  5 * isq::frequency[Hz]));

static_assert(invalid_addition(quantity_point{5 * isq::activity[Bq]}, 5 * isq::frequency[Hz]));
static_assert(invalid_addition(5 * isq::activity[Bq], quantity_point{5 * isq::frequency[Hz]}));
static_assert(invalid_subtraction(quantity_point{5 * isq::activity[Bq]}, 5 * isq::frequency[Hz]));
static_assert(invalid_subtraction(quantity_point{5 * isq::activity[Bq]}, quantity_point{5 * isq::frequency[Hz]}));

static_assert(invalid_addition(quantity_point{5 * isq::activity[Bq]}, 10 / (2 * isq::duration[s]),
                               5 * isq::frequency[Hz]));
static_assert(invalid_addition(5 * isq::activity[Bq], quantity_point{10 / (2 * isq::duration[s])},
                               5 * isq::frequency[Hz]));
static_assert(invalid_addition(5 * isq::activity[Bq], 10 / (2 * isq::duration[s]),
                               quantity_point{5 * isq::frequency[Hz]}));
static_assert(invalid_subtraction(quantity_point{5 * isq::activity[Bq]}, 10 / (2 * isq::duration[s]),
                                  5 * isq::frequency[Hz]));

// value_cast

static_assert(value_cast<m>(quantity_point{2 * km}).numerical_value_in(m) == 2000);
static_assert(value_cast<km>(quantity_point{2000 * m}).numerical_value_in(km) == 2);
static_assert(value_cast<int>(quantity_point{1.23 * m}).numerical_value_in(m) == 1);
static_assert(value_cast<km / h>(quantity_point{2000.0 * m / (3600.0 * s)}).numerical_value_in(km / h) == 2);
// lvalue references in value_cast
namespace lvalue_tests {
constexpr quantity_point lvalue_qp{2 * km};
static_assert(value_cast<m>(lvalue_qp).numerical_value_in(m) == 2000);
static_assert(value_cast<float>(lvalue_qp).numerical_value_in(km) == 2.f);
static_assert(value_cast<m, float>(lvalue_qp).numerical_value_in(m) == 2000.f);
static_assert(value_cast<float, m>(lvalue_qp).numerical_value_in(m) == 2000.f);
}  // namespace lvalue_tests

static_assert(value_cast<quantity<km, int>>(quantity_point{2000 * m}).numerical_value_in(km) == 2);
static_assert(value_cast<quantity_point<km>>(quantity_point{2000 * m}).numerical_value_in(km) == 2);

template<typename ToQ, typename FromQ>
constexpr bool value_cast_is_forbidden()
{
  // it appears we cannot have the requires clause right inside static_assert
  return !requires(FromQ q) { value_cast<ToQ>(q); };
}
static_assert(value_cast_is_forbidden<quantity_point<m>, quantity_point<isq::width[m]>>(),
              "value_cast shall not cast between different quantity types");
static_assert(value_cast_is_forbidden<quantity_point<isq::width[m]>, quantity_point<m>>(),
              "value_cast shall not cast between different quantity types");
// value_cast which does not touch the point_origin (branch 1: same origin, delegates to quantity sudo_cast)
static_assert(value_cast<quantity_point<isq::height[m]>>(quantity_point{2 * isq::height[km]})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(m) == 2000);
static_assert(value_cast<quantity_point<isq::height[km]>>(quantity_point{2000 * isq::height[m]})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(km) == 2);

// value_cast which changes only the point origin, same unit (branch 2: no unit scaling, pure origin shift)
// -- floating-point intermediate (int input, default double output)
static_assert(value_cast<quantity_point<isq::height[m], mean_sea_level>>(quantity_point{2000 * isq::height[m],
                                                                                        ground_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(m) == 2042);
// -- integer intermediate: both reps are int, no promotion to double
static_assert(value_cast<quantity_point<isq::height[m], mean_sea_level, int>>(quantity_point{int{2000} * isq::height[m],
                                                                                             ground_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(m) == 2042);
static_assert(value_cast<quantity_point<isq::height[m], ground_level, int>>(quantity_point{int{2042} * isq::height[m],
                                                                                           mean_sea_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(m) == 2000);
// -- double intermediate with a fractional value
static_assert(value_cast<quantity_point<isq::height[m], mean_sea_level, double>>(quantity_point{2000.5 * isq::height[m],
                                                                                                ground_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(m) == 2042.5);

// value_cast which changes both unit and point origin with a floating-point intermediate
// (branch 3: point_for path avoids FP precision loss when computing the offset in the intermediate unit)
// -- from-unit is larger (km→m): intermediate stays in km, then point_for shifts to MSL
static_assert(value_cast<quantity_point<isq::height[m], mean_sea_level>>(quantity_point{2 * isq::height[km],
                                                                                        ground_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(m) == 2042);
// -- to-unit is larger (m→km): intermediate moves to km; 2000.0 m → 2.0 km, then +42 m → 2042.0 m → 2.042 km
static_assert(value_cast<quantity_point<isq::height[km], mean_sea_level>>(quantity_point{2000.0 * isq::height[m],
                                                                                         ground_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(km) == 2.042);

// value_cast which changes unit, rep, and point origin in integers
// -- 100 mm from ground_level is 10 cm, and ground_level is 4200 cm above MSL
static_assert(value_cast<quantity_point<isq::height[cm], mean_sea_level, int>>(
                quantity_point{std::int8_t{100} * isq::height[mm], ground_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(cm) == 4210);
// -- and back: a destination type that can't hold the offset (`-42000 mm`) still holds the result
static_assert(value_cast<quantity_point<isq::height[mm], ground_level, std::int8_t>>(
                quantity_point{4210 * isq::height[cm], mean_sea_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(mm) == 100);
// -- neither `43000 mm` nor the offset of `-42000 mm` fits `std::int16_t`, but their sum does
static_assert(value_cast<quantity_point<isq::height[mm], ground_level, std::int16_t>>(
                quantity_point{std::int16_t{43} * isq::height[m], mean_sea_level})
                .quantity_from_origin_is_an_implementation_detail_.numerical_value_in(mm) == 1000);

// The value and the origin offset are added exactly and the sum is rounded once, by every policy.
// `absolute_zero + 300 K` is 26.85 deg_C, and `absolute_zero + 600 mK` is -272.55 deg_C. Rounding the
// offset of -273.15 deg_C on its own would give 27 and -273 (truncated), or -274 (rounded_down).
template<auto Policy, QuantityPoint QP>
constexpr auto in_celsius(QP qp)
{
  return value_cast<quantity_point<si::degree_Celsius, si::ice_point, int>>(qp, Policy)
    .delta_from(si::ice_point)
    .numerical_value_in(si::degree_Celsius);
}
static_assert(in_celsius<truncated>(si::absolute_zero + delta<si::kelvin>(300)) == 26);
static_assert(in_celsius<rounded>(si::absolute_zero + delta<si::kelvin>(300)) == 27);
static_assert(in_celsius<rounded_down>(si::absolute_zero + delta<si::kelvin>(300)) == 26);
static_assert(in_celsius<rounded_up>(si::absolute_zero + delta<si::kelvin>(300)) == 27);
static_assert(in_celsius<truncated>(si::absolute_zero + delta<si::kelvin>(274)) == 0);
static_assert(in_celsius<truncated>(si::absolute_zero + delta<si::milli<si::kelvin>>(600)) == -272);
static_assert(in_celsius<rounded>(si::absolute_zero + delta<si::milli<si::kelvin>>(600)) == -273);
static_assert(in_celsius<rounded_down>(si::absolute_zero + delta<si::milli<si::kelvin>>(600)) == -273);
static_assert(in_celsius<rounded_up>(si::absolute_zero + delta<si::milli<si::kelvin>>(600)) == -272);
// -- a tie (273.65 K is exactly 0.5 deg_C) rounds to even
static_assert(in_celsius<rounded>(si::absolute_zero + delta<si::milli<si::kelvin>>(273'650)) == 0);
static_assert(in_celsius<rounded>(si::absolute_zero + delta<si::milli<si::kelvin>>(274'650)) == 2);
// -- the same unit, different origins: 300 K is 26.85 K above the ice point
static_assert(value_cast<quantity_point<si::kelvin, si::ice_point, int>>(si::absolute_zero + delta<si::kelvin>(300))
                .delta_from(si::ice_point)
                .numerical_value_in(si::kelvin) == 26);
static_assert(value_cast<quantity_point<si::kelvin, si::ice_point, int>>(si::absolute_zero + delta<si::kelvin>(300),
                                                                         rounded)
                .delta_from(si::ice_point)
                .numerical_value_in(si::kelvin) == 27);
// -- 64-bit values
static_assert(value_cast<quantity_point<si::degree_Celsius, si::ice_point, std::int64_t>>(
                si::absolute_zero + delta<si::milli<si::kelvin>>(std::int64_t{600}), rounded_down)
                .delta_from(si::ice_point)
                .numerical_value_in(si::degree_Celsius) == -273);
// -- truncation towards zero reaches zero from below in an unsigned type: 273 K is -0.15 deg_C
static_assert(value_cast<quantity_point<si::degree_Celsius, si::ice_point, unsigned>>(si::absolute_zero +
                                                                                      delta<si::kelvin>(273u))
                .delta_from(si::ice_point)
                .numerical_value_in(si::degree_Celsius) == 0u);

//////////////////
// explicit conversion
//////////////////

static_assert(is_of_type<isq::height(zeroth_length + 1 * m), quantity_point<isq::height[m], zeroth_length, int>>);
static_assert(
  is_of_type<isq::height(zeroth_length + isq::length(1 * m)), quantity_point<isq::height[m], zeroth_length, int>>);
static_assert(
  is_of_type<kind_of<isq::length>(zeroth_length + isq::length(1 * m)), quantity_point<si::metre, zeroth_length, int>>);
static_assert(
  is_of_type<kind_of<isq::length>(zeroth_length + isq::height(1 * m)), quantity_point<si::metre, zeroth_length, int>>);


//////////////////
// quantity_cast
//////////////////

static_assert(
  is_of_type<quantity_cast<isq::height>(zeroth_length + 1 * m), quantity_point<isq::height[m], zeroth_length, int>>);
static_assert(is_of_type<quantity_cast<isq::height>(zeroth_length + isq::length(1 * m)),
                         quantity_point<isq::height[m], zeroth_length, int>>);
static_assert(is_of_type<quantity_cast<isq::height>(zeroth_length + isq::width(1 * m)),
                         quantity_point<isq::height[m], zeroth_length, int>>);
static_assert(is_of_type<quantity_cast<kind_of<isq::length>>(zeroth_length + isq::length(1 * m)),
                         quantity_point<si::metre, zeroth_length, int>>);
static_assert(is_of_type<quantity_cast<kind_of<isq::length>>(zeroth_length + isq::height(1 * m)),
                         quantity_point<si::metre, zeroth_length, int>>);

}  // namespace
