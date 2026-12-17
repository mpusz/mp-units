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

#include <mp-units/bits/config.h>
#include <mp-units/systems/angular.h>
#include <mp-units/systems/codata/adopted_values.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/iec.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/usc.h>
#include <mp-units/systems/yard_pound.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <string_view>
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si;
using namespace mp_units::iec;
using namespace mp_units::yard_pound;

using enum character_set;
using enum unit_symbol_solidus;
using enum unit_symbol_separator;
using usf = unit_symbol_formatting;

// named units
static_assert(unit_symbol(metre) == "m");
static_assert(unit_symbol(second) == "s");
static_assert(unit_symbol(joule) == "J");
static_assert(unit_symbol(degree_Celsius) == "\u00b0C");
static_assert(unit_symbol<usf{.char_set = basic}>(degree_Celsius) == "`C");
static_assert(unit_symbol(non_si::angstrom) == "\u00c5");
static_assert(unit_symbol<usf{.char_set = basic}>(non_si::angstrom) == "angstrom");
static_assert(unit_symbol(non_si::barn) == "b");
static_assert(unit_symbol(non_si::gal) == "Gal");
static_assert(unit_symbol(non_si::dalton) == "Da");
static_assert(unit_symbol(non_si::nautical_mile) == "nmi");
static_assert(unit_symbol(non_si::knot) == "kn");
static_assert(unit_symbol(non_si::var) == "var");
static_assert(unit_symbol(kilogram) == "kg");
static_assert(unit_symbol(hour) == "h");

// prefixed units
static_assert(unit_symbol(quecto<ohm>) == "qΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(quecto<ohm>) == "qohm");
static_assert(unit_symbol(ronto<ohm>) == "rΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(ronto<ohm>) == "rohm");
static_assert(unit_symbol(yocto<ohm>) == "yΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(yocto<ohm>) == "yohm");
static_assert(unit_symbol(zepto<ohm>) == "zΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(zepto<ohm>) == "zohm");
static_assert(unit_symbol(atto<ohm>) == "aΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(atto<ohm>) == "aohm");
static_assert(unit_symbol(femto<ohm>) == "fΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(femto<ohm>) == "fohm");
static_assert(unit_symbol(pico<ohm>) == "pΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(pico<ohm>) == "pohm");
static_assert(unit_symbol(nano<ohm>) == "nΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(nano<ohm>) == "nohm");
static_assert(unit_symbol(micro<ohm>) == "µΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(micro<ohm>) == "uohm");
static_assert(unit_symbol(milli<ohm>) == "mΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(milli<ohm>) == "mohm");
static_assert(unit_symbol(centi<ohm>) == "cΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(centi<ohm>) == "cohm");
static_assert(unit_symbol(deci<ohm>) == "dΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(deci<ohm>) == "dohm");
static_assert(unit_symbol(deca<ohm>) == "daΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(deca<ohm>) == "daohm");
static_assert(unit_symbol(hecto<ohm>) == "hΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(hecto<ohm>) == "hohm");
static_assert(unit_symbol(kilo<ohm>) == "kΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(kilo<ohm>) == "kohm");
static_assert(unit_symbol(mega<ohm>) == "MΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(mega<ohm>) == "Mohm");
static_assert(unit_symbol(giga<ohm>) == "GΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(giga<ohm>) == "Gohm");
static_assert(unit_symbol(tera<ohm>) == "TΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(tera<ohm>) == "Tohm");
static_assert(unit_symbol(peta<ohm>) == "PΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(peta<ohm>) == "Pohm");
static_assert(unit_symbol(exa<ohm>) == "EΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(exa<ohm>) == "Eohm");
static_assert(unit_symbol(zetta<ohm>) == "ZΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(zetta<ohm>) == "Zohm");
static_assert(unit_symbol(yotta<ohm>) == "YΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(yotta<ohm>) == "Yohm");
static_assert(unit_symbol(ronna<ohm>) == "RΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(ronna<ohm>) == "Rohm");
static_assert(unit_symbol(quetta<ohm>) == "QΩ");
static_assert(unit_symbol<usf{.char_set = basic}>(quetta<ohm>) == "Qohm");

static_assert(unit_symbol(kibi<bit>) == "Kibit");
static_assert(unit_symbol(mebi<bit>) == "Mibit");
static_assert(unit_symbol(gibi<bit>) == "Gibit");
static_assert(unit_symbol(tebi<bit>) == "Tibit");
static_assert(unit_symbol(pebi<bit>) == "Pibit");
static_assert(unit_symbol(exbi<bit>) == "Eibit");
static_assert(unit_symbol(zebi<bit>) == "Zibit");
static_assert(unit_symbol(yobi<bit>) == "Yibit");
static_assert(unit_symbol(robi<bit>) == "Ribit");
static_assert(unit_symbol(quebi<bit>) == "Qibit");

// scaled units
static_assert(unit_symbol(mag<100> * metre) == "(100 m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<100> * metre) == "(100 m)");
static_assert(unit_symbol(mag<1000> * metre) == "(10³ m)");
static_assert(unit_symbol(mag_power<10, 3> * metre) == "(10³ m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<1000> * metre) == "(10^3 m)");
static_assert(unit_symbol(mag<6000> * metre) == "(6 × 10³ m)");
static_assert(unit_symbol(mag<6> * mag_power<10, 3> * metre) == "(6 × 10³ m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<6000> * metre) == "(6 x 10^3 m)");
static_assert(unit_symbol(mag<10'600> * metre) == "(10600 m)");
static_assert(unit_symbol(mag<60> * second) == "(60 s)");
static_assert(unit_symbol(mag_ratio<1, 18> * metre / second) == "(1/18 m)/s");
static_assert(unit_symbol(mag_ratio<1, 18> * (metre / second)) == "(1/18 m/s)");
static_assert(unit_symbol(mag_ratio<1, 1800> * metre / second) == "(1/1800 m)/s");
static_assert(unit_symbol(mag_ratio<1, 1800> * (metre / second)) == "(1/1800 m/s)");
static_assert(unit_symbol(mag_ratio<1, 18'000> * metre / second) == "(1/18 × 10⁻³ m)/s");
static_assert(unit_symbol(mag_ratio<1, 18'000> * (metre / second)) == "(1/18 × 10⁻³ m/s)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag_ratio<1, 18'000> * metre / second) == "(1/18 x 10^-3 m)/s");
static_assert(unit_symbol<usf{.char_set = basic}>(mag_ratio<1, 18'000> * (metre / second)) == "(1/18 x 10^-3 m/s)");

// fractional powers of integer bases
static_assert(unit_symbol(mag_power<2, 1, 2> * one) == "(2^(1/2))");
static_assert(unit_symbol<usf{.char_set = basic}>(mag_power<2, 1, 2> * one) == "(2^(1/2))");
static_assert(unit_symbol(mag_power<2, 1, 2> * metre) == "(2^(1/2) m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag_power<2, 1, 2> * metre) == "(2^(1/2) m)");
static_assert(unit_symbol(mag<1> / mag_power<2, 1, 2> * one) == "(1/2^(1/2))");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<1> / mag_power<2, 1, 2> * one) == "(1/2^(1/2))");
static_assert(unit_symbol(mag<1> / mag_power<2, 1, 2> * metre) == "(1/2^(1/2) m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<1> / mag_power<2, 1, 2> * metre) == "(1/2^(1/2) m)");
static_assert(unit_symbol(mag_power<2, 70> * metre) == "(2⁷⁰ m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag_power<2, 70> * metre) == "(2^70 m)");
// a power of ten or of one prime prints at any size, without exact digits
static_assert(unit_symbol(mag_power<10, 331> * metre) == "(10³³¹ m)");
static_assert(unit_symbol(mag_power<2, 826> * metre) == "(2⁸²⁶ m)");
static_assert(unit_symbol(mag<1> / mag_power<2, 826> * metre) == "(1/2⁸²⁶ m)");

// magnitude constants
#if !MP_UNITS_HAS_FLOATING_POINT_NTTP
inline constexpr struct e final : mag_constant<"e"> {
  static constexpr long double _value_ = std::numbers::e_v<long double>;
#else
inline constexpr struct e final : mag_constant<"e", std::numbers::e_v<long double> > {
#endif
} e;

static_assert(unit_symbol(mag<detail::pi_c> * one) == "(π)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<detail::pi_c> * one) == "(pi)");
static_assert(unit_symbol(mag<detail::pi_c> * metre) == "(π m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<detail::pi_c> * metre) == "(pi m)");
static_assert(unit_symbol(mag<2> * mag<detail::pi_c> * metre) == "(2 π m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<2> * mag<detail::pi_c> * metre) == "(2 pi m)");
static_assert(unit_symbol<usf{.separator = half_high_dot}>(mag<2> * mag<detail::pi_c> * metre) == "(2⋅π m)");

static_assert(unit_symbol(mag<1> / mag<detail::pi_c> * one) == "(1/π)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<1> / mag<detail::pi_c> * one) == "(1/pi)");
static_assert(unit_symbol<usf{.solidus = never}>(mag<1> / mag<detail::pi_c> * one) == "(π⁻¹)");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(mag<1> / mag<detail::pi_c> * one) == "(pi^-1)");

static_assert(unit_symbol(mag<1> / mag<detail::pi_c> * metre) == "(1/π m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<1> / mag<detail::pi_c> * metre) == "(1/pi m)");
static_assert(unit_symbol<usf{.solidus = never}>(mag<1> / mag<detail::pi_c> * metre) == "(π⁻¹ m)");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(mag<1> / mag<detail::pi_c> * metre) == "(pi^-1 m)");

static_assert(unit_symbol(mag<2> / mag<detail::pi_c> * metre) == "(2/π m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<2> / mag<detail::pi_c> * metre) == "(2/pi m)");
static_assert(unit_symbol<usf{.solidus = never}>(mag<2> / mag<detail::pi_c> * metre) == "(2 π⁻¹ m)");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(mag<2> / mag<detail::pi_c> * metre) ==
              "(2 pi^-1 m)");
static_assert(unit_symbol<usf{.solidus = never, .separator = half_high_dot}>(mag<2> / mag<detail::pi_c> * metre) ==
              "(2⋅π⁻¹ m)");

static_assert(unit_symbol(mag<1> / (mag<2> * mag<detail::pi_c>)*metre) == "(2⁻¹ π⁻¹ m)");
static_assert(unit_symbol<usf{.solidus = always}>(mag<1> / (mag<2> * mag<detail::pi_c>)*metre) == "(1/(2 π) m)");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = always}>(mag<1> / (mag<2> * mag<detail::pi_c>)*metre) ==
              "(1/(2 pi) m)");
static_assert(unit_symbol(mag_ratio<1, 2> / mag<detail::pi_c> * metre) == "(2⁻¹ π⁻¹ m)");
static_assert(unit_symbol<usf{.solidus = always}>(mag_ratio<1, 2> / mag<detail::pi_c> * metre) == "(1/(2 π) m)");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = always}>(mag_ratio<1, 2> / mag<detail::pi_c> * metre) ==
              "(1/(2 pi) m)");
static_assert(unit_symbol(mag_ratio<1, 2> * mag<detail::pi_c> * metre) == "(π/2 m)");

static_assert(unit_symbol(mag_power<detail::pi_c, 2> * one) == "(π²)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag_power<detail::pi_c, 2> * one) == "(pi^2)");
static_assert(unit_symbol(mag_power<detail::pi_c, 1, 2> * metre) == "(π^(1/2) m)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag_power<detail::pi_c, 1, 2> * metre) == "(pi^(1/2) m)");

static_assert(unit_symbol(mag<detail::pi_c> * mag<e> * one) == "(e π)");
static_assert(unit_symbol(mag<e> * mag<detail::pi_c> * one) == "(e π)");
static_assert(unit_symbol<usf{.char_set = basic}>(mag<detail::pi_c> * mag<e> * one) == "(e pi)");
static_assert(unit_symbol(mag<detail::pi_c> / mag<e> * one) == "(π/e)");
static_assert(unit_symbol(mag<1> / mag<e> * mag<detail::pi_c> * one) == "(π/e)");
static_assert(unit_symbol<usf{.solidus = never}>(mag<detail::pi_c> / mag<e> * one) == "(π e⁻¹)");
static_assert(unit_symbol(mag<e> / mag<detail::pi_c> * one) == "(e/π)");
static_assert(unit_symbol(mag<1> / mag<detail::pi_c> * mag<e> * one) == "(e/π)");
static_assert(unit_symbol<usf{.solidus = never}>(mag<e> / mag<detail::pi_c> * one) == "(e π⁻¹)");
static_assert(unit_symbol(mag<1> / (mag<detail::pi_c> * mag<e>)*one) == "(e⁻¹ π⁻¹)");
static_assert(unit_symbol<usf{.solidus = always}>(mag<1> / (mag<detail::pi_c> * mag<e>)*one) == "(1/(e π))");
static_assert(unit_symbol(mag<2> / (mag<detail::pi_c> * mag<e>)*one) == "(2 e⁻¹ π⁻¹)");
static_assert(unit_symbol<usf{.solidus = always}>(mag<2> / (mag<detail::pi_c> * mag<e>)*one) == "(2/(e π))");

// common units
static_assert(unit_symbol(detail::find_common_reference(kilo<metre>, mile)) == "[(1/15625 km), (1/25146 mi)]");
static_assert(unit_symbol(detail::find_common_reference(kilo<metre> / hour, metre / second)) ==
              "[(1/5 km/h), (1/18 m/s)]");
static_assert(unit_symbol(detail::find_common_reference(kilo<metre> / hour, metre / second) / second) ==
              "[(1/5 km/h), (1/18 m/s)]/s");
static_assert(unit_symbol(detail::find_common_reference(kilo<metre> / hour, metre / second) * second) ==
              "[(1/5 km/h), (1/18 m/s)] s");
static_assert(unit_symbol(detail::find_common_reference(radian, degree)) == "[(1/π°), (1/180 rad)]");
// members print in ascending magnitude, whatever their names
static_assert(unit_symbol(detail::find_common_reference(degree_Celsius, usc::degree_Fahrenheit)) ==
              "[(1/5 °F), (1/9 °C)]");
static_assert(unit_symbol(detail::find_common_reference(usc::degree_Fahrenheit, degree_Celsius)) ==
              "[(1/5 °F), (1/9 °C)]");
// two equivalent members print as themselves
static_assert(unit_symbol(detail::find_common_reference(iec::byte, iec::octet)) == "[B, o]");

// derived units
static_assert(unit_symbol(one) == "");  // NOLINT(readability-container-size-empty)
static_assert(unit_symbol(percent) == "%");
static_assert(unit_symbol(per_mille) == "‰");
static_assert(unit_symbol<usf{.char_set = basic}>(per_mille) == "%o");
static_assert(unit_symbol(parts_per_million) == "ppm");
static_assert(unit_symbol(square(metre)) == "m²");
static_assert(unit_symbol<usf{.char_set = basic}>(square(metre)) == "m^2");
static_assert(unit_symbol(cubic(metre)) == "m³");
static_assert(unit_symbol<usf{.char_set = basic}>(cubic(metre)) == "m^3");
static_assert(unit_symbol(kilo<metre> * metre) == "km m");
static_assert(unit_symbol<usf{.separator = half_high_dot}>(kilo<metre> * metre) == "km⋅m");
static_assert(unit_symbol(metre / metre) == "");  // NOLINT(readability-container-size-empty)
static_assert(unit_symbol(kilo<metre> / metre) == "km/m");
static_assert(unit_symbol<usf{.solidus = never}>(kilo<metre> / metre) == "km m⁻¹");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(kilo<metre> / metre) == "km m^-1");
static_assert(unit_symbol(metre / second) == "m/s");
static_assert(unit_symbol<usf{.solidus = always}>(metre / second) == "m/s");
static_assert(unit_symbol<usf{.solidus = never}>(metre / second) == "m s⁻¹");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(metre / second) == "m s^-1");
static_assert(unit_symbol<usf{.solidus = never, .separator = half_high_dot}>(metre / second) == "m⋅s⁻¹");
static_assert(unit_symbol(metre / square(second)) == "m/s²");
static_assert(unit_symbol<usf{.char_set = basic}>(metre / square(second)) == "m/s^2");
static_assert(unit_symbol<usf{.solidus = always}>(metre / square(second)) == "m/s²");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = always}>(metre / square(second)) == "m/s^2");
static_assert(unit_symbol<usf{.solidus = never}>(metre / square(second)) == "m s⁻²");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(metre / square(second)) == "m s^-2");
static_assert(unit_symbol<usf{.solidus = never, .separator = half_high_dot}>(metre / square(second)) == "m⋅s⁻²");
static_assert(unit_symbol(kilogram * metre / square(second)) == "kg m/s²");
static_assert(unit_symbol<usf{.separator = half_high_dot}>(kilogram * metre / square(second)) == "kg⋅m/s²");
static_assert(unit_symbol<usf{.char_set = basic}>(kilogram * metre / square(second)) == "kg m/s^2");
static_assert(unit_symbol<usf{.solidus = always}>(kilogram * metre / square(second)) == "kg m/s²");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = always}>(kilogram * metre / square(second)) == "kg m/s^2");
static_assert(unit_symbol<usf{.solidus = never}>(kilogram * metre / square(second)) == "kg m s⁻²");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(kilogram * metre / square(second)) == "kg m s^-2");
static_assert(unit_symbol<usf{.solidus = never, .separator = half_high_dot}>(kilogram * metre / square(second)) ==
              "kg⋅m⋅s⁻²");
static_assert(unit_symbol(one / metre / square(second)) == "m⁻¹ s⁻²");
static_assert(unit_symbol<usf{.solidus = always}>(one / metre / square(second)) == "1/(m s²)");
static_assert(unit_symbol(kilogram / metre / square(second)) == "kg m⁻¹ s⁻²");
static_assert(unit_symbol<usf{.separator = half_high_dot}>(kilogram / metre / square(second)) == "kg⋅m⁻¹⋅s⁻²");
static_assert(unit_symbol<usf{.char_set = basic}>(kilogram / metre / square(second)) == "kg m^-1 s^-2");
static_assert(unit_symbol<usf{.solidus = always}>(kilogram / metre / square(second)) == "kg/(m s²)");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = always}>(kilogram / metre / square(second)) ==
              "kg/(m s^2)");
static_assert(unit_symbol<usf{.solidus = never}>(kilogram / metre / square(second)) == "kg m⁻¹ s⁻²");
static_assert(unit_symbol<usf{.char_set = basic, .solidus = never}>(kilogram / metre / square(second)) ==
              "kg m^-1 s^-2");
static_assert(unit_symbol<usf{.solidus = never, .separator = half_high_dot}>(kilogram / metre / square(second)) ==
              "kg⋅m⁻¹⋅s⁻²");
static_assert(unit_symbol(pow<123>(metre)) == "m¹²³");
static_assert(unit_symbol(pow<1, 2>(metre)) == "m^(1/2)");
static_assert(unit_symbol(pow<3, 5>(metre)) == "m^(3/5)");
static_assert(unit_symbol(pow<1, 2>(metre / second)) == "m^(1/2)/s^(1/2)");
static_assert(unit_symbol<usf{.solidus = never}>(pow<1, 2>(metre / second)) == "m^(1/2) s^-(1/2)");
static_assert(unit_symbol(litre / (mag<100> * kilo<metre>)) == "L/(100 km)");
static_assert(unit_symbol((mag<10> * metre) / (mag<20> * second)) == "(10 m)/(20 s)");
static_assert(unit_symbol(pow<2>(mag<3600> * second)) == "(3600 s)²");

// dimensionless unit
static_assert(unit_symbol(radian) == "rad");

// Physical constants
static_assert(unit_symbol(speed_of_light_in_vacuum) == "c");
static_assert(unit_symbol(gram * codata::standard_gravity * speed_of_light_in_vacuum) == "g₀ g c");
static_assert(unit_symbol(gram / codata::standard_gravity) == "g/g₀");
static_assert(unit_symbol(kilo<metre> / second / mega<iau::parsec>) == "km Mpc⁻¹ s⁻¹");

// other character types: UTF-8 is transcoded, and the basic form is converted character by character
static_assert(unit_symbol<usf{}, char8_t>(ohm) == u8"Ω");
static_assert(unit_symbol<usf{.char_set = basic}, char8_t>(ohm) == u8"ohm");
static_assert(unit_symbol<usf{}, char16_t>(ohm) == u"Ω");
static_assert(unit_symbol<usf{.char_set = basic}, char16_t>(ohm) == u"ohm");
static_assert(unit_symbol<usf{}, char32_t>(ohm) == U"Ω");
static_assert(unit_symbol<usf{.char_set = basic}, char32_t>(ohm) == U"ohm");
static_assert(unit_symbol<usf{}, char16_t>(micro<metre>) == u"µm");
static_assert(unit_symbol<usf{}, char32_t>(micro<metre>) == U"µm");
static_assert(unit_symbol<usf{}, char16_t>(degree_Celsius) == u"°C");
static_assert(unit_symbol<usf{}, char32_t>(degree_Celsius) == U"°C");
static_assert(unit_symbol<usf{}, char16_t>(square(metre)) == u"m²");
static_assert(unit_symbol<usf{}, char32_t>(square(metre)) == U"m²");
static_assert(unit_symbol<usf{.char_set = basic}, char16_t>(square(metre)) == u"m^2");
static_assert(unit_symbol<usf{.char_set = basic}, char32_t>(square(metre)) == U"m^2");
static_assert(unit_symbol<usf{}, char16_t>(mag<10> * metre) == u"(10 m)");
static_assert(unit_symbol<usf{}, char32_t>(mag<10> * metre) == U"(10 m)");
static_assert(unit_symbol<usf{.char_set = basic}, char8_t>(mag<10> * metre) == u8"(10 m)");
static_assert(unit_symbol<usf{}, wchar_t>(ohm) == L"Ω");
static_assert(unit_symbol<usf{.char_set = basic}, wchar_t>(ohm) == L"ohm");
static_assert(unit_symbol<usf{}, wchar_t>(micro<metre>) == L"µm");
static_assert(unit_symbol<usf{}, wchar_t>(square(metre)) == L"m²");
static_assert(unit_symbol<usf{}, wchar_t>(mag<10> * metre) == L"(10 m)");

}  // namespace
