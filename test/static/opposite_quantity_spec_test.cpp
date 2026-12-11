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

#include <mp-units/bits/compiler.h>
#include <mp-units/framework.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/safe_int.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <limits>
#include <type_traits>
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

// a pair declared on one side only
QUANTITY_SPEC(sink_rate, isq::speed, possibly_negative);
QUANTITY_SPEC(climb_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);
// descendants inherit the relation on both sides
QUANTITY_SPEC(polar_sink_rate, sink_rate);
QUANTITY_SPEC(variometer_climb_rate, climb_rate);
// a sibling that is not opposite
QUANTITY_SPEC(true_airspeed, isq::speed);

// more specific pairs below the general one, one entity each
QUANTITY_SPEC(aircraft_sink_rate, sink_rate);
QUANTITY_SPEC(aircraft_climb_rate, climb_rate, opposite_of<aircraft_sink_rate>);
QUANTITY_SPEC(air_sink_rate, sink_rate);
QUANTITY_SPEC(air_climb_rate, climb_rate, opposite_of<air_sink_rate>);
QUANTITY_SPEC(glider_sink_rate, aircraft_sink_rate);
// a pair refined from the side that doesn't declare the general one
QUANTITY_SPEC(balloon_climb_rate, climb_rate);
QUANTITY_SPEC(balloon_sink_rate, sink_rate, opposite_of<balloon_climb_rate>);

// a pair with equations
QUANTITY_SPEC(vertical_sink, isq::speed, isq::height / isq::duration, possibly_negative);
QUANTITY_SPEC(vertical_climb, isq::speed, isq::height / isq::duration, possibly_negative, opposite_of<vertical_sink>);

// ISO 80000-3 item 3-1.3: height, depth, and altitude differ in the sign chosen by convention
QUANTITY_SPEC(depth, isq::length, possibly_negative, opposite_of<isq::altitude>);

// descendants that leave the conditions checked at the declaration
QUANTITY_SPEC(climb_velocity, climb_rate, quantity_tensor_order::vector);
QUANTITY_SPEC(sink_velocity, sink_rate, quantity_tensor_order::vector);
QUANTITY_SPEC(climb_strict_kind, climb_rate, strict_kind);
// the chain stops at a vector or a strict kind: their descendants are outside the pair, and a
// pair below a strict kind is a pair of its own
QUANTITY_SPEC(climb_component, climb_velocity, quantity_tensor_order::scalar);
QUANTITY_SPEC(sink_component, sink_velocity, quantity_tensor_order::scalar);
// a child that takes the vector character from its equation
QUANTITY_SPEC(climb_velocity_eq, climb_rate, isq::displacement / isq::duration);
QUANTITY_SPEC(climb_component_eq, climb_velocity_eq, quantity_tensor_order::scalar);
QUANTITY_SPEC(climb_strict_kind_down, climb_strict_kind);
QUANTITY_SPEC(climb_strict_kind_up, climb_strict_kind, opposite_of<climb_strict_kind_down>);
QUANTITY_SPEC(climb_magnitude, climb_rate, non_negative);
// named quantities defined by equations with opposite factors
QUANTITY_SPEC(height_gain, climb_rate* isq::duration);
QUANTITY_SPEC(vertical_distance, isq::length, possibly_negative);
QUANTITY_SPEC(height_gained, vertical_distance, climb_rate* isq::duration);
QUANTITY_SPEC(height_lost, vertical_distance, sink_rate* isq::duration);
// a descendant that restates a more general equation is still a climbed height
QUANTITY_SPEC(height_gained_restated, height_gained, isq::speed* isq::duration);
QUANTITY_SPEC(height_gained_restated_child, height_gained_restated);
QUANTITY_SPEC(height_lost_restated, height_lost, isq::speed* isq::duration);
QUANTITY_SPEC(height_lost_restated_child, height_lost_restated);
QUANTITY_SPEC(height_climbed, vertical_distance, variometer_climb_rate* isq::duration);

// the relation

template<QuantitySpec A, QuantitySpec B>
consteval bool are_opposite(A, B)
{
  return detail::are_opposite<A, B>;
}

static_assert(are_opposite(climb_rate, sink_rate));
static_assert(are_opposite(sink_rate, climb_rate));
static_assert(are_opposite(polar_sink_rate, climb_rate));
static_assert(are_opposite(climb_rate, polar_sink_rate));
static_assert(are_opposite(polar_sink_rate, variometer_climb_rate));
static_assert(are_opposite(variometer_climb_rate, polar_sink_rate));
static_assert(are_opposite(vertical_climb, vertical_sink));
static_assert(are_opposite(depth, isq::height));
static_assert(!are_opposite(climb_rate, climb_rate));
static_assert(!are_opposite(climb_rate, true_airspeed));
static_assert(!are_opposite(sink_rate, true_airspeed));
static_assert(!are_opposite(climb_rate, isq::speed));
static_assert(!are_opposite(sink_rate, polar_sink_rate));
static_assert(!are_opposite(climb_rate, vertical_sink));
// a vector has no sign to flip, and a strict kind is another kind
static_assert(!are_opposite(climb_velocity, sink_velocity));
static_assert(!are_opposite(climb_velocity, sink_rate));
static_assert(!are_opposite(climb_strict_kind, sink_rate));
static_assert(!are_opposite(climb_component, sink_rate));
static_assert(!are_opposite(sink_component, climb_rate));
static_assert(!are_opposite(climb_component, sink_component));
static_assert(!are_opposite(climb_velocity_eq, sink_rate));
static_assert(!are_opposite(climb_component_eq, sink_rate));
static_assert(!are_opposite(climb_strict_kind_down, sink_rate));
static_assert(are_opposite(climb_strict_kind_up, climb_strict_kind_down));
static_assert(!are_opposite(climb_strict_kind_up, sink_rate));
// a non-negative quantity stays opposite
static_assert(are_opposite(climb_magnitude, sink_rate));

// no conversion between opposites keeps the value

static_assert(!utility::castable(climb_rate, sink_rate));
static_assert(!utility::castable(sink_rate, climb_rate));
static_assert(!utility::castable(polar_sink_rate, variometer_climb_rate));
static_assert(!utility::castable(variometer_climb_rate, polar_sink_rate));
static_assert(!utility::castable(climb_rate, polar_sink_rate));
static_assert(!utility::castable(vertical_climb, vertical_sink));
static_assert(!utility::castable(depth, isq::altitude));
static_assert(!utility::castable(isq::height, depth));

// the rest of the tree is untouched
static_assert(utility::castable(climb_rate, true_airspeed));
static_assert(utility::implicitly_convertible(climb_rate, isq::speed));
static_assert(utility::implicitly_convertible(polar_sink_rate, sink_rate));
static_assert(utility::explicitly_convertible(sink_rate, polar_sink_rate));
static_assert(utility::implicitly_convertible(depth, isq::length));
// the user commits to a direction when converting from the common ancestor
static_assert(utility::explicitly_convertible(isq::speed, sink_rate));
static_assert(utility::implicitly_convertible(kind_of<isq::speed>, climb_rate));
static_assert(utility::implicitly_convertible(vertical_climb, isq::height / isq::duration));
static_assert(utility::explicitly_convertible(isq::height / isq::duration, vertical_sink));

template<auto From, auto To>
concept invalid_conversions = requires {
  requires !requires { quantity_cast<To>(From(1. * m / s)); };
  requires !requires { To(From(1. * m / s)); };
  requires !requires { quantity<To[m / s]>(From(1. * m / s)); };
  requires !requires { From(1. * m / s) + To(1. * m / s); };
  requires !requires { From(1. * m / s) - To(1. * m / s); };
  requires !requires { From(1. * m / s) == To(1. * m / s); };
  requires !requires { From(1. * m / s) < To(1. * m / s); };
  requires !requires { typename std::common_type_t<quantity<From[m / s]>, quantity<To[m / s]>>; };
};
static_assert(invalid_conversions<climb_rate, sink_rate>);
static_assert(invalid_conversions<sink_rate, climb_rate>);
static_assert(invalid_conversions<polar_sink_rate, variometer_climb_rate>);
static_assert(invalid_conversions<climb_rate, polar_sink_rate>);
static_assert(invalid_conversions<vertical_climb, vertical_sink>);

// opposite factors of derived quantities: the height gained and the height lost
static_assert(!utility::castable(climb_rate * isq::duration, sink_rate* isq::duration));
static_assert(!utility::castable(climb_rate / isq::duration, sink_rate / isq::duration));
static_assert(!detail::have_common_quantity_spec(climb_rate * isq::duration, sink_rate* isq::duration));
static_assert(!detail::have_common_quantity_spec(climb_rate / isq::duration, sink_rate / isq::duration));
static_assert(!detail::have_common_quantity_spec(variometer_climb_rate * isq::duration,
                                                 polar_sink_rate* isq::duration));
// conservative: the squares have one sign, but convert through `to_opposite` first
static_assert(!detail::have_common_quantity_spec(pow<2>(climb_rate), pow<2>(sink_rate)));
static_assert(detail::have_common_quantity_spec(climb_rate * isq::duration, isq::speed* isq::duration));
static_assert(detail::have_common_quantity_spec(climb_rate * isq::duration, true_airspeed* isq::duration));
template<auto From, auto To>
concept invalid_derived_addition = !requires { From(1. * m / s) * (1. * s) + To(1. * m / s) * (1. * s); };
static_assert(invalid_derived_addition<climb_rate, sink_rate>);
// a named quantity is read through its equation, as the equation rule reads it
static_assert(!detail::have_common_quantity_spec(height_gain, sink_rate* isq::duration));
static_assert(!detail::have_common_quantity_spec(sink_rate * isq::duration, height_gain));
static_assert(!detail::have_common_quantity_spec(height_gained, height_lost));
static_assert(!detail::have_common_quantity_spec(height_gained_restated, height_lost));
static_assert(!detail::have_common_quantity_spec(height_lost, height_gained_restated));
static_assert(!detail::have_common_quantity_spec(height_gained_restated_child, height_lost));
static_assert(!detail::have_common_quantity_spec(height_lost_restated, height_gained));
static_assert(!detail::have_common_quantity_spec(height_gained, height_lost_restated));
static_assert(!detail::have_common_quantity_spec(height_lost_restated_child, height_gained));
static_assert(!detail::have_common_quantity_spec(height_gained_restated / isq::duration, height_lost / isq::duration));
static_assert(!detail::have_common_quantity_spec(height_lost_restated / isq::duration, height_gained / isq::duration));
// a descendant that left the pair isn't opposite through its ancestors: only their equations count
static_assert(detail::find_common_quantity_spec(climb_component, sink_rate) == isq::speed);
static_assert(detail::find_common_quantity_spec(sink_rate, climb_component) == isq::speed);
static_assert(detail::find_common_quantity_spec(sink_component, climb_rate) == isq::speed);
static_assert(detail::find_common_quantity_spec(climb_rate, sink_component) == isq::speed);
// a strict kind is separated by the kind boundary, not by the opposite rule
static_assert(!detail::have_common_quantity_spec(climb_strict_kind, sink_rate));
static_assert(!detail::have_common_quantity_spec(climb_strict_kind, true_airspeed));
static_assert(!detail::have_common_quantity_spec(height_gained, sink_rate* isq::duration));
static_assert(!detail::have_common_quantity_spec(height_climbed, polar_sink_rate* isq::duration));
static_assert(detail::have_common_quantity_spec(height_gain, climb_rate* isq::duration));
static_assert(detail::have_common_quantity_spec(height_gained, height_climbed));
static_assert(detail::have_common_quantity_spec(height_gained, vertical_distance));

// refined pairs: every sink is measured opposite to every climb, so nothing keeps the value
// between them, but `to_opposite` follows the most specific declaration
static_assert(are_opposite(aircraft_climb_rate, aircraft_sink_rate));
static_assert(are_opposite(aircraft_climb_rate, air_sink_rate));
static_assert(are_opposite(air_climb_rate, aircraft_sink_rate));
static_assert(are_opposite(air_climb_rate, sink_rate));
static_assert(!are_opposite(aircraft_climb_rate, air_climb_rate));
static_assert(!are_opposite(aircraft_sink_rate, air_sink_rate));
static_assert(invalid_conversions<aircraft_climb_rate, aircraft_sink_rate>);
static_assert(invalid_conversions<air_climb_rate, aircraft_sink_rate>);
static_assert(invalid_conversions<aircraft_sink_rate, air_climb_rate>);
static_assert(utility::castable(aircraft_climb_rate, air_climb_rate));

template<QuantitySpec A, QuantitySpec B>
consteval bool convertible_to_opposite(A, B)
{
  return detail::convertible_to_opposite<A, B>;
}

static_assert(convertible_to_opposite(aircraft_climb_rate, aircraft_sink_rate));
static_assert(convertible_to_opposite(aircraft_sink_rate, aircraft_climb_rate));
static_assert(convertible_to_opposite(aircraft_climb_rate, glider_sink_rate));
static_assert(convertible_to_opposite(glider_sink_rate, aircraft_climb_rate));
static_assert(convertible_to_opposite(air_climb_rate, air_sink_rate));
static_assert(convertible_to_opposite(balloon_sink_rate, balloon_climb_rate));
static_assert(convertible_to_opposite(balloon_climb_rate, balloon_sink_rate));
static_assert(convertible_to_opposite(balloon_sink_rate, climb_rate));
static_assert(!convertible_to_opposite(balloon_sink_rate, aircraft_climb_rate));
static_assert(!convertible_to_opposite(aircraft_climb_rate, balloon_sink_rate));
static_assert(are_opposite(balloon_sink_rate, aircraft_climb_rate));
// the narrower pair also holds towards the declaring quantity: another child of `climb_rate` is
// not converted to `balloon_sink_rate`, nor `balloon_sink_rate` to it
static_assert(!convertible_to_opposite(variometer_climb_rate, balloon_sink_rate));
static_assert(!convertible_to_opposite(balloon_sink_rate, variometer_climb_rate));
static_assert(convertible_to_opposite(climb_rate, balloon_sink_rate));
// up to the general opposite and down from it
static_assert(convertible_to_opposite(aircraft_climb_rate, sink_rate));
static_assert(convertible_to_opposite(sink_rate, aircraft_climb_rate));
static_assert(convertible_to_opposite(climb_rate, aircraft_sink_rate));
static_assert(convertible_to_opposite(aircraft_sink_rate, climb_rate));
// across the entities
static_assert(!convertible_to_opposite(aircraft_climb_rate, air_sink_rate));
static_assert(!convertible_to_opposite(air_sink_rate, aircraft_climb_rate));
static_assert(!convertible_to_opposite(air_climb_rate, aircraft_sink_rate));
static_assert(!convertible_to_opposite(glider_sink_rate, air_climb_rate));


template<auto From, auto To>
concept valid_arithmetic = requires {
  From(1. * m / s) + To(1. * m / s);
  From(1. * m / s) == To(1. * m / s);
};
static_assert(valid_arithmetic<climb_rate, true_airspeed>);
static_assert(valid_arithmetic<climb_rate, isq::speed>);
static_assert(valid_arithmetic<polar_sink_rate, sink_rate>);

// `to_opposite` negates the value

static_assert(to_opposite<sink_rate>(climb_rate(2.5 * m / s)) == sink_rate(-2.5 * m / s));
static_assert(
  std::is_same_v<decltype(to_opposite<sink_rate>(climb_rate(2.5 * m / s))), const quantity<sink_rate[m / s], double>> ||
  std::is_same_v<decltype(to_opposite<sink_rate>(climb_rate(2.5 * m / s))), quantity<sink_rate[m / s], double>>);
static_assert(to_opposite<climb_rate>(sink_rate(-1 * km / h)) == climb_rate(1 * km / h));
static_assert(to_opposite<climb_rate>(sink_rate(-1 * km / h)).unit == km / h);
static_assert(to_opposite<polar_sink_rate>(climb_rate(2 * m / s)) == polar_sink_rate(-2 * m / s));
static_assert(to_opposite<climb_rate>(polar_sink_rate(2 * m / s)) == climb_rate(-2 * m / s));
static_assert(to_opposite<variometer_climb_rate>(polar_sink_rate(2 * m / s)) == variometer_climb_rate(-2 * m / s));
static_assert(to_opposite<vertical_sink>(vertical_climb(3 * m / s)) == vertical_sink(-3 * m / s));
static_assert(to_opposite<depth>(isq::height(5 * m)) == depth(-5 * m));
static_assert(to_opposite<isq::altitude>(depth(10 * m)) == isq::altitude(-10 * m));
static_assert(to_opposite<sink_rate>(climb_rate(std::numeric_limits<int>::max() * m / s)) ==
              sink_rate(-std::numeric_limits<int>::max() * m / s));
static_assert(to_opposite<sink_rate>(to_opposite<climb_rate>(sink_rate(4 * m / s))) == sink_rate(4 * m / s));

template<auto To, auto Q>
concept invalid_to_opposite = !requires { to_opposite<To>(Q); };
static_assert(invalid_to_opposite<true_airspeed, climb_rate(1 * m / s)>);
static_assert(invalid_to_opposite<climb_rate, climb_rate(1 * m / s)>);
static_assert(invalid_to_opposite<isq::speed, climb_rate(1 * m / s)>);
static_assert(invalid_to_opposite<sink_rate, isq::speed(1 * m / s)>);
static_assert(invalid_to_opposite<sink_rate, (1 * m / s)>);
static_assert(invalid_to_opposite<kind_of<isq::speed>, climb_rate(1 * m / s)>);
static_assert(invalid_to_opposite<isq::height / isq::duration, vertical_climb(1 * m / s)>);
static_assert(invalid_to_opposite<sink_rate, vertical_climb(1 * m / s)>);
static_assert(invalid_to_opposite<sink_velocity, climb_velocity(1 * m / s)>);
static_assert(invalid_to_opposite<sink_rate, climb_velocity_eq(1 * m / s)>);
static_assert(invalid_to_opposite<sink_rate, climb_strict_kind(1 * m / s)>);
static_assert(invalid_to_opposite<climb_strict_kind, sink_rate(1 * m / s)>);
// a non-negative target would get a negative value
static_assert(invalid_to_opposite<climb_magnitude, sink_rate(1 * m / s)>);
static_assert(to_opposite<sink_rate>(climb_magnitude(1 * m / s)) == sink_rate(-1 * m / s));
static_assert(invalid_to_opposite<isq::height, depth(5 * m)>);
static_assert(invalid_to_opposite<isq::height, isq::depth(5 * m)>);
// refined pairs
static_assert(to_opposite<aircraft_sink_rate>(aircraft_climb_rate(1 * m / s)) == aircraft_sink_rate(-1 * m / s));
static_assert(to_opposite<sink_rate>(air_climb_rate(1 * m / s)) == sink_rate(-1 * m / s));
static_assert(invalid_to_opposite<air_sink_rate, aircraft_climb_rate(1 * m / s)>);
static_assert(invalid_to_opposite<air_climb_rate, glider_sink_rate(1 * m / s)>);
// a type without negative values
static_assert(invalid_to_opposite<sink_rate, climb_rate(1u * m / s)>);
static_assert(invalid_to_opposite<sink_rate, climb_rate(std::uint8_t{1} * m / s)>);
template<auto To, typename Q>
concept invalid_to_opposite_for = !requires(Q qty) { to_opposite<To>(qty); };
static_assert(invalid_to_opposite_for<sink_rate, quantity<climb_rate[m / s], utility::safe_int<unsigned>>>);
static_assert(to_opposite<sink_rate>(climb_rate(utility::safe_int<int>{2} * m / s)) ==
              sink_rate(utility::safe_int<int>{-2} * m / s));

// negating the lowest value of a signed integer is undefined, so not a constant expression
template<auto Q>
concept constant_opposite =
  requires { typename std::integral_constant<int, to_opposite<sink_rate>(Q).numerical_value_in(m / s)>; };
static_assert(constant_opposite<climb_rate(std::numeric_limits<int>::max() * m / s)>);
// MSVC accepts the overflowing negation as a constant expression (a reproducer without the library
// fails too). Confirmed on MSVC 19.52 (`_MSC_VER` 1952); older versions were not tested.
// UPSTREAM(msvc ..1952, none)
#if !(MP_UNITS_COMP_MSVC && MP_UNITS_COMP_MSVC <= 1952)
static_assert(!constant_opposite<climb_rate(std::numeric_limits<int>::min() * m / s)>);
#endif

}  // namespace
