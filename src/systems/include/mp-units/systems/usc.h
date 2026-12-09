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

#include <mp-units/bits/module_macros.h>
#include <mp-units/systems/iupac.h>

// IWYU pragma: begin_exports
#include <mp-units/systems/yard_pound.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework.h>
#endif
// IWYU pragma: end_exports

/**
 * The United States customary system of units
 *
 * Extends @ref yard_pound with units specific to the United States, such as the US gallon
 * and the barrel.
 *
 * @code{.cpp}
 * using usc::unit_symbols::gal;
 *
 * quantity volume = 1. * gal;
 * quantity in_litres = volume.in(L);  // 3.78541 L
 * @endcode
 *
 * @see [Yard-Pound Systems](docs:users_guide/systems/yard_pound) in the User's Guide
 * @see [USC System](docs:reference/systems_reference/systems/usc) for every entity it defines
 */
MP_UNITS_EXPORT
namespace mp_units::usc {

// clang-format off

// https://en.wikipedia.org/wiki/United_States_customary_units#Length
// nautical
inline constexpr struct cable final : named_unit<"cb(us)", mag<120> * yard_pound::fathom> {} cable;

// survey
struct us_survey_foot final : named_unit<"ft(us)", mag_ratio<1'200, 3'937> * si::metre> {};
struct us_survey_mile final : named_unit<"mi(us)", mag<5280> * us_survey_foot{}> {};

[[deprecated("In accordance with NIST SP 811, as of January 1, 2023, the use of the U.S. survey foot and U.S. survey mile is deprecated.")]]
inline constexpr us_survey_foot us_survey_foot;

[[deprecated("In accordance with NIST SP 811, as of January 1, 2023, the use of the U.S. survey foot and U.S. survey mile is deprecated.")]]
inline constexpr us_survey_mile us_survey_mile;

inline constexpr struct link final : named_unit<"li", mag_ratio<33, 50> * yard_pound::foot> {} link;
inline constexpr struct rod final : named_unit<"rd", mag<25> * link> {} rod;
inline constexpr struct chain final : named_unit<"ch", mag<4> * rod> {} chain;
inline constexpr struct furlong final : named_unit<"fur", mag<10> * chain> {} furlong;
// clang-format on

/**
 * The units of _length_ and _area_ based on the US survey foot
 *
 * The survey foot, link, rod, chain, furlong, survey mile, and league, defined from the US
 * survey foot of 1200/3937 m, which the US deprecated as of January 1, 2023. The acre and
 * section based on the survey chain are kept for land records made before 2023.
 *
 * @code{.cpp}
 * // a boundary of 5280 ft on a land survey recorded before 2023, read as international feet by mistake
 * quantity boundary = 5280. * usc::survey1893::us_survey_foot;
 * quantity error = (boundary - 5280. * yard_pound::foot).in(mm);  // 3.21869 mm
 * @endcode
 */
namespace survey1893 {

// clang-format off
inline constexpr struct us_survey_foot final : named_unit<"ft(us)", mag_ratio<1'200, 3'937> * si::metre> {} us_survey_foot;
inline constexpr struct link final : named_unit<"li", mag_ratio<33, 50> * us_survey_foot> {} link;
inline constexpr struct rod final : named_unit<"rd", mag<25> * link> {} rod;
inline constexpr struct chain final : named_unit<"ch", mag<4> * rod> {} chain;
inline constexpr struct furlong final : named_unit<"fur", mag<10> * chain> {} furlong;
inline constexpr struct us_survey_mile final : named_unit<"mi(us)", mag<8> * furlong> {} us_survey_mile;
inline constexpr struct league final : named_unit<"lea", mag<3> * us_survey_mile> {} league;

// area, for land records made before 2023
inline constexpr struct acre final : named_unit<"acre", mag<10> * square(chain)> {} acre;
inline constexpr struct section final : named_unit<"section", mag<640> * acre> {} section;
// clang-format on

}  // namespace survey1893

// clang-format off
// https://en.wikipedia.org/wiki/United_States_customary_units#Area
// 43,560 ft² = 10 ch² = 160 rd², per NIST's revised unit conversion factors
inline constexpr struct acre final : named_unit<"acre", mag<10> * square(chain)> {} acre;
inline constexpr struct section final : named_unit<"section", mag<640> * acre> {} section;

// NIST Handbook 44 (2026), Appendix C, Section 2, "Units of Liquid Volume" and
// "Apothecaries Units of Liquid Volume", and Section 5, "Units of Capacity or Volume".
// https://www.nist.gov/document/2026-nist-handbook-44-appendix-c
inline constexpr struct gallon final : named_unit<"gal", mag<231> * cubic(yard_pound::inch)> {} gallon;
inline constexpr struct pottle final : named_unit<"pot", mag_ratio<1, 2> * gallon> {} pottle;
inline constexpr struct quart final : named_unit<"qt", mag_ratio<1, 2> * pottle> {} quart;
inline constexpr struct pint final : named_unit<"pt", mag_ratio<1, 2> * quart> {} pint;
inline constexpr struct cup final : named_unit<"c", mag_ratio<1, 2> * pint> {} cup;
inline constexpr struct gill final : named_unit<"gi", mag_ratio<1, 2> * cup> {} gill;
inline constexpr struct fluid_ounce final : named_unit<"fl oz", mag_ratio<1, 4> * gill> {} fluid_ounce;
inline constexpr struct tablespoon final : named_unit<"tbsp", mag_ratio<1, 2> * fluid_ounce> {} tablespoon;
inline constexpr struct shot final : named_unit<"jig", mag<3> * tablespoon> {} shot;
inline constexpr struct teaspoon final : named_unit<"tsp", mag_ratio<1, 3> * tablespoon> {} teaspoon;
inline constexpr struct minim final : named_unit<"min", mag_ratio<1, 80> * teaspoon> {} minim;
inline constexpr struct fluid_dram final : named_unit<"fl dr", mag<60> * minim> {} fluid_dram;
inline constexpr struct barrel final : named_unit<"bbl", mag_ratio<315, 10> * gallon> {} barrel;
inline constexpr struct oil_barrel final : named_unit<"bbl", mag_ratio<4, 3> * barrel> {} oil_barrel;
inline constexpr struct hogshead final : named_unit<"hogshead", mag<63> * gallon> {} hogshead;

// NIST Handbook 44 (2026), Appendix C, Section 2, "Units of Dry Volume", and Section 5,
// "Units of Capacity or Volume".
// https://www.nist.gov/document/2026-nist-handbook-44-appendix-c
inline constexpr struct dry_barrel final : named_unit<"bbl", mag<7056> * cubic(yard_pound::inch)> {} dry_barrel;
inline constexpr struct bushel final : named_unit<"bu", mag_ratio<3'523'907'016'688, 100'000'000'000> * si::litre> {} bushel;
inline constexpr struct peck final : named_unit<"pk", mag_ratio<1, 4> * bushel> {} peck;
inline constexpr struct dry_gallon final : named_unit<"gal", mag_ratio<1, 2> * peck> {} dry_gallon;
inline constexpr struct dry_quart final : named_unit<"qt", mag_ratio<1, 4> * dry_gallon> {} dry_quart;
inline constexpr struct dry_pint final : named_unit<"pt", mag_ratio<1, 2> * dry_quart> {} dry_pint;

// NIST Handbook 44 (2026), Appendix C, Section 2, "Avoirdupois Units of Mass" and
// "Troy Units of Mass".
// https://www.nist.gov/document/2026-nist-handbook-44-appendix-c
inline constexpr struct quarter final : named_unit<"qr", mag<25> * yard_pound::pound> {} quarter;
inline constexpr struct short_hundredweight final : named_unit<"cwt", mag<100> * yard_pound::pound> {} short_hundredweight;
// NIST Handbook 44, Appendix C: "tn" is the required abbreviation for the short ton
inline constexpr struct ton final : named_unit<"tn", mag<2'000> * yard_pound::pound> {} ton;
inline constexpr auto short_ton = ton;
inline constexpr struct pennyweight final : named_unit<"dwt", mag<24> * yard_pound::grain> {} pennyweight;
inline constexpr struct troy_once final : named_unit<"oz t", mag<20> * pennyweight> {} troy_once;
inline constexpr struct troy_pound final : named_unit<"lb t", mag<12> * troy_once> {} troy_pound;

// https://en.wikipedia.org/wiki/Inch_of_mercury
// The conventional inch of mercury: the conventional millimetre of mercury with an inch for the
// millimetre, so exactly 25.4 mmHg.
inline constexpr struct inch_of_mercury final : named_unit<"inHg", mag_ratio<254, 10> * iupac::millimetre_of_mercury> {} inch_of_mercury;

// https://en.wikipedia.org/wiki/Fahrenheit
[[deprecated("2.6.0: Use `si::absolute_zero` instead")]]
inline constexpr auto zeroth_rankine = si::absolute_zero;
inline constexpr struct rankine final : named_unit<symbol_text{u8"°R", "`R"}, mag_ratio<5, 9> * si::kelvin, si::absolute_zero> {} rankine;

inline constexpr struct fahrenheit_zero final : relative_point_origin<::mp_units::point<si::milli<rankine>>(459'670)> {} fahrenheit_zero;
[[deprecated("2.6.0: Use `fahrenheit_zero` instead")]]
inline constexpr auto zeroth_degree_Fahrenheit = fahrenheit_zero;
inline constexpr struct degree_Fahrenheit final : named_unit<symbol_text{u8"°F", "`F"}, rankine, fahrenheit_zero> {} degree_Fahrenheit;
// clang-format on

namespace unit_symbols {

using namespace yard_pound::unit_symbols;

inline constexpr auto cb = cable;
[[deprecated(
  "In accordance with NIST SP 811, as of January 1, 2023, the use of the U.S. survey foot and U.S. survey mile is "
  "deprecated.")]] inline constexpr struct us_survey_foot us_ft;
[[deprecated(
  "In accordance with NIST SP 811, as of January 1, 2023, the use of the U.S. survey foot and U.S. survey mile is "
  "deprecated.")]] inline constexpr struct us_survey_mile us_mi;
inline constexpr auto li = link;
inline constexpr auto rd = rod;
inline constexpr auto ch = chain;
inline constexpr auto fur = furlong;

using usc::acre;
using usc::section;

inline constexpr auto gal = gallon;
inline constexpr auto pot = pottle;
inline constexpr auto qt = quart;
inline constexpr auto pt = pint;
inline constexpr auto c = cup;
inline constexpr auto gi = gill;
inline constexpr auto fl_oz = fluid_ounce;
inline constexpr auto tbsp = tablespoon;
inline constexpr auto jig = shot;
inline constexpr auto tsp = teaspoon;
inline constexpr auto min = minim;
inline constexpr auto fl_dr = fluid_dram;
inline constexpr auto bbl = barrel;

inline constexpr auto dry_bbl = dry_barrel;
inline constexpr auto bu = bushel;
inline constexpr auto pk = peck;
inline constexpr auto dry_gal = dry_gallon;
inline constexpr auto dry_qt = dry_quart;
inline constexpr auto dry_pt = dry_pint;

inline constexpr auto qr = quarter;
inline constexpr auto cwt = short_hundredweight;
inline constexpr auto t = ton;
inline constexpr auto dwt = pennyweight;
inline constexpr auto oz_t = troy_once;
inline constexpr auto lb_t = troy_pound;

inline constexpr auto inHg = inch_of_mercury;

inline constexpr auto deg_F = degree_Fahrenheit;

}  // namespace unit_symbols

using namespace yard_pound;

}  // namespace mp_units::usc
