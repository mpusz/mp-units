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
#include <mp-units/math.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si/unit_symbols.h>
#endif

// Example 5 of "Kalman Filter from the Ground Up", section 4.2: estimating the height of a building
// (also at https://www.kalmanfilter.net/kalman1d.html#ex5)

using namespace mp_units;

void print_header(QuantityOf<isq::height> auto initial, QuantityOf<pow<2>(isq::height)> auto variance)
{
  std::cout << MP_UNITS_STD_FMT::format("Initial: {} {}\n", initial, variance);
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>8} | {:>5} | {:>16} | {:>16}\n", "N", "Measured", "Gain",
                                        "Curr. Estimate", "Next Estimate");
}

void print(int step, const auto& measured, const auto& gain, const auto& estimate, const auto& estimate_variance,
           const auto& prediction, const auto& prediction_variance)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "{:2} | {:8} | {:5:N[.2f]} | {:6:N[.2f]} {:8:N[.2f]} | {:6:N[.2f]} {:8:N[.2f]}\n", step, measured, gain, estimate,
    estimate_variance, prediction, prediction_variance);
}

int main()
{
  using namespace mp_units::si::unit_symbols;

  const quantity<isq::height[m]> initial = 60. * m;                   // x̂0,0, a human estimate
  const quantity initial_variance = pow<2>(isq::height(15. * m));     // p0,0 = σ², σ = 15 m
  const quantity measurement_variance = pow<2>(isq::height(5. * m));  // rn = σ², σ = 5 m (the altimeter)
  const std::array measurements = {49.03 * m, 48.44 * m, 55.21 * m, 49.98 * m, 50.6 * m,
                                   52.61 * m, 45.87 * m, 42.64 * m, 48.26 * m, 55.84 * m};

  print_header(initial, initial_variance);
  // the building does not change its height: x̂1,0 = x̂0,0 (4.1), p1,0 = p0,0 (4.3)
  quantity prediction = initial;
  quantity prediction_variance = initial_variance;
  for (int step = 1; const auto& measurement : measurements) {
    // Step 1: measure (zn), Step 2: update
    const quantity gain = kalman::kalman_gain(prediction_variance, measurement_variance);     // (4.12)
    const quantity estimate = kalman::state_update(prediction, measurement, gain);            // (4.18)
    const quantity estimate_variance = kalman::covariance_update(prediction_variance, gain);  // (4.17)
    // Step 3: predict (4.1, 4.3)
    prediction = estimate;
    prediction_variance = estimate_variance;
    print(step++, measurement, gain, estimate, estimate_variance, prediction, prediction_variance);
  }
}
