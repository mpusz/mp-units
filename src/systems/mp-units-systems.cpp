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

module;

#include <mp-units/bits/core_gmf.h>
#include <chrono>

export module mp_units.systems;

export import mp_units.core;
#ifdef MP_UNITS_IMPORT_STD
import std;
#endif

#define MP_UNITS_IN_MODULE_INTERFACE

#include <mp-units/systems/angular.h>
#include <mp-units/systems/cgs.h>
#include <mp-units/systems/codata.h>
#include <mp-units/systems/hep.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/iec.h>
#include <mp-units/systems/iec80000.h>
#include <mp-units/systems/imperial.h>
#include <mp-units/systems/international.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/isq_angle.h>
#include <mp-units/systems/iupac.h>
#include <mp-units/systems/natural.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/typographic.h>
#include <mp-units/systems/usc.h>
#include <mp-units/systems/yard_pound.h>

// Unit conversions need the canonical units of the units involved, and `value * unit` needs the
// quantity specification of the unit. Computing both here for the SI base units, the SI units with
// special names, and the units most used in everyday, automotive and engineering code puts them in
// the BMI, where an importer finds them instead of instantiating them itself (measured with Clang).
// The list is kept short on purpose: an entry costs every build of the BMI, and a niche unit is
// better computed by the few TUs that use it.
namespace mp_units::detail {

template<Unit auto... Us>
constexpr bool warm_units = (((void)mp_units::detail::get_canonical_unit(Us), (void)get_quantity_spec(Us)), ..., true);

static_assert(
  warm_units<si::metre, si::kilogram, si::second, si::ampere, si::kelvin, si::mole, si::candela, si::radian,
             si::steradian, si::hertz, si::newton, si::pascal, si::joule, si::watt, si::coulomb, si::volt, si::farad,
             si::ohm, si::siemens, si::weber, si::tesla, si::henry, si::lumen, si::lux, si::becquerel, si::gray,
             si::sievert, si::katal, square(si::metre), cubic(si::metre), si::metre / si::second,
             si::metre / square(si::second), si::kilo<si::metre>, si::centi<si::metre>, si::milli<si::metre>,
             yard_pound::mile, yard_pound::inch, si::gram, si::tonne, si::milli<si::second>, si::minute, si::hour,
             si::day, si::litre, si::milli<si::litre>, si::kilo<si::metre> / si::hour, yard_pound::mile / si::hour,
             si::kilo<si::watt>, si::kilo<si::watt> * si::hour, si::kilo<si::pascal>, si::mega<si::pascal>, si::bar,
             si::newton * si::metre, si::degree_Celsius, si::degree>);

}  // namespace mp_units::detail
