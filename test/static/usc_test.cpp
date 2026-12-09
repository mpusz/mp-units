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
#include <mp-units/bits/diagnostics.h>
#include <mp-units/systems/imperial.h>
#include <mp-units/systems/isq/mechanics.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/iupac.h>
#include <mp-units/systems/si/prefixes.h>
#include <mp-units/systems/si/units.h>
#include <mp-units/systems/usc.h>

namespace {

using namespace mp_units;
using namespace mp_units::usc;
using namespace mp_units::usc::unit_symbols;

/* ************** BASE DIMENSIONS **************** */

// https://en.wikipedia.org/wiki/United_States_customary_units#Length

// International
static_assert(isq::length(20 * twip) == isq::length(1 * p));
static_assert(isq::length(1000 * mil) == isq::length(1 * in));
static_assert(isq::length(72 * p) == isq::length(1 * in));
static_assert(isq::length(1 * P) == isq::length(12 * p));
static_assert(isq::length(1 * in) == isq::length(6 * P));
static_assert(isq::length(1 * ft) == isq::length(12 * in));
static_assert(isq::length(1 * yd) == isq::length(3 * ft));
static_assert(isq::length(1 * mi) == isq::length(5280 * ft));

// International Nautical
static_assert(isq::length(1 * cb) == isq::length(120 * ftm));
static_assert(isq::length(1 * nmi) == isq::length(1852 * si::metre));

// US survey
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(isq::length(3937 * us_ft) == isq::length(1200 * si::metre));
static_assert(isq::length(3937 * us_mi) == isq::length(6336 * si::kilo<si::metre>));
MP_UNITS_DIAGNOSTIC_POP

static_assert(isq::length(50 * li) == isq::length(33 * ft));
static_assert(isq::length(1 * rd) == isq::length(25 * li));
static_assert(isq::length(1 * ch) == isq::length(4 * rd));
static_assert(isq::length(1 * fur) == isq::length(10 * ch));
static_assert(isq::length(1 * lea) == isq::length(3 * mi));

static_assert(isq::length(50 * survey1893::link) == isq::length(33 * survey1893::us_survey_foot));
static_assert(isq::length(3937 * survey1893::us_survey_foot) == isq::length(1200 * si::metre));
static_assert(isq::length(1 * survey1893::rod) == isq::length(25 * survey1893::link));
static_assert(isq::length(1 * survey1893::chain) == isq::length(4 * survey1893::rod));
static_assert(isq::length(1 * survey1893::furlong) == isq::length(10 * survey1893::chain));
static_assert(isq::length(1 * survey1893::us_survey_mile) == isq::length(8 * survey1893::furlong));
static_assert(isq::length(1 * survey1893::league) == isq::length(3 * survey1893::us_survey_mile));

// Area, international (NIST: 43,560 ft² = 10 ch² = 160 rd²)
static_assert(isq::area(1 * square(foot)) == isq::area(144 * square(inch)));
static_assert(isq::area(1 * square(chain)) == isq::area(4356 * square(foot)));
static_assert(isq::area(1 * acre) == isq::area(43'560 * square(foot)));
static_assert(isq::area(1 * acre) == isq::area(10 * square(chain)));
static_assert(isq::area(1 * acre) == isq::area(160 * square(rod)));
static_assert(isq::area(1 * section) == isq::area(1 * square(mile)));

// Area, US survey (land records before 2023)
static_assert(isq::area(1 * square(survey1893::chain)) == isq::area(4356 * square(survey1893::us_survey_foot)));
static_assert(isq::area(1 * survey1893::acre) == isq::area(43'560 * square(survey1893::us_survey_foot)));
static_assert(isq::area(1 * survey1893::section) == isq::area(1 * square(survey1893::us_survey_mile)));

// usc::acre and imperial::acre have the same value
static_assert(utility::equivalent(usc::acre, imperial::acre));
// the survey acre is about 4 ppm larger
static_assert(isq::area(1. * usc::acre) != isq::area(1. * survey1893::acre));

// Volume
static_assert(isq::volume(1 * cubic(foot)) == isq::volume(1'728 * cubic(inch)));
static_assert(isq::volume(1 * cubic(yard)) == isq::volume(27 * cubic(foot)));
static_assert(isq::volume(1 * (acre * foot)) == isq::volume(43'560 * cubic(foot)));
static_assert(isq::volume(1 * (survey1893::acre * survey1893::us_survey_foot)) ==
              isq::volume(43'560 * cubic(survey1893::us_survey_foot)));

// Fluid volume
// NIST Handbook 44 (2026), Appendix C
// (https://www.nist.gov/document/2026-nist-handbook-44-appendix-c).
// Section 2, "Units of Liquid Volume" and "Apothecaries Units of Liquid Volume":
// 4 qt = 8 pt = 32 gi = 128 fl oz = 1 024 fl dr = 61 440 min = 1 gal = 231 in^3.
// Section 2 rounds the fluid ounce and the fluid dram; these asserts use the whole-number
// relations. Section 5, "Units of Capacity or Volume", marks 1 cup = 8 fl oz,
// 1 tbsp = 1/2 fl oz, and 1 tsp = 1/3 tbsp as exact: 16 c, 256 tbsp, and 768 tsp per gallon.
static_assert(isq::volume(1 * gal) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(4 * qt) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(8 * pt) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(32 * gi) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(128 * fl_oz) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(1'024 * fl_dr) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(61'440 * min) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(16 * c) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(256 * tbsp) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(768 * tsp) == isq::volume(231 * cubic(inch)));
static_assert(isq::volume(1 * fl_dr) == isq::volume(60 * min));
static_assert(isq::volume(1 * tsp) == isq::volume(80 * min));
static_assert(isq::volume(1 * tbsp) == isq::volume(3 * tsp));
static_assert(isq::volume(1 * fl_oz) == isq::volume(2 * tbsp));
static_assert(isq::volume(1 * jig) == isq::volume(3 * tbsp));
static_assert(isq::volume(1 * gi) == isq::volume(4 * fl_oz));
static_assert(isq::volume(1 * c) == isq::volume(2 * gi));
static_assert(isq::volume(1 * pt) == isq::volume(2 * c));
static_assert(isq::volume(1 * qt) == isq::volume(2 * pt));
static_assert(isq::volume(1 * pot) == isq::volume(2 * qt));
static_assert(isq::volume(1 * gal) == isq::volume(4 * qt));
// Section 5, footnote 22: a liquid barrel is 31 to 42 gallons. It names both the 31 1/2-gallon
// barrel of many state laws and the 42-gallon barrel of crude oil.
static_assert(isq::volume(2 * bbl) == isq::volume(63 * gal));
static_assert(isq::volume(3 * oil_barrel) == isq::volume(4 * bbl));
static_assert(isq::volume(2 * hogshead) == isq::volume(3 * oil_barrel));

// Dry volume
// Appendix C, Section 5 marks 1 bu = 2 150.42 in^3 as exact. Section 2 builds the peck, the
// dry quart, and the dry pint from it (4 pk = 32 dry qt = 64 dry pt = 1 bu). 50 bu cancels
// the hundredths: 2 150.42 * 50 = 107 521. The dry barrel is 7 056 in^3 (Section 5); the
// "105 dry quarts" printed beside it is rounded.
static_assert(isq::volume(50 * bu) == isq::volume(107'521 * cubic(inch)));
static_assert(isq::volume(200 * pk) == isq::volume(107'521 * cubic(inch)));
static_assert(isq::volume(1'600 * dry_qt) == isq::volume(107'521 * cubic(inch)));
static_assert(isq::volume(3'200 * dry_pt) == isq::volume(107'521 * cubic(inch)));
static_assert(isq::volume(1 * dry_qt) == isq::volume(2 * dry_pt));
static_assert(isq::volume(1 * dry_gal) == isq::volume(4 * dry_qt));
static_assert(isq::volume(1 * pk) == isq::volume(2 * dry_gal));
static_assert(isq::volume(1 * bu) == isq::volume(4 * pk));
static_assert(isq::volume(1 * dry_bbl) == isq::volume(7056 * cubic(inch)));

// Mass
// Appendix C, Section 2, "Avoirdupois Units of Mass" and "Troy Units of Mass", and Section 5,
// "Units of Mass": 1 cwt = 100 lb, 1 short ton = 2 000 lb, 1 dwt = 24 gr, 1 oz t = 480 gr,
// and 1 lb t = 5 760 gr, each exact. `pound` and `grain` themselves are defined in yard_pound.h.
static_assert(isq::mass(7'000 * gr) == isq::mass(1 * lb));
static_assert(isq::mass(32 * dr) == isq::mass(875 * gr));
static_assert(isq::mass(1 * oz) == isq::mass(16 * dr));
static_assert(isq::mass(1 * lb) == isq::mass(16 * oz));
static_assert(isq::mass(1 * qr) == isq::mass(25 * lb));
static_assert(isq::mass(1 * cwt) == isq::mass(4 * qr));
static_assert(isq::mass(1 * cwt) == isq::mass(100 * lb));
static_assert(isq::mass(1 * t) == isq::mass(20 * cwt));
static_assert(isq::mass(1 * t) == isq::mass(2'000 * lb));
static_assert(isq::mass(1 * dwt) == isq::mass(24 * gr));
static_assert(isq::mass(1 * oz_t) == isq::mass(20 * dwt));
static_assert(isq::mass(1 * oz_t) == isq::mass(480 * gr));
static_assert(isq::mass(1 * lb_t) == isq::mass(12 * oz_t));
static_assert(isq::mass(1 * lb_t) == isq::mass(5'760 * gr));

// the short ton prints the NIST abbreviation, not the symbol of the tonne
static_assert(unit_symbol(usc::ton) == "tn");

// Pressure
// the conventional inHg is exactly 25.4 conventional mmHg, 3386.388 640 341 Pa
static_assert(utility::equivalent(inHg, mag_ratio<254, 10>* iupac::millimetre_of_mercury));
static_assert(utility::equivalent(inHg, mag_ratio<3'386'388'640'341, 1'000'000'000>* si::pascal));
// the formerly disabled integer comparison (#614), now at the exact value
static_assert(isq::pressure(1'000'000'000LL * inHg) == isq::pressure(3'386'388'640'341LL * si::pascal));

// Temperature
static_assert(delta<isq::thermodynamic_temperature[deg_F]>(9) ==
              delta<isq::thermodynamic_temperature[si::degree_Celsius]>(5));


// the surveyor's units of the two systems are equal, independently defined, and share a symbol:
// both are members of their common unit, ordered by their definitions, and the symbol repeats
static_assert(is_of_type<detail::find_common_reference(imperial::link, usc::link),
                         common_unit<struct imperial::link, struct usc::link>>);
static_assert(is_of_type<detail::find_common_reference(usc::link, imperial::link),
                         common_unit<struct imperial::link, struct usc::link>>);
static_assert(unit_symbol(detail::find_common_reference(imperial::link, usc::link)) == "[li, li]");
// the same symbol and the same definition: only the type names are left to order them, so that
// the common unit is the same for both orders
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(std::is_same_v<decltype(detail::find_common_reference(usc::us_survey_foot, survey1893::us_survey_foot)),
                             decltype(detail::find_common_reference(survey1893::us_survey_foot, usc::us_survey_foot))>);
MP_UNITS_DIAGNOSTIC_POP

}  // namespace
