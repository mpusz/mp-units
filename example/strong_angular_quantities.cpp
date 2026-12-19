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

#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <iostream>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/isq_angle.h>
#include <mp-units/systems/si.h>
#endif

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

// τ = r F sin θ / (1 rad), solved for F. `isq_angle::cotes_angle` is the 1 rad.
quantity<isq_angle::force[N]> handle_force(quantity<isq_angle::torque[N * m / angular::radian]> torque,
                                           quantity<isq_angle::position_vector[m]> lever_arm,
                                           quantity<isq_angle::angular_measure[angular::radian]> angle)
{
  return torque * isq_angle::cotes_angle / (lever_arm * angular::sin(angle));
}

int main()
{
  // These using-declarations hide the `si` `deg` and `rad` of the directive above.
  using mp_units::angular::unit_symbols::deg;
  using mp_units::angular::unit_symbols::rad;

  // The wheel nut specification and the torque wrench
  const quantity torque = isq_angle::torque(120. * N * m / rad);
  const quantity lever_arm = isq_angle::position_vector(40. * cm);

  // The force on the handle, pushed at right angles to it and at 70° to it
  const quantity perpendicular = isq_angle::angular_measure(90. * deg);
  const quantity slanted = isq_angle::angular_measure(70. * deg);
  std::cout << "Tightening to " << torque << " with a " << lever_arm << " lever arm takes\n"
            << "  " << handle_force(torque, lever_arm, perpendicular) << " at " << perpendicular << " to the handle\n"
            << "  " << handle_force(torque, lever_arm, slanted) << " at " << slanted << " to the handle\n";

  // From snug, the torque rises in proportion to the turn, from about zero to the specification,
  // so the work is half the final torque times the turn
  const quantity turn = isq_angle::rotational_displacement(30. * deg);
  const quantity<isq::work[J]> work = 0.5 * torque * turn;
  std::cout << "Turning the nut " << turn << " from snug takes " << work << " of work\n";
}
