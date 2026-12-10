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
#include <mp-units/ext/fixed_string.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/systems/isq/electromagnetism.h>
#include <mp-units/systems/isq/light_and_radiation.h>
#include <mp-units/systems/isq/mechanics.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>
#if MP_UNITS_HOSTED
#include <mp-units/math.h>
#include <mp-units/utility/cartesian_tensor.h>
#include <mp-units/utility/cartesian_vector.h>
#endif
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <concepts>
#include <cstdint>
#include <limits>
#include <optional>
#include <type_traits>
#include <utility>
#if __has_include(<stdfloat>)
#include <stdfloat>
#endif
#if MP_UNITS_HOSTED
#include <chrono>
#include <complex>
#endif
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
#if MP_UNITS_HOSTED
using namespace std::complex_literals;
using v = utility::cartesian_vector<double>;
#endif

//////////////////////////////
// quantity class invariants
//////////////////////////////

static_assert(sizeof(quantity<si::metre>) == sizeof(double));
static_assert(sizeof(quantity<isq::length[m]>) == sizeof(double));
static_assert(sizeof(quantity<si::metre, short>) == sizeof(short));
static_assert(sizeof(quantity<isq::length[m], short>) == sizeof(short));
static_assert(sizeof(quantity<si::metre, std::int8_t>) == sizeof(std::int8_t));
static_assert(sizeof(quantity<si::metre, std::uint8_t>) == sizeof(std::uint8_t));

template<template<auto, typename> typename Q>
concept invalid_types = requires {
  requires !requires { typename Q<isq::dim_length, double>; };  // dimension instead of reference
  requires !requires { typename Q<isq::length, double>; };      // quantity_spec instead of reference
  requires !requires { typename Q<isq::length[m], bool>; };     // bool is not a valid representation type
  requires !requires { typename Q<isq::length[m], char>; };     // nor is a character type
  requires !requires { typename Q<isq::length[m], wchar_t>; };
  requires !requires { typename Q<isq::length[m], char8_t>; };
  requires !requires { typename Q<isq::length[m], char16_t>; };
  requires !requires { typename Q<isq::length[m], char32_t>; };
  requires !requires { typename Q<si::metre, char>; };
  requires !requires { typename Q<isq::length[m], quantity<isq::length[m]>>; };  // quantity used as Rep
  requires !requires { typename Q<isq::length[m], const int>; };                 // a representation is cv-unqualified
  requires !requires { typename Q<isq::length[m], volatile int>; };
  requires !requires { typename Q<isq::length[m], const volatile int>; };
  requires !requires { typename Q<isq::length[m], int&>; };  // nor a reference
  requires !requires { typename Q<isq::length[m], const int&>; };
  requires !requires { typename Q<isq::length[m], int&&>; };
#if MP_UNITS_HOSTED
  requires !requires {
    typename Q<isq::position_vector[si::metre], utility::cartesian_tensor<double>>;
  };  // a tensor representation cannot fill a (lower-order) vector quantity
  requires !requires {
    typename Q<isq::length[si::metre], utility::cartesian_vector<double>>;
  };  // a vector representation cannot fill a scalar quantity (order rank)
  // field is exact: a real quantity rejects a complex representation, and vice versa
  requires !requires { typename Q<isq::voltage[V], std::complex<double>>; };
  requires !requires { typename Q<isq::voltage_phasor[V], double>; };
#endif
};
static_assert(invalid_types<quantity>);

///////////////////////////////
// magnitude (vector/tensor norm)
///////////////////////////////

template<typename Q>
concept has_magnitude = requires(const Q q) { q.magnitude(); };

// a scalar quantity has no magnitude, even though the `magnitude` CPO would run std::abs on its double
static_assert(!has_magnitude<quantity<isq::speed[m / s]>>);
static_assert(!has_magnitude<quantity<isq::length[m]>>);

// a vector quantity backed by a plain double is a valid (degenerate 1D) vector: it has a magnitude
static_assert(has_magnitude<quantity<isq::velocity[m / s], double>>);
static_assert(QuantityOf<decltype(std::declval<quantity<isq::velocity[m / s], double>>().magnitude()),
                         quantity_tensor_order::scalar>);

// the magnitude of an unsigned value is the value itself
static_assert(magnitude(4u) == 4u);
static_assert(magnitude(std::uint8_t{200}) == std::uint8_t{200});
static_assert((4u * isq::velocity[m / s]).magnitude().numerical_value_in(m / s) == 4u);

#if MP_UNITS_HOSTED
QUANTITY_SPEC(complex_velocity, isq::velocity, quantity_field::complex);

using vel_vec = quantity<isq::velocity[m / s], utility::cartesian_vector<double>>;
using vel_veci = quantity<isq::velocity[m / s], utility::cartesian_vector<int>>;
using cvel_vec = quantity<complex_velocity[m / s], utility::cartesian_vector<std::complex<double>>>;
using cvel_1d = quantity<complex_velocity[m / s], std::complex<double>>;
using stress_tensor = quantity<isq::stress[si::pascal], utility::cartesian_tensor<double>>;

// vector and tensor quantities expose a magnitude, real and complex fields alike
static_assert(has_magnitude<vel_vec>);
static_assert(has_magnitude<vel_veci>);
static_assert(has_magnitude<cvel_vec>);
static_assert(has_magnitude<stress_tensor>);

// a complex scalar (a phasor) is still a scalar: no magnitude
static_assert(!has_magnitude<quantity<isq::voltage_phasor[V], std::complex<double>>>);

// a complex scalar is a valid degenerate 1D complex vector, so it has a magnitude too: the modulus
// |z| of its single component (symmetric with the real double case above)
static_assert(has_magnitude<cvel_1d>);

// the magnitude of a vector/tensor is a scalar quantity; a complex vector yields a real scalar
static_assert(QuantityOf<decltype(std::declval<vel_vec>().magnitude()), quantity_tensor_order::scalar>);
static_assert(QuantityOf<decltype(std::declval<stress_tensor>().magnitude()), quantity_tensor_order::scalar>);
static_assert(QuantityOf<decltype(std::declval<cvel_vec>().magnitude()), quantity_field::real>);
static_assert(QuantityOf<decltype(std::declval<cvel_1d>().magnitude()), quantity_field::real>);
#endif

static_assert(std::is_trivially_default_constructible_v<quantity<isq::length[m]>>);
static_assert(std::is_trivially_copy_constructible_v<quantity<isq::length[m]>>);
static_assert(std::is_trivially_move_constructible_v<quantity<isq::length[m]>>);
static_assert(std::is_trivially_copy_assignable_v<quantity<isq::length[m]>>);
static_assert(std::is_trivially_move_assignable_v<quantity<isq::length[m]>>);
static_assert(std::is_trivially_destructible_v<quantity<isq::length[m]>>);

static_assert(std::is_nothrow_default_constructible_v<quantity<isq::length[m]>>);
static_assert(std::is_nothrow_copy_constructible_v<quantity<isq::length[m]>>);
static_assert(std::is_nothrow_move_constructible_v<quantity<isq::length[m]>>);
static_assert(std::is_nothrow_copy_assignable_v<quantity<isq::length[m]>>);
static_assert(std::is_nothrow_move_assignable_v<quantity<isq::length[m]>>);
static_assert(std::is_nothrow_destructible_v<quantity<isq::length[m]>>);

static_assert(std::is_trivially_copyable_v<quantity<isq::length[m]>>);
static_assert(std::is_standard_layout_v<quantity<isq::length[m]>>);

static_assert(std::default_initializable<quantity<isq::length[m]>>);
static_assert(std::move_constructible<quantity<isq::length[m]>>);
static_assert(std::copy_constructible<quantity<isq::length[m]>>);
static_assert(std::equality_comparable<quantity<isq::length[m]>>);
static_assert(std::totally_ordered<quantity<isq::length[m]>>);
static_assert(std::regular<quantity<isq::length[m]>>);

static_assert(std::three_way_comparable<quantity<isq::length[m]>>);


//////////////////
// member values
//////////////////

static_assert(quantity<si::metre>::reference == si::metre);
static_assert(quantity<si::metre>::quantity_spec == kind_of<isq::length>);
static_assert(quantity<si::metre>::dimension == isq::dim_length);
static_assert(quantity<si::metre>::unit == si::metre);
static_assert(unit_for<quantity<si::metre>> == si::metre);
static_assert(reference_for<quantity<si::metre>> == si::metre);

static_assert(quantity<isq::length[m]>::reference == isq::length[m]);
static_assert(quantity<isq::length[m]>::quantity_spec == isq::length);
static_assert(quantity<isq::length[m]>::dimension == isq::dim_length);
static_assert(quantity<isq::length[m]>::unit == si::metre);
static_assert(unit_for<quantity<isq::length[m]>> == si::metre);
static_assert(reference_for<quantity<isq::length[m]>> == isq::length[m]);

static_assert(quantity<one>::reference == one);
static_assert(quantity<one>::quantity_spec == kind_of<dimensionless>);
static_assert(quantity<one>::dimension == dimension_one);
static_assert(quantity<one>::unit == one);
static_assert(unit_for<quantity<one>> == one);
static_assert(reference_for<quantity<one>> == one);

static_assert(quantity<dimensionless[one]>::reference == dimensionless[one]);
static_assert(quantity<dimensionless[one]>::quantity_spec == dimensionless);
static_assert(quantity<dimensionless[one]>::dimension == dimension_one);
static_assert(quantity<dimensionless[one]>::unit == one);
static_assert(unit_for<quantity<dimensionless[one]>> == one);
static_assert(reference_for<quantity<dimensionless[one]>> == dimensionless[one]);

static_assert(quantity<si::radian>::reference == si::radian);
static_assert(quantity<si::radian>::quantity_spec == kind_of<isq::angular_measure>);
static_assert(quantity<si::radian>::dimension == dimension_one);
static_assert(quantity<si::radian>::unit == si::radian);
static_assert(unit_for<quantity<si::radian>> == si::radian);
static_assert(reference_for<quantity<si::radian>> == si::radian);

static_assert(quantity<isq::angular_measure[rad]>::reference == isq::angular_measure[rad]);
static_assert(quantity<isq::angular_measure[rad]>::quantity_spec == isq::angular_measure);
static_assert(quantity<isq::angular_measure[rad]>::dimension == dimension_one);
static_assert(quantity<isq::angular_measure[rad]>::unit == si::radian);
static_assert(unit_for<quantity<isq::angular_measure[rad]>> == si::radian);
static_assert(reference_for<quantity<isq::angular_measure[rad]>> == isq::angular_measure[rad]);

/////////////////
// member types
/////////////////

static_assert(std::is_same_v<quantity<isq::length[m]>::rep, double>);
static_assert(std::is_same_v<rep_for<quantity<isq::length[m]>>, double>);
static_assert(std::is_same_v<quantity<isq::length[m], int>::rep, int>);
static_assert(std::is_same_v<rep_for<quantity<isq::length[m], int>>, int>);

[[maybe_unused]] volatile std::int16_t vint = 123;
static_assert(std::is_same_v<decltype(quantity(vint * m))::rep, std::int16_t>);
static_assert(std::is_same_v<decltype(quantity(vint, m))::rep, std::int16_t>);


////////////////////////////
// static member functions
////////////////////////////

static_assert(quantity<isq::length[m], int>::zero().numerical_value_in(m) == 0);
static_assert(quantity<isq::length[m], int>::min().numerical_value_in(m) == std::numeric_limits<int>::lowest());
static_assert(quantity<isq::length[m], int>::max().numerical_value_in(m) == std::numeric_limits<int>::max());
static_assert(quantity<isq::length[m], double>::zero().numerical_value_in(m) == 0.0);
static_assert(quantity<isq::length[m], double>::min().numerical_value_in(m) == std::numeric_limits<double>::lowest());
static_assert(quantity<isq::length[m], double>::max().numerical_value_in(m) == std::numeric_limits<double>::max());


/////////////////////////////////////////////////
// construction from value and a unit
/////////////////////////////////////////////////

static_assert(std::constructible_from<quantity<si::metre>, double, struct si::metre>);
static_assert(std::constructible_from<quantity<isq::length[m]>, double, decltype(isq::length[m])>);
static_assert(std::constructible_from<quantity<si::metre>, double, si::kilo_<struct si::metre>>);
static_assert(std::constructible_from<quantity<si::kilo<si::metre>>, double, struct si::metre>);

static_assert(std::constructible_from<quantity<si::metre, float>, double, struct si::metre>);
static_assert(std::constructible_from<quantity<isq::length[m], float>, double, decltype(isq::length[m])>);
static_assert(std::constructible_from<quantity<si::metre, float>, double, si::kilo_<struct si::metre>>);
static_assert(std::constructible_from<quantity<si::kilo<si::metre>, float>, double, struct si::metre>);

static_assert(std::constructible_from<quantity<si::metre, int>, int, struct si::metre>);
static_assert(std::constructible_from<quantity<isq::length[m], int>, int, decltype(isq::length[m])>);
static_assert(std::constructible_from<quantity<si::metre, int>, int, si::kilo_<struct si::metre>>);
static_assert(
  !std::constructible_from<quantity<si::kilo<si::metre>, int>, int, struct si::metre>);  // truncating unit conversion

static_assert(std::constructible_from<quantity<si::metre>, int, struct si::metre>);
static_assert(std::constructible_from<quantity<si::metre>, int, si::kilo_<struct si::metre>>);
static_assert(std::constructible_from<quantity<si::kilo<si::metre>>, int, struct si::metre>);

// truncating representation conversion
static_assert(!std::constructible_from<quantity<si::metre, int>, double, struct si::metre>);
static_assert(!std::constructible_from<quantity<si::metre, int>, double, si::kilo_<struct si::metre>>);
static_assert(!std::constructible_from<quantity<si::kilo<si::metre>, int>, double, struct si::metre>);

/////////////////////////////////////////////////
// no construction from value (unless unit one)
/////////////////////////////////////////////////

// construction from a value is private
static_assert(!std::constructible_from<quantity<isq::length[m]>, double>);
static_assert(!std::convertible_to<double, quantity<isq::length[m]>>);

static_assert(!std::constructible_from<quantity<isq::length[m], int>, int>);
static_assert(!std::convertible_to<int, quantity<isq::length[m], int>>);

static_assert(std::constructible_from<quantity<one>, double>);
static_assert(std::convertible_to<double, quantity<one>>);

static_assert(std::constructible_from<quantity<one>, int>);
static_assert(std::convertible_to<int, quantity<one>>);

static_assert(!std::constructible_from<quantity<one, int>, double>);  // truncating
static_assert(!std::convertible_to<double, quantity<one, int>>);      // truncating

static_assert(std::constructible_from<quantity<dimensionless[one]>, double>);
static_assert(std::convertible_to<double, quantity<dimensionless[one]>>);

static_assert(std::constructible_from<quantity<dimensionless[one]>, int>);
static_assert(std::convertible_to<int, quantity<dimensionless[one]>>);

static_assert(std::constructible_from<quantity<isq::rotation[one]>, double>);
static_assert(std::convertible_to<double, quantity<isq::rotation[one]>>);

static_assert(std::constructible_from<quantity<isq::angular_measure[one]>, double>);
static_assert(!std::convertible_to<double, quantity<isq::angular_measure[one]>>);

// a dimensionless quantity in `one` is not a number to construct another one from
QUANTITY_SPEC(wing_cleanliness, dimensionless, strict_kind);
QUANTITY_SPEC(polar_sink_factor, dimensionless, strict_kind);
static_assert(!std::constructible_from<quantity<polar_sink_factor[one]>, quantity<wing_cleanliness[one]>>);
static_assert(!std::constructible_from<quantity<polar_sink_factor[one], int>, quantity<wing_cleanliness[one], int>>);
static_assert(!std::constructible_from<quantity<polar_sink_factor[one], float>, quantity<wing_cleanliness[one]>>);
static_assert(!std::constructible_from<quantity<isq::strain[one]>, quantity<isq::refractive_index[one]>>);
static_assert(!std::constructible_from<quantity<isq::angular_measure[one]>, quantity<isq::solid_angular_measure[one]>>);
// its number and two explicit conversions the user writes are still fine
static_assert(std::constructible_from<double, quantity<wing_cleanliness[one]>>);
static_assert(std::constructible_from<quantity<dimensionless[one]>, quantity<wing_cleanliness[one]>>);
static_assert(std::constructible_from<quantity<polar_sink_factor[one]>, quantity<dimensionless[one]>>);


///////////////////////////////////////
// construction from another quantity
///////////////////////////////////////

// conversion only between convertible quantities
static_assert(std::constructible_from<quantity<isq::length[m]>, quantity<isq::length[m]>>);
static_assert(std::convertible_to<quantity<isq::length[m]>, quantity<isq::length[m]>>);
static_assert(std::constructible_from<quantity<isq::length[m]>, quantity<isq::distance[m]>>);
static_assert(std::convertible_to<quantity<isq::distance[m]>, quantity<isq::length[m]>>);
static_assert(std::constructible_from<quantity<isq::length[m]>, quantity<isq::length[km]>>);
static_assert(std::convertible_to<quantity<isq::length[km]>, quantity<isq::length[m]>>);

static_assert(std::constructible_from<quantity<si::hertz>, quantity<isq::frequency[Hz]>>);
static_assert(std::convertible_to<quantity<isq::frequency[Hz]>, quantity<si::hertz>>);
static_assert(std::constructible_from<quantity<one / si::second>, quantity<isq::frequency[Hz]>>);
static_assert(std::convertible_to<quantity<isq::frequency[Hz]>, quantity<one / si::second>>);
static_assert(std::constructible_from<quantity<si::hertz>, quantity<isq::frequency[one / si::second]>>);
static_assert(std::convertible_to<quantity<isq::frequency[one / si::second]>, quantity<si::hertz>>);

#if MP_UNITS_HOSTED
static_assert(std::constructible_from<quantity<si::volt, std::complex<double>>,
                                      quantity<isq::voltage_phasor[V], std::complex<double>>>);
static_assert(std::convertible_to<quantity<isq::voltage_phasor[V], std::complex<double>>,
                                  quantity<si::volt, std::complex<double>>>);
static_assert(std::constructible_from<quantity<isq::voltage_phasor[V], std::complex<double>>,
                                      quantity<si::volt, std::complex<double>>>);
static_assert(std::convertible_to<quantity<si::volt, std::complex<double>>,
                                  quantity<isq::voltage_phasor[V], std::complex<double>>>);

static_assert(std::constructible_from<quantity<si::metre, utility::cartesian_vector<double>>,
                                      quantity<isq::position_vector[m], utility::cartesian_vector<double>>>);
static_assert(std::convertible_to<quantity<isq::position_vector[m], utility::cartesian_vector<double>>,
                                  quantity<si::metre, utility::cartesian_vector<double>>>);
static_assert(std::constructible_from<quantity<isq::position_vector[m], utility::cartesian_vector<double>>,
                                      quantity<si::metre, utility::cartesian_vector<double>>>);
static_assert(std::convertible_to<quantity<si::metre, utility::cartesian_vector<double>>,
                                  quantity<isq::position_vector[m], utility::cartesian_vector<double>>>);
#endif


// conversion between different quantities not allowed
static_assert(!std::constructible_from<quantity<isq::length[m]>, quantity<isq::duration[s]>>);
static_assert(!std::convertible_to<quantity<isq::duration[s]>, quantity<isq::length[m]>>);
static_assert(!std::constructible_from<quantity<isq::length[m]>, quantity<isq::speed[m / s]>>);
static_assert(!std::convertible_to<quantity<isq::speed[m / s]>, quantity<isq::length[m]>>);
static_assert(!std::constructible_from<quantity<isq::frequency[Hz]>, quantity<isq::activity[Bq]>>);  // other kind
static_assert(!std::convertible_to<quantity<isq::activity[Bq]>, quantity<isq::frequency[Hz]>>);
static_assert(!std::constructible_from<quantity<isq::height[m]>, quantity<isq::width[m]>>);  // other branch
static_assert(!std::convertible_to<quantity<isq::width[m]>, quantity<isq::height[m]>>);
static_assert(!std::convertible_to<quantity<isq::length[m]>, quantity<isq::height[m]>>);  // downcast is explicit
static_assert(!std::constructible_from<quantity<m>, quantity<one>>);
static_assert(!std::constructible_from<quantity<one>, quantity<m / s>>);
static_assert(!std::constructible_from<quantity<m>, double, decltype(s)>);  // value with a unit of another quantity

// implicit conversion from another quantity only if non-truncating
static_assert(std::constructible_from<quantity<isq::length[m]>, quantity<isq::length[m], int>>);  // int -> double OK
static_assert(std::convertible_to<quantity<isq::length[m], int>, quantity<isq::length[m]>>);      // int -> double OK

static_assert(!std::constructible_from<quantity<isq::length[m], int>,
                                       quantity<isq::length[m]>>);  // truncating double -> int not allowed
static_assert(!std::convertible_to<quantity<isq::length[m]>,
                                   quantity<isq::length[m], int>>);  // truncating double -> int not allowed

static_assert(std::constructible_from<quantity<isq::length[m], int>,
                                      quantity<isq::length[km], int>>);  // kilometre<int> -> metre<int> OK
static_assert(std::convertible_to<quantity<isq::length[km], int>,
                                  quantity<isq::length[m], int>>);  // kilometre<int> -> metre<int> OK

static_assert(!std::constructible_from<quantity<isq::length[km], int>,
                                       quantity<isq::length[m], int>>);  // truncating metre<int> ->
                                                                         // kilometre<int> not allowed
static_assert(
  !std::convertible_to<quantity<isq::length[m], int>,
                       quantity<isq::length[km], int>>);  // truncating metre<int> -> kilometre<int> not allowed

// converting to double always OK
static_assert(std::constructible_from<quantity<isq::length[m]>, quantity<isq::length[km], int>>);
static_assert(std::convertible_to<quantity<isq::length[km], int>, quantity<isq::length[m]>>);
static_assert(std::constructible_from<quantity<isq::length[km]>, quantity<isq::length[m], int>>);
static_assert(std::convertible_to<quantity<isq::length[m], int>, quantity<isq::length[km]>>);

static_assert(!std::convertible_to<quantity<isq::angular_measure[rad]>, quantity<dimensionless[one]>>);
static_assert(!std::convertible_to<quantity<isq::angular_measure[rad]>, quantity<one>>);
static_assert(!std::convertible_to<quantity<rad>, quantity<one>>);
static_assert(!std::convertible_to<quantity<isq::angular_measure[one]>, quantity<dimensionless[one]>>);
static_assert(!std::convertible_to<quantity<isq::angular_measure[one]>, quantity<one>>);

// explicit-construction only
static_assert(std::constructible_from<quantity<isq::distance[m]>, quantity<isq::length[m]>>);
static_assert(!std::convertible_to<quantity<isq::length[m]>, quantity<isq::distance[m]>>);


///////////////////////
// obtaining a number
///////////////////////

static_assert(quantity<isq::length[m], int>(123 * m).numerical_value_in(m) == 123);
static_assert(quantity<isq::length[m], int>(2 * km).numerical_value_in(m) == 2000);
static_assert(quantity<isq::length[km], int>(2 * km).numerical_value_in(km) == 2);
static_assert(quantity<isq::length[km]>(1500 * m).numerical_value_in(km) == 1.5);

// numerical_value_in<Rep>(U): the number in another representation, refused wherever `in<Rep>(U)` is
static_assert(std::is_same_v<decltype((2 * km).numerical_value_in<double>(m)), double>);
static_assert((2 * km).numerical_value_in<double>(m) == 2000.);
static_assert((1500 * m).numerical_value_in<double>(km) == 1.5);
static_assert((1.5 * m).numerical_value_in<int>(mm, truncated) == 1500);
static_assert((2500 * m).numerical_value_in<long>(km, rounded) == 2);  // tie rounds to even
static_assert((2999 * m).numerical_value_in<long>(km, rounded_down) == 2);

template<typename Integral = quantity<si::metre, int>, typename Floating = quantity<si::metre>>
concept invalid_numerical_value_in = requires(Integral integral, Floating floating) {
  requires !requires { integral.template numerical_value_in<int>(km); };              // scaling down truncates
  requires !requires { floating.template numerical_value_in<int>(mm); };              // a floating-point value narrows
  requires !requires { integral.template numerical_value_in<int>(s); };               // not a unit of length
  requires !requires { floating.template numerical_value_in<double>(km, rounded); };  // nothing to round
  requires !requires { floating.template numerical_value_in<double>(km, rounded_down); };  // nothing to round
};
static_assert(invalid_numerical_value_in<>);


////////////////////////////////////////////////////////
// explicit conversion to a number (when unit is one)
////////////////////////////////////////////////////////

static_assert(!std::convertible_to<quantity<one>, double>);
static_assert(std::constructible_from<double, quantity<one>>);
static_assert(!std::convertible_to<quantity<one>, int>);
static_assert(std::constructible_from<int, quantity<one>>);
static_assert(!std::convertible_to<quantity<one, int>, double>);
static_assert(std::constructible_from<double, quantity<one, int>>);
static_assert(!std::convertible_to<quantity<isq::rotation[one]>, double>);
static_assert(std::constructible_from<double, quantity<isq::rotation[one]>>);
static_assert(!std::convertible_to<quantity<isq::rotation[one]>, int>);
static_assert(std::constructible_from<int, quantity<isq::rotation[one]>>);
static_assert(!std::convertible_to<quantity<isq::rotation[one], int>, double>);
static_assert(std::constructible_from<double, quantity<isq::rotation[one], int>>);
#if MP_UNITS_HOSTED
static_assert(!std::convertible_to<quantity<one, std::complex<double>>, std::complex<double>>);
static_assert(std::constructible_from<std::complex<double>, quantity<one, std::complex<double>>>);
static_assert(!std::convertible_to<quantity<one, double>, std::complex<double>>);
static_assert(std::constructible_from<std::complex<double>, quantity<one, double>>);
static_assert(
  !std::convertible_to<quantity<one, utility::cartesian_vector<double>>, utility::cartesian_vector<double>>);
static_assert(
  std::constructible_from<utility::cartesian_vector<double>, quantity<one, utility::cartesian_vector<double>>>);
static_assert(!std::convertible_to<quantity<one, double>, utility::cartesian_vector<double>>);
static_assert(std::constructible_from<utility::cartesian_vector<double>, quantity<one, double>>);
#endif

static_assert(!std::convertible_to<quantity<rad>, double>);
static_assert(!std::constructible_from<double, quantity<rad>>);
static_assert(!std::convertible_to<quantity<rad>, int>);
static_assert(!std::constructible_from<int, quantity<rad>>);
static_assert(!std::convertible_to<quantity<rad, int>, double>);
static_assert(!std::constructible_from<double, quantity<rad, int>>);
static_assert(!std::convertible_to<quantity<isq::angular_measure[one]>, double>);
static_assert(std::constructible_from<double, quantity<isq::angular_measure[one]>>);
static_assert(!std::convertible_to<quantity<isq::angular_measure[one]>, int>);
static_assert(std::constructible_from<int, quantity<isq::angular_measure[one]>>);
static_assert(!std::convertible_to<quantity<isq::angular_measure[one], int>, double>);
static_assert(std::constructible_from<double, quantity<isq::angular_measure[one], int>>);


///////////////////////////////////
// multiply syntax
///////////////////////////////////

static_assert(is_of_type<42 * m, quantity<si::metre, int>>);
static_assert(is_of_type<42. * km, quantity<si::kilo<si::metre>, double>>);
static_assert(is_of_type<42 * isq::height[m], quantity<isq::height[m], int>>);
static_assert(is_of_type<42. * isq::height[km], quantity<isq::height[km], double>>);
static_assert(is_of_type<isq::height(42 * m), quantity<isq::height[m], int>>);
static_assert(is_of_type<isq::height(42. * km), quantity<isq::height[km], double>>);

#if MP_UNITS_HOSTED

static_assert(
  is_of_type<utility::cartesian_vector{1., 2., 3.} * m, quantity<si::metre, utility::cartesian_vector<double>>>);
// self-referential constraint cycle when dividing utility::cartesian_vector<Quantity> by a unit
static_assert(requires { utility::cartesian_vector{0, 0, -60} * km / h; });

// `vector * unit` must not depend on value category: a named lvalue yields the same vector quantity as a
// prvalue (a `Reference`/`Quantity` operand is excluded from `cartesian_vector`'s element-wise scaling so
// the framework's `Rep * Reference` operator is the sole match). Regression for #809.
inline constexpr utility::cartesian_vector cvec_lvalue{1., 2., 3.};
static_assert(is_of_type<cvec_lvalue * m, quantity<si::metre, utility::cartesian_vector<double>>>);
static_assert(is_of_type<cvec_lvalue*(m / s), quantity<si::metre / si::second, utility::cartesian_vector<double>>>);
// scaling by a plain number stays a bare `cartesian_vector` (element-wise), unchanged by the guard
static_assert(is_of_type<cvec_lvalue * 2., utility::cartesian_vector<double>>);
static_assert(is_of_type<2. * cvec_lvalue, utility::cartesian_vector<double>>);
static_assert(is_of_type<cvec_lvalue / 2., utility::cartesian_vector<double>>);
// a scalar quantity over a *bare unit* (a `kind_of` reference) times a vector is unambiguous and yields a
// vector quantity over that kind, which the user pins to a concrete vector spec (`isq::velocity`)
static_assert(
  is_of_type<(1. * m / s) * cvec_lvalue, quantity<si::metre / si::second, utility::cartesian_vector<double>>>);
static_assert(
  is_of_type<cvec_lvalue * (1. * m / s), quantity<si::metre / si::second, utility::cartesian_vector<double>>>);
static_assert(std::constructible_from<quantity<isq::velocity[m / s], utility::cartesian_vector<double>>,
                                      decltype(cvec_lvalue * (1. * m / s))>);
// scaling a *scalar-character* quantity by a *vector* representation raises the tensor order, so the
// specific scalar spec cannot describe the result; the framework cannot infer the concrete vector
// sibling (that speed's is velocity), so the result is expressed over the spec's tensor-order-agnostic
// *kind*, which the caller pins to a concrete vector spec. Regression for #809.
static_assert(is_of_type<quantity<isq::speed[m / s]>{} * utility::cartesian_vector{0., -1., 0.},
                         quantity<kind_of<isq::speed>[m / s], utility::cartesian_vector<double>>>);
static_assert(is_of_type<utility::cartesian_vector{0., -1., 0.} * quantity<isq::speed[m / s]>{},
                         quantity<kind_of<isq::speed>[m / s], utility::cartesian_vector<double>>>);
static_assert(
  std::constructible_from<quantity<isq::velocity[m / s], utility::cartesian_vector<double>>,
                          decltype(quantity<isq::speed[m / s]>{} * utility::cartesian_vector{0., -1., 0.})>);
// scaling by a plain (scalar) number keeps the specific scalar spec - no order is raised
static_assert(is_of_type<quantity<isq::speed[m / s]>{} * 2., quantity<isq::speed[m / s], double>>);
// the real->complex *field* axis is not bridged this way: a real scalar spec rejects a complex rep
template<typename Rep>
concept speed_scales_by = requires(Rep r) { quantity<isq::speed[m / s]>{} * r; };
static_assert(speed_scales_by<utility::cartesian_vector<double>>);  // order raised -> kind
static_assert(!speed_scales_by<std::complex<double>>);              // field mismatch -> rejected
// Value / quantity raises order too: vector / speed -> kind of inverse(speed)
static_assert(is_of_type<utility::cartesian_vector{0., -1., 0.} / isq::speed(2. * m / s),
                         quantity<kind_of<inverse(isq::speed)>[s / m], utility::cartesian_vector<double>>>);
// the demotion uses the spec's *kind tree root* (`get_kind`), not the spec wrapped as-is: scaling a
// child scalar spec (`isq::width`, a kind of `isq::length`) by a vector yields a length-kind vector
// quantity, so a *sibling* vector spec such as `isq::position_vector` pins - which `kind_of<isq::width>`
// would not permit.
static_assert(std::constructible_from<quantity<isq::position_vector[m], utility::cartesian_vector<double>>,
                                      decltype(isq::width(2. * m) * utility::cartesian_vector{0., 1., 0.})>);
// the order-raising demotion also covers tensors (order 2): a scalar spec times a tensor representation
static_assert(is_of_type<isq::speed(2. * m / s) * utility::cartesian_tensor<double>{},
                         quantity<kind_of<isq::speed>[m / s], utility::cartesian_tensor<double>>>);
// defensive: the demotion is gated on a *scalar* spec, so a vector-character spec is never demoted to
// its kind - scaling it by a scalar keeps its exact spec
static_assert(is_of_type<quantity<isq::velocity[m / s], utility::cartesian_vector<double>>{} * 2.,
                         quantity<isq::velocity[m / s], utility::cartesian_vector<double>>>);

// utility::cartesian_vector<double>: unit conversion via UsesFloatingPointScaling (FP element type)
// Use bare SI units (no quantity spec) since isq::length is real_scalar, not vector
static_assert(quantity<si::kilo<si::metre>, utility::cartesian_vector<double>>(utility::cartesian_vector{1., 2., 3.} *
                                                                               km)
                .numerical_value_in(m) == utility::cartesian_vector{1000., 2000., 3000.});
static_assert(quantity<si::metre, utility::cartesian_vector<double>>(utility::cartesian_vector{2000., 4000., 6000.} * m)
                .numerical_value_in(km) == utility::cartesian_vector{2., 4., 6.});
// utility::cartesian_vector<int>: unit conversion via UsesIntegerScaling (integer element type)
static_assert(quantity<si::kilo<si::metre>, utility::cartesian_vector<int>>(utility::cartesian_vector{1, 2, 3} * km)
                .numerical_value_in(m) == utility::cartesian_vector{1000, 2000, 3000});
static_assert(
  std::constructible_from<quantity<si::metre, utility::cartesian_vector<int>>,
                          quantity<si::kilo<si::metre>, utility::cartesian_vector<int>>>);  // km→m: ×1000, OK
static_assert(
  !std::constructible_from<quantity<si::kilo<si::metre>, utility::cartesian_vector<int>>,
                           quantity<si::metre, utility::cartesian_vector<int>>>);  // m→km: ÷1000, truncating

#endif

// fixed-width FP: scaling factor is computed in long double and narrowed via static_cast
#if defined(__STDCPP_FLOAT32_T__)
static_assert(quantity<km, std::float32_t>(std::float32_t{2} * km).numerical_value_in(m) == std::float32_t{2000});
static_assert(quantity<m, std::float32_t>(std::float32_t{2000} * m).numerical_value_in(km) == std::float32_t{2});
#endif

///////////////////////////////////
// converting to a different unit
///////////////////////////////////

static_assert(is_of_type<(2. * km).in(m), quantity<si::metre>>);
static_assert(is_of_type<isq::length(2. * km).in(m), quantity<isq::length[m]>>);
static_assert(is_of_type<isq::height(2. * km).in(m), quantity<isq::height[m]>>);

static_assert(is_of_type<(2 * km).in<double>(m), quantity<si::metre>>);
static_assert(is_of_type<isq::length(2 * km).in<double>(m), quantity<isq::length[m]>>);
static_assert(is_of_type<isq::height(2 * km).in<double>(m), quantity<isq::height[m]>>);

static_assert(is_of_type<(2 * m).in<double>(), quantity<si::metre>>);
static_assert(is_of_type<isq::length(2 * m).in<double>(), quantity<isq::length[m]>>);
static_assert(is_of_type<isq::height(2 * m).in<double>(), quantity<isq::height[m]>>);

static_assert(quantity<isq::length[km]>(2. * km).in(km).numerical_value_in(km) == 2.);
static_assert(quantity<isq::length[km]>(2. * km).in(m).numerical_value_in(m) == 2000.);
static_assert(quantity<isq::length[m]>(2000. * m).in(km).numerical_value_in(km) == 2.);
static_assert(quantity<isq::length[km], int>(2 * km).in(km).numerical_value_in(km) == 2);
static_assert(quantity<isq::length[km], int>(2 * km).in(m).numerical_value_in(m) == 2000);

static_assert(is_of_type<(2. * km).in(m, truncated), quantity<si::metre>>);
static_assert(is_of_type<isq::length(2. * km).in(m, truncated), quantity<isq::length[m]>>);
static_assert(is_of_type<isq::height(2. * km).in(m, truncated), quantity<isq::height[m]>>);

static_assert(quantity<isq::length[km]>(2. * km).in(km, truncated).numerical_value_in(km) == 2.);
static_assert(quantity<isq::length[km]>(2. * km).in(m, truncated).numerical_value_in(m) == 2000.);
static_assert(quantity<isq::length[m]>(2000. * m).in(km, truncated).numerical_value_in(km) == 2.);
static_assert(quantity<isq::length[km], int>(2 * km).in(km, truncated).numerical_value_in(km) == 2);
static_assert(quantity<isq::length[km], int>(2 * km).in(m, truncated).numerical_value_in(m) == 2000);
static_assert(quantity<isq::length[m], int>(2000 * m).in(km, truncated).numerical_value_in(km) == 2);

// rounding policies for truncating unit conversions (integral representation, rational factor)
static_assert((1234 * m).in(km, truncated).numerical_value_in(km) == 1);
static_assert((1234 * m).in(km, rounded).numerical_value_in(km) == 1);
static_assert((1567 * m).in(km, rounded).numerical_value_in(km) == 2);
static_assert((1500 * m).in(km, rounded).numerical_value_in(km) == 2);  // tie rounds to even
static_assert((2500 * m).in(km, rounded).numerical_value_in(km) == 2);  // tie rounds to even
static_assert((3500 * m).in(km, rounded).numerical_value_in(km) == 4);  // tie rounds to even
static_assert((1234 * m).in(km, rounded_down).numerical_value_in(km) == 1);
static_assert((1234 * m).in(km, rounded_up).numerical_value_in(km) == 2);
static_assert((1000 * m).in(km, rounded_up).numerical_value_in(km) == 1);  // exact conversion needs no adjustment

// negative values: `truncated` rounds towards zero, `rounded_down` towards negative infinity
static_assert((-1234 * m).in(km, truncated).numerical_value_in(km) == -1);
static_assert((-1234 * m).in(km, rounded_down).numerical_value_in(km) == -2);
static_assert((-1234 * m).in(km, rounded_up).numerical_value_in(km) == -1);
static_assert((-1500 * m).in(km, rounded).numerical_value_in(km) == -2);  // tie rounds to even
static_assert((-1567 * m).in(km, rounded).numerical_value_in(km) == -2);

// rounding policies for representation type conversions
static_assert((1.5 * s).in<int>(rounded).numerical_value_in(s) == 2);
static_assert((2.5 * s).in<int>(rounded).numerical_value_in(s) == 2);  // tie rounds to even
static_assert((1.9 * s).in<int>(truncated).numerical_value_in(s) == 1);
static_assert((-1.9 * s).in<int>(truncated).numerical_value_in(s) == -1);
static_assert((-1.1 * s).in<int>(rounded_down).numerical_value_in(s) == -2);
static_assert((1.1 * s).in<int>(rounded_up).numerical_value_in(s) == 2);

// rounding policies for unit and representation type conversions in one step
static_assert((1.23 * s).in<int>(ms, rounded).numerical_value_in(ms) == 1230);

// a floating-point destination accepts only `truncated` (static_cast semantics)
static_assert((1.5 * km).in(m, truncated).numerical_value_in(m) == 1500.);

// Values at or above 2^52 are already integral, so rounding must return them untouched
// rather than round-trip them through a narrower integer type.
static_assert((1.e19 * mm).in<std::int64_t>(m, rounded).numerical_value_in(m) == 10'000'000'000'000'000LL);
static_assert((-1.e19 * mm).in<std::int64_t>(m, rounded).numerical_value_in(m) == -10'000'000'000'000'000LL);

// numerical value accessor with a rounding policy
static_assert((1567 * m).numerical_value_in(km, truncated) == 1);
static_assert((1567 * m).numerical_value_in(km, rounded) == 2);

template<template<auto, typename> typename Q>
concept invalid_rounding_policy = requires {
  // a floating-point destination keeps the fractional part, so there is nothing to round
  requires !requires { Q<isq::length[m], double>(2500. * m).in(km, rounded); };
  requires !requires { Q<isq::length[km], double>(2. * km).in(m, rounded_down); };
  requires !requires { Q<isq::length[km], double>(2. * km).in(m, rounded_up); };
  requires !requires { Q<isq::length[m], double>(2. * m).template in<float>(rounded_down); };
  requires !requires { Q<isq::length[m], int>(2500 * m).template in<double>(km, rounded); };
};
static_assert(invalid_rounding_policy<quantity>);

#if MP_UNITS_HOSTED
// A complex representation has no single value to compare against a rounding boundary, so an
// adjusting policy is unavailable where rounding would actually happen (an integral destination).
// Its floating-point conversions round nothing, so they accept only `truncated`.
template<typename Policy>
concept phasor_conversion_valid =
  requires(quantity<isq::voltage_phasor[V], std::complex<double>> q, Policy p) { q.in(mV, p); };
static_assert(phasor_conversion_valid<truncated_t>);
static_assert(!phasor_conversion_valid<rounded_t>);
static_assert(!phasor_conversion_valid<rounded_down_t>);
static_assert(!phasor_conversion_valid<rounded_up_t>);
#endif

// A representation type that scales itself through `operator*(T, UnitMagnitude)` is given no rounding
// mode, so a unit conversion accepts only the truncation its own operator applies
struct self_scaling_count {
  // the arithmetic makes it a representation type, and only the constraints below look at it
  std::int64_t count;
  constexpr self_scaling_count() = default;
  constexpr explicit self_scaling_count(std::int64_t value) : count(value) {}
  constexpr self_scaling_count operator-() const { return self_scaling_count{-count}; }
  [[maybe_unused]] friend constexpr self_scaling_count operator+(self_scaling_count lhs, self_scaling_count rhs)
  {
    return self_scaling_count{lhs.count + rhs.count};
  }
  [[maybe_unused]] friend constexpr self_scaling_count operator-(self_scaling_count lhs, self_scaling_count rhs)
  {
    return self_scaling_count{lhs.count - rhs.count};
  }
  [[maybe_unused]] friend constexpr self_scaling_count operator*(self_scaling_count lhs, self_scaling_count rhs)
  {
    return self_scaling_count{lhs.count * rhs.count};
  }
  [[maybe_unused]] friend constexpr self_scaling_count operator/(self_scaling_count lhs, self_scaling_count rhs)
  {
    return self_scaling_count{lhs.count / rhs.count};
  }
  [[maybe_unused]] friend constexpr auto operator<=>(self_scaling_count, self_scaling_count) = default;
  template<UnitMagnitude M>
  friend constexpr self_scaling_count operator*(self_scaling_count value, M)
  {
    return self_scaling_count{scale_by_magnitude<std::int64_t>(M{}, value.count)};
  }
};

template<typename Rep>
concept self_scaling_rounding_rejected = requires(quantity<m, Rep> qty) {
  requires requires { value_cast<km>(qty); };
  requires requires { value_cast<km>(qty, truncated); };
  requires !requires { value_cast<km>(qty, rounded); };
  requires !requires { qty.in(km, rounded_down); };
  requires !requires { qty.numerical_value_in(km, rounded_up); };
};
static_assert(self_scaling_rounding_rejected<self_scaling_count>);

#if MP_UNITS_HOSTED
// An irrational factor scales a plain integer through a fixed-point approximation, so a vector of
// integers, which has no single integer to scale, needs a floating-point element type for it
inline constexpr struct pi_metre final : named_unit<"pi_m", pi * si::metre> {
} pi_metre;

template<typename Rep>
concept irrationally_scalable = requires(quantity<isq::displacement[pi_metre], Rep> qty) { value_cast<m>(qty); };
static_assert(irrationally_scalable<utility::cartesian_vector<double>>);
static_assert(!irrationally_scalable<utility::cartesian_vector<int>>);
#endif

static_assert((15. * m).in(nm).numerical_value_in(m) == 15.);
static_assert((15'000. * nm).in(m).numerical_value_in(nm) == 15'000.);

// check if unit conversion works - don't bother about the actual result
static_assert((1. * rad + 1. * deg).in(rad) != 0 * rad);
static_assert((1. * rad + 1. * deg).in(deg) != 0 * deg);
static_assert((1. * rad + 1. * deg).in(one) != isq::angular_measure(0 * one));

#if MP_UNITS_HOSTED
static_assert(((2.f + 1if) * isq::voltage_phasor[V]).in(mV).numerical_value_in(mV) == 2000.f + 1000if);
static_assert(((2.f + 1if) * isq::voltage_phasor[V]).in(mV).numerical_value_in(V) == 2.f + 1if);
static_assert(((2. + 1i) * isq::voltage_phasor[V]).in(mV).numerical_value_in(mV) == 2000. + 1000i);
static_assert(((2. + 1i) * isq::voltage_phasor[V]).in(mV).numerical_value_in(V) == 2. + 1i);
static_assert(((2.L + 1il) * isq::voltage_phasor[V]).in(mV).numerical_value_in(mV) == 2000.L + 1000il);
static_assert(((2.L + 1il) * isq::voltage_phasor[V]).in(mV).numerical_value_in(V) == 2.L + 1il);

static_assert((v{1., 2., 3.} * isq::position_vector[m]).in(mm).numerical_value_in(mm) == v{1000., 2000., 3000.});
static_assert((v{1., 2., 3.} * isq::position_vector[m]).in(mm).numerical_value_in(m) == v{1., 2., 3.});
#endif

template<template<auto, typename> typename Q>
concept invalid_unit_conversion = requires {
  requires !requires { Q<isq::length[m], int>(2000 * m).in(km); };     // truncating conversion
  requires !requires { Q<isq::length[m], int>(2 * m).in(s); };         // unit of a different quantity & dimension
  requires !requires { Q<isq::frequency[Hz], int>(60 * Hz).in(Bq); };  // unit of a different kind (same dimension)

  requires !requires { Q<isq::length[m], int>(2 * m).in(s, truncated); };  // unit of a different quantity & dimension
  requires !requires {
    Q<isq::frequency[Hz], int>(60 * Hz).in(Bq, truncated);
  };  // unit of a different kind (same dimension)
};
static_assert(invalid_unit_conversion<quantity>);

static_assert(quantity<isq::length[km]>(2. * km).numerical_value_in(km) == 2.);
static_assert(quantity<isq::length[km]>(2. * km).numerical_value_in(m) == 2000.);
static_assert(quantity<isq::length[m]>(2000. * m).numerical_value_in(km) == 2.);
static_assert(quantity<isq::length[km], int>(2 * km).numerical_value_in(km) == 2);
static_assert(quantity<isq::length[km], int>(2 * km).numerical_value_in(m) == 2000);

template<template<auto, typename> typename Q>
concept invalid_getter_with_unit_conversion = requires {
  requires !requires { Q<isq::length[m], int>(2000 * m).numerical_value_in(km); };     // truncating conversion
  requires !requires { Q<isq::length[m], int>(2 * m).numerical_value_in(s); };         // invalid unit
  requires !requires { Q<isq::frequency[Hz], int>(60 * Hz).numerical_value_in(Bq); };  // unit of a different kind
};
static_assert(invalid_getter_with_unit_conversion<quantity>);

// a reference to the stored number is handed out in an equivalent unit of the same kind
static_assert(requires(quantity<isq::frequency[Hz], int> freq) {
  { freq.numerical_value_ref_in(one / s) } -> std::same_as<int&>;
});

template<template<auto, typename> typename Q>
concept invalid_reference_getter =
  requires(Q<isq::length[m], int> q, Q<isq::frequency[Hz], int> freq, const Q<isq::frequency[Hz], int> const_freq) {
    requires !requires { q.numerical_value_ref_in(km); };                             // non-equivalent unit
    requires !requires { q.numerical_value_ref_in(s); };                              // unit of a different quantity
    requires !requires { Q<isq::length[m], int>(2 * m).numerical_value_ref_in(m); };  // temporary
    requires !requires { freq.numerical_value_ref_in(Bq); };        // unit of a different kind (same magnitude)
    requires !requires { const_freq.numerical_value_ref_in(Bq); };  // unit of a different kind (same magnitude)
  };
static_assert(invalid_reference_getter<quantity>);


///////////////////////////////////////
// derived quantities
///////////////////////////////////////

template<Reference auto R, basic_fixed_string additional_nttp_argument,
         RepresentationOf<get_quantity_spec(R)> Rep = double>
struct child_quantity : quantity<R, Rep> {
  using quantity_type = quantity<R, Rep>;
  static constexpr auto reference = R;
  static constexpr auto quantity_spec = quantity_type::quantity_spec;
  static constexpr auto dimension = quantity_type::dimension;
  static constexpr auto unit = quantity_type::unit;
  using rep = Rep;

  child_quantity() = default;
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  constexpr explicit(false) child_quantity(const quantity_type& t) : quantity_type(t) {}
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  constexpr explicit(false) child_quantity(quantity_type&& qt) : quantity_type(std::move(qt)) {}

  constexpr child_quantity& operator=(const quantity_type& qt)
  {
    quantity_type::operator=(qt);
    return *this;
  }
  constexpr child_quantity& operator=(quantity_type&& qt)
  {
    quantity_type::operator=(std::move(qt));
    return *this;
  }
  // NOLINTBEGIN(google-explicit-constructor, hicpp-explicit-conversions)
  constexpr explicit(false) operator quantity_type&() & noexcept { return *this; }
  constexpr explicit(false) operator const quantity_type&() const& noexcept { return *this; }
  constexpr explicit(false) operator quantity_type&&() && noexcept { return *this; }
  constexpr explicit(false) operator const quantity_type&&() const&& noexcept { return *this; }
  // NOLINTEND(google-explicit-constructor, hicpp-explicit-conversions)
};

static_assert(Quantity<child_quantity<isq::length[m], "NTTP type description">>);

constexpr QuantityOf<isq::length> auto get_length_child_quantity() noexcept
{
  child_quantity<isq::length[m], "NTTP type description"> dist{};
  dist += 1 * m;
  dist = dist + 1 * m;
  dist *= 0.5;
  return dist;
}
static_assert(get_length_child_quantity() == 1 * m);


//////////////////////////////////////
// a product converts to its own unit
//////////////////////////////////////

// `q1 * q2` has the unit `U1 * U2` and the quantity specification `Q1 * Q2`, and the kind of
// `U1 * U2` is the kinds of `U1` and `U2` multiplied into one product, so the product converts to
// its own unit only if that one kind reaches `Q1 * Q2`. Angles, solid angles, and plain numbers are
// where that used to fail: `kg m² rad/s` carries one angle, and `angular_velocity *
// moment_of_inertia` carries one and takes one away again (a moment of inertia is defined over an
// angular velocity), so read as one product the angle looked lost, and the angle of `rad/s` died
// against the `rotation` in `rotation * angular_velocity` before `angular_velocity` was expanded.
template<auto R>
concept has_own_unit =
  UnitOf<MP_UNITS_NONCONST_TYPE(get_unit(R)), get_quantity_spec(R)> && requires(quantity<R> q) { q.in(get_unit(R)); };

template<auto R1, auto R2>
consteval bool products_have_own_units()
{
  bool result = true;
  if constexpr (requires { R1 * R2; }) result = result && has_own_unit<R1 * R2>;
  if constexpr (requires { R1 / R2; }) result = result && has_own_unit<R1 / R2>;
  return result;
}

template<auto R, auto... Rs>
consteval bool products_with_each_have_own_units()
{
  return (... && products_have_own_units<R, Rs>());
}

// every ordered pair of the references, products and quotients
template<auto... Rs>
consteval bool all_products_have_own_units()
{
  return (... && products_with_each_have_own_units<Rs, Rs...>());
}

static_assert(all_products_have_own_units<isq::angular_velocity[rad / s], isq::angular_measure[rad],
                                          isq::solid_angular_measure[sr], isq::radiant_intensity[W / sr],
                                          isq::radiance[W / (sr * m2)], isq::rotation[one], dimensionless[percent],
                                          isq::moment_of_inertia[kg * m2], isq::power[W], isq::action[J * s]>());

// the pairs that regressed when the conversion engine was rewritten
static_assert(has_own_unit<isq::angular_velocity[rad / s] * isq::moment_of_inertia[kg * m2]>);  // L = I ω
static_assert(has_own_unit<isq::moment_of_inertia[kg * m2] * isq::angular_velocity[rad / s]>);
static_assert(has_own_unit<isq::angular_acceleration[rad / s2] * isq::moment_of_inertia[kg * m2]>);  // M = I α
static_assert(has_own_unit<isq::torque[N * m] * isq::power[W]>);
static_assert(has_own_unit<isq::torque[N * m] * isq::radiant_intensity[W / sr]>);
static_assert(has_own_unit<isq::action[J * s] * isq::torque[N * m]>);
static_assert(has_own_unit<isq::rotation[one] * isq::angular_velocity[rad / s]>);  // the angle hides in the velocity
static_assert(has_own_unit<isq::rotation[one] / isq::radiance[W / (sr * m2)]>);
static_assert(has_own_unit<isq::radiant_intensity[W / sr] / isq::rotation[one]>);

// units that cancel between the operands
static_assert(has_own_unit<isq::angular_impulse[N * m * s] * isq::power[W]>);  // `s` against the `1/s` in `W`
static_assert(has_own_unit<isq::power[W] * isq::angular_impulse[N * m * s]>);
static_assert(has_own_unit<isq::angular_impulse[N * m * s] * isq::radiant_intensity[W / sr]>);
static_assert(has_own_unit<isq::torque[N * m] * isq::radiance[W / (sr * m2)]>);                  // `m` against `m⁻²`
static_assert(has_own_unit<isq::phase_coefficient[rad / m] * isq::moment_of_inertia[kg * m2]>);  // `kg m rad`
static_assert(has_own_unit<isq::angular_repetency[rad / m] * isq::moment_of_inertia[kg * m2]>);
static_assert(has_own_unit<isq::angular_velocity[rad / s] * isq::moment_of_inertia[kg * m2] * isq::time[s]>);
static_assert(has_own_unit<isq::angular_velocity[rad / s] * isq::moment_of_inertia[kg * m2] * isq::rotation[one]>);
static_assert(has_own_unit<isq::rotation[one] * isq::moment_of_inertia[kg * m2] * isq::angular_velocity[rad / s]>);
static_assert(has_own_unit<isq::angular_velocity[rad / s] * isq::moment_of_inertia[kg * m2] * isq::rotation[one] *
                           isq::rotation[one]>);
static_assert(has_own_unit<isq::torque[N * m] * isq::power[W] / isq::area[m2]>);
static_assert(has_own_unit<isq::torque[N * m] * isq::power[W] / isq::acceleration[m / s2]>);
static_assert(has_own_unit<isq::torque[N * m] * isq::radiant_intensity[W / sr] / isq::acceleration[m / s2]>);

// a typed quantity times a simple one: the simple one's kinds become kind factors of the product
static_assert(has_own_unit<isq::angular_velocity[rad / s] * (kg * m2)>);
static_assert(has_own_unit<(rad / s) * isq::moment_of_inertia[kg * m2]>);
static_assert(has_own_unit<isq::torque[N * m] * W>);
static_assert(has_own_unit<isq::angular_impulse[N * m * s] * W>);
static_assert(has_own_unit<isq::torque[N * m] * isq::power[W] / m2>);

/////////
// CTAD
/////////

static_assert(std::is_same_v<decltype(quantity{123 * m})::rep, int>);
static_assert(std::is_same_v<decltype(quantity{123. * m})::rep, double>);
static_assert(quantity{123. * m}.unit == si::metre);
static_assert(quantity{123. * m}.quantity_spec == kind_of<isq::length>);
static_assert(quantity{123. * h}.unit == si::hour);
static_assert(quantity{123. * h}.quantity_spec == kind_of<isq::duration>);
static_assert(std::is_same_v<decltype(quantity{123})::rep, int>);
static_assert(std::is_same_v<decltype(quantity{123.})::rep, double>);
static_assert(quantity{123}.unit == one);
static_assert(quantity{123}.quantity_spec == kind_of<dimensionless>);

#if MP_UNITS_HOSTED
static_assert(quantity{123. + 1i}.unit == one);
static_assert(quantity{123. + 1i}.quantity_spec == kind_of<dimensionless>);

static_assert(quantity{v{1., 2., 3}}.unit == one);
static_assert(quantity{v{1., 2., 3}}.quantity_spec == kind_of<dimensionless>);

using namespace std::chrono_literals;
static_assert(std::is_same_v<decltype(quantity{123s})::rep, std::chrono::seconds::rep>);
static_assert(std::is_same_v<rep_for<decltype(quantity{123s})>, std::chrono::seconds::rep>);

static_assert(
  std::is_same_v<decltype(quantity{123.s})::rep, decltype(::operator""s(static_cast<long double>(123.)))::rep>);
static_assert(
  std::is_same_v<rep_for<decltype(quantity{123.s})>, decltype(::operator""s(static_cast<long double>(123.)))::rep>);
static_assert(quantity{24h}.unit == si::hour);
static_assert(unit_for<decltype(quantity{24h})> == si::hour);
static_assert(reference_for<decltype(quantity{24h})> == si::hour);
static_assert(quantity{24h}.quantity_spec == kind_of<isq::duration>);
#endif

////////////////////////
// assignment operator
////////////////////////

static_assert([] {
  auto l1 = 1 * m, l2 = 2 * m;
  return l2 = l1;
}()
                .numerical_value_in(m) == 1);
static_assert([] {
  const auto l1 = 1 * m;
  auto l2 = 2 * m;
  return l2 = l1;
}()
                .numerical_value_in(m) == 1);
static_assert([]() {
  auto l1 = 1 * m, l2 = 2 * m;
  return l2 = std::move(l1);  // NOLINT(*-move-const-arg)
}()
                .numerical_value_in(m) == 1);

static_assert([]() {
  quantity q(1);
  return q = 2;
}()
                .numerical_value_in(one) == 2);

////////////////////
// unary operators
////////////////////

static_assert((+123 * m).numerical_value_in(m) == 123);
static_assert((-123 * m).numerical_value_in(m) == -123);
static_assert((+(-123 * m)).numerical_value_in(m) == -123);
static_assert((-(-123 * m)).numerical_value_in(m) == 123);

static_assert([](auto val) {
  const auto vv = val++;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(val, vv);
}(123 * m) == std::pair(124 * m, 123 * m));
static_assert([](auto val) {
  const auto vv = ++val;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(val, vv);
}(123 * m) == std::pair(124 * m, 124 * m));
static_assert([](auto val) {
  const auto vv = val--;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(val, vv);
}(123 * m) == std::pair(122 * m, 123 * m));
static_assert([](auto val) {
  const auto vv = --val;  // NOLINT(bugprone-inc-dec-in-conditions)
  return std::pair(val, vv);
}(123 * m) == std::pair(122 * m, 122 * m));

static_assert(std::is_same_v<decltype((+(short{0} * m)).numerical_value_in(m)), int>);


////////////////////////
// compound assignment
////////////////////////

// same type
static_assert([q = 1 * m]() mutable { return q += 1 * m; }().numerical_value_in(m) == 2);
static_assert([q = 2 * m]() mutable { return q -= 1 * m; }().numerical_value_in(m) == 1);
static_assert([q = 1 * m]() mutable { return q *= 2; }().numerical_value_in(m) == 2);
static_assert([q = 2 * m]() mutable { return q /= 2; }().numerical_value_in(m) == 1);
static_assert([q = 1 * m]() mutable { return q *= 2 * one; }().numerical_value_in(m) == 2);
static_assert([q = 2 * m]() mutable { return q /= 2 * one; }().numerical_value_in(m) == 1);
static_assert([q = 7 * m]() mutable { return q %= 2 * m; }().numerical_value_in(m) == 1);

#if MP_UNITS_HOSTED
static_assert([q = (1. + 1i) * V]() mutable { return q += (1. + 1i) * V; }().numerical_value_in(V) == 2. + 2i);
static_assert([q = (2. + 2i) * V]() mutable { return q -= (1. + 1i) * V; }().numerical_value_in(V) == 1. + 1i);
static_assert([q = (1. + 1i) * V]() mutable { return q += 1. * V; }().numerical_value_in(V) == 2. + 1i);
static_assert([q = (2. + 2i) * V]() mutable { return q -= 1. * V; }().numerical_value_in(V) == 1. + 2i);
static_assert([q = (1. + 1i) * V]() mutable { return q *= 2.; }().numerical_value_in(V) == 2. + 2i);
static_assert([q = (2. + 2i) * V]() mutable { return q /= 2.; }().numerical_value_in(V) == 1. + 1i);
static_assert([q = (1. + 1i) * V]() mutable { return q *= 2. * one; }().numerical_value_in(V) == 2. + 2i);
static_assert([q = (2. + 2i) * V]() mutable { return q /= 2. * one; }().numerical_value_in(V) == 1. + 1i);
static_assert([q = (1. + 1i) * V]() mutable { return q *= (2. + 1i) * one; }().numerical_value_in(V) ==
              (1. + 1i) * (2. + 1i));
static_assert([q = (2. + 2i) * V]() mutable { return q /= (2. + 1i) * one; }().numerical_value_in(V) ==
              (2. + 2i) / (2. + 1i));

static_assert([q = v{1., 2., 3.} * m]() mutable { return q += v{1., 2., 3.} * m; }().numerical_value_in(m) ==
              v{2., 4., 6.});
static_assert([q = v{2., 4., 6.} * m]() mutable { return q -= v{1., 2., 3.} * m; }().numerical_value_in(m) ==
              v{1., 2., 3.});
static_assert([q = v{1., 2., 3.} * m]() mutable { return q *= 2.; }().numerical_value_in(m) == v{2., 4., 6.});
static_assert([q = v{2., 4., 6.} * m]() mutable { return q /= 2.; }().numerical_value_in(m) == v{1., 2., 3.});
static_assert([q = v{1., 2., 3.} * m]() mutable { return q *= 2. * one; }().numerical_value_in(m) == v{2., 4., 6.});
static_assert([q = v{2., 4., 6.} * m]() mutable { return q /= 2. * one; }().numerical_value_in(m) == v{1., 2., 3.});
#endif

// different representation types
static_assert([q = 2.5 * m]() mutable { return q += 3 * m; }().numerical_value_in(m) == 5.5);
static_assert([q = 5.5 * m]() mutable { return q -= 3 * m; }().numerical_value_in(m) == 2.5);
static_assert([q = 2.5 * m]() mutable { return q *= 3; }().numerical_value_in(m) == 7.5);
static_assert([q = 7.5 * m]() mutable { return q /= 3; }().numerical_value_in(m) == 2.5);
static_assert([q = 2.5 * m]() mutable { return q *= 3 * one; }().numerical_value_in(m) == 7.5);
static_assert([q = 7.5 * m]() mutable { return q /= 3 * one; }().numerical_value_in(m) == 2.5);

// different units
static_assert([q = 1 * m]() mutable { return q += 1 * km; }().numerical_value_in(m) == 1001);
static_assert([q = 2000 * m]() mutable { return q -= 1 * km; }().numerical_value_in(m) == 1000);
static_assert([q = 3500 * m]() mutable { return q %= 1 * km; }().numerical_value_in(m) == 500);
// the right operand scales to the unit of the left one only in the representation of the left one
static_assert([q = 1. * km]() mutable { return q += 500 * m; }().numerical_value_in(km) == 1.5);
static_assert([q = 1. * km]() mutable { return q -= 500 * m; }().numerical_value_in(km) == 0.5);
#if MP_UNITS_HOSTED
static_assert([q = (1000. + 1000i) * V]() mutable { return q += (1. + 1i) * kV; }().numerical_value_in(V) ==
              2000. + 2000i);
static_assert([q = (2000. + 2000i) * V]() mutable { return q -= (1. + 1i) * kV; }().numerical_value_in(V) ==
              1000. + 1000i);
static_assert([q = (v{1000., 2000., 3000.} * m)]() mutable { return q += v{1., 2., 3.} * km; }().numerical_value_in(
                m) == v{2000., 4000., 6000.});
static_assert([q = (v{2000., 4000., 6000.} * m)]() mutable { return q -= v{1., 2., 3.} * km; }().numerical_value_in(
                m) == v{1000., 2000., 3000.});
#endif

// convertible quantity types
static_assert([q = isq::length(1 * m)]() mutable { return q += isq::height(1 * m); }().numerical_value_in(m) == 2);
static_assert([q = isq::length(2 * m)]() mutable { return q -= isq::height(1 * m); }().numerical_value_in(m) == 1);
static_assert([q = isq::length(7 * m)]() mutable { return q %= isq::height(2 * m); }().numerical_value_in(m) == 1);

static_assert([q = std::uint8_t{255} * m]() mutable { return q %= 256 * m; }().numerical_value_in(m) ==
              [] {
                std::uint8_t ui(255);
                return ui %= 256;
              }());
static_assert([q = std::uint8_t{255} * m]() mutable { return q %= 257 * m; }().numerical_value_in(m) ==
              [] {
                std::uint8_t ui(255);
                return ui %= 257;
              }());

// lack of consistency with binary operator
static_assert(
  is_of_type<1 * (isq::length / isq::duration)[m / s] + 1 * isq::speed[m / s], quantity<isq::speed[m / s], int>>);
static_assert(
  is_of_type<[q = 1 * (isq::length / isq::duration)[m / s]]() mutable { return q += 1 * isq::speed[m / s]; }(),
             quantity<(isq::length / isq::duration)[m / s], int>>);

template<template<auto, typename> typename Q>
concept invalid_compound_assignments = requires() {
  // truncating not allowed
  requires !requires(Q<isq::length[m], int> l) { l += 2.5 * m; };
  requires !requires(Q<isq::length[m], int> l) { l -= 2.5 * m; };
  requires !requires(Q<isq::length[km], int> l) { l += 2 * isq::length[m]; };
  requires !requires(Q<isq::length[km], int> l) { l -= 2 * isq::length[m]; };
  requires !requires(Q<isq::length[km], int> l) { l %= 2 * isq::length[m]; };
  requires !requires(Q<isq::length[km], int> l) { l %= 2 * percent; };
  requires !requires(Q<isq::length[km], int> l) { l %= 2. * percent; };
  requires !requires(Q<isq::length[m], int> l) { l *= 2.5; };
  requires !requires(Q<isq::length[m], int> l) { l /= 2.5; };
  requires !requires(Q<isq::length[m], int> l) { l *= 2.5 * one; };
  requires !requires(Q<isq::length[m], int> l) { l /= 2.5 * one; };

  // compound assignment with a non-convertible quantity not allowed
  requires !requires(Q<isq::height[m], int> l) { l += 2 * isq::length[m]; };
  requires !requires(Q<isq::height[m], int> l) { l -= 2 * isq::length[m]; };
  requires !requires(Q<isq::height[m], int> l) { l %= 2 * isq::length[m]; };

  // dimensionless quantities with a unit different than `one`
  requires !requires(Q<isq::length[km], int> l) { l *= 1 * (km / m); };
  requires !requires(Q<isq::length[km], int> l) { l /= 1 * (km / m); };
  requires !requires(Q<isq::length[km], int> l) { l %= 1 * (km / m); };

  // only quantities can be added or subtracted
  requires !requires(Q<isq::length[m], int> l) { l += 2; };
  requires !requires(Q<isq::length[m], int> l) { l -= 2; };

  // compound multiply/divide by another quantity not allowed
  requires !requires(Q<isq::length[m], int> l) { l *= 2 * m; };
  requires !requires(Q<isq::length[m], int> l) { l /= 2 * m; };

  // modulo operations on a floating point representation not allowed
  requires !requires(Q<isq::length[m], double> l) { l %= 2.; };
  requires !requires(Q<isq::length[m], double> l) { l %= 2; };
  requires !requires(Q<isq::length[m], double> l) { l %= 2. * m; };
  requires !requires(Q<isq::length[m], double> l) { l %= 2 * m; };
  requires !requires(Q<isq::length[m], int> l) { l %= 2. * m; };

#if MP_UNITS_HOSTED
  // modulo operations on a complex representation type not allowed
  requires !requires(Q<si::volt, std::complex<double>> l) { l %= (2. + 2i) * V; };

  // modulo operations on a vector representation type not allowed
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l %= v{2.} * m; };

  // arithmetics of vector and scalar quantities not allowed
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l += 2. * m; };
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l -= 2. * m; };

  // multiplication and division of vector quantities not allowed
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l *= v{1., 2., 3.}; };
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l /= v{1., 2., 3.}; };
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l *= v{1., 2., 3.} * one; };
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l /= v{1., 2., 3.} * one; };
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l *= v{1., 2., 3.} * m; };
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> l) { l /= v{1., 2., 3.} * m; };
#endif

  // no unit constants
  requires !requires(Q<isq::length[m], int> l) { l += m; };
  requires !requires(Q<isq::length[m], int> l) { l -= m; };
  requires !requires(Q<isq::length[m], int> l) { l *= m; };
  requires !requires(Q<isq::length[m], int> l) { l /= m; };
  requires !requires(Q<isq::length[m], int> l) { l %= m; };
};
static_assert(invalid_compound_assignments<quantity>);


////////////////////
// binary operators
////////////////////

template<template<auto, typename> typename Q>
concept invalid_binary_operations = requires {
  // no crossdimensional addition and subtraction
  requires !requires { 1 * s + Q<isq::length[m], int>(1 * m); };
  requires !requires { 1 * s - Q<isq::length[m], int>(1 * m); };

  // no floating-point modulo
  requires !requires(Q<isq::length[m], double> a) { a % (2 * m); };
  requires !requires(Q<isq::length[m], double> a) { 2 * m % a; };
  requires !requires(Q<isq::length[m], double> a) { a % 2; };
  requires !requires(Q<isq::length[m], double> a, Q<isq::length[m], double> b) { a % b; };
  requires !requires(Q<isq::length[m], double> a, Q<isq::length[m], int> b) { a % b; };
  requires !requires(Q<isq::length[m], double> a, Q<isq::length[m], int> b) { b % a; };

#if MP_UNITS_HOSTED
  // no complex modulo
  requires !requires(Q<si::volt, std::complex<double>> a) { a % ((2. + 2i) * V); };
  // no vector modulo
  requires !requires(Q<si::metre, utility::cartesian_vector<double>> a) { a % (v{2.} * m); };
#endif

  // raw numbers
  requires !requires { Q<isq::length[m], int>(1 * m) + 1; };
  requires !requires { 1 + Q<isq::length[m], int>(1 * m); };
  requires !requires { Q<isq::length[m], int>(1 * m) - 1; };
  requires !requires { 1 - Q<isq::length[m], int>(1 * m); };
  requires !requires { Q<isq::length[m], int>(1 * m) % 1; };

  // unit constants
  requires !requires { Q<isq::length[m], int>(1) + m; };
  requires !requires { Q<isq::length[m], int>(1) - m; };
  requires !requires { Q<isq::length[m], int>(1) % m; };
  requires !requires { m + Q<isq::length[m], int>(1); };
  requires !requires { m - Q<isq::length[m], int>(1); };
  requires !requires { m % Q<isq::length[m], int>(1); };
};
static_assert(invalid_binary_operations<quantity>);

// a sub-kind is a kind of its own: a quantity of its parent kind crosses into it, and back, only
// explicitly, so a number and an angle neither add nor compare, and they have no common type
template<auto Q1, auto Q2>
concept apart_kinds = requires {
  requires !requires { Q1 + Q2; };
  requires !requires { Q2 + Q1; };
  requires !requires { Q1 - Q2; };
  requires !requires { Q1 == Q2; };
  requires !requires { Q1 < Q2; };
  requires !requires { typename std::common_type_t<decltype(Q1), decltype(Q2)>; };
  requires !std::convertible_to<decltype(Q1), quantity<decltype(Q2)::reference, double>>;
  requires !std::convertible_to<decltype(Q2), quantity<decltype(Q1)::reference, double>>;
  requires std::constructible_from<quantity<decltype(Q2)::reference, double>, decltype(Q1)>;
  requires std::constructible_from<quantity<decltype(Q1)::reference, double>, decltype(Q2)>;
};
static_assert(apart_kinds<1 * rad, 1 * one>);
static_assert(apart_kinds<1 * rad, 1 * percent>);
static_assert(apart_kinds<1 * deg, 1 * percent>);
static_assert(apart_kinds<isq::angular_measure(1 * rad), 1 * one>);
static_assert(apart_kinds<1 * lm / W, isq::luminous_efficacy_of_source(1 * lm / W)>);
static_assert(apart_kinds<1 / s, 1 * rad / s>);

// a frequency and the corresponding angular frequency have different numerical values (ω = 2π f), so `Hz`
// doesn't convert to `rad/s` even explicitly, and multiplying by the angle of one cycle does
static_assert(!std::constructible_from<quantity<rad / s, double>, quantity<Hz, double>>);
static_assert(std::convertible_to<decltype(2. * π * rad * (50. * Hz)), quantity<rad / s, double>>);
static_assert(std::convertible_to<decltype(isq::phase_angle(2. * π * rad) * isq::frequency(50. * Hz)),
                                  quantity<isq::angular_frequency[rad / s], double>>);
static_assert(std::convertible_to<quantity<Hz, double>, quantity<one / s, double>>);

// nor does `Hz` measure an angular frequency, so `.in(Hz)` on an angle per time is ill-formed, while
// `1/s` measures one, as ISO 80000-3 gives s⁻¹ as the unit of angular frequency
static_assert(!UnitOf<decltype(Hz), isq::angular_measure / isq::time>);
static_assert(!UnitOf<decltype(Hz), isq::angular_frequency>);
static_assert(UnitOf<decltype(one / s), isq::angular_frequency>);
static_assert(UnitOf<decltype(rad / s), isq::angular_frequency>);
static_assert(UnitOf<decltype(Hz), isq::frequency>);
// also not where the angular frequency is written out or sits in a product
static_assert(!UnitOf<decltype(Hz), isq::phase_angle * isq::frequency>);
static_assert(UnitOf<decltype(one / s), isq::phase_angle * isq::frequency>);
static_assert(!UnitOf<decltype(Hz / m), isq::angular_frequency / isq::width>);
static_assert(!UnitOf<decltype(Hz * Hz), pow<2>(isq::angular_frequency)>);
// a phase speed is ω/k = f λ, so the angles cancel
static_assert(UnitOf<decltype(m * Hz), isq::phase_speed>);
// likewise, `cd/m²` measures luminance and doesn't measure `isq::illuminance` (lx = cd sr/m²)
static_assert(!UnitOf<decltype(cd / m2), isq::illuminance>);
static_assert(UnitOf<decltype(cd / m2), isq::luminance>);
static_assert(UnitOf<decltype(lm / m2), isq::illuminance>);
// and in the other direction
static_assert(!std::constructible_from<quantity<cd / m2, double>, quantity<isq::illuminance[lx], double>>);
static_assert(!std::constructible_from<quantity<Hz * Hz, double>,
                                       quantity<pow<2>(isq::angular_frequency)[rad * rad / (s * s)], double>>);
// a frequency times an angle isn't a frequency, in either direction
static_assert(!std::constructible_from<quantity<Hz, double>, quantity<Hz * rad, double>>);
static_assert(!std::constructible_from<quantity<Hz * rad, double>, quantity<Hz, double>>);
template<typename Q>
concept convertible_to_hertz = requires(Q q) { q.in(Hz); };
static_assert(!convertible_to_hertz<decltype(isq::angular_measure(1. * rad) / isq::time(1. * s))>);
static_assert(!convertible_to_hertz<decltype(1. * rad / s)>);
static_assert(convertible_to_hertz<decltype(isq::frequency(1. / s))>);

// a change of unit asks whether the new unit measures the quantity, not whether the two units' kinds
// relate: a sampling rate in hertz times a duration is a number of samples, while a frequency times a
// time is no count, as a hertz counts cycles
QUANTITY_SPEC(sample_count, dimensionless, strict_kind);
QUANTITY_SPEC(sample_duration, isq::period_duration);
QUANTITY_SPEC(sampling_rate, isq::frequency, sample_count / sample_duration);
inline constexpr struct sample final : named_unit<"Smpl", one, kind_of<sample_count>> {
} sample;
template<typename Q>
concept in_samples = requires(Q q) { q.in(sample); };
static_assert(in_samples<decltype(35. * ms * sampling_rate(44'100. * Hz))>);
static_assert(!in_samples<decltype(35. * ms * (44'100. * Hz))>);
static_assert(!in_samples<decltype(isq::frequency(44'100. * Hz) * isq::time(35. * ms))>);

// nor does `rad/s` convert to `Hz`, as 1 rad/s is not 1 Hz, while dropping the angle into `1/s` is
// explicit, as for any angle
static_assert(!std::constructible_from<quantity<Hz, double>, quantity<rad / s, double>>);
// a typed frequency is reached from an angle per time explicitly, but `rad/s` and `Hz` are no units of
// one quantity, so not in `Hz`
static_assert(!std::constructible_from<quantity<isq::frequency[Hz], double>, quantity<rad / s, double>>);
// a typed target without an angle is reached explicitly from a unit with one
static_assert(std::constructible_from<quantity<isq::torque[N * m], double>, quantity<N * m / rad, double>>);
static_assert(std::constructible_from<quantity<isq::power[W], double>, quantity<N * m * rad / s, double>>);
static_assert(
  std::constructible_from<quantity<isq::angular_momentum[kg * m2 / s], double>, quantity<kg * m2 * rad / s, double>>);
static_assert(std::constructible_from<quantity<isq::radiant_flux[W], double>, quantity<W / sr, double>>);
static_assert(std::constructible_from<quantity<one / s, double>, quantity<rad / s, double>>);
static_assert(!std::convertible_to<quantity<rad / s, double>, quantity<one / s, double>>);

// so `Hz` and `deg/s` have no common unit, in either order
template<auto U1, auto U2>
concept with_common_unit = requires { mp_units::detail::find_common_unit(U1, U2); };
static_assert(!with_common_unit<Hz, deg / s>);
static_assert(!with_common_unit<deg / s, Hz>);
static_assert(with_common_unit<Hz, one / s>);

// once both are made the sub-kind, they are quantities of one kind
static_assert(
  is_of_type<isq::angular_measure(1 * rad) + isq::angular_measure(1 * one), quantity<isq::angular_measure[rad], int>>);
static_assert(isq::angular_measure(1 * rad) + isq::angular_measure(100 * percent) == isq::angular_measure(2 * rad));
static_assert(isq::angular_measure(1 * rad) == isq::angular_measure(1 * one));

// the common unit of a degree and a percent measures an angle, because `one` does, so two angles in
// those units add, while a degree and a percent as plain quantities stay apart (above)
static_assert(get_quantity_spec(std::common_type_t<quantity<isq::angular_measure[percent], double>,
                                                   quantity<isq::angular_measure[deg], double>>::unit) ==
              kind_of<isq::angular_measure>);
static_assert(
  QuantityOf<decltype(isq::angular_measure(1. * percent) + isq::angular_measure(1. * deg)), isq::angular_measure>);
static_assert(isq::angular_measure(50. * percent) + isq::angular_measure(0. * deg) == isq::angular_measure(0.5 * rad));

// same representation type
static_assert(is_of_type<1 * m + 1 * m, quantity<si::metre, int>>);
static_assert(is_of_type<1 * m + 1 * km, quantity<si::metre, int>>);
static_assert(is_of_type<1 * km + 1 * m, quantity<si::metre, int>>);

static_assert(is_of_type<1 * m + isq::length(1 * m), quantity<isq::length[m], int>>);
static_assert(is_of_type<1 * m + isq::length(1 * km), quantity<isq::length[m], int>>);
static_assert(is_of_type<1 * km + isq::length(1 * m), quantity<isq::length[m], int>>);

static_assert(is_of_type<isq::length(1 * m) + 1 * m, quantity<isq::length[m], int>>);
static_assert(is_of_type<isq::length(1 * m) + 1 * km, quantity<isq::length[m], int>>);
static_assert(is_of_type<isq::length(1 * km) + 1 * m, quantity<isq::length[m], int>>);

static_assert(is_of_type<1 * m - 1 * m, quantity<si::metre, int>>);
static_assert(is_of_type<1 * km - 1 * m, quantity<si::metre, int>>);
static_assert(is_of_type<1 * m - 1 * km, quantity<si::metre, int>>);

static_assert(is_of_type<1 * m - isq::length(1 * m), quantity<isq::length[m], int>>);
static_assert(is_of_type<1 * m - isq::length(1 * km), quantity<isq::length[m], int>>);
static_assert(is_of_type<1 * km - isq::length(1 * m), quantity<isq::length[m], int>>);

static_assert(is_of_type<isq::length(1 * m) - 1 * m, quantity<isq::length[m], int>>);
static_assert(is_of_type<isq::length(1 * m) - 1 * km, quantity<isq::length[m], int>>);
static_assert(is_of_type<isq::length(1 * km) - 1 * m, quantity<isq::length[m], int>>);

static_assert(is_of_type<1 * N * (1 * m), quantity<derived_unit<struct si::metre, struct si::newton>{}, int>>);

static_assert(is_of_type<1 * m * 1, quantity<si::metre, int>>);
static_assert(is_of_type<1 * m * (1 * one), quantity<si::metre, int>>);
static_assert(is_of_type<1 * m * (1 * percent), quantity<derived_unit<struct percent, struct si::metre>{}, int>>);

static_assert(is_of_type<1 * (1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<1 * one * (1 * m), quantity<si::metre, int>>);
static_assert(is_of_type<1 * percent * (1 * m), quantity<derived_unit<struct percent, struct si::metre>{}, int>>);

static_assert(is_of_type<1 * m / (1 * s), quantity<derived_unit<struct si::metre, per<struct si::second>>{}, int>>);
static_assert(is_of_type<1 * m / (1 * m), quantity<one, int>>);
static_assert(
  is_of_type<1 * km / (1 * m), quantity<derived_unit<si::kilo_<struct si::metre>, per<struct si::metre>>{}, int>>);

static_assert(is_of_type<1 * m / 1, quantity<si::metre, int>>);
static_assert(is_of_type<1 * m / (1 * one), quantity<si::metre, int>>);
static_assert(is_of_type<1 * m / (1 * percent), quantity<derived_unit<struct si::metre, per<struct percent>>{}, int>>);

static_assert(is_of_type<1 / (1 * s), quantity<derived_unit<struct one, per<struct si::second>>{}, int>>);
static_assert(is_of_type<1 / s, quantity<derived_unit<struct one, per<struct si::second>>{}, int>>);
static_assert(is_of_type<1 * one / (1 * s), quantity<derived_unit<struct one, per<struct si::second>>{}, int>>);
static_assert(is_of_type<1 * percent / (1 * s), quantity<derived_unit<struct percent, per<struct si::second>>{}, int>>);

static_assert(is_of_type<4 * m % (2 * m), quantity<si::metre, int>>);
static_assert(is_of_type<1'234 * m % (1 * km), quantity<si::metre, int>>);
static_assert(is_of_type<1 * km % (300 * m), quantity<si::metre, int>>);
static_assert(is_of_type<4 * one % (2 * one), quantity<one, int>>);

// check for integral types promotion
static_assert(std::is_same_v<decltype(std::uint8_t{0} * m + std::uint8_t{0} * m)::rep, int>);
static_assert(std::is_same_v<decltype(std::uint8_t{0} * m - std::uint8_t{0} * m)::rep, int>);
static_assert((std::uint8_t{128} * m + std::uint8_t{128} * m).numerical_value_in(m) ==
              std::uint8_t{128} + std::uint8_t{128});
static_assert((std::uint8_t{0} * m - std::uint8_t{1} * m).numerical_value_in(m) == std::uint8_t{0} - std::uint8_t{1});

static_assert(std::is_same_v<decltype((std::uint8_t{0} * m) % (std::uint8_t{0} * m))::rep,
                             decltype(std::uint8_t{0} % std::uint8_t{0})>);

// different representation types
static_assert(is_of_type<1. * m + 1 * m, quantity<si::metre, double>>);
static_assert(is_of_type<1 * m + 1. * km, quantity<si::metre, double>>);
static_assert(is_of_type<1 * km + 1. * m, quantity<si::metre, double>>);

static_assert(is_of_type<1 * m - 1. * m, quantity<si::metre, double>>);
static_assert(is_of_type<1. * km - 1 * m, quantity<si::metre, double>>);
static_assert(is_of_type<1. * m - 1 * km, quantity<si::metre, double>>);

static_assert(is_of_type<1. * N * (1 * m), quantity<derived_unit<struct si::metre, struct si::newton>{}, double>>);

static_assert(is_of_type<1 * m * 1., quantity<si::metre, double>>);
static_assert(is_of_type<1 * m * (1. * one), quantity<si::metre, double>>);
static_assert(is_of_type<1 * m * (1. * percent), quantity<derived_unit<struct percent, struct si::metre>{}, double>>);

static_assert(is_of_type<1 * (1. * m), quantity<si::metre, double>>);
static_assert(is_of_type<1. * one * (1 * m), quantity<si::metre, double>>);
static_assert(is_of_type<1 * percent * (1. * m), quantity<derived_unit<struct percent, struct si::metre>{}, double>>);

static_assert(is_of_type<1 * m / (1. * s), quantity<derived_unit<struct si::metre, per<struct si::second>>{}, double>>);
static_assert(is_of_type<1. * m / (1 * m), quantity<one, double>>);
static_assert(
  is_of_type<1. * km / (1 * m), quantity<derived_unit<si::kilo_<struct si::metre>, per<struct si::metre>>{}, double>>);

static_assert(is_of_type<1. * m / 1, quantity<si::metre, double>>);
static_assert(is_of_type<1 * m / (1. * one), quantity<si::metre, double>>);
static_assert(
  is_of_type<1 * m / (1. * percent), quantity<derived_unit<struct si::metre, per<struct percent>>{}, double>>);

static_assert(is_of_type<1 / (1. * s), quantity<derived_unit<struct one, per<struct si::second>>{}, double>>);
static_assert(is_of_type<1. / s, quantity<derived_unit<struct one, per<struct si::second>>{}, double>>);
static_assert(is_of_type<1. * one / (1 * s), quantity<derived_unit<struct one, per<struct si::second>>{}, double>>);
static_assert(
  is_of_type<1 * percent / (1. * s), quantity<derived_unit<struct percent, per<struct si::second>>{}, double>>);

// different units
static_assert(is_of_type<1 * m + 1 * km, quantity<si::metre, int>>);
static_assert(is_of_type<1. * m + 1 * km, quantity<si::metre, double>>);
static_assert(is_of_type<1 * m + 1. * km, quantity<si::metre, double>>);
static_assert(is_of_type<1. * m + 1. * km, quantity<si::metre, double>>);

static_assert(is_of_type<1 * km + 1 * m, quantity<si::metre, int>>);
static_assert(is_of_type<1. * km + 1 * m, quantity<si::metre, double>>);
static_assert(is_of_type<1 * km + 1. * m, quantity<si::metre, double>>);
static_assert(is_of_type<1. * km + 1. * m, quantity<si::metre, double>>);

static_assert(is_of_type<1 * m - 1 * km, quantity<si::metre, int>>);
static_assert(is_of_type<1. * m - 1 * km, quantity<si::metre, double>>);
static_assert(is_of_type<1 * m - 1. * km, quantity<si::metre, double>>);
static_assert(is_of_type<1. * m - 1. * km, quantity<si::metre, double>>);

static_assert(is_of_type<1 * km - 1 * m, quantity<si::metre, int>>);
static_assert(is_of_type<1. * km - 1 * m, quantity<si::metre, double>>);
static_assert(is_of_type<1 * km - 1. * m, quantity<si::metre, double>>);
static_assert(is_of_type<1. * km - 1. * m, quantity<si::metre, double>>);

static_assert(is_of_type<1 * m % (1 * km), quantity<si::metre, int>>);

// different dimensions
static_assert(is_of_type<1 * m / s * (1 * s), quantity<si::metre, int>>);
static_assert(is_of_type<1 * m / s * (1 * h),
                         quantity<derived_unit<struct si::hour, struct si::metre, per<struct si::second>>{}, int>>);
static_assert(is_of_type<1 * m * (1 * min), quantity<derived_unit<struct si::minute, struct si::metre>{}, int>>);
static_assert(is_of_type<1 * s * (1 * Hz), quantity<derived_unit<struct si::hertz, struct si::second>{}, int>>);
static_assert(is_of_type<1 / (1 * min), quantity<derived_unit<struct one, per<struct si::minute>>{}, int>>);
static_assert(is_of_type<1 / (1 * Hz), quantity<derived_unit<struct one, per<struct si::hertz>>{}, int>>);
static_assert(is_of_type<1 / (1 * km), quantity<derived_unit<struct one, per<si::kilo_<struct si::metre>>>{}, int>>);
static_assert(is_of_type<1 / min, quantity<derived_unit<struct one, per<struct si::minute>>{}, int>>);
static_assert(is_of_type<1 / Hz, quantity<derived_unit<struct one, per<struct si::hertz>>{}, int>>);
static_assert(is_of_type<1 / km, quantity<derived_unit<struct one, per<si::kilo_<struct si::metre>>>{}, int>>);
static_assert(
  is_of_type<1 * km / (1 * m), quantity<derived_unit<si::kilo_<struct si::metre>, per<struct si::metre>>{}, int>>);
static_assert(is_of_type<1 * m / (1 * s), quantity<derived_unit<struct si::metre, per<struct si::second>>{}, int>>);
static_assert(is_of_type<1 * m / (1 * min), quantity<derived_unit<struct si::metre, per<struct si::minute>>{}, int>>);
static_assert(is_of_type<1 * min / (1 * m), quantity<derived_unit<struct si::minute, per<struct si::metre>>{}, int>>);

static_assert((1 * m + 1 * m).numerical_value_in(m) == 2);
static_assert((1 * m + 1 * km).numerical_value_in(m) == 1001);
static_assert((1 * km + 1 * m).numerical_value_in(m) == 1001);
static_assert((2 * m - 1 * m).numerical_value_in(m) == 1);
static_assert((1 * km - 1 * m).numerical_value_in(m) == 999);
static_assert((2 * m * 2).numerical_value_in(m) == 4);
static_assert((2 * m * (2 * one)).numerical_value_in(m) == 4);
static_assert((2 * m * (2 * percent)).numerical_value_in(percent * m) == 4);
static_assert((3 * 3 * m).numerical_value_in(m) == 9);
static_assert(((3 * one) * (3 * m)).numerical_value_in(m) == 9);
static_assert(((3 * percent) * (3 * m)).numerical_value_in(percent * m) == 9);
static_assert((4 * m / 2).numerical_value_in(m) == 2);
static_assert((4 * m / (2 * one)).numerical_value_in(m) == 2);
static_assert((4 * m / (2 * percent)).numerical_value_in(m / percent) == 2);
static_assert((4 * km / (2 * m)).numerical_value_in(km / m) == 2);
static_assert((4000 * m / (2 * m)).numerical_value_in(one) == 2000);

static_assert((1.5 * m + 1 * m).numerical_value_in(m) == 2.5);
static_assert((1.5 * m + 1 * km).numerical_value_in(m) == 1001.5);
static_assert((1.5 * km + 1 * m).numerical_value_in(m) == 1501);
static_assert((2.5 * m - 1 * m).numerical_value_in(m) == 1.5);
static_assert((1.5 * km - 1 * m).numerical_value_in(m) == 1499);
static_assert((2.5 * m * 2).numerical_value_in(m) == 5);
static_assert((2.5 * m * (2 * one)).numerical_value_in(m) == 5);
static_assert((2.5 * m * (2 * percent)).numerical_value_in(m * percent) == 5);
static_assert((2.5L * (2 * m)).numerical_value_in(m) == 5);
static_assert((2.5L * one * (2 * m)).numerical_value_in(m) == 5);
static_assert((2.5L * percent * (2 * m)).numerical_value_in(m * percent) == 5);
static_assert((5. * m / 2).numerical_value_in(m) == 2.5);
static_assert((5. * m / (2 * one)).numerical_value_in(m) == 2.5);
static_assert((5. * m / (2 * percent)).numerical_value_in(m / percent) == 2.5);
static_assert((5. * km / (2 * m)).numerical_value_in(km / m) == 2.5);
static_assert((5000. * m / (2 * m)).numerical_value_in(one) == 2500);

static_assert((1 * m + 1.5 * m).numerical_value_in(m) == 2.5);
static_assert((1 * m + 1.5 * km).numerical_value_in(m) == 1501);
static_assert((1 * km + 1.5 * m).numerical_value_in(m) == 1001.5);
static_assert((2 * m - 1.5 * m).numerical_value_in(m) == 0.5);
static_assert((1 * km - 1.5 * m).numerical_value_in(m) == 998.5);
static_assert((2 * m * 2.5L).numerical_value_in(m) == 5);
static_assert((2 * m * (2.5L * one)).numerical_value_in(m) == 5);
static_assert((2 * m * (2.5L * percent)).numerical_value_in(m * percent) == 5);
static_assert((2 * 2.5 * m).numerical_value_in(m) == 5);
static_assert((2 * one * (2.5 * m)).numerical_value_in(m) == 5);
static_assert((2 * percent * (2.5 * m)).numerical_value_in(m * percent) == 5);
static_assert((5 * m / 2.5L).numerical_value_in(m) == 2);
static_assert((5 * m / (2.5L * one)).numerical_value_in(m) == 2);
static_assert((5 * m / (2.5L * percent)).numerical_value_in(m / percent) == 2);
static_assert((5 * km / (2.5 * m)).numerical_value_in(km / m) == 2);
static_assert((5000 * m / (2.5 * m)).numerical_value_in(one) == 2000);

static_assert((7 * m % (2 * m)).numerical_value_in(m) == 1);
static_assert((7 * km % (2000 * m)).numerical_value_in(m) == 1000);
static_assert((1300 * m % (1 * km)).numerical_value_in(m) == 300);
static_assert((7 * one % (2 * one)).numerical_value_in(one) == 1);

static_assert((10 * m2 * (10 * m2)) / (50 * m2) == 2 * m2);

static_assert((10 * km / (5 * m)).numerical_value_in(km / m) == 2);
static_assert((10 * km / (5 * m)).numerical_value_in(one) == 2000);
static_assert((10 * s * (2 * kHz)).numerical_value_in(s * kHz) == 20);

// commutativity and associativity
static_assert(10 * isq::length[si::metre] / (2 * isq::duration[s]) + 5 * isq::speed[m / s] == 10 * isq::speed[m / s]);
static_assert(5 * isq::speed[m / s] + 10 * isq::length[m] / (2 * isq::duration[s]) == 10 * isq::speed[m / s]);
static_assert(10 * isq::length[m] / (2 * isq::duration[s]) - 5 * isq::speed[m / s] == 0 * isq::speed[m / s]);
static_assert(5 * isq::speed[m / s] - 10 * isq::length[m] / (2 * isq::duration[s]) == 0 * isq::speed[m / s]);

static_assert(
  is_of_type<10 * isq::length[m] / (2 * isq::duration[s]) + 5 * isq::speed[m / s], quantity<isq::speed[m / s], int>>);
static_assert(
  is_of_type<5 * isq::speed[m / s] + 10 * isq::length[m] / (2 * isq::duration[s]), quantity<isq::speed[m / s], int>>);
static_assert(
  is_of_type<10 * isq::length[m] / (2 * isq::duration[s]) - 5 * isq::speed[m / s], quantity<isq::speed[m / s], int>>);
static_assert(
  is_of_type<5 * isq::speed[m / s] - 10 * isq::length[m] / (2 * isq::duration[s]), quantity<isq::speed[m / s], int>>);

static_assert(10 / (2 * isq::duration[s]) + 5 * isq::frequency[Hz] == 10 * isq::frequency[Hz]);
static_assert(5 * isq::frequency[Hz] + 10 / (2 * isq::duration[s]) == 10 * isq::frequency[Hz]);
static_assert(10 / (2 * isq::duration[s]) - 5 * isq::frequency[Hz] == 0 * isq::frequency[Hz]);
static_assert(5 * isq::frequency[Hz] - 10 / (2 * isq::duration[s]) == 0 * isq::frequency[Hz]);

static_assert(
  is_of_type<10 / (2 * isq::period_duration[s]) + 5 * isq::frequency[Hz], quantity<isq::frequency[Hz], int>>);
static_assert(
  is_of_type<5 * isq::frequency[Hz] + 10 / (2 * isq::period_duration[s]), quantity<isq::frequency[Hz], int>>);
static_assert(
  is_of_type<10 / (2 * isq::period_duration[s]) - 5 * isq::frequency[Hz], quantity<isq::frequency[Hz], int>>);
static_assert(
  is_of_type<5 * isq::frequency[Hz] - 10 / (2 * isq::period_duration[s]), quantity<isq::frequency[Hz], int>>);

static_assert(
  is_of_type<isq::speed(1 * m / s) + isq::length(1. * m) / isq::duration(1. * s), quantity<isq::speed[m / s], double>>);
static_assert(
  is_of_type<isq::length(1. * m) / isq::duration(1. * s) + isq::speed(1 * m / s), quantity<isq::speed[m / s], double>>);
static_assert(
  is_of_type<isq::speed(1 * m / s) - isq::length(1. * m) / isq::duration(1. * s), quantity<isq::speed[m / s], double>>);
static_assert(
  is_of_type<isq::length(1. * m) / isq::duration(1. * s) - isq::speed(1 * m / s), quantity<isq::speed[m / s], double>>);

#if MP_UNITS_HOSTED
static_assert(std::is_same_v<decltype((isq::mass(1 * kg) * pow<2>(isq::length(1 * m) / isq::duration(1 * s))).in(J) +
                                      isq::energy(1 * kg * m2 / s2)),
                             quantity<isq::energy[J], int>>);
static_assert(std::is_same_v<decltype(isq::energy(1 * kg * m2 / s2) +
                                      (isq::mass(1 * kg) * pow<2>(isq::length(1 * m) / isq::duration(1 * s))).in(J)),
                             quantity<isq::energy[J], int>>);
static_assert(std::is_same_v<decltype((isq::mass(1 * kg) * pow<2>(isq::length(1 * m) / isq::duration(1 * s)))
                                        .in(J)-isq::energy(1 * kg * m2 / s2)),
                             quantity<isq::energy[J], int>>);
static_assert(std::is_same_v<decltype(isq::energy(1 * kg * m2 / s2) -
                                      (isq::mass(1 * kg) * pow<2>(isq::length(1 * m) / isq::duration(1 * s))).in(J)),
                             quantity<isq::energy[J], int>>);
#endif

static_assert(is_of_type<child_quantity<si::metre, "L">(1. * m) + 1 * m, quantity<si::metre>>);
static_assert(is_of_type<1 * m + child_quantity<si::metre, "L">(1. * m), quantity<si::metre>>);
static_assert(is_of_type<child_quantity<si::metre, "L">(1. * m) - 1 * m, quantity<si::metre>>);
static_assert(is_of_type<1 * m - child_quantity<si::metre, "L">(1. * m), quantity<si::metre>>);

// Different named dimensions
template<typename... Ts>
consteval bool invalid_arithmetic(Ts... ts)
{
  return !requires { (... + ts); } && !requires { (... - ts); };
}
static_assert(invalid_arithmetic(5 * isq::activity[Bq], 5 * isq::frequency[Hz]));
static_assert(invalid_arithmetic(5 * isq::activity[Bq], 10 / (2 * isq::duration[s]), 5 * isq::frequency[Hz]));
// a unit in between doesn't make hertz and becquerel meet: the sum keeps the frequency it measures
static_assert(invalid_arithmetic(1. * (mag_ratio<1, 2> / s), 1. * Hz, 1. * Bq));
static_assert(invalid_arithmetic(1. * Hz, 1. * (mag_ratio<1, 2> / s), 1. * Bq));
static_assert(invalid_arithmetic(1. * Bq, 1. * (mag_ratio<1, 2> / s), 1. * Hz));
static_assert(
  is_of_type<1. * (mag_ratio<1, 2> / s) + 1. * Hz, quantity<kind_of<isq::frequency>[mag_ratio<1, 2> / s], double>>);

// irrational conversion factors require floating point representation
static_assert(invalid_arithmetic(1 * rad, 1 * deg));
static_assert(is_of_type<1. * rad + 1 * deg, quantity<common_unit<struct si::degree, struct si::radian>{}, double>>);
static_assert(is_of_type<1 * rad + 1. * deg, quantity<common_unit<struct si::degree, struct si::radian>{}, double>>);
static_assert(is_of_type<1. * rad + 1. * deg, quantity<common_unit<struct si::degree, struct si::radian>{}, double>>);

// Physical constants
static_assert(1 * si::si2019::speed_of_light_in_vacuum + 10 * isq::speed[m / s] == 299'792'468 * isq::speed[m / s]);

// Implicit conversions allowed between quantities of `convertible` references
[[maybe_unused]] constexpr quantity<isq::speed[km / h]> speed = 120 * isq::length[km] / (2 * isq::duration[h]);

// dimensionless
static_assert([q = 3 * one]() mutable { return q *= 2 * one; }() == 6 * one);
static_assert([q = 6 * one]() mutable { return q /= 2 * one; }() == 3 * one);
static_assert(1 * one + 1 * one == 2 * one);
static_assert(2 * one - 1 * one == 1 * one);
static_assert(2 * one * (2 * one) == 4 * one);
static_assert(2 * (2 * one) == 4 * one);
static_assert(2 * one * 2 == 4 * one);
static_assert(4 * one / (2 * one) == 2 * one);
static_assert(4 / (2 * one) == 2 * one);
static_assert(4 * one / 2 == 2 * one);
static_assert(4 * one % (2 * one) == 0 * one);

#if MP_UNITS_HOSTED
static_assert([q = (3. + 3i) * one]() mutable { return q *= (2. + 2i) * one; }() == (3. + 3i) * (2. + 2i) * one);
static_assert([q = (6. + 6i) * one]() mutable { return q /= (2. + 2i) * one; }() == (6. + 6i) / (2. + 2i) * one);
static_assert((1. + 1i) * one + (1. + 1i) * one == (2. + 2i) * one);
static_assert((2. + 2i) * one - (1. + 1i) * one == (1. + 1i) * one);
static_assert((2. + 2i) * one * (2. * one) == (4. + 4i) * one);
static_assert((2. + 2i) * ((2. + 2i) * one) == (2. + 2i) * (2. + 2i) * one);
static_assert((2. + 2i) * one * (2. + 2i) == (2. + 2i) * (2. + 2i) * one);
static_assert((4. + 4i) * one / ((2. + 2i) * one) == (4. + 4i) / (2. + 2i) * one);
static_assert((4. + 4i) / ((2. + 2i) * one) == (4. + 4i) / (2. + 2i) * one);
static_assert((4. + 4i) * one / (2. + 2i) == (4. + 4i) / (2. + 2i) * one);

static_assert(v{1., 2., 3.} * one + v{1., 2., 3.} * one == v{2., 4., 6.} * one);
static_assert(v{2., 4., 6.} * one - v{1., 2., 3.} * one == v{1., 2., 3.} * one);
#endif

static_assert(1 * one + 1 == 2);
static_assert(1 + 1 * one == 2);
static_assert(2 * one - 1 == 1);
static_assert(2 - 1 * one == 1);
static_assert(1 * one + 1.23 == 2.23);
static_assert(1 + 1.23 * one == 2.23);
static_assert(2.23 * one - 1 == 1.23);
static_assert(2.23 - 1 * one == 1.23);
static_assert(4 * one % (2) == 0);
static_assert(4 % (2 * one) == 0);

#if MP_UNITS_HOSTED
static_assert((1. + 1i) * one + (1. + 1i) == 2. + 2i);
static_assert((1. + 1i) + (1. + 1i) * one == 2. + 2i);
static_assert((2. + 2i) * one - (1. + 1i) == 1. + 1i);
static_assert((2. + 2i) - (1. + 1i) * one == 1. + 1i);
static_assert(1. * one + (1. + 1i) == (2. + 1i));
static_assert(1. + (1. + 1i) * one == (2. + 1i));
static_assert(2. * one - (1. + 1i) == (1. - 1i));
static_assert(2. - (1. + 1i) * one == (1. - 1i));

static_assert(v{1., 2., 3.} * one + v{1., 2., 3.} == v{2., 4., 6.});
static_assert(v{1., 2., 3.} + v{1., 2., 3.} * one == v{2., 4., 6.});
static_assert(v{2., 4., 6.} * one - v{1., 2., 3.} == v{1., 2., 3.});
static_assert(v{2., 4., 6.} - v{1., 2., 3.} * one == v{1., 2., 3.});
#endif

static_assert(is_of_type<dimensionless(42), quantity<dimensionless[one], int>>);
static_assert(is_of_type<isq::rotation(3.14), quantity<isq::rotation[one], double>>);
static_assert(is_of_type<isq::angular_measure(3.14), quantity<isq::angular_measure[one], double>>);

template<auto QS>
concept invalid_dimensionless_conversion = requires { requires !requires { QS(42); }; };

static_assert(invalid_dimensionless_conversion<isq::length>);

template<auto QS, auto Q>
concept invalid_quantity_spec_conversion = requires { requires !requires { QS(Q); }; };

static_assert(invalid_quantity_spec_conversion<isq::length, 42. * s>);              // different dimension
static_assert(invalid_quantity_spec_conversion<isq::activity, 42. * Hz>);           // different kind
static_assert(invalid_quantity_spec_conversion<isq::height, 42. * isq::width[m]>);  // different branch

static_assert(2 * rad * (2 * rad) == 4 * pow<2>(rad));

// modulo arithmetics
static_assert(5 * h % (120 * min) == 60 * min);
static_assert(300 * min % (2 * h) == 60 * min);
static_assert(300 * min % (120 * min) == 60 * min);

constexpr auto quotient_remainder_theorem(auto q1, auto q2)
{
  auto quotient = q1 / q2;
  auto reminder = q1 % q2;
  auto q = quotient * q2 + reminder;
  return q;
}

// this works only if two quantities have the same unit
static_assert(quotient_remainder_theorem(7 * m, 3 * m) == 7 * m);
static_assert(quotient_remainder_theorem(3'000 * m, 400 * m) == 3'000 * m);

static_assert(std::is_same_v<decltype(0 * one + 0.0 * one), decltype(0.0 * one)>);
static_assert(std::is_same_v<decltype(0 * one - 0.0 * one), decltype(0.0 * one)>);
static_assert(std::is_same_v<decltype(0.0 * one + 0 * one), decltype(0.0 * one)>);
static_assert(std::is_same_v<decltype(0.0 * one - 0 * one), decltype(0.0 * one)>);

static_assert(1 * one - 30 * percent == (100 - 30) * percent);
static_assert(1 * one + 30 * percent == (100 + 30) * percent);

static_assert(std::is_same_v<decltype(std::uint8_t{0} * one + std::uint8_t{0} * one)::rep, int>);
static_assert(std::is_same_v<decltype(std::uint8_t{0} * one - std::uint8_t{0} * one)::rep, int>);
static_assert((std::uint8_t{128} * one + std::uint8_t{128} * one).numerical_value_in(one) ==
              std::uint8_t{128} + std::uint8_t{128});
static_assert((std::uint8_t{0} * one - std::uint8_t{1} * one).numerical_value_in(one) ==
              std::uint8_t{0} - std::uint8_t{1});
static_assert(std::is_same_v<decltype(std::uint8_t{0} * one % (std::uint8_t{0} * one))::rep,
                             decltype(std::uint8_t{0} % std::uint8_t{0})>);

static_assert(2 * one * (1 * m) == 2 * m);
static_assert(2 * one / (1 * m) == 2 / (1 * m));

#if MP_UNITS_HOSTED

///////////////////////
// complex quantities
///////////////////////

static_assert((1. + 1i) * V + (1. + 1i) * V == (2. + 2i) * V);
static_assert((1. + 1i) * V + 1. * V == (2. + 1i) * V);
static_assert((1000. + 1000i) * V + (1. + 1i) * kV == (2000. + 2000i) * V);
static_assert((1000. + 1000i) * V + 1. * kV == (2000. + 1000i) * V);
static_assert((2. + 2i) * V - (1. + 1i) * V == (1. + 1i) * V);
static_assert((2. + 2i) * V - 1. * V == (1. + 2i) * V);
static_assert((2000. + 2000i) * V - (1. + 1i) * kV == (1000. + 1000i) * V);
static_assert((2000. + 2000i) * V - 1. * kV == (1000. + 2000i) * V);
static_assert((1. + 1i) * V + isq::voltage_phasor((1. + 1i) * V) == (2. + 2i) * V);
static_assert(isq::voltage_phasor((1. + 1i) * V) + 1. * V == (2. + 1i) * V);
static_assert((2. + 2i) * V - isq::voltage_phasor((1. + 1i) * V) == (1. + 1i) * V);
static_assert(isq::voltage_phasor((2. + 2i) * V) - 1. * V == (1. + 2i) * V);

static_assert((1. + 1i) * V * 2. == (2. + 2i) * V);
static_assert((1. + 1i) * V * (2. * one) == (2. + 2i) * V);
static_assert((2. + 2i) * V / 2. == (1. + 1i) * V);
static_assert((2. + 2i) * V / (2. * one) == (1. + 1i) * V);
static_assert((1. + 1i) * V * (2. + 1i) == (1. + 1i) * (2. + 1i) * V);
static_assert((2. + 2i) * V / (2. + 1i) == (2. + 2i) / (2. + 1i) * V);
static_assert((1. + 1i) * V * (2. + 1i) * one == (1. + 1i) * (2. + 1i) * V);
static_assert((2. + 2i) * V / (2. + 1i) * one == (2. + 2i) / (2. + 1i) * V);
static_assert((1. + 1i) * V * (2. + 1i) * A == (1. + 1i) * (2. + 1i) * V * A);
static_assert((2. + 2i) * V / ((2. + 1i) * A) == (2. + 2i) / (2. + 1i) * V / A);

//////////////////////
// vector quantities
//////////////////////

static_assert(v{1., 2., 3.} * m + v{1., 2., 3.} * m == v{2., 4., 6.} * m);
static_assert(v{1000., 2000., 3000.} * m + v{1., 2., 3.} * km == v{2000., 4000., 6000.} * m);
static_assert(v{2., 4., 6.} * m - v{1., 2., 3.} * m == v{1., 2., 3.} * m);
static_assert(v{2000., 4000., 6000.} * m - v{1., 2., 3.} * km == v{1000., 2000., 3000.} * m);
static_assert(v{1., 2., 3.} * m + isq::displacement(v{1., 2., 3.} * m) == v{2., 4., 6.} * m);
static_assert(v{2., 4., 6.} * m - isq::displacement(v{1., 2., 3.} * m) == v{1., 2., 3.} * m);

static_assert(v{1., 2., 3.} * m * 2. == v{2., 4., 6.} * m);
static_assert(v{1., 2., 3.} * m * (2. * one) == v{2., 4., 6.} * m);
static_assert(v{1., 2., 3.} * m * (2. * s) == v{2., 4., 6.} * m * s);
static_assert(v{2., 4., 6.} * m / 2. == v{1., 2., 3.} * m);
static_assert(v{2., 4., 6.} * m / (2. * one) == v{1., 2., 3.} * m);
static_assert(v{2., 4., 6.} * m / (2. * s) == v{1., 2., 3.} * m / s);
#endif


///////////////////////
// equality operators
///////////////////////

static_assert(std::equality_comparable_with<quantity<si::metre>, quantity<si::metre>>);
static_assert(std::equality_comparable_with<quantity<si::metre>, quantity<si::metre, int>>);
static_assert(std::equality_comparable_with<quantity<si::metre>, quantity<si::kilo<si::metre>, int>>);
static_assert(std::equality_comparable_with<quantity<si::metre, int>, quantity<si::kilo<si::metre>, int>>);
static_assert(std::equality_comparable_with<quantity<isq::length[si::metre]>, quantity<si::metre>>);
static_assert(std::equality_comparable_with<quantity<isq::length[si::metre]>, quantity<si::metre, int>>);
static_assert(std::equality_comparable_with<quantity<isq::length[si::metre]>, quantity<si::kilo<si::metre>, int>>);
static_assert(std::equality_comparable_with<quantity<isq::width[si::metre]>, quantity<si::metre>>);
static_assert(std::equality_comparable_with<quantity<isq::width[si::metre]>, quantity<si::metre, int>>);
static_assert(std::equality_comparable_with<quantity<isq::width[si::metre]>, quantity<si::kilo<si::metre>, int>>);
static_assert(std::equality_comparable_with<quantity<isq::width[si::metre]>, quantity<isq::height[si::metre]>>);
static_assert(std::equality_comparable_with<quantity<isq::width[si::metre]>, quantity<isq::height[si::metre], int>>);
static_assert(
  std::equality_comparable_with<quantity<isq::width[si::metre]>, quantity<isq::height[si::kilo<si::metre>], int>>);

template<auto M>
concept no_crossdimensional_equality = requires {
  requires !requires { 1 * s == 1 * M; };
  requires !requires { 1 * s != 1 * M; };
};
static_assert(no_crossdimensional_equality<si::metre>);

// same type
static_assert(123 * m == 123 * m);
static_assert(321 * m != 123 * m);
static_assert(!(123 * m == 321 * m));
static_assert(!(123 * m != 123 * m));

// different types
static_assert(123. * m == 123 * m);
static_assert(321. * m != 123 * m);
static_assert(!(123. * m == 321 * m));
static_assert(!(123. * m != 123 * m));

static_assert(123 * km == 123'000 * m);
static_assert(321 * km != 123'000 * m);
static_assert(!(123 * km == 321'000 * m));
static_assert(!(123 * km != 123'000 * m));

// Named and derived dimensions (same units)
static_assert(10 * isq::length[m] / (2 * isq::duration[s]) == 5 * isq::speed[m / s]);
static_assert(5 * isq::speed[m / s] == 10 * isq::length[m] / (2 * isq::duration[s]));

// Same named dimension & different but equivalent unit
static_assert(10 * isq::frequency[one / s] == 10 * isq::frequency[Hz]);
static_assert(10 * isq::frequency[Hz] == 10 * isq::frequency[one / s]);

// Named and derived dimensions (different but equivalent units)
static_assert(10 / (2 * isq::duration[s]) == 5 * isq::frequency[Hz]);
static_assert(5 * isq::frequency[Hz] == 10 / (2 * isq::duration[s]));
static_assert(5 * isq::force[N] * (2 * isq::length[m]) == 10 * isq::mechanical_energy[J]);
static_assert(10 * isq::mechanical_energy[J] == 5 * isq::force[N] * (2 * isq::length[m]));

// Physical constants
static_assert(1 * si::si2019::speed_of_light_in_vacuum == 299'792'458 * isq::speed[m / s]);

// Different named dimensions
template<Reference auto R1, Reference auto R2>
constexpr bool invalid_comparison = !requires { 2 * R1 == 2 * R2; } && !requires { 2 * R2 == 2 * R1; };
static_assert(invalid_comparison<isq::activity[Bq], isq::frequency[Hz]>);

#if MP_UNITS_HOSTED
static_assert((1. + 1i) * one == 1. + 1i);
static_assert(1. + 1i != (2. + 2i) * one);
static_assert(v{1., 2., 3.} * one == v{1., 2., 3.});
static_assert(v{1., 2., 3.} != v{3., 2., 1.} * one);
#endif

static_assert(0 * m == zero);
static_assert(0. * m == zero);
static_assert(0 * km == zero);
static_assert(42 * m != zero);
static_assert(42. * m != zero);
static_assert(zero == 0 * m);
static_assert(zero != 42. * m);
static_assert(!(42 * m == zero));
static_assert(!(0. * m != zero));

// a number keeps comparing against a dimensionless quantity in `one`
static_assert(0 * one == zero);
static_assert(0 * one == 0);

// `zero` compares against quantities, not against a plain number or vector
template<typename T>
concept zero_comparable = requires(T val) { val == zero; };
static_assert(!zero_comparable<int>);
static_assert(!zero_comparable<double>);
static_assert(!zero_comparable<bool>);
#if MP_UNITS_HOSTED
static_assert(!zero_comparable<v>);
static_assert(!zero_comparable<std::complex<double>>);
#endif

// a quantity of a vector or of a complex number compares against `zero` with `==`, but only a
// quantity of a real scalar is ordered against it
template<typename T>
concept zero_orderable = requires(T val) { val < zero; };
static_assert(zero_orderable<quantity<isq::length[m]>>);
#if MP_UNITS_HOSTED
static_assert(v{} * isq::displacement[m] == zero);
static_assert(v{1., 0., 0.} * isq::displacement[m] != zero);
static_assert(!zero_orderable<quantity<isq::displacement[m], v>>);
static_assert(cvel_1d::zero() == zero);
static_assert(!zero_orderable<cvel_1d>);
#endif

// `zero` converts to no representation type: it would then reach a function that takes a number
#if MP_UNITS_HOSTED
static_assert(!std::convertible_to<zero_t, v>);
static_assert(!std::convertible_to<zero_t, std::complex<double>>);
#endif

// `zero` is a tag, not a number: it converts to no arithmetic type, and a number doesn't stand in
// for it. A requires-expression sees every rejection, so a probe agrees with a direct use.
static_assert(!std::convertible_to<zero_t, int>);
static_assert(!std::convertible_to<zero_t, double>);
static_assert(!std::convertible_to<int, zero_t>);
template<template<auto, typename> typename Q>
concept invalid_zero_comparison = requires {
  requires !requires(Q<isq::length[m], int> lhs) { lhs == 0; };              // a number without a unit
  requires !requires(Q<isq::length[m], int> lhs) { lhs < 0; };               // a number without a unit
  requires !requires(Q<isq::length[m], int> lhs) { lhs == 1; };              // non-zero literal
  requires !requires(Q<isq::length[m], double> lhs) { lhs > 1.5; };          // non-zero literal
  requires !requires(Q<isq::length[m], int> lhs, int rhs) { lhs == rhs; };   // runtime value
  requires !requires(Q<isq::length[m], int> lhs, int rhs) { lhs <=> rhs; };  // runtime value
};
static_assert(invalid_zero_comparison<quantity>);

// the standard comparison concepts hold, because `zero` converts to every quantity
static_assert(std::equality_comparable_with<quantity<isq::length[m], int>, zero_t>);
static_assert(std::totally_ordered_with<quantity<isq::length[m], double>, zero_t>);
static_assert(std::totally_ordered<zero_t>);
static_assert(zero == zero);

// `zero` initializes and assigns a quantity of any unit and representation
static_assert(quantity<isq::length[m], int>{zero} == 0 * m);
static_assert(std::is_convertible_v<zero_t, quantity<isq::length[km], double>>);
static_assert([] {
  quantity<isq::speed[km / h]> airspeed = 42. * km / h;
  airspeed = zero;
  return airspeed;
}() == 0. * km / h);

///////////////////////
// ordering operators
///////////////////////

template<auto M>
concept no_crossdimensional_ordering = requires {
  requires !requires { 1 * s < 1 * M; };
  requires !requires { 1 * s > 1 * M; };
  requires !requires { 1 * s <= 1 * M; };
  requires !requires { 1 * s >= 1 * M; };
};
static_assert(no_crossdimensional_ordering<si::metre>);

// same type
static_assert(123 * m < 321 * m);
static_assert(123 * m <= 123 * m);
static_assert(123 * m <= 321 * m);
static_assert(321 * m > 123 * m);
static_assert(123 * m >= 123 * m);
static_assert(321 * m >= 123 * m);
static_assert(!(321 * m < 123 * m));
static_assert(!(123 * m < 123 * m));
static_assert(!(321 * m <= 123 * m));
static_assert(!(123 * m > 321 * m));
static_assert(!(123 * m > 123 * m));
static_assert(!(123 * m >= 321 * m));

// different types
static_assert(123. * m < 321 * m);
static_assert(123. * m <= 123 * m);
static_assert(123. * m <= 321 * m);
static_assert(321. * m > 123 * m);
static_assert(123. * m >= 123 * m);
static_assert(321. * m >= 123 * m);
static_assert(!(321. * m < 123 * m));
static_assert(!(123. * m < 123 * m));
static_assert(!(321. * m <= 123 * m));
static_assert(!(123. * m > 321 * m));
static_assert(!(123. * m > 123 * m));
static_assert(!(123. * m >= 321 * m));

static_assert(123 * km < 321'000 * m);
static_assert(123 * km <= 123'000 * m);
static_assert(123 * km <= 321'000 * m);
static_assert(321 * km > 123'000 * m);
static_assert(123 * km >= 123'000 * m);
static_assert(321 * km >= 123'000 * m);
static_assert(!(321 * km < 123'000 * m));
static_assert(!(123 * km < 123'000 * m));
static_assert(!(321 * km <= 123'000 * m));
static_assert(!(123 * km > 321'000 * m));
static_assert(!(123 * km > 123'000 * m));
static_assert(!(123 * km >= 321'000 * m));

static_assert(1 * one < 2);
static_assert(1 < 2 * one);

static_assert(42 * m > zero);
static_assert(42. * m > zero);
static_assert(-42 * m < zero);
static_assert(-42. * m < zero);
static_assert(zero < 42 * m);
static_assert(zero > -42. * m);
static_assert(!(-42 * m > zero));
static_assert(!(42. * m < zero));

static_assert(42 * m >= zero);
static_assert(0 * m >= zero);
static_assert(-42. * m <= zero);
static_assert(0. * m <= zero);
static_assert(!(-42 * m >= zero));
static_assert(!(42. * m <= zero));

static_assert((-42 * m <=> zero) == std::strong_ordering::less);
static_assert((0. * m <=> zero) == std::partial_ordering::equivalent);

// Mixed-signedness comparison must reflect the true mathematical value, not the wrapped
// unsigned result of reducing both operands to their common representation type (GH #703).
static_assert(-1 * m < 1u * m);
static_assert(1u * m > -1 * m);
static_assert(-1 * m <= 1u * m);
static_assert(!(-1 * m >= 1u * m));
static_assert(!(-1 * m == 1u * m));
static_assert(3 * m == 3u * m);
static_assert(3u * m == 3 * m);
static_assert((-1 * m <=> 1u * m) == std::strong_ordering::less);
static_assert((1u * m <=> -1 * m) == std::strong_ordering::greater);
static_assert((3 * m <=> 3u * m) == std::strong_ordering::equal);
// ... including across units, where the value is scaled to the common unit first ...
static_assert(-1 * km < 1u * m);
static_assert(1u * m > -1 * km);
static_assert(-5 * km < 0u * m);
static_assert(2000u * m == 2 * km);
static_assert(2 * km == 2000u * m);
static_assert(!(2001u * m == 2 * km));
// ... and for wider integer representations, in either signedness order ...
static_assert(std::int64_t{-1} * m < 1u * m);
static_assert(-1 * m < std::uint64_t{1} * m);
static_assert(std::uint64_t{5} * m > std::int32_t{-7} * m);

// Comparisons between quantities of the same dimension but incompatible units are disabled
// at compile-time when the unit-ratio scaling would overflow even the double-width integer
// type.  A template wrapper is used so that the SFINAE failure inside the requires-expression
// is treated as a substitution failure rather than a hard error.
// cubic(km) vs cubic(pm): common-unit factor = 10^45 > 2^127, so integer comparison is
// SFINAE'd out regardless of rep width.
template<Reference auto R1, Reference auto R2>
constexpr bool no_cross_unit_int_comparison = !requires { 1 * R1 == 1 * R2; } && !requires { 1 * R1 < 1 * R2; } &&
                                              !requires { 1 * R2 == 1 * R1; } && !requires { 1 * R2 < 1 * R1; };
static_assert(no_cross_unit_int_comparison<isq::volume[cubic(km)], isq::volume[cubic(pm)]>);
// Linear length pair: Zm (10^21 m) vs am (10^-18 m): factor = 10^39 > 2^127, so even value=1
// makes integer comparison ill-formed.
static_assert(no_cross_unit_int_comparison<isq::length[Zm], isq::length[am]>);
// The same pair as plain units, in arithmetic and in a forced conversion as well: this spelling
// reaches `try_get_value` with a disengaged result, which the typed one above does not.
template<Reference auto R1, Reference auto R2>
constexpr bool no_cross_unit_int_arithmetic =
  !requires { 1 * R1 + 1 * R2; } && !requires { 1 * R1 - 1 * R2; } && !requires { (1 * R1).in(R2, truncated); };
static_assert(no_cross_unit_int_comparison<Zm, am>);
static_assert(no_cross_unit_int_arithmetic<Zm, am>);


//////////////////
// dimensionless
//////////////////

static_assert(is_of_type<10 * km / (5 * km), quantity<one, int>>);

static_assert((50. * m / (100. * m)).numerical_value_in(percent) == 50);
static_assert(50. * m / (100. * m) == 50 * percent);

static_assert((50. * percent).numerical_value_in(one) == 0.5);


//////////////////
// common_type
//////////////////

static_assert(std::is_same_v<std::common_type_t<quantity<isq::speed[m / s], int>,
                                                quantity<(isq::length / isq::duration)[m / s], double>>,
                             quantity<isq::speed[m / s], double>>);
static_assert(std::is_same_v<std::common_type_t<quantity<(isq::mass * pow<2>(isq::length / isq::duration))[J], double>,
                                                quantity<isq::energy[kg * m2 / s2], double>>,
                             quantity<isq::energy[J], double>>);

static_assert(std::is_same_v<std::common_type_t<quantity<one, int>, int>, quantity<one, int>>);
static_assert(std::is_same_v<std::common_type_t<quantity<one, int>, double>, quantity<one, double>>);
static_assert(std::is_same_v<std::common_type_t<quantity<one, double>, int>, quantity<one, double>>);
static_assert(std::is_same_v<std::common_type_t<quantity<isq::angular_measure[one], int>, int>,
                             quantity<isq::angular_measure[one], int>>);
static_assert(std::is_same_v<std::common_type_t<quantity<isq::angular_measure[one], int>, double>,
                             quantity<isq::angular_measure[one], double>>);
static_assert(std::is_same_v<std::common_type_t<quantity<isq::angular_measure[one], double>, int>,
                             quantity<isq::angular_measure[one], double>>);


//////////////////
// value_cast
//////////////////

static_assert(value_cast<m>(2 * km).numerical_value_in(m) == 2000);
static_assert(value_cast<km>(2000 * m).numerical_value_in(km) == 2);
static_assert(value_cast<km / h>(2000.0 * m / (3600.0 * s)).numerical_value_in(km / h) == 2);

static_assert(value_cast<int>(1.23 * m).numerical_value_in(m) == 1);
static_assert(value_cast<km, int>(1.23 * m).numerical_value_in(km) == 0);
static_assert(value_cast<int, km>(1.23 * m).numerical_value_in(km) == 0);

// value_cast with a rounding policy
static_assert(value_cast<km>(1567 * m, rounded).numerical_value_in(km) == 2);
static_assert(value_cast<km>(1567 * m, truncated).numerical_value_in(km) == 1);
static_assert(value_cast<int>(1.5 * m, rounded).numerical_value_in(m) == 2);
static_assert(value_cast<km, int>(1567. * m, rounded).numerical_value_in(km) == 2);
static_assert(value_cast<int, km>(1567. * m, rounded_up).numerical_value_in(km) == 2);
static_assert(value_cast<quantity<km, int>>(1567 * m, rounded).numerical_value_in(km) == 2);

static_assert((2 * km).in(m, truncated).numerical_value_in(m) == 2000);
static_assert((2000 * m).in(km, truncated).numerical_value_in(km) == 2);
static_assert((2000.0 * m / (3600.0 * s)).in(km / h, truncated).numerical_value_in(km / h) == 2);

static_assert((1.23 * m).in<int>(truncated).numerical_value_in(m) == 1);
static_assert((1.23 * m).in<int>(km, truncated).numerical_value_in(km) == 0);

// deprecated forcing conversions remain available for the transition period
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert((2 * km).force_in(m).numerical_value_in(m) == 2000);
static_assert((2000 * m).force_in(km).numerical_value_in(km) == 2);
static_assert((1.23 * m).force_in<int>().numerical_value_in(m) == 1);
static_assert((1.23 * m).force_in<int>(km).numerical_value_in(km) == 0);
static_assert((1567 * m).force_numerical_value_in(km) == 1);
MP_UNITS_DIAGNOSTIC_POP

//////////////////
// quantity_cast
//////////////////

static_assert(is_of_type<quantity_cast<isq::distance>(1 * m), quantity<isq::distance[m], int>>);
static_assert(is_of_type<quantity_cast<isq::distance>(isq::length(1 * m)), quantity<isq::distance[m], int>>);
static_assert(is_of_type<quantity_cast<kind_of<isq::length>>(isq::length(1 * m)), quantity<si::metre, int>>);
static_assert(is_of_type<quantity_cast<kind_of<isq::length>>(isq::distance(1 * m)), quantity<si::metre, int>>);

static_assert(is_of_type<quantity_cast<dimensionless>(1. * isq::angular_measure[one]), quantity<dimensionless[one]>>);
static_assert(
  is_of_type<quantity_cast<dimensionless>((1. * isq::angular_measure[rad]).in(one)), quantity<dimensionless[one]>>);
static_assert(is_of_type<quantity_cast<dimensionless>((1. * rad).in(one)), quantity<dimensionless[one]>>);

// lvalue references in quantity_cast
namespace lvalue_tests {
constexpr quantity<m, int> lvalue_q = 1 * m;
static_assert(is_of_type<quantity_cast<isq::distance>(lvalue_q), quantity<isq::distance[m], int>>);
}  // namespace lvalue_tests

template<template<auto, typename> typename Q>
concept invalid_quantity_cast = requires {
  requires !requires { quantity_cast<dimensionless>(Q<rad, double>(42. * rad)); };
  requires !requires { quantity_cast<dimensionless>(Q<isq::angular_measure[rad], double>(42. * rad)); };
  requires !requires { quantity_cast<isq::duration>(Q<isq::length[m], double>(42. * m)); };       // different dimension
  requires !requires { quantity_cast<isq::activity>(Q<isq::frequency[Hz], double>(42. * Hz)); };  // different kind
};
static_assert(invalid_quantity_cast<quantity>);

template<template<auto, typename> typename Q>
concept invalid_value_cast = requires(Q<isq::height[m], double> q) {
  requires !requires { value_cast<s>(q); };                                         // unit of a different quantity
  requires !requires { value_cast<Bq>(Q<isq::frequency[Hz], double>(42. * Hz)); };  // unit of a different kind
  requires !requires { value_cast<Q<isq::width[m], double>>(q); };  // value_cast does not change the spec
  requires !requires { value_cast<Q<isq::length[m], double>>(q); };
  requires !requires { value_cast<bool>(q); };  // not a representation type
};
static_assert(invalid_value_cast<quantity>);

// QuantityOf
static_assert(QuantityOf<quantity<isq::length[m]>, isq::length>);
static_assert(QuantityOf<quantity<isq::width[m]>, isq::length>);
static_assert(QuantityOf<quantity<isq::position_vector[m], int>, isq::length>);
static_assert(!QuantityOf<quantity<isq::length[m]>, isq::width>);
static_assert(QuantityOf<quantity<m>, isq::width>);
static_assert(QuantityOf<quantity<m>, isq::position_vector>);
static_assert(QuantityOf<quantity<kind_of<isq::length>[m]>, isq::width>);
static_assert(QuantityOf<quantity<kind_of<isq::length>[m]>, isq::position_vector>);
static_assert(!QuantityOf<quantity<isq::width[m]>, isq::altitude>);

static_assert(QuantityOf<quantity<isq::speed[m / s]>, isq::speed>);
static_assert(QuantityOf<quantity<isq::speed[m / s]>, isq::length / isq::duration>);
static_assert(QuantityOf<quantity<m / s>, isq::length / isq::duration>);
static_assert(QuantityOf<quantity<kind_of<isq::speed>[m / s]>, isq::length / isq::duration>);
static_assert(!QuantityOf<quantity<isq::speed[m / s]>, isq::distance / isq::duration>);
static_assert(!QuantityOf<quantity<isq::speed[m / s]>, isq::width / isq::duration>);
static_assert(QuantityOf<quantity<m / s>, isq::width / isq::duration>);
static_assert(QuantityOf<quantity<kind_of<isq::speed>[m / s]>, isq::width / isq::duration>);
static_assert(!QuantityOf<quantity<isq::speed[m / s]>, isq::displacement / isq::duration>);
static_assert(QuantityOf<quantity<m / s>, isq::displacement / isq::duration>);
static_assert(QuantityOf<quantity<kind_of<isq::speed>[m / s]>, isq::displacement / isq::duration>);
static_assert(QuantityOf<quantity<isq::velocity[m / s], int>, isq::displacement / isq::duration>);

static_assert(QuantityOf<decltype(10 * m), isq::height>);                        // kind of
static_assert(QuantityOf<decltype(10 * kind_of<isq::length>[m]), isq::height>);  // kind of
static_assert(!QuantityOf<decltype(10 * isq::length[m]), isq::height>);          // more generic
static_assert(!QuantityOf<decltype(10 * isq::width[m]), isq::height>);           // different branch
static_assert(QuantityOf<decltype(10 * isq::speed[m / s]), isq::speed>);
static_assert(
  QuantityOf<decltype(20 * isq::length[m] / (2 * isq::duration[s])), isq::speed>);  // derived unnamed quantity

// overflowing unit conversions
template<auto Q>
concept overflowing_unit_conversion = requires {
  requires !requires { quantity<si::metre, std::int8_t>(Q); };
  requires !requires { quantity<si::milli<si::metre>, std::int16_t>(Q); };
  requires !requires { Q.in(si::metre); };
  requires !requires { Q.in(si::metre, truncated); };
  requires !requires { Q + std::int8_t(1) * nm; };    // promotion to int
  requires !requires { Q - std::int8_t(1) * nm; };    // promotion to int
  requires !requires { Q % (std::int8_t(1) * nm); };  // promotion to int
  requires !requires { Q == std::int8_t(1) * m; };
  requires !requires { Q < std::int8_t(1) * m; };
  requires !requires { typename std::common_type_t<decltype(Q), quantity<si::metre, std::int8_t>>; };
};
static_assert(overflowing_unit_conversion<std::int8_t(1) * km>);

// std::optional
static_assert(
  std::equality_comparable_with<std::optional<quantity<isq::length[m], int>>, quantity<isq::length[m], int>>);
#if MP_UNITS_HOSTED
static_assert(std::equality_comparable_with<std::optional<quantity<si::volt, std::complex<double>>>,
                                            quantity<si::volt, std::complex<double>>>);
static_assert(std::equality_comparable_with<std::optional<quantity<si::metre, utility::cartesian_vector<double>>>,
                                            quantity<si::metre, utility::cartesian_vector<double>>>);
#endif

}  // namespace


// `representation_canonical_type` forwards a `const` and a reference to the unqualified type, so that a
// specialization for an expression-template proxy applies to every result type an operator can yield
namespace {

struct canonical_test_proxy {};

}  // namespace

template<>
struct mp_units::representation_canonical_type<canonical_test_proxy> {
  using type = double;
};

namespace {

using namespace mp_units;

static_assert(std::same_as<representation_canonical_type_t<int>, int>);
static_assert(std::same_as<representation_canonical_type_t<const int&>, int>);
static_assert(std::same_as<representation_canonical_type_t<canonical_test_proxy>, double>);
static_assert(std::same_as<representation_canonical_type_t<const canonical_test_proxy>, double>);
static_assert(std::same_as<representation_canonical_type_t<canonical_test_proxy&>, double>);
static_assert(std::same_as<representation_canonical_type_t<const canonical_test_proxy&>, double>);
static_assert(std::same_as<representation_canonical_type_t<canonical_test_proxy&&>, double>);

// An operand of `+`, `-`, `%`, or a comparison that already has the representation type and an
// equivalent unit of the common quantity is read by reference instead of being copied (GH #837), also
// when its quantity specification differs. Any other operand is converted.
template<typename Common, typename Q>
using to_common_quantity_result = decltype(detail::to_common_quantity<Common>(std::declval<const Q&>()));

static_assert(std::same_as<to_common_quantity_result<quantity<si::metre, int>, quantity<si::metre, int>>,
                           const quantity<si::metre, int>&>);
static_assert(
  std::same_as<to_common_quantity_result<quantity<isq::length[si::metre], int>, quantity<isq::height[si::metre], int>>,
               const quantity<isq::height[si::metre], int>&>);
static_assert(std::same_as<to_common_quantity_result<quantity<si::metre, double>, quantity<si::metre, int>>,
                           quantity<si::metre, double>>);
static_assert(std::same_as<to_common_quantity_result<quantity<si::metre, int>, quantity<si::kilo<si::metre>, int>>,
                           quantity<si::metre, int>>);

}  // namespace
