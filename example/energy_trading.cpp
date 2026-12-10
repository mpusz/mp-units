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

// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! Before you commit any changes to this file please make sure to check if it !!!
// !!! renders correctly in the documentation "Examples" section.                 !!!
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <chrono>
#include <iostream>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/yard_pound.h>
#endif

using namespace mp_units;

// clang-format off
inline constexpr struct dim_money final : base_dimension<symbol_text{u8"¤", "$"}> {} dim_money;
// clang-format on

QUANTITY_SPEC(money, dim_money);

// The energy content of the gas: the heat (ISO 80000-5, item 5-6.1) its combustion releases, on
// the gross calorific value basis used for gas trading. It is a kind of its own, so a MWh of gas
// is never implicitly added to, or compared with, a MWh of electricity (ISO 80000-6, item 6-62).
QUANTITY_SPEC(fuel_energy, isq::heat, strict_kind);

// A thermodynamic efficiency (ISO 80000-5, item 5-25.1): the electricity a gas-fired plant
// delivers per unit of fuel energy it burns.
QUANTITY_SPEC(plant_efficiency, isq::thermodynamic_efficiency, isq::active_energy / fuel_energy);

// clang-format off
inline constexpr struct euro          final : named_unit<"EUR", kind_of<money>> {} euro;
inline constexpr struct megawatt_hour final : named_unit<"MWh", si::mega<si::watt> * non_si::hour> {} megawatt_hour;
// 1 therm = 100 000 Btu (International Table); the US therm is a slightly different unit
inline constexpr struct therm         final : named_unit<"thm", mag<100'000> * yard_pound::british_thermal_unit> {} therm;
// "MM" is the trade's 10⁶; `mega<Btu>` would print "MBtu", which the trade reads as 10³ Btu
inline constexpr struct million_btu   final : named_unit<"MMBtu", mag<1'000'000> * yard_pound::british_thermal_unit> {} million_btu;
// clang-format on

namespace unit_symbols {

inline constexpr auto EUR = euro;
inline constexpr auto MWh = megawatt_hour;
inline constexpr auto thm = therm;
inline constexpr auto MMBtu = million_btu;

}  // namespace unit_symbols

using namespace unit_symbols;
using si::unit_symbols::h;
using si::unit_symbols::MW;

using power_price = quantity<money[EUR] / isq::active_energy[MWh]>;
using gas_price = quantity<money[EUR] / fuel_energy[MWh]>;

// The hours of a delivery month in the market's time zone. 24 h × days is wrong twice a
// year: a month with a clock change has an hour less (March) or more (October).
quantity<non_si::hour, int> delivery_hours(std::chrono::year_month month)
{
  using namespace std::chrono;
#if __cpp_lib_chrono >= 201907L
  const time_zone* market = locate_zone("Europe/Berlin");
  const quantity_point begin = zoned_time{market, local_days{month / 1}}.get_sys_time();
  const quantity_point end = zoned_time{market, local_days{(month + months{1}) / 1}}.get_sys_time();
  // `truncated` drops nothing: both ends are at local midnight and Berlin's UTC offset changes by
  // whole hours, so the difference is a whole number of hours
  return (end - begin).in<int>(h, truncated);
#else
  // libc++ and GCC before 14 report `__cpp_lib_chrono` below 201907L, even where they ship part
  // or all of the time-zone database. A trading system would take the hours from the exchange's
  // product calendar. This fallback applies the EU rule (Directive 2000/84/EC): the clocks go
  // forward in March and back in October.
  const quantity_point begin = sys_days{month / 1};
  const quantity_point end = sys_days{(month + months{1}) / 1};
  quantity hours = (end - begin).in<int>(h);
  if (month.month() == March) hours -= 1 * h;
  if (month.month() == October) hours += 1 * h;
  return hours;
#endif
}

struct base_load_contract {
  std::chrono::year_month delivery;
  quantity<isq::active_power[MW]> capacity;
  power_price price;
};

quantity<money[EUR]> contract_value(quantity<isq::active_energy[MWh]> volume, power_price price)
{
  return price * volume;
}

int main()
{
  using namespace std::chrono;

  // Sell 25 MW base-load for October 2027 and buy the gas that produces it
  const base_load_contract sale = {year{2027} / October, 25. * MW, 92.40 * EUR / MWh};
  const gas_price ttf(34.20 * EUR / MWh);             // fuel_energy is a strict kind: the price enters it explicitly
  const quantity eta = plant_efficiency(0.52 * one);  // gross calorific value basis, like the gas price

  const quantity hours = delivery_hours(sale.delivery);
  const quantity volume = isq::active_energy(sale.capacity * hours).in(MWh);
  const quantity revenue = contract_value(volume, sale.price);
  // const quantity revenue = contract_value(sale.capacity, sale.price);              // ❌ MW is not MWh
  // const quantity<money[EUR]> revenue = sale.price * sale.capacity;                 // ❌ EUR/MWh × MW is EUR/h
  // const quantity<isq::active_energy[MWh]> v = sale.capacity * (31 * non_si::day);  // compiles, 1 h short

  const quantity<fuel_energy[MWh]> fuel = volume / eta;
  // const quantity<fuel_energy[MWh]> fuel = volume / 0.52;   // ❌ still a MWh of power
  // const quantity total = volume + fuel;                    // ❌ MWh of power + MWh of gas
  const quantity<money[EUR]> fuel_cost = fuel * ttf;

  const power_price spark_spread = sale.price - ttf / eta;
  // const quantity spread = sale.price - ttf;  // ❌ EUR per MWh of power - EUR per MWh of gas

  std::cout << MP_UNITS_STD_FMT::format("Power: {} × {} = {::N[.0f]} @ {::N[.2f]} = {::N[.2f]}\n", sale.capacity, hours,
                                        volume, sale.price, revenue);
  std::cout << MP_UNITS_STD_FMT::format("Gas:   {::N[.0f]} = {::N[.0f]} = {::N[.0f]} @ {::N[.2f]} = {::N[.2f]}\n", fuel,
                                        fuel.in(thm), fuel.in(MMBtu), ttf, fuel_cost);
  std::cout << MP_UNITS_STD_FMT::format("Spark spread at {::N[.0f]}: {::N[.2f]}, margin {::N[.2f]}\n", eta.in(percent),
                                        spark_spread, revenue - fuel_cost);
}
