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
#include <mp-units/bits/hacks.h>
#include <mp-units/ext/type_name.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si/prefixes.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <type_traits>
#endif

namespace {

using namespace mp_units;
using namespace mp_units::detail;

using one_ = struct one;
using percent_ = struct percent;

// clang-format off
// prefixes
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct milli_  final : prefixed_unit<"m", mag_power<10, -3>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct kilo_   final : prefixed_unit<"k", mag_power<10, 3>, U{}> {};
template<PrefixableUnit auto U> constexpr milli_<MP_UNITS_NTTP_HACK(decltype(U))> milli;
template<PrefixableUnit auto U> constexpr kilo_<MP_UNITS_NTTP_HACK(decltype(U))> kilo;

// base units
inline constexpr struct second_ final : named_unit<"s", kind_of<isq::duration>> {} second;
inline constexpr struct metre_ final : named_unit<"m", kind_of<isq::length>> {} metre;
inline constexpr struct gram_ final : named_unit<"g", kind_of<isq::mass>> {} gram;
inline constexpr auto kilogram = kilo<gram>;
inline constexpr struct kelvin_ final : named_unit<"K", kind_of<isq::thermodynamic_temperature>> {} kelvin;

inline constexpr struct beat_ final : named_unit<"beat", one> {} beat;
inline constexpr struct cow_ final : named_unit<"cow", kind_of<dimensionless>> {} cow;

// derived named units
inline constexpr struct radian_ final : named_unit<"rad", metre / metre, kind_of<isq::angular_measure>> {} radian;
inline constexpr struct revolution_ final : named_unit<"rev", mag<2> * π * radian> {} revolution;
inline constexpr struct steradian_ final : named_unit<"sr", square(metre) / square(metre), kind_of<isq::solid_angular_measure>> {} steradian;
inline constexpr struct hertz_ final : named_unit<"Hz", inverse(second), kind_of<isq::frequency>> {} hertz;
inline constexpr struct becquerel_ final : named_unit<"Bq", inverse(second), kind_of<isq::activity>> {} becquerel;
inline constexpr struct newton_ final : named_unit<"N", kilogram * metre / square(second)> {} newton;
inline constexpr struct pascal_ final : named_unit<"Pa", newton / square(metre)> {} pascal;
inline constexpr struct joule_ final : named_unit<"J", newton * metre> {} joule;
inline constexpr struct watt_ final : named_unit<"W", joule / second> {} watt;
inline constexpr struct degree_Celsius_ final : named_unit<symbol_text{u8"°C", "`C"}, kelvin> {} degree_Celsius;
inline constexpr struct degree_Fahrenheit_ final : named_unit<symbol_text{u8"°F", "`F"}, mag_ratio<5, 9> * degree_Celsius> {} degree_Fahrenheit;

inline constexpr struct minute_ final : named_unit<"min", mag<60> * second> {} minute;
inline constexpr struct hour_ final : named_unit<"h", mag<60> * minute> {} hour;
inline constexpr struct degree_ final : named_unit<symbol_text{u8"°", "deg"}, mag_ratio<1, 180> * π * radian> {} degree;

inline constexpr struct yard_ final : named_unit<"yd", mag_ratio<9'144, 10'000> * metre> {} yard;
inline constexpr struct mile_ final : named_unit<"mi", mag<1760> * yard> {} mile;
inline constexpr struct nautical_mile_ final : named_unit<"nmi", mag<1852> * metre> {} nautical_mile;
// twins for the common unit: identical definitions, names sorting before and after everything else
inline constexpr struct aaa_unit_ final : named_unit<"aaa", mag<3> * metre> {} aaa_unit;
inline constexpr struct zzz_unit_ final : named_unit<"zzz", mag<3> * metre> {} zzz_unit;
inline constexpr struct aaa_metre_ final : named_unit<"aaam", metre> {} aaa_metre;
inline constexpr struct zzz_metre_ final : named_unit<"zzzm", metre> {} zzz_metre;

inline constexpr auto kilometre = kilo<metre>;
inline constexpr auto kilojoule = kilo<joule>;

// physical constant units
inline constexpr struct standard_gravity_ final : named_constant<symbol_text{u8"g₀", "g_0"}, mag_ratio<980'665, 100'000> * metre / square(second)> {} standard_gravity;
inline constexpr struct speed_of_light_in_vacuum_ final : named_constant<"c", mag<299'792'458> * metre / second> {} speed_of_light_in_vacuum;
inline constexpr struct helion_g_factor final : named_constant<symbol_text{u8"𝘨ₕ", "g_h"}, -mag_ratio<4'255'250'615, 1'000'000'000> * one> {} helion_g_factor;

// clang-format on

// concepts verification
static_assert(Unit<metre_>);
static_assert(Unit<second_>);
static_assert(Unit<decltype(kilogram)>);
static_assert(Unit<hertz_>);
static_assert(Unit<newton_>);
static_assert(Unit<minute_>);
static_assert(Unit<si::kilo_<struct gram_>>);
static_assert(Unit<decltype(square(metre))>);
static_assert(Unit<decltype(cubic(metre))>);
static_assert(Unit<decltype(mag<60> * second)>);
static_assert(Unit<decltype(second * second)>);
static_assert(Unit<decltype(metre / second)>);
static_assert(Unit<decltype(kilometre)>);
static_assert(PrefixableUnit<metre_>);
static_assert(PrefixableUnit<hertz_>);
static_assert(PrefixableUnit<newton_>);
static_assert(PrefixableUnit<minute_>);
static_assert(PrefixableUnit<radian_>);
static_assert(!PrefixableUnit<decltype(kilogram)>);
static_assert(!PrefixableUnit<decltype(kilojoule)>);
static_assert(!PrefixableUnit<si::kilo_<struct gram_>>);
static_assert(!PrefixableUnit<decltype(square(metre))>);
static_assert(!PrefixableUnit<decltype(cubic(metre))>);
static_assert(!PrefixableUnit<decltype(mag<60> * second)>);
static_assert(!PrefixableUnit<decltype(kilometre)>);

// named unit
static_assert(is_of_type<metre, metre_>);
static_assert(is_of_type<get_canonical_unit(metre).reference_unit, metre_>);
static_assert(get_canonical_unit(metre).mag == mag<1>);
static_assert(metre == metre);
static_assert(metre != second);

static_assert(is_of_type<degree_Celsius, degree_Celsius_>);
static_assert(is_of_type<get_canonical_unit(degree_Celsius).reference_unit, kelvin_>);
static_assert(get_canonical_unit(degree_Celsius).mag == mag<1>);
static_assert(degree_Celsius != kelvin);
static_assert(utility::equivalent(degree_Celsius, kelvin));

static_assert(is_of_type<radian, radian_>);
static_assert(is_of_type<get_canonical_unit(radian).reference_unit, one_>);
static_assert(get_canonical_unit(radian).mag == mag<1>);

static_assert(is_of_type<degree, degree_>);
static_assert(is_of_type<get_canonical_unit(degree).reference_unit, one_>);
static_assert(get_canonical_unit(degree).mag == mag<detail::pi_c> / mag<180>);
static_assert(radian != degree);
static_assert(radian != one);

static_assert(is_of_type<steradian, steradian_>);
static_assert(is_of_type<get_canonical_unit(steradian).reference_unit, one_>);
static_assert(get_canonical_unit(steradian).mag == mag<1>);
static_assert(radian != steradian);

static_assert(is_of_type<minute, minute_>);
static_assert(is_of_type<get_canonical_unit(minute).reference_unit, second_>);
static_assert(get_canonical_unit(minute).mag == mag<60>);
static_assert(minute != second);

static_assert(is_of_type<hour, hour_>);
static_assert(is_of_type<get_canonical_unit(hour).reference_unit, second_>);
static_assert(get_canonical_unit(hour).mag == mag<3600>);

static_assert(hour != second);
static_assert(hour != minute);
static_assert(hour == hour);

static_assert(is_of_type<newton, newton_>);
static_assert(
  is_of_type<get_canonical_unit(newton).reference_unit, derived_unit<gram_, metre_, per<power<second_, 2>>>>);
static_assert(get_canonical_unit(newton).mag == mag<1000>);  // !!! (because of kilogram)
static_assert(newton == newton);

static_assert(is_of_type<joule, joule_>);
static_assert(
  is_of_type<get_canonical_unit(joule).reference_unit, derived_unit<gram_, power<metre_, 2>, per<power<second_, 2>>>>);
static_assert(get_canonical_unit(joule).mag == mag<1000>);  // !!! (because of kilogram)
static_assert(joule == joule);
static_assert(joule != newton);

// constant_unit
static_assert(is_of_type<standard_gravity, standard_gravity_>);
static_assert(
  is_of_type<get_canonical_unit(standard_gravity).reference_unit, derived_unit<metre_, per<power<second_, 2>>>>);
static_assert(get_canonical_unit(standard_gravity).mag == mag_ratio<980'665, 100'000>);
static_assert(standard_gravity == standard_gravity);
static_assert(standard_gravity != metre / square(second));  // magnitude is different
static_assert(standard_gravity._symbol_ == symbol_text{u8"g₀", "g_0"});

// prefixed_unit
static_assert(is_of_type<kilometre, MP_UNITS_NONCONST_TYPE(kilo<metre>)>);
static_assert(is_of_type<get_canonical_unit(kilometre).reference_unit, metre_>);
static_assert(get_canonical_unit(kilometre).mag == mag<1000>);
static_assert(kilometre != metre);
static_assert(kilometre._symbol_ == "km");

static_assert(is_of_type<kilojoule, MP_UNITS_NONCONST_TYPE(kilo<joule>)>);
static_assert(is_of_type<get_canonical_unit(kilojoule).reference_unit,
                         derived_unit<gram_, power<metre_, 2>, per<power<second_, 2>>>>);
static_assert(get_canonical_unit(kilojoule).mag == mag<1'000'000>);
static_assert(kilojoule != joule);
static_assert(kilojoule._symbol_ == "kJ");

static_assert(is_of_type<kilo<metre>, kilo_<metre_>>);
static_assert(is_of_type<kilo<joule>, kilo_<joule_>>);

static_assert(is_of_type<kilometre / metre, derived_unit<MP_UNITS_NONCONST_TYPE(kilo<metre>), per<metre_>>>);  // !!!


// prefixes
static_assert(si::quecto<metre>._symbol_ == "qm");
static_assert(si::ronto<metre>._symbol_ == "rm");
static_assert(si::yocto<metre>._symbol_ == "ym");
static_assert(si::zepto<metre>._symbol_ == "zm");
static_assert(si::atto<metre>._symbol_ == "am");
static_assert(si::femto<metre>._symbol_ == "fm");
static_assert(si::pico<metre>._symbol_ == "pm");
static_assert(si::nano<metre>._symbol_ == "nm");
static_assert(si::micro<metre>._symbol_ == symbol_text{u8"µm", "um"});
static_assert(si::milli<metre>._symbol_ == "mm");
static_assert(si::centi<metre>._symbol_ == "cm");
static_assert(si::deci<metre>._symbol_ == "dm");
static_assert(si::deca<metre>._symbol_ == "dam");
static_assert(si::hecto<metre>._symbol_ == "hm");
static_assert(si::kilo<metre>._symbol_ == "km");
static_assert(si::mega<metre>._symbol_ == "Mm");
static_assert(si::giga<metre>._symbol_ == "Gm");
static_assert(si::tera<metre>._symbol_ == "Tm");
static_assert(si::peta<metre>._symbol_ == "Pm");
static_assert(si::exa<metre>._symbol_ == "Em");
static_assert(si::zetta<metre>._symbol_ == "Zm");
static_assert(si::yotta<metre>._symbol_ == "Ym");
static_assert(si::ronna<metre>._symbol_ == "Rm");
static_assert(si::quetta<metre>._symbol_ == "Qm");

// scaled_unit
constexpr auto m_1 = mag<1> * metre;
static_assert(is_of_type<m_1, metre_>);
static_assert(is_of_type<get_canonical_unit(m_1).reference_unit, metre_>);
static_assert(get_canonical_unit(m_1).mag == mag<1>);

constexpr auto m_2 = mag<2> * metre;
static_assert(is_of_type<m_2, scaled_unit<mag<2>, metre_>>);
static_assert(is_of_type<get_canonical_unit(m_2).reference_unit, metre_>);
static_assert(get_canonical_unit(m_2).mag == mag<2>);

constexpr auto m_3 = mag_ratio<1, 2> * m_2;
static_assert(is_of_type<m_3, metre_>);
static_assert(is_of_type<get_canonical_unit(m_3).reference_unit, metre_>);
static_assert(get_canonical_unit(m_3).mag == mag<1>);

constexpr auto m_4 = mag_ratio<1, 2> * (mag<4> * metre);
static_assert(is_of_type<m_4, scaled_unit<mag<2>, metre_>>);
static_assert(is_of_type<get_canonical_unit(m_4).reference_unit, metre_>);
static_assert(get_canonical_unit(m_4).mag == mag<2>);

constexpr auto km_2 = mag<2> * kilometre;
static_assert(is_of_type<km_2, scaled_unit<mag<2>, kilo_<metre_>>>);
static_assert(is_of_type<get_canonical_unit(km_2).reference_unit, metre_>);
static_assert(get_canonical_unit(km_2).mag == mag<2000>);

constexpr auto kJ_42 = mag<42> * kilo<joule>;
static_assert(is_of_type<kJ_42, scaled_unit<mag<42>, kilo_<joule_>>>);
static_assert(
  is_of_type<get_canonical_unit(kJ_42).reference_unit, derived_unit<gram_, power<metre_, 2>, per<power<second_, 2>>>>);
static_assert(get_canonical_unit(kJ_42).mag == mag<42'000'000>);


// derived unit expression template syntax verification
static_assert(is_of_type<inverse(second), derived_unit<one_, per<second_>>>);
static_assert(is_of_type<one / (inverse(second)), second_>);

static_assert(is_of_type<one * second, second_>);
static_assert(is_of_type<second * one, second_>);
static_assert(is_of_type<one * inverse(second), derived_unit<one_, per<second_>>>);
static_assert(is_of_type<one / second * one, derived_unit<one_, per<second_>>>);

static_assert(is_of_type<metre * second, derived_unit<metre_, second_>>);
static_assert(is_of_type<metre * metre, derived_unit<power<metre_, 2>>>);
static_assert(is_of_type<square(metre), derived_unit<power<metre_, 2>>>);
static_assert(is_of_type<cubic(metre), derived_unit<power<metre_, 3>>>);
static_assert(is_of_type<square(metre) * metre, derived_unit<power<metre_, 3>>>);
static_assert(is_of_type<metre * square(metre), derived_unit<power<metre_, 3>>>);
static_assert(is_of_type<square(metre) / metre, metre_>);
static_assert(is_of_type<cubic(metre) / metre, derived_unit<power<metre_, 2>>>);
static_assert(is_of_type<cubic(metre) / square(metre), metre_>);

static_assert(is_of_type<metre / second, derived_unit<metre_, per<second_>>>);
static_assert(is_of_type<metre / square(second), derived_unit<metre_, per<power<second_, 2>>>>);
static_assert(is_of_type<metre / square(second) / second, derived_unit<metre_, per<power<second_, 3>>>>);

static_assert(is_of_type<metre * metre * second, derived_unit<power<metre_, 2>, second_>>);
static_assert(is_of_type<metre * second * metre, derived_unit<power<metre_, 2>, second_>>);

static_assert(is_of_type<metre*(second* metre), derived_unit<power<metre_, 2>, second_>>);
static_assert(is_of_type<second*(metre* metre), derived_unit<power<metre_, 2>, second_>>);

static_assert(is_of_type<one / second * metre, derived_unit<metre_, per<second_>>>);
static_assert(is_of_type<one / second * second, one_>);

static_assert(is_of_type<second / one, second_>);
static_assert(is_of_type<one / second / one, derived_unit<one_, per<second_>>>);

static_assert(is_of_type<metre / second * second, metre_>);
static_assert(is_of_type<one / second * inverse(second), derived_unit<one_, per<power<second_, 2>>>>);
static_assert(is_of_type<one / (second * second), derived_unit<one_, per<power<second_, 2>>>>);
static_assert(is_of_type<one / inverse(second* second), derived_unit<power<second_, 2>>>);

static_assert(is_of_type<metre / second * inverse(second), derived_unit<metre_, per<power<second_, 2>>>>);
static_assert(is_of_type<metre / second*(metre / second), derived_unit<power<metre_, 2>, per<power<second_, 2>>>>);
static_assert(is_of_type<metre / second*(second / metre), one_>);

static_assert(is_of_type<watt / joule, derived_unit<watt_, per<joule_>>>);
static_assert(is_of_type<joule / watt, derived_unit<joule_, per<watt_>>>);

static_assert(is_of_type<one / second, derived_unit<one_, per<second_>>>);
static_assert(is_of_type<one / inverse(second), second_>);
static_assert(is_of_type<one / inverse(second), second_>);

static_assert(is_of_type<inverse(pascal), derived_unit<one_, per<pascal_>>>);
static_assert(is_of_type<inverse(gram) * metre * square(second), derived_unit<metre_, power<second_, 2>, per<gram_>>>);
static_assert(
  is_of_type<inverse(gram / (metre * square(second))), derived_unit<metre_, power<second_, 2>, per<gram_>>>);
static_assert(is_of_type<one*(metre* square(second) / gram), derived_unit<metre_, power<second_, 2>, per<gram_>>>);
static_assert(is_of_type<one * metre * square(second) / gram, derived_unit<metre_, power<second_, 2>, per<gram_>>>);
static_assert(is_of_type<(metre * square(second) / gram) * one, derived_unit<metre_, power<second_, 2>, per<gram_>>>);
static_assert(is_of_type<metre * square(second) / gram * one, derived_unit<metre_, power<second_, 2>, per<gram_>>>);

static_assert(is_of_type<standard_gravity * gram, derived_unit<gram_, standard_gravity_>>);
static_assert(is_of_type<gram * standard_gravity, derived_unit<gram_, standard_gravity_>>);
static_assert(is_of_type<standard_gravity / gram, derived_unit<standard_gravity_, per<gram_>>>);
static_assert(is_of_type<gram / standard_gravity, derived_unit<gram_, per<standard_gravity_>>>);
static_assert(is_of_type<standard_gravity * gram / standard_gravity, gram_>);
static_assert(is_of_type<speed_of_light_in_vacuum * gram * standard_gravity,
                         derived_unit<gram_, speed_of_light_in_vacuum_, standard_gravity_>>);
static_assert(is_of_type<gram * standard_gravity * speed_of_light_in_vacuum,
                         derived_unit<gram_, speed_of_light_in_vacuum_, standard_gravity_>>);

static_assert(std::is_same_v<decltype(inverse(second) * metre), decltype(metre / second)>);
static_assert(std::is_same_v<decltype(metre * inverse(second)), decltype(metre / second)>);
static_assert(std::is_same_v<decltype((metre / second) * inverse(second)), decltype(metre / second / second)>);
static_assert(std::is_same_v<decltype((metre / second) * inverse(second)), decltype(metre / (second * second))>);
static_assert(std::is_same_v<decltype((metre / second) * inverse(second)), decltype(metre / square(second))>);


// derived unit normalization
constexpr auto m_per_s = metre / second;
static_assert(is_of_type<get_canonical_unit(m_per_s).reference_unit, derived_unit<metre_, per<second_>>>);
static_assert(get_canonical_unit(m_per_s).mag == mag<1>);

constexpr auto km_per_s = kilometre / second;
static_assert(is_of_type<km_per_s, derived_unit<kilo_<metre_>, per<second_>>>);
static_assert(is_of_type<get_canonical_unit(km_per_s).reference_unit, derived_unit<metre_, per<second_>>>);
static_assert(get_canonical_unit(km_per_s).mag == mag<1000>);

constexpr auto km_per_h = kilometre / hour;
static_assert(is_of_type<km_per_h, derived_unit<kilo_<metre_>, per<hour_>>>);
static_assert(is_of_type<get_canonical_unit(km_per_h).reference_unit, derived_unit<metre_, per<second_>>>);
static_assert(get_canonical_unit(km_per_h).mag == mag_ratio<1000, 3600>);

static_assert(is_of_type<get_canonical_unit(inverse(metre)).reference_unit, derived_unit<one_, per<metre_>>>);
static_assert(is_of_type<get_canonical_unit(inverse(hertz)).reference_unit, second_>);

static_assert(
  is_of_type<get_canonical_unit(pascal).reference_unit, derived_unit<gram_, per<metre_, power<second_, 2>>>>);
static_assert(
  is_of_type<get_canonical_unit(one / pascal).reference_unit, derived_unit<metre_, power<second_, 2>, per<gram_>>>);

static_assert(
  is_of_type<get_canonical_unit(standard_gravity).reference_unit, derived_unit<metre_, per<power<second_, 2>>>>);
static_assert(get_canonical_unit(standard_gravity).mag == mag_ratio<980'665, 100'000>);
static_assert(is_of_type<get_canonical_unit(standard_gravity* gram).reference_unit,
                         derived_unit<gram_, metre_, per<power<second_, 2>>>>);
static_assert(is_of_type<get_canonical_unit(standard_gravity / speed_of_light_in_vacuum).reference_unit,
                         derived_unit<one_, per<second_>>>);

// negative named constant
static_assert(Unit<decltype(helion_g_factor)>);
static_assert(!PrefixableUnit<decltype(helion_g_factor)>);
static_assert(get_canonical_unit(helion_g_factor).mag == -mag_ratio<4'255'250'615, 1'000'000'000>);

// named units require a positive canonical magnitude (only named constants may be negative)
// object construction forces the class template to be complete, so constraint failure on every
// `named_unit` specialization is detected (the primary template is declared but never defined)
template<auto U>
concept valid_named_unit = Unit<MP_UNITS_NTTP_HACK(decltype(U))> && requires { named_unit<"tst", U>{}; };

static_assert(valid_named_unit<metre / second>);
static_assert(valid_named_unit<mag<-1> * helion_g_factor>);  // two sign flips cancel
static_assert(valid_named_unit<square(helion_g_factor)>);    // even power is positive
static_assert(!valid_named_unit<mag<-1> * metre>);
static_assert(!valid_named_unit<-mag_ratio<1, 2> * metre>);
static_assert(!valid_named_unit<helion_g_factor * metre>);
static_assert(!valid_named_unit<one / helion_g_factor>);   // negative denominator flips the sign
static_assert(!valid_named_unit<cubic(helion_g_factor)>);  // odd power stays negative

// a base unit and a unit restricted to a quantity take a quantity kind, not the quantity itself
template<auto... Args>
concept named_unit_arguments = requires { named_unit<"tst", Args...>{}; };

static_assert(named_unit_arguments<kind_of<isq::length>>);
static_assert(!named_unit_arguments<isq::length>);
static_assert(named_unit_arguments<inverse(second), kind_of<isq::frequency>>);
static_assert(!named_unit_arguments<inverse(second), isq::frequency>);

// operations commutativity
template<typename Lhs, typename Rhs>
concept has_unit_product = requires { Lhs{} * Rhs{}; };

template<Unit Lhs, Unit Rhs>
consteval bool check_local_unit_product(Lhs lhs, Rhs rhs)
{
  constexpr bool distinct_type_names = type_name<Lhs>() != type_name<Rhs>();
  static_assert(has_unit_product<Lhs, Rhs> == distinct_type_names);
  static_assert(has_unit_product<Rhs, Lhs> == distinct_type_names);
  if constexpr (distinct_type_names) {
    static_assert(std::is_same_v<decltype(lhs * rhs), decltype(rhs * lhs)>);
    static_assert(std::is_same_v<decltype(lhs * rhs / lhs), Rhs>);
  }

  return std::is_same_v<decltype(lhs * lhs / lhs), Lhs>;
}

// some compilers omit the enclosing function or lambda from a local type's name.
static_assert([] {
  constexpr auto length_unit = [] {
    struct local_unit final : named_unit<"local_unit", metre> {};
    return local_unit{};
  };
  constexpr auto time_unit = [] {
    struct local_unit final : named_unit<"local_unit", second> {};
    return local_unit{};
  };
  return check_local_unit_product(length_unit(), time_unit());
}());

constexpr auto u1 = mag<1000> * kilometre / hour;
static_assert(is_of_type<u1, derived_unit<scaled_unit<mag<1000>, kilo_<metre_>>, per<hour_>>>);
static_assert(is_of_type<get_canonical_unit(u1).reference_unit, derived_unit<metre_, per<second_>>>);
static_assert(get_canonical_unit(u1).mag == mag_ratio<1'000'000, 3'600>);

constexpr auto u2 = mag<1000> * (kilometre / hour);
static_assert(is_of_type<u2, scaled_unit<mag<1000>, derived_unit<kilo_<metre_>, per<hour_>>>>);
static_assert(is_of_type<get_canonical_unit(u2).reference_unit, derived_unit<metre_, per<second_>>>);
static_assert(get_canonical_unit(u2).mag == mag_ratio<1'000'000, 3'600>);

constexpr auto u3 = one / hour * (mag<1000> * kilometre);
static_assert(is_of_type<u3, derived_unit<scaled_unit<mag<1000>, kilo_<metre_>>, per<hour_>>>);
static_assert(is_of_type<get_canonical_unit(u3).reference_unit, derived_unit<metre_, per<second_>>>);
static_assert(get_canonical_unit(u3).mag == mag_ratio<1'000'000, 3'600>);

template<auto& s>
concept invalid_operations = requires {
  requires !requires { s < s; };
  requires !requires { s / 2; };
  requires !requires { s * 2; };
  requires !requires { s + 2; };
  requires !requires { 2 + s; };
  requires !requires { s + s; };
  requires !requires { s - 2; };
  requires !requires { 2 - s; };
  requires !requires { s - s; };
  requires !requires { s == 2; };
  requires !requires { 2 == s; };
  requires !requires { s < 2; };
  requires !requires { 2 < s; };
  requires !requires { s + isq::duration[second]; };
  requires !requires { s - isq::duration[second]; };
  requires !requires { s < isq::duration[second]; };
  requires !requires { isq::duration[second] + s; };
  requires !requires { isq::duration[second] - s; };
  requires !requires { s + 1 * isq::duration[second]; };
  requires !requires { s - 1 * isq::duration[second]; };
  requires !requires { s * (1 * isq::duration[second]); };
  requires !requires { s / (1 * isq::duration[second]); };
  requires !requires { s == 1 * isq::duration[second]; };
  requires !requires { s < 1 * isq::duration[second]; };
  requires !requires { 1 * isq::duration[second] + s; };
  requires !requires { 1 * isq::duration[second] - s; };
  requires !requires { 1 * isq::duration[second] == s; };
  requires !requires { 1 * isq::duration[second] < s; };
};
static_assert(invalid_operations<second>);

// comparisons of the same units
static_assert(second == second);
static_assert(metre / second == metre / second);
static_assert(milli<metre> / milli<second> != si::micro<metre> / si::micro<second>);
static_assert(utility::equivalent(milli<metre> / milli<second>, si::micro<metre> / si::micro<second>));
static_assert(milli<metre> / si::micro<second> != si::micro<metre> / si::nano<second>);
static_assert(utility::equivalent(milli<metre> / si::micro<second>, si::micro<metre> / si::nano<second>));
static_assert(si::micro<metre> / milli<second> != si::nano<metre> / si::micro<second>);
static_assert(utility::equivalent(si::micro<metre> / milli<second>, si::nano<metre> / si::micro<second>));
static_assert(milli<metre> * kilo<metre> != si::deci<metre> * si::deca<metre>);
static_assert(utility::equivalent(milli<metre> * kilo<metre>, si::deci<metre>* si::deca<metre>));
static_assert(kilo<metre> * milli<metre> != si::deca<metre> * si::deci<metre>);
static_assert(utility::equivalent(kilo<metre> * milli<metre>, si::deca<metre>* si::deci<metre>));

// comparisons of equivalent units (named vs unnamed/derived)
static_assert(one / second != hertz);
static_assert(utility::equivalent(one / second, hertz));

// comparisons of equivalent units of different quantities
static_assert(hertz != becquerel);

// comparisons of scaled units
static_assert(kilo<metre> == kilometre);
static_assert(mag<1000> * metre != kilo<metre>);
static_assert(utility::equivalent(mag<1000> * metre, kilo<metre>));
static_assert(mag<1000> * metre != kilometre);
static_assert(utility::equivalent(mag<1000> * metre, kilometre));

static_assert(mag<60> * metre / second != metre / (mag_ratio<1, 60> * second));
static_assert(utility::equivalent(mag<60> * metre / second, metre / (mag_ratio<1, 60> * second)));

// static_assert(mag<detail::pi_c> * one * metre == mag<detail::pi_c> * metre);
// static_assert(mag<detail::pi_c> * metre / (mag<detail::pi_c> * one) == metre);
// static_assert(mag<detail::pi_c> * one / (mag<detail::pi_c> * metre) == one / metre);

static_assert(metre != kilometre);
static_assert(mag<100> * metre != kilometre);
static_assert(milli<metre> != kilometre);

// comparisons of non-compatible units
static_assert(metre != metre * metre);

// one
static_assert(is_of_type<metre / metre, one_>);
static_assert(is_of_type<kilo<metre> / metre, derived_unit<kilo_<metre_>, per<metre_>>>);
static_assert(metre / metre == one);
static_assert(hertz * second != one);
static_assert(utility::equivalent(hertz * second, one));
static_assert(one * one == one);
static_assert(is_of_type<one * one, one_>);
static_assert(one * percent == percent);
static_assert(percent * one == percent);
static_assert(is_of_type<one * percent, percent_>);
static_assert(is_of_type<percent * one, percent_>);

static_assert(hertz != one / second);
static_assert(utility::equivalent(hertz, one / second));
static_assert(newton != kilogram * metre / square(second));
static_assert(utility::equivalent(newton, kilogram* metre / square(second)));
static_assert(joule != kilogram * square(metre) / square(second));
static_assert(utility::equivalent(joule, kilogram* square(metre) / square(second)));
static_assert(joule != newton * metre);
static_assert(utility::equivalent(joule, newton* metre));
static_assert(watt != joule / second);
static_assert(utility::equivalent(watt, joule / second));
static_assert(watt != kilogram * square(metre) / cubic(second));
static_assert(utility::equivalent(watt, kilogram* square(metre) / cubic(second)));

// power
static_assert(std::is_same_v<decltype(pow<2>(metre)), decltype(metre * metre)>);
static_assert(std::is_same_v<decltype(pow<2>(kilometre)), decltype(kilometre * kilometre)>);
static_assert(std::is_same_v<decltype(pow<2>(kilo<metre>)), decltype(kilo<metre> * kilo<metre>)>);
static_assert(std::is_same_v<decltype(pow<2>(hour)), decltype(hour * hour)>);
static_assert(
  std::is_same_v<decltype(pow<2>(mag<3600> * second)), decltype((mag<3600> * second) * (mag<3600> * second))>);
static_assert(std::is_same_v<decltype(pow<2>(metre / second)), decltype(metre * metre / second / second)>);
static_assert(std::is_same_v<decltype(pow<2>(kilometre / hour)), decltype(kilometre * kilometre / hour / hour)>);
static_assert(std::is_same_v<decltype(pow<-1>(metre)), decltype(inverse(metre))>);
static_assert(std::is_same_v<decltype(pow<-1>(kilometre)), decltype(inverse(kilometre))>);
static_assert(std::is_same_v<decltype(pow<-2>(metre / second)), decltype(second * second / metre / metre)>);
static_assert(std::is_same_v<decltype(pow<-1>(pow<-1>(kilometre))), decltype(pow<1>(kilometre))>);

static_assert(is_of_type<pow<0>(metre), one_>);
static_assert(is_of_type<pow<1>(metre), metre_>);
static_assert(is_of_type<pow<2, 2>(metre), metre_>);
static_assert(is_of_type<pow<4, 2>(metre), derived_unit<power<metre_, 2>>>);
static_assert(is_of_type<pow<2>(one), one_>);
static_assert(is_of_type<pow<2>(percent), derived_unit<power<percent_, 2>>>);
static_assert(is_of_type<pow<2>(radian), derived_unit<power<radian_, 2>>>);
static_assert(is_of_type<pow<2>(metre), derived_unit<power<metre_, 2>>>);
static_assert(is_of_type<pow<1, 2>(metre), derived_unit<power<metre_, 1, 2>>>);
static_assert(is_of_type<pow<1, 2>(metre* metre), metre_>);
static_assert(is_of_type<pow<1, 3>(metre * metre * metre), metre_>);
static_assert(is_of_type<pow<1, 3>(metre* metre), derived_unit<power<metre_, 2, 3>>>);
static_assert(is_of_type<pow<1, 2>(metre / second), derived_unit<power<metre_, 1, 2>, per<power<second_, 1, 2>>>>);
static_assert(is_of_type<pow<1, 2>(metre / (second * second)), derived_unit<power<metre_, 1, 2>, per<second_>>>);
static_assert(is_of_type<kilometre * kilometre, derived_unit<power<kilo_<metre_>, 2>>>);

// every route to one value spells the reduced, positive exponent
static_assert(is_of_type<pow<2, 4>(metre), derived_unit<power<metre_, 1, 2>>>);
static_assert(is_of_type<pow<-2, -4>(metre), derived_unit<power<metre_, 1, 2>>>);
static_assert(is_of_type<pow<6, 4>(metre / second), derived_unit<power<metre_, 3, 2>, per<power<second_, 3, 2>>>>);

// `power` spells only the reduced, positive exponent other than one, so a hand-written
// `power<metre_, 4, 2>` cannot become a second type for `power<metre_, 2>`
template<typename F>
concept valid_power_spellings = requires {
  typename power<F, 2>;
  typename power<F, 1, 2>;
  typename power<F, 3, 2>;
  typename power<F, 2, 3>;
};
static_assert(valid_power_spellings<metre_>);

template<typename F>
concept invalid_power_spellings = requires {
  requires !requires { typename power<F, 0>; };      // zero exponent
  requires !requires { typename power<F, 1>; };      // the factor itself
  requires !requires { typename power<F, 2, 2>; };   // the factor itself
  requires !requires { typename power<F, 1, 0>; };   // zero denominator
  requires !requires { typename power<F, -2>; };     // negative exponent belongs in `per`
  requires !requires { typename power<F, -1, 2>; };  // negative exponent belongs in `per`
  requires !requires { typename power<F, 3, -2>; };  // negative exponent belongs in `per`
};
static_assert(invalid_power_spellings<metre_>);

template<typename F>
concept non_reduced_power_spellings = requires {
  requires !requires { typename power<F, 4, 2>; };    // spelled `power<F, 2>`
  requires !requires { typename power<F, 2, 4>; };    // spelled `power<F, 1, 2>`
  requires !requires { typename power<F, 2, 1>; };    // spelled `power<F, 2>`
  requires !requires { typename power<F, -2, -4>; };  // spelled `power<F, 1, 2>`
  requires !requires { typename power<F, -3, -2>; };  // spelled `power<F, 3, 2>`
};
static_assert(non_reduced_power_spellings<metre_>);

static_assert(is_of_type<pow<2>(kilometre), derived_unit<power<kilo_<metre_>, 2>>>);
static_assert(is_of_type<pow<2>(kilo<metre>), derived_unit<power<kilo_<metre_>, 2>>>);
static_assert(is_of_type<pow<2>(hour), derived_unit<power<hour_, 2>>>);
static_assert(is_of_type<pow<2>(mag<3600>* second), derived_unit<power<scaled_unit<mag<3600>, second_>, 2>>>);

// detail::find_common_reference on units
// The members of a common unit are the minimal units under "divides" (an integer multiple, ignoring
// the sign and treating irrational factors as integral). One member is returned as is, several as
// `common_unit` ordered by ascending magnitude. Every row also asserts commutativity.
template<auto U1, auto U2, typename R>
concept common_unit_is = std::is_same_v<MP_UNITS_NONCONST_TYPE(detail::find_common_reference(U1, U2)), R> &&
                         std::is_same_v<MP_UNITS_NONCONST_TYPE(detail::find_common_reference(U2, U1)), R>;

// the finer unit of a pair of multiples
static_assert(common_unit_is<gram, gram, gram_>);
static_assert(common_unit_is<kilogram, kilogram, kilo_<gram_>>);
static_assert(common_unit_is<gram, kilogram, gram_>);
static_assert(common_unit_is<second, hour, second_>);
static_assert(common_unit_is<minute, hour, minute_>);
static_assert(common_unit_is<kilo<metre>, milli<metre>, milli_<metre_>>);
static_assert(common_unit_is<yard, mile, yard_>);
static_assert(common_unit_is<speed_of_light_in_vacuum, metre / second, derived_unit<metre_, per<second_>>>);
// π is a factor like any other, so a revolution is a multiple of a radian
static_assert(common_unit_is<radian, revolution, radian_>);
static_assert(common_unit_is<mag<2> * π * metre, metre, metre_>);
// a fractional power is not an integer multiple, but the common magnitude is still the finer unit's
static_assert(common_unit_is<mag_power<2, 1, 2> * metre, metre, metre_>);
static_assert(common_unit_is<mag_power<2, 3, 2> * metre, metre, metre_>);
// the sign is not part of "divides": a unit and its negation meet in the positive one
static_assert(common_unit_is<mag<-1> * metre, metre, metre_>);
static_assert(common_unit_is<mag<-3> * metre, metre, metre_>);

// equivalent units: the one defined in terms of the other wins
static_assert(common_unit_is<kilo<gram>, kilogram, kilo_<gram_>>);
static_assert(common_unit_is<mag<1000> * gram, kilogram, kilo_<gram_>>);
static_assert(common_unit_is<one / second, hertz, hertz_>);
static_assert(common_unit_is<beat, one, beat_>);
static_assert(common_unit_is<aaa_metre, metre, aaa_metre_>);
static_assert(common_unit_is<zzz_metre, metre, zzz_metre_>);
static_assert(common_unit_is<kelvin, degree_Celsius, degree_Celsius_>);
// two independent definitions of one unit: neither is privileged
static_assert(common_unit_is<aaa_metre, zzz_metre, common_unit<aaa_metre_, zzz_metre_>>);
// of two anonymous expressions the more composed one wins, and a tie keeps both
static_assert(common_unit_is<newton * metre, kilogram * square(metre) / square(second), decltype(newton * metre)>);
static_assert(
  common_unit_is<newton * metre, watt * second, common_unit<decltype(newton * metre), decltype(watt * second)>>);
// a scaled expression against a derived one of the same magnitude: the one scaled by less than one first
static_assert(common_unit_is<mag<1000>*(gram* metre), kilogram * metre,
                             common_unit<decltype(kilogram * metre), decltype(mag<1000> * (gram * metre))>>);

template<auto u>
concept no_common_unit = requires { requires !requires { detail::find_common_reference(u, one); }; };
static_assert(no_common_unit<cow>);

// those should return instantiations of the `common_unit` class template, finer unit first
static_assert(common_unit_is<kilometre, mile, common_unit<kilo_<metre_>, mile_>>);
static_assert(
  common_unit_is<kilometre / hour, metre / second, common_unit<decltype(kilometre / hour), decltype(metre / second)>>);
static_assert(common_unit_is<radian, degree, common_unit<degree_, radian_>>);
static_assert(common_unit_is<degree_Celsius, degree_Fahrenheit, common_unit<degree_Fahrenheit_, degree_Celsius_>>);
// the member order follows the magnitude, never the name
static_assert(common_unit_is<aaa_unit, kilometre, common_unit<aaa_unit_, kilo_<metre_>>>);
static_assert(common_unit_is<zzz_unit, kilometre, common_unit<zzz_unit_, kilo_<metre_>>>);
static_assert(common_unit_is<aaa_unit, milli<metre>, milli_<metre_>>);
static_assert(common_unit_is<zzz_unit, milli<metre>, milli_<metre_>>);
// a negative member keeps its sign in its own factor
static_assert(common_unit_is<helion_g_factor, one, common_unit<one_, struct helion_g_factor>>);
static_assert(is_of_type<detail::find_common_reference(detail::find_common_reference(degree_Celsius, degree_Fahrenheit),
                                                       detail::find_common_reference(mag_ratio<5, 9>* degree_Celsius,
                                                                                     si::milli<kelvin>)),
                         decltype(detail::find_common_reference(degree_Fahrenheit, si::milli<kelvin>))>);
// anonymous scaled units have no name worth keeping: their common unit is the common scaled unit
static_assert(
  common_unit_is<mag_ratio<1, 20> * kelvin, mag_ratio<1, 9> * kelvin, scaled_unit<mag_ratio<1, 180>, kelvin_>>);

static_assert(is_of_type<detail::find_common_reference(mile, kilometre) / second,
                         derived_unit<common_unit<kilo_<metre_>, mile_>, per<second_>>>);

// the result is a function of the set of units, whatever the grouping or order
static_assert(is_of_type<detail::find_common_reference(kilometre, mile, nautical_mile),
                         common_unit<kilo_<metre_>, mile_, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(nautical_mile, mile, kilometre),
                         common_unit<kilo_<metre_>, mile_, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(kilometre, nautical_mile, mile),
                         common_unit<kilo_<metre_>, mile_, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(kilometre, detail::find_common_reference(mile, nautical_mile)),
                         common_unit<kilo_<metre_>, mile_, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(nautical_mile, detail::find_common_reference(mile, kilometre)),
                         common_unit<kilo_<metre_>, mile_, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(detail::find_common_reference(kilometre, nautical_mile),
                                                       detail::find_common_reference(mile, kilometre)),
                         common_unit<kilo_<metre_>, mile_, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(kilometre, mile, kilometre), common_unit<kilo_<metre_>, mile_>>);
static_assert(is_of_type<detail::find_common_reference(mile, kilometre, mile), common_unit<kilo_<metre_>, mile_>>);
static_assert(is_of_type<detail::find_common_reference(mile, detail::find_common_reference(kilometre, mile)),
                         common_unit<kilo_<metre_>, mile_>>);
// a `common_unit` inside a derived unit is an ordinary factor, not a member to flatten
static_assert(
  is_of_type<
    detail::find_common_reference(detail::find_common_reference(kilometre, mile) / second, metre / second),
    common_unit<derived_unit<common_unit<kilo_<metre_>, mile_>, per<second_>>, derived_unit<metre_, per<second_>>>>);
// a member another member divides is dropped
static_assert(is_of_type<detail::find_common_reference(kilometre, mile, metre), common_unit<metre_, mile_>>);
static_assert(is_of_type<detail::find_common_reference(kilometre, mile, milli<metre>), milli_<metre_>>);
// two anonymous scaled units give way to their common scaled unit, also next to a named member
static_assert(
  is_of_type<detail::find_common_reference(mag<2>* metre, mile, mag<3>* metre), common_unit<metre_, mile_>>);
static_assert(
  is_of_type<detail::find_common_reference(mag<3>* metre, mag<2>* metre, mile), common_unit<metre_, mile_>>);
static_assert(
  is_of_type<detail::find_common_reference(mile, mag<3>* metre, mag<2>* metre), common_unit<metre_, mile_>>);
static_assert(is_of_type<detail::find_common_reference(mag<2>* metre, kilometre, mag<3>* metre), metre_>);
// an anonymous scaled unit another unit strictly divides is dropped before any is replaced, in every order
using km_and_3_m = common_unit<std::remove_const_t<decltype(mag<3> * metre)>, kilo_<metre_>>;
static_assert(is_of_type<detail::find_common_reference(kilometre, mag<2>* kilometre, mag<3>* metre), km_and_3_m>);
static_assert(is_of_type<detail::find_common_reference(kilometre, mag<3>* metre, mag<2>* kilometre), km_and_3_m>);
static_assert(is_of_type<detail::find_common_reference(mag<2>* kilometre, kilometre, mag<3>* metre), km_and_3_m>);
static_assert(is_of_type<detail::find_common_reference(mag<2>* kilometre, mag<3>* metre, kilometre), km_and_3_m>);
static_assert(is_of_type<detail::find_common_reference(mag<3>* metre, kilometre, mag<2>* kilometre), km_and_3_m>);
static_assert(is_of_type<detail::find_common_reference(mag<3>* metre, mag<2>* kilometre, kilometre), km_and_3_m>);
// a nested call has already replaced the two anonymous scaled units, so the grouping can matter
static_assert(
  is_of_type<detail::find_common_reference(detail::find_common_reference(mag<2>* kilometre, mag<3>* metre), kilometre),
             metre_>);
// a three-argument call over incompatible kinds is a constraint failure, not a hard error
template<auto U1, auto U2, auto U3>
concept no_common_unit3 = requires { requires !requires { detail::find_common_reference(U1, U2, U3); }; };
static_assert(no_common_unit3<hertz, becquerel, one / second>);
static_assert(no_common_unit3<one / second, hertz, becquerel>);
// no unit in between makes two incompatible units meet, in any order
static_assert(no_common_unit3<mag_ratio<1, 2> / second, hertz, becquerel>);
static_assert(no_common_unit3<mag_ratio<1, 2> / second, becquerel, hertz>);
static_assert(no_common_unit3<hertz, mag_ratio<1, 2> / second, becquerel>);
static_assert(no_common_unit3<hertz, becquerel, mag_ratio<1, 2> / second>);
static_assert(no_common_unit3<becquerel, mag_ratio<1, 2> / second, hertz>);
static_assert(no_common_unit3<becquerel, hertz, mag_ratio<1, 2> / second>);
// four and more units fold the same way
static_assert(is_of_type<detail::find_common_reference(kilometre, mile, nautical_mile, yard),
                         common_unit<yard_, kilo_<metre_>, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(yard, nautical_mile, mile, kilometre),
                         common_unit<yard_, kilo_<metre_>, nautical_mile_>>);
static_assert(is_of_type<detail::find_common_reference(kilometre, mile, nautical_mile, yard, milli<metre>),
                         common_unit<milli_<metre_>, yard_>>);
template<auto U1, auto U2, auto U3, auto U4>
concept no_common_unit4 = requires { requires !requires { detail::find_common_reference(U1, U2, U3, U4); }; };
static_assert(no_common_unit4<one / second, hertz, hertz, becquerel>);

// the deprecated public names still forward to the common unit
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(is_of_type<get_common_reference(kilometre, mile, metre), common_unit<metre_, mile_>>);
static_assert(is_of_type<get_common_unit(kilometre), kilo_<metre_>>);
static_assert(is_of_type<get_common_unit(kilometre, mile), common_unit<kilo_<metre_>, mile_>>);
static_assert(is_of_type<get_common_unit(kilometre, mile, metre), common_unit<metre_, mile_>>);
MP_UNITS_DIAGNOSTIC_POP

// check underlying types
static_assert(std::derived_from<decltype(detail::find_common_reference(kilometre / hour, metre / second)),
                                detail::scaled_unit_impl<mag_ratio<1, 18>, derived_unit<metre_, per<second_>>>>);
static_assert(std::derived_from<decltype(detail::find_common_reference(metre / second, kilometre / hour)),
                                detail::scaled_unit_impl<mag_ratio<1, 18>, derived_unit<metre_, per<second_>>>>);
static_assert(std::derived_from<decltype(detail::find_common_reference(kilometre, mile)),
                                detail::scaled_unit_impl<mag_ratio<8, 125>, metre_>>);
static_assert(std::derived_from<decltype(detail::find_common_reference(mile, kilometre)),
                                detail::scaled_unit_impl<mag_ratio<8, 125>, metre_>>);
static_assert(std::derived_from<decltype(detail::find_common_reference(kilometre, mile, si::centi<metre>)),
                                detail::scaled_unit_impl<mag_ratio<1, 500>, metre_>>);

// `named_unit` takes a point origin and `no_space_before_unit_symbol` after the definition, in any order
// clang-format off
inline constexpr struct origin_a_ final : absolute_point_origin<isq::thermodynamic_temperature> {} origin_a;
inline constexpr struct origin_b_ final : relative_point_origin<origin_a + 1 * kelvin> {} origin_b;

inline constexpr struct base_tag_origin_ final : named_unit<"Kt", kind_of<isq::thermodynamic_temperature>, no_space_before_unit_symbol, origin_a> {} base_tag_origin;
inline constexpr struct base_origin_tag_ final : named_unit<"Ko", kind_of<isq::thermodynamic_temperature>, origin_a, no_space_before_unit_symbol> {} base_origin_tag;
inline constexpr struct alias_tag_origin_ final : named_unit<"Ct", kelvin, no_space_before_unit_symbol, origin_a> {} alias_tag_origin;
inline constexpr struct alias_origin_tag_ final : named_unit<"Co", kelvin, origin_a, no_space_before_unit_symbol> {} alias_origin_tag;
inline constexpr struct restricted_tag_ final : named_unit<"rt", metre / metre, kind_of<isq::angular_measure>, no_space_before_unit_symbol> {} restricted_tag;
inline constexpr struct restricted_origin_tag_ final : named_unit<"ro", kelvin, kind_of<isq::thermodynamic_temperature>, origin_a, no_space_before_unit_symbol> {} restricted_origin_tag;
inline constexpr struct spaceless_degree_ final : named_unit<symbol_text{u8"°", "deg"}, mag_ratio<1, 180> * π * radian, no_space_before_unit_symbol> {} spaceless_degree;

// a unit defined in terms of one of the above has a symbol of its own
inline constexpr struct degree_alias_ final : named_unit<"da", spaceless_degree> {} degree_alias;
inline constexpr struct scaled_degree_alias_ final : named_unit<"sda", mag<15> * spaceless_degree> {} scaled_degree_alias;
inline constexpr struct degree_constant_ final : named_constant<"dc", spaceless_degree> {} degree_constant;
// and replaces the origin it would inherit
inline constexpr struct origin_replaced_ final : named_unit<"Cr", base_tag_origin, origin_b> {} origin_replaced;
// clang-format on

static_assert(!space_before_symbol(base_tag_origin));
static_assert(!space_before_symbol(base_origin_tag));
static_assert(!space_before_symbol(alias_tag_origin));
static_assert(!space_before_symbol(alias_origin_tag));
static_assert(!space_before_symbol(restricted_tag));
static_assert(!space_before_symbol(restricted_origin_tag));
static_assert(!space_before_symbol(spaceless_degree));
static_assert(base_tag_origin._point_origin_ == origin_a);
static_assert(base_origin_tag._point_origin_ == origin_a);
static_assert(alias_tag_origin._point_origin_ == origin_a);
static_assert(alias_origin_tag._point_origin_ == origin_a);
static_assert(restricted_origin_tag._point_origin_ == origin_a);
static_assert(origin_replaced._point_origin_ == origin_b);
template<auto U>
concept has_point_origin = requires { U._point_origin_; };
static_assert(!has_point_origin<restricted_tag>);

static_assert(space_before_symbol(metre));
static_assert(space_before_symbol(degree));
static_assert(space_before_symbol(percent));
static_assert(!space_before_symbol(one));

// the space belongs to the symbol, so it does not propagate
static_assert(space_before_symbol(degree_alias));
static_assert(space_before_symbol(scaled_degree_alias));
static_assert(space_before_symbol(degree_constant));
static_assert(space_before_symbol(origin_replaced));
static_assert(space_before_symbol(milli<spaceless_degree>));
static_assert(space_before_symbol(mag<15> * spaceless_degree));
static_assert(space_before_symbol(spaceless_degree / second));
static_assert(space_before_symbol(square(spaceless_degree)));

// the deprecated variable reports the definition
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
static_assert(!space_before_unit_symbol<spaceless_degree>);
static_assert(space_before_unit_symbol<metre>);
static_assert(!space_before_unit_symbol<one>);
MP_UNITS_DIAGNOSTIC_POP

template<auto... Args>
concept named_unit_args_accepted = requires { typename named_unit<"x", Args...>; };

static_assert(named_unit_args_accepted<kind_of<isq::length>, no_space_before_unit_symbol>);
static_assert(!named_unit_args_accepted<kind_of<isq::thermodynamic_temperature>, origin_a, origin_b>);
static_assert(!named_unit_args_accepted<kelvin, origin_a, no_space_before_unit_symbol, origin_b>);
static_assert(
  !named_unit_args_accepted<kind_of<isq::length>, no_space_before_unit_symbol, no_space_before_unit_symbol>);
static_assert(!named_unit_args_accepted<kelvin, no_space_before_unit_symbol, origin_a, no_space_before_unit_symbol>);
static_assert(!named_unit_args_accepted<kind_of<isq::length>, 42>);
static_assert(!named_unit_args_accepted<metre / metre, no_space_before_unit_symbol, kind_of<isq::angular_measure>>);
static_assert(!named_unit_args_accepted<kelvin, origin_a, kind_of<isq::thermodynamic_temperature>>);

// a common unit prints a list of its units, not the symbol of the unit it derives from
// clang-format off
inline constexpr struct spaceless_base_ final : named_unit<"sb", kind_of<isq::length>, no_space_before_unit_symbol> {} spaceless_base;
struct double_base_ final : named_unit<"db", mag<2> * spaceless_base> {};
struct triple_base_ final : named_unit<"tb", mag<3> * spaceless_base> {};
// clang-format on
static_assert(space_before_symbol(common_unit<double_base_, triple_base_>{}));

}  // namespace
