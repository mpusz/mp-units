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

// IWYU pragma: begin_exports
#include <mp-units/systems/yard_pound.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework.h>
#endif
// IWYU pragma: end_exports

/**
 * The British imperial system of units
 *
 * Extends @ref yard_pound with units specific to the United Kingdom, such as the stone and
 * the imperial gallon.
 *
 * @code{.cpp}
 * using imperial::unit_symbols::st;
 *
 * quantity body_mass = 11. * st;
 * quantity in_kilograms = body_mass.in(kg);  // 69.8532 kg
 * @endcode
 *
 * @see [Yard-Pound Systems](docs:users_guide/systems/yard_pound) in the User's Guide
 * @see [Imperial System](docs:reference/systems_reference/systems/imperial) for every entity it defines
 */
MP_UNITS_EXPORT
namespace mp_units::imperial {

// clang-format off
// https://en.wikipedia.org/wiki/Imperial_units#Length
inline constexpr struct hand final : named_unit<"hh", mag_ratio<1, 3> * yard_pound::foot> {} hand;
inline constexpr struct barleycorn final : named_unit<"Bc", mag_ratio<1, 3> * yard_pound::inch> {} barleycorn;
inline constexpr struct thou final : named_unit<"th", mag_ratio<1, 12'000> * yard_pound::foot> {} thou;
// Weights and Measures Act 1985, Schedule 1, Part VI
// https://www.legislation.gov.uk/ukpga/1985/72/schedule/1
inline constexpr struct chain final : named_unit<"ch", mag<22> * yard_pound::yard> {} chain;
inline constexpr struct furlong final : named_unit<"fur", mag<10> * chain> {} furlong;

// maritime units
inline constexpr struct cable final : named_unit<"cb", mag_ratio<1, 10> * yard_pound::nautical_mile> {} cable;

// survey
inline constexpr struct link final : named_unit<"li", mag_ratio<1, 100> * chain> {} link;
inline constexpr struct rod final : named_unit<"rd", mag<25> * link> {} rod;

// https://en.wikipedia.org/wiki/Imperial_units#Area
inline constexpr struct perch final : named_unit<"perch", square(rod)> {} perch;
// Weights and Measures Act 1985, Schedule 1, Part VI
// https://www.legislation.gov.uk/ukpga/1985/72/schedule/1
inline constexpr struct rood final : named_unit<"rood", mag<40> * perch> {} rood;
inline constexpr struct acre final : named_unit<"acre", mag<4> * rood> {} acre;

// Weights and Measures Act 1985, Schedule 1, Part VI, except the pint, which is in Part IV
// https://www.legislation.gov.uk/ukpga/1985/72/schedule/1
inline constexpr struct gallon final : named_unit<"gal", mag_ratio<454'609, 100'000> * si::litre> {} gallon;
inline constexpr struct quart final : named_unit<"qt", mag_ratio<1, 4> * gallon> {} quart;
inline constexpr struct pint final : named_unit<"pt", mag_ratio<1, 2> * quart> {} pint;
inline constexpr struct gill final : named_unit<"gi", mag_ratio<1, 4> * pint> {} gill;
inline constexpr struct fluid_ounce final : named_unit<"fl oz", mag_ratio<1, 5> * gill> {} fluid_ounce;

// https://en.wikipedia.org/wiki/Avoirdupois_system#Post-Elizabethan_units
inline constexpr auto drachm = yard_pound::dram;
// Weights and Measures Act 1985, Schedule 1, Part VI
// https://www.legislation.gov.uk/ukpga/1985/72/schedule/1
inline constexpr struct stone final : named_unit<"st", mag<14> * yard_pound::pound> {} stone;
inline constexpr struct quarter final : named_unit<"qr", mag<2> * stone> {} quarter;
inline constexpr struct long_hundredweight final : named_unit<"cwt", mag<8> * stone> {} long_hundredweight;
// Weights and Measures Act 1985, Schedule 1, Part VI names it "ton" and defines no abbreviation
inline constexpr struct ton final : named_unit<"ton", mag<2'240> * yard_pound::pound> {} ton;
inline constexpr auto long_ton = ton;
// clang-format on

namespace unit_symbols {

using namespace yard_pound::unit_symbols;

inline constexpr auto hh = hand;
inline constexpr auto Bc = barleycorn;
inline constexpr auto th = thou;
inline constexpr auto ch = chain;
inline constexpr auto fur = furlong;

inline constexpr auto cb = cable;

inline constexpr auto li = link;
inline constexpr auto rd = rod;

using imperial::acre;
using imperial::perch;
using imperial::rood;

inline constexpr auto gal = gallon;
inline constexpr auto qt = quart;
inline constexpr auto pt = pint;
inline constexpr auto gi = gill;
inline constexpr auto fl_oz = fluid_ounce;

inline constexpr auto st = stone;
inline constexpr auto qr = quarter;
inline constexpr auto cwt = long_hundredweight;
inline constexpr auto t = ton;

}  // namespace unit_symbols

using namespace yard_pound;

}  // namespace mp_units::imperial
