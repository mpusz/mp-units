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
#include <mp-units/systems/angular.h>
#include <mp-units/systems/astronomy.h>
#include <mp-units/systems/cgs.h>
#include <mp-units/systems/codata.h>
#include <mp-units/systems/hep.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/iec.h>
#include <mp-units/systems/iec80000.h>
#include <mp-units/systems/imperial.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/isq_angle.h>
#include <mp-units/systems/iupac.h>
#include <mp-units/systems/natural.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/typographic.h>
#include <mp-units/systems/usc.h>
#include <mp-units/systems/yard_pound.h>
#include <mp-units/utility/opposites_consistent.h>

#if defined(__cpp_impl_reflection) && defined(__cpp_constexpr_exceptions)

#ifndef MP_UNITS_IMPORT_STD
#include <meta>
#endif

// Pairs that agree, in the shapes `opposite_of` allows
namespace consistent {

using namespace mp_units;

QUANTITY_SPEC(sink_rate, isq::speed, possibly_negative);
QUANTITY_SPEC(climb_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);
QUANTITY_SPEC(polar_sink_rate, sink_rate);
QUANTITY_SPEC(variometer_climb_rate, climb_rate);
// more specific pairs, declared from either side
QUANTITY_SPEC(aircraft_sink_rate, sink_rate);
QUANTITY_SPEC(aircraft_climb_rate, climb_rate, opposite_of<aircraft_sink_rate>);
QUANTITY_SPEC(balloon_climb_rate, climb_rate);
QUANTITY_SPEC(balloon_sink_rate, sink_rate, opposite_of<balloon_climb_rate>);
// a pair with equations
QUANTITY_SPEC(vertical_sink, isq::speed, isq::height / isq::duration, possibly_negative);
QUANTITY_SPEC(vertical_climb, isq::speed, isq::height / isq::duration, possibly_negative, opposite_of<vertical_sink>);
// below a vector or a strict kind, a pair is a pair of its own
QUANTITY_SPEC(sink_velocity, sink_rate, quantity_tensor_order::vector);
QUANTITY_SPEC(sink_component_down, sink_velocity, quantity_tensor_order::scalar, possibly_negative);
QUANTITY_SPEC(sink_component_up, sink_velocity, quantity_tensor_order::scalar, possibly_negative,
              opposite_of<sink_component_down>);
QUANTITY_SPEC(climb_strict_kind, climb_rate, strict_kind);
QUANTITY_SPEC(climb_strict_kind_down, climb_strict_kind);
QUANTITY_SPEC(climb_strict_kind_up, climb_strict_kind, opposite_of<climb_strict_kind_down>);
// a pair below the ISQ pair `isq::depth` and `isq::altitude`
QUANTITY_SPEC(well_depth, isq::depth);
QUANTITY_SPEC(peak_altitude, isq::altitude, opposite_of<well_depth>);

}  // namespace consistent

// Two sink rates declared opposite to each other, found in a nested namespace
namespace same_side::nested {

using namespace mp_units;

QUANTITY_SPEC(sink_rate, isq::speed, possibly_negative);
QUANTITY_SPEC(climb_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);
QUANTITY_SPEC(polar_sink_rate, sink_rate);
QUANTITY_SPEC(effective_sink_rate, sink_rate, opposite_of<polar_sink_rate>);

}  // namespace same_side::nested

// A sink rate declared opposite to a quantity that isn't a climb rate
namespace unrelated_opposite {

using namespace mp_units;

QUANTITY_SPEC(sink_rate, isq::speed, possibly_negative);
QUANTITY_SPEC(climb_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);
QUANTITY_SPEC(lift, isq::speed, possibly_negative);
QUANTITY_SPEC(drop, sink_rate, opposite_of<lift>);

}  // namespace unrelated_opposite

// A sink rate declared the opposite of two unrelated quantities
namespace two_opposites {

using namespace mp_units;

QUANTITY_SPEC(sink_rate, isq::speed, possibly_negative);
QUANTITY_SPEC(climb_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);
QUANTITY_SPEC(up_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);

}  // namespace two_opposites

// Two altitudes declared opposite to each other, a conflict only with `isq::depth` in view
namespace over_isq {

using namespace mp_units;

QUANTITY_SPEC(summit_altitude, isq::altitude);
QUANTITY_SPEC(burial_altitude, isq::altitude, opposite_of<summit_altitude>);

}  // namespace over_isq

namespace {

using namespace mp_units;

template<std::meta::info... Ns>
concept consistent_namespaces = requires { typename std::bool_constant<utility::opposites_consistent(Ns...)>; };

// the class of a quantity specification, from its object of the same name
consteval std::meta::info qs(std::meta::info object) { return std::meta::remove_const(std::meta::type_of(object)); }

template<std::meta::info... Ns>
consteval bool conflict(std::meta::info quantity, std::meta::info other_quantity)
{
  const auto conflicts = utility::detail::opposite_conflicts(Ns...);
  return conflicts.size() == 1 && conflicts[0].declaration.quantity == qs(quantity) &&
         conflicts[0].other.quantity == qs(other_quantity);
}

// every system of quantities the library ships
static_assert(utility::opposites_consistent(^^mp_units));
static_assert(utility::opposites_consistent(^^mp_units::isq));

static_assert(utility::opposites_consistent(^^consistent, ^^mp_units::isq));

// a quantity below the side of a pair that doesn't declare it declares an opposite on the same side
static_assert(conflict<^^same_side>(^^same_side::nested::effective_sink_rate, ^^same_side::nested::climb_rate));
static_assert(!consistent_namespaces<^^same_side>);

// a quantity below that side declares an opposite outside the declaring side
static_assert(conflict<^^unrelated_opposite>(^^unrelated_opposite::drop, ^^unrelated_opposite::climb_rate));
static_assert(!consistent_namespaces<^^unrelated_opposite>);

// a quantity on that side declared the opposite of a quantity outside the declaring side, reported
// from both declarations
static_assert(utility::detail::opposite_conflicts(^^two_opposites).size() == 2);
static_assert(!consistent_namespaces<^^two_opposites>);

// the pair of the ISQ is seen only when its namespace is scanned
static_assert(utility::opposites_consistent(^^over_isq));
static_assert(conflict<^^over_isq, ^^mp_units::isq>(^^over_isq::burial_altitude, ^^mp_units::isq::depth));
static_assert(!consistent_namespaces<^^over_isq, ^^mp_units::isq>);

// a namespace alias names the namespace it aliases
namespace same_side_alias = same_side;
static_assert(conflict<^^same_side_alias>(^^same_side::nested::effective_sink_rate, ^^same_side::nested::climb_rate));

// only namespaces are scanned
static_assert(consistent_namespaces<^^consistent>);
static_assert(!consistent_namespaces<^^consistent::climb_rate>);

}  // namespace

#endif
