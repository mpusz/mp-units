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

#include "kalman.h"
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <iostream>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si/unit_symbols.h>
#endif

// Example 1 of "Kalman Filter from the Ground Up", section 3.1: weighing a gold bar
// (also at https://www.kalmanfilter.net/alphabeta.html#ex1)

using namespace mp_units;

void print_header(QuantityOf<isq::mass> auto initial)
{
  std::cout << MP_UNITS_STD_FMT::format("Initial: {}\n", initial);
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>9} | {:>8} | {:>14} | {:>14}\n", "N", "Gain", "Measured",
                                        "Curr. Estimate", "Next Estimate");
}

void print(int step, QuantityOf<dimensionless> auto gain, QuantityOf<isq::mass> auto measured,
           QuantityOf<isq::mass> auto estimate, QuantityOf<isq::mass> auto prediction)
{
  std::cout << MP_UNITS_STD_FMT::format("{:2} | {:9:N[.2f]} | {:8} | {:14:N[.2f]} | {:14:N[.2f]}\n", step, gain,
                                        measured, estimate, prediction);
}

int main()
{
  using namespace mp_units::si::unit_symbols;

  const quantity<isq::mass[g]> initial_guess = 1. * kg;  // x̂0,0
  const std::array measurements = {996 * g,  994 * g, 1021 * g, 1000 * g, 1002 * g,
                                   1010 * g, 983 * g, 971 * g,  993 * g,  1023 * g};

  print_header(initial_guess);
  quantity prediction = initial_guess;  // x̂1,0 = x̂0,0 (4.1): the weight of the bar does not change
  for (int step = 1; const auto& measurement : measurements) {
    // Step 1: measure (zn), Step 2: update
    const quantity gain = 1. / step;                                                // αn = 1/n
    const quantity estimate = kalman::state_update(prediction, measurement, gain);  // (3.3)
    // Step 3: predict, x̂n+1,n = x̂n,n (4.1)
    prediction = estimate;
    print(step++, gain, measurement, estimate, prediction);
  }
}
