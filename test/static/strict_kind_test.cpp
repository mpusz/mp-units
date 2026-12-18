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

#include <mp-units/framework.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <concepts>
#endif

// Every effect of `strict_kind` that the User's Guide lists, on a child, on a child that defines an
// equation, and on a root defined by an equation alone. A quantity without the flag stands next to
// each of them, so every assert shows what the flag changes.

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

// a child of a named quantity
QUANTITY_SPEC(fluid_head, isq::height, strict_kind);
QUANTITY_SPEC(static_head, fluid_head);
QUANTITY_SPEC(plain_head, isq::height);

// a child that defines an equation of its own
QUANTITY_SPEC(aspect_ratio, dimensionless, isq::width / isq::height, strict_kind);
QUANTITY_SPEC(plain_aspect_ratio, dimensionless, isq::width / isq::height);

// a root, defined by an equation alone
QUANTITY_SPEC(interest_rate, inverse(isq::duration), strict_kind);
QUANTITY_SPEC(overnight_rate, interest_rate);
QUANTITY_SPEC(plain_rate, inverse(isq::duration));

// named quantities whose equations hold a strict kind
QUANTITY_SPEC(growth, dimensionless, interest_rate* isq::duration);
QUANTITY_SPEC(growth_root, interest_rate* isq::duration);
QUANTITY_SPEC(head_change_rate, fluid_head / isq::duration);

template<auto From, auto To>
constexpr bool explicit_only = utility::explicitly_convertible(From, To) && !utility::implicitly_convertible(From, To);

// --- 1. a kind of its own ---

static_assert(get_kind(fluid_head) == kind_of<fluid_head>);
static_assert(get_kind(static_head) == kind_of<fluid_head>);
static_assert(get_kind(plain_head) == kind_of<isq::length>);
static_assert(get_kind(aspect_ratio) == kind_of<aspect_ratio>);
static_assert(get_kind(interest_rate) == kind_of<interest_rate>);
static_assert(get_kind(overnight_rate) == kind_of<interest_rate>);
// a root is a kind without the flag as well
static_assert(get_kind(plain_rate) == kind_of<plain_rate>);

// the quantities below it are of its kind and behave as in any other tree
static_assert(utility::implicitly_convertible(static_head, fluid_head));
static_assert(explicit_only<fluid_head, static_head>);
static_assert(utility::implicitly_convertible(overnight_rate, interest_rate));
static_assert(explicit_only<interest_rate, overnight_rate>);

// a strict kind below it is a kind of its own again
QUANTITY_SPEC(gauge_head, fluid_head, strict_kind);
static_assert(get_kind(gauge_head) == kind_of<gauge_head>);
QUANTITY_SPEC(gauge_head_reading, gauge_head);
static_assert(get_kind(gauge_head_reading) == kind_of<gauge_head>);
static_assert(explicit_only<gauge_head_reading, fluid_head>);
static_assert(explicit_only<gauge_head, fluid_head>);
static_assert(explicit_only<fluid_head, gauge_head>);

// it keeps the units of its parent or of its equation
static_assert(UnitOf<decltype(m), fluid_head>);
static_assert(UnitOf<decltype(one), aspect_ratio>);
static_assert(UnitOf<decltype(one / s), interest_rate>);
static_assert(UnitOf<decltype(one / s), plain_rate>);
// `Hz` is the unit of another root in both cases
static_assert(!UnitOf<decltype(Hz), interest_rate>);
static_assert(!UnitOf<decltype(Hz), plain_rate>);

// a unit may be limited to it
inline constexpr struct head_metre final : named_unit<"mH", si::metre, kind_of<fluid_head>> {
} head_metre;
inline constexpr struct daily_rate_unit final : named_unit<"pd", one / si::day, kind_of<interest_rate>> {
} daily_rate_unit;
static_assert(UnitOf<decltype(head_metre), static_head>);
static_assert(!UnitOf<decltype(head_metre), isq::height>);
static_assert(UnitOf<decltype(daily_rate_unit), overnight_rate>);
static_assert(!UnitOf<decltype(daily_rate_unit), plain_rate>);
static_assert(QuantityOf<decltype(25 * daily_rate_unit), kind_of<interest_rate>>);

// it leaves the opposite pair of its parent, as it is another kind
QUANTITY_SPEC(sink_rate, isq::speed, possibly_negative);
QUANTITY_SPEC(climb_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);
QUANTITY_SPEC(variometer_climb_rate, climb_rate);
QUANTITY_SPEC(strict_climb_rate, climb_rate, strict_kind);
template<auto To, auto From>
concept converts_to_opposite = requires { to_opposite<To>(From); };

static_assert(converts_to_opposite<sink_rate, variometer_climb_rate(1. * m / s)>);
static_assert(!converts_to_opposite<sink_rate, strict_climb_rate(1. * m / s)>);

// --- 2. to and from the parent only explicitly ---

static_assert(explicit_only<fluid_head, isq::height>);
static_assert(explicit_only<isq::height, fluid_head>);
static_assert(explicit_only<fluid_head, isq::length>);
static_assert(explicit_only<isq::length, fluid_head>);
static_assert(explicit_only<static_head, isq::height>);
static_assert(explicit_only<aspect_ratio, dimensionless>);
static_assert(explicit_only<dimensionless, aspect_ratio>);
// without the flag a child converts to its parent implicitly
static_assert(utility::implicitly_convertible(plain_head, isq::height));
static_assert(utility::implicitly_convertible(plain_aspect_ratio, dimensionless));

// the kind of the parent, which is what a bare unit carries, converts only explicitly as well
static_assert(explicit_only<kind_of<isq::length>, fluid_head>);
static_assert(explicit_only<fluid_head, kind_of<isq::length>>);
static_assert(utility::implicitly_convertible(kind_of<isq::length>, plain_head));
static_assert(explicit_only<kind_of<inverse(isq::duration)>, interest_rate>);
static_assert(explicit_only<interest_rate, kind_of<inverse(isq::duration)>>);
static_assert(utility::implicitly_convertible(kind_of<inverse(isq::duration)>, plain_rate));

// so does a quantity equation of the parent's dimension, also when some of its factors are kinds, as
// they are in a quantity computed with a defining constant of the SI
static_assert(explicit_only<isq::energy / isq::force, fluid_head>);
static_assert(explicit_only<isq::energy / kind_of<isq::force>, fluid_head>);
static_assert(explicit_only<kind_of<isq::energy / isq::force>, fluid_head>);
static_assert(explicit_only<isq::energy / kind_of<isq::action>, interest_rate>);

// two strict kinds under one parent don't convert at all, and neither do two roots
static_assert(!utility::castable(fluid_head, aspect_ratio));
QUANTITY_SPEC(water_head, isq::height, strict_kind);
static_assert(!utility::castable(fluid_head, water_head));
static_assert(!utility::castable(water_head, fluid_head));
static_assert(!utility::castable(interest_rate, plain_rate));
static_assert(!utility::castable(plain_rate, interest_rate));
static_assert(!utility::castable(interest_rate, isq::frequency));

// --- 3. to and from its own equation only explicitly ---

static_assert(explicit_only<aspect_ratio, isq::width / isq::height>);
static_assert(explicit_only<isq::width / isq::height, aspect_ratio>);
static_assert(explicit_only<interest_rate, inverse(isq::duration)>);
static_assert(explicit_only<inverse(isq::duration), interest_rate>);
// a quantity below a strict kind converts to and from its own equation only explicitly as well
QUANTITY_SPEC(restated_rate, interest_rate, inverse(isq::duration));
static_assert(explicit_only<restated_rate, inverse(isq::duration)>);
static_assert(explicit_only<inverse(isq::duration), restated_rate>);
static_assert(explicit_only<isq::rotational_displacement, isq::path_length / isq::radius>);
static_assert(explicit_only<isq::path_length / isq::radius, isq::rotational_displacement>);

// without the flag a quantity and its equation convert implicitly both ways
static_assert(utility::implicitly_convertible(plain_aspect_ratio, isq::width / isq::height));
static_assert(utility::implicitly_convertible(isq::width / isq::height, plain_aspect_ratio));
static_assert(utility::implicitly_convertible(plain_rate, inverse(isq::duration)));
static_assert(utility::implicitly_convertible(inverse(isq::duration), plain_rate));

// --- 4. the kind is carried through quantity equations ---

// a product or a quotient that holds a strict kind doesn't reduce to the plain result implicitly
static_assert(explicit_only<interest_rate * isq::duration, dimensionless>);
static_assert(explicit_only<dimensionless, interest_rate * isq::duration>);
static_assert(utility::implicitly_convertible(plain_rate * isq::duration, dimensionless));
static_assert(explicit_only<fluid_head / isq::duration, isq::speed>);
static_assert(utility::implicitly_convertible(plain_head / isq::duration, isq::speed));
static_assert(explicit_only<fluid_head * isq::width, isq::area>);
static_assert(utility::implicitly_convertible(plain_head * isq::width, isq::area));
static_assert(explicit_only<inverse(interest_rate), isq::duration>);
// the unit of such a product is the plain one
static_assert(UnitOf<decltype(one), interest_rate * isq::duration>);

// a strict kind that cancels leaves a plain quantity
static_assert(utility::implicitly_convertible(interest_rate / interest_rate, dimensionless));
static_assert(interest_rate / interest_rate == plain_rate / plain_rate);
static_assert(utility::implicitly_convertible(interest_rate / overnight_rate, dimensionless));
static_assert(utility::implicitly_convertible(fluid_head / static_head, dimensionless));
// like a dimension, it doesn't convert to its inverse
static_assert(!utility::castable(interest_rate, inverse(interest_rate)));

// a named quantity whose equation holds a strict kind carries it: under a parent it converts
// to and from its equation implicitly, and to and from the parent only explicitly
static_assert(utility::implicitly_convertible(interest_rate * isq::duration, growth));
static_assert(utility::implicitly_convertible(growth, interest_rate* isq::duration));
static_assert(utility::implicitly_convertible(growth / isq::duration, interest_rate));
static_assert(explicit_only<growth, dimensionless>);
static_assert(explicit_only<dimensionless, growth>);
// its unit is still the unit of its parent
static_assert(UnitOf<decltype(one), growth>);
static_assert(utility::implicitly_convertible(kind_of<dimensionless>, growth));

// a root defined by such an equation starts a tree that the plain quantity isn't part of
static_assert(!utility::castable(growth_root, dimensionless));
static_assert(!utility::castable(dimensionless, growth_root));
static_assert(!utility::castable(head_change_rate, isq::speed));
static_assert(!utility::castable(isq::speed, head_change_rate));
static_assert(explicit_only<isq::length / isq::duration, head_change_rate>);

// --- the same on quantities ---

template<auto Lhs, auto Rhs>
concept addable = requires { Lhs + Rhs; };

template<auto Lhs, auto Rhs>
concept comparable = requires { Lhs == Rhs; };

template<typename From, typename To>
concept only_explicitly_constructible = std::constructible_from<To, From> && !std::convertible_to<From, To>;

inline constexpr auto head = fluid_head(2. * m);
inline constexpr auto rate = interest_rate(0.05 / (1. * s));

static_assert(!addable<head, 2. * m>);
static_assert(!addable<head, isq::height(2. * m)>);
static_assert(!comparable<head, isq::height(2. * m)>);
static_assert(!addable<head, water_head(2. * m)>);
static_assert(addable<head, static_head(2. * m)>);
static_assert(addable<plain_head(2. * m), 2. * m>);

static_assert(!addable<rate, 0.05 / (1. * s)>);
static_assert(!comparable<rate, 0.05 / (1. * s)>);
static_assert(!addable<rate, plain_rate(0.05 / (1. * s))>);
static_assert(addable<rate, overnight_rate(0.05 / (1. * s))>);
static_assert(addable<plain_rate(0.05 / (1. * s)), 0.05 / (1. * s)>);

static_assert(only_explicitly_constructible<decltype(2. * m), quantity<fluid_head[m]>>);
static_assert(only_explicitly_constructible<decltype(head), quantity<isq::height[m]>>);
static_assert(only_explicitly_constructible<decltype(0.05 / (1. * s)), quantity<interest_rate[one / s]>>);
static_assert(std::convertible_to<decltype(0.05 / (1. * s)), quantity<plain_rate[one / s]>>);

// `rate * duration` stays what it is until the code says it is a number
static_assert(only_explicitly_constructible<decltype(rate * isq::duration(2. * s)), quantity<dimensionless[one]>>);
static_assert(only_explicitly_constructible<decltype(rate * isq::duration(2. * s)), quantity<one>>);
static_assert(std::convertible_to<decltype(rate * isq::duration(2. * s)), quantity<growth[one]>>);
static_assert(
  std::convertible_to<decltype(plain_rate(0.05 / (1. * s)) * isq::duration(2. * s)), quantity<dimensionless[one]>>);

}  // namespace
