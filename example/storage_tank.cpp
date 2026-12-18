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
#include <mp-units/ext/contracts.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <chrono>
#include <concepts>
#include <iostream>
#include <numbers>
#include <string>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/math.h>
#include <mp-units/systems/codata/adopted_values.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

// add a custom quantity type of kind isq::length
QUANTITY_SPEC(horizontal_length, isq::length);

// add a custom derived quantity type of kind isq::area
// with a constrained quantity equation
QUANTITY_SPEC(horizontal_area, isq::area, horizontal_length* isq::width);

// The mistakes the quantities above catch: each conversion below is rejected. The last check is the right recipe,
// which must convert.

// a side wall taken for the base
static_assert(!utility::implicitly_convertible(isq::height * isq::width, horizontal_area));
static_assert(!utility::implicitly_convertible(horizontal_length * isq::height, horizontal_area));

// a plain area, the parent of horizontal_area, needs an explicit cast
static_assert(!utility::implicitly_convertible(isq::area, horizontal_area));

// the height passed for the width
static_assert(!utility::implicitly_convertible(isq::height, isq::width));

// the right recipe
static_assert(utility::implicitly_convertible(horizontal_length * isq::width, horizontal_area));

inline constexpr auto g0 = 1 * codata::standard_gravity;

// A tank on load cells. The weighing indicator reads the gross mass, the tank and its contents together, and
// the tare is the mass of the empty tank, recorded when the system was commissioned.
class StorageTank {
  quantity<horizontal_area[m2]> base_;
  quantity<isq::height[m]> height_;
  quantity<isq::mass[kg]> tare_;
  quantity<isq::mass_density[kg / m3]> density_;
public:
  constexpr StorageTank(quantity<horizontal_area[m2]> base, quantity<isq::height[m]> height,
                        quantity<isq::mass[kg]> tare, quantity<isq::mass_density[kg / m3]> density)
    MP_UNITS_PRE(!(density <= density.zero())) :
      base_(base), height_(height), tare_(tare), density_(density)
  {
    MP_UNITS_EXPECTS(!(density <= density.zero()));
  }

  [[nodiscard]] constexpr quantity<isq::mass[kg]> contents_mass(quantity<isq::mass[kg]> gross_mass) const
  {
    return gross_mass - tare_;
  }

  [[nodiscard]] constexpr quantity<isq::height[m]> fill_level(quantity<isq::mass[kg]> gross_mass) const
  {
    return isq::height(contents_mass(gross_mass) / (density_ * base_));
  }

  [[nodiscard]] constexpr quantity<isq::volume[m3]> spare_capacity(quantity<isq::mass[kg]> gross_mass) const
  {
    return (height_ - fill_level(gross_mass)) * base_;
  }

  [[nodiscard]] constexpr quantity<isq::mass[kg]> full_gross_mass() const { return tare_ + density_ * base_ * height_; }
};

class CylindricalStorageTank : public StorageTank {
public:
  constexpr CylindricalStorageTank(quantity<isq::radius[m]> radius, quantity<isq::height[m]> height,
                                   quantity<isq::mass[kg]> tare, quantity<isq::mass_density[kg / m3]> density) :
      StorageTank(quantity_cast<horizontal_area>(pow<2>(radius) * π), height, tare, density)
  {
  }
};

class RectangularStorageTank : public StorageTank {
public:
  constexpr RectangularStorageTank(quantity<horizontal_length[m]> length, quantity<isq::width[m]> width,
                                   quantity<isq::height[m]> height, quantity<isq::mass[kg]> tare,
                                   quantity<isq::mass_density[kg / m3]> density) :
      StorageTank(length * width, height, tare, density)
  {
  }
};

}  // namespace

int main()
{
  const quantity height = isq::height(1'200 * mm);
  const auto tank = RectangularStorageTank(horizontal_length(1'000 * mm), isq::width(800 * mm), height,
                                           isq::mass(180 * kg), isq::mass_density(1'000 * kg / m3));

  // four load cells, one under each leg, each rated for 500 kg
  const int load_cells = 4;
  const quantity load_cell_capacity = isq::mass(500 * kg);
  const quantity full_gross_mass = tank.full_gross_mass();
  const quantity utilization = full_gross_mass / (load_cells * load_cell_capacity);
  const QuantityOf<isq::force> auto leg_load = isq::weight(full_gross_mass * g0) / load_cells;

  // two readings of the weighing indicator a minute apart while a pump fills the tank
  const quantity interval = value_cast<double>(quantity{std::chrono::seconds{60}});
  const quantity gross_mass_1 = isq::mass(380. * kg);
  const quantity gross_mass_2 = isq::mass(404. * kg);

  const quantity fill_level = tank.fill_level(gross_mass_2);
  const quantity fill_ratio = fill_level / height;
  const quantity spare_capacity = tank.spare_capacity(gross_mass_2);
  const QuantityOf<isq::mass_change_rate> auto inflow = (gross_mass_2 - gross_mass_1) / interval;
  const QuantityOf<isq::speed> auto rise_rate = (fill_level - tank.fill_level(gross_mass_1)) / interval;

  // a float switch, independent of the load cells, stops the pump before the tank overflows
  const quantity float_switch_level = isq::height(1'100 * mm);
  const QuantityOf<isq::duration> auto time_to_switch = (float_switch_level - fill_level) / rise_rate;

  std::cout << MP_UNITS_STD_FMT::format("full tank = {} ({::N[.0f]} of the load cell capacity)\n", full_gross_mass,
                                        utilization.in(percent));
  std::cout << MP_UNITS_STD_FMT::format("load on each leg = {} ({::N[.2f]})\n", leg_load, leg_load.in(kN));
  std::cout << MP_UNITS_STD_FMT::format("fill level = {} ({::N[.1f]} full)\n", fill_level, fill_ratio.in(percent));
  std::cout << MP_UNITS_STD_FMT::format("spare capacity = {} ({::N[.0f]})\n", spare_capacity, spare_capacity.in(L));
  std::cout << MP_UNITS_STD_FMT::format("inflow = {}\n", inflow);
  std::cout << MP_UNITS_STD_FMT::format("level rises at {::N[.1f]}\n", rise_rate.in(mm / s));
  std::cout << MP_UNITS_STD_FMT::format("float switch trips in {::N[.0f]}\n", time_to_switch.in(s));
}
