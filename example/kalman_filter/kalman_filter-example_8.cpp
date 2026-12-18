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
#include <mp-units/framework/quantity_point.h>
#include <mp-units/math.h>
#include <mp-units/systems/isq/thermodynamics.h>
#include <mp-units/systems/si.h>
#endif

// Example 8 of "Kalman Filter from the Ground Up", section 5.4: estimating the temperature of
// a heating liquid with a higher process noise (also at https://www.kalmanfilter.net/kalman1d_pn.html#ex8)

using namespace mp_units;

void print_header(QuantityPoint auto initial, Quantity auto variance)
{
  std::cout << MP_UNITS_STD_FMT::format("Initial: {} {}\n", initial, variance);
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>10} | {:>7} | {:>22} | {:>22}\n", "N", "Measured", "Gain",
                                        "Curr. Estimate", "Next Estimate");
}

void print(int step, const auto& measured, const auto& gain, const auto& estimate, const auto& estimate_variance,
           const auto& prediction, const auto& prediction_variance)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "{:2} | {:10} | {:7:N[.4f]} | {:10:N[.3f]} {:11:N[.4f]} | {:10:N[.3f]} {:11:N[.4f]}\n", step, measured, gain,
    estimate, estimate_variance, prediction, prediction_variance);
}

int main()
{
  using namespace mp_units::si::unit_symbols;

  const quantity_point initial = point<deg_C>(10.);                    // x̂0,0, a guess
  const quantity initial_variance = pow<2>(delta<deg_C>(100.));        // p0,0 = σ², σ = 100 °C
  const quantity process_noise_variance = delta<pow<2>(deg_C)>(0.15);  // q
  const quantity measurement_variance = pow<2>(delta<deg_C>(0.1));     // rn = σ², σ = 0.1 °C
  const std::array measurements = {
    point<deg_C>(50.486), point<deg_C>(50.963), point<deg_C>(51.597), point<deg_C>(52.001), point<deg_C>(52.518),
    point<deg_C>(53.05),  point<deg_C>(53.438), point<deg_C>(53.858), point<deg_C>(54.465), point<deg_C>(55.114)};

  print_header(initial, initial_variance);
  // the dynamic model: a constant temperature, x̂1,0 = x̂0,0 (4.1), p1,0 = p0,0 + q (5.1); the higher q
  // makes the filter trust the measurements more, which reduces the lag of Example 7
  quantity_point prediction = initial;
  quantity prediction_variance = kalman::covariance_extrapolation(initial_variance, process_noise_variance);
  for (int step = 1; const auto& measurement : measurements) {
    // Step 1: measure (zn), Step 2: update
    const quantity gain = kalman::kalman_gain(prediction_variance, measurement_variance);     // (4.12)
    const quantity_point estimate = kalman::state_update(prediction, measurement, gain);      // (4.18)
    const quantity estimate_variance = kalman::covariance_update(prediction_variance, gain);  // (4.17)
    // Step 3: predict (4.1, 5.1)
    prediction = estimate;
    prediction_variance = kalman::covariance_extrapolation(estimate_variance, process_noise_variance);
    print(step++, measurement, gain, estimate, estimate_variance, prediction, prediction_variance);
  }
}
