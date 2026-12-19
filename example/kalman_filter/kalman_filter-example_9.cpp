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
#include <cstddef>
#include <iostream>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/math.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si/unit_symbols.h>
#endif

// Example 9 of "Kalman Filter from the Ground Up", section 9.1: estimating the location of a vehicle
// on the XY plane from a position sensor (also at https://www.kalmanfilter.net/multiExamples.html#ex9)

using namespace mp_units;

void print_header()
{
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>19} | {:>49} | {:>24} | {:>22}\n", "n", "zn (x, y)",
                                        "x̂n,n (x, ẋ, ẍ, y, ẏ, ÿ)", "Kn (x, ẋ, ẍ)", "Pn,n (px, pẋ, pẍ)");
}

void print(std::size_t step, const auto& measured, const auto& estimate, const auto& gain, const auto& covariance)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "{:2} | {:19:0[:N[.2f]]1[:N[.2f]]} | {:9:N[.2f]} {:9:N[.2f]} {:9:N[.2f]} {:9:N[.2f]} {:4:N[.2f]} {:4:N[.2f]} | "
    "{:6:N[.4f]} {:7:N[.4f]} {:9:N[.4f]} | {:6:N[.1f]} {:7:N[.1f]} {:7:N[.1f]}\n",
    step, measured, get<0>(estimate), get<1>(estimate), get<2>(estimate), get<3>(estimate), get<4>(estimate),
    get<5>(estimate), get<0, 0>(gain), get<1, 0>(gain), get<2, 0>(gain), get<0, 0>(covariance), get<1, 1>(covariance),
    get<2, 2>(covariance));
}

int main()
{
  using namespace mp_units::si::unit_symbols;
  using position = quantity_point<isq::displacement[m]>;
  using velocity = quantity<isq::velocity[m / s]>;
  using acceleration = quantity<isq::acceleration[m / s2]>;
  // the state vector (9.3): the position, the velocity, and the acceleration on the X and Y axes
  using state = kalman::vector<position, velocity, acceleration, position, velocity, acceleration>;

  // the filter parameters
  const quantity dt = 1. * s;                                // Δt
  const quantity sigma_a = isq::acceleration(0.2 * m / s2);  // σa, the random acceleration
  const quantity sigma_m = isq::displacement(3. * m);        // σxm = σym, the sensor error

  // the same constant acceleration model on both axes
  const kalman::matrix axis_transition{kalman::vector{1. * one, dt, pow<2>(dt) / 2},  //
                                       kalman::vector{0. / s, 1. * one, dt},          //
                                       kalman::vector{0. / s2, 0. / s, 1. * one}};
  const kalman::matrix axis_process_noise =
    pow<2>(sigma_a) * kalman::matrix{kalman::vector{pow<4>(dt) / 4, pow<3>(dt) / 2, pow<2>(dt) / 2},  //
                                     kalman::vector{pow<3>(dt) / 2, pow<2>(dt), dt},                  //
                                     kalman::vector{pow<2>(dt) / 2, dt, 1. * one}};
  const kalman::matrix transition = kalman::block_diagonal(axis_transition, axis_transition);           // F (9.4)
  const kalman::matrix process_noise = kalman::block_diagonal(axis_process_noise, axis_process_noise);  // Q (9.10)

  // H (9.17): the sensor measures the position on both axes
  const kalman::matrix observation{kalman::vector{1. * one, 0. * s, 0. * s2, 0. * one, 0. * s, 0. * s2},
                                   kalman::vector{0. * one, 0. * s, 0. * s2, 1. * one, 0. * s, 0. * s2}};
  const kalman::matrix measurement_covariance{kalman::vector{pow<2>(sigma_m), 0. * m2},  // R (9.19)
                                              kalman::vector{0. * m2, pow<2>(sigma_m)}};

  // the measurements (Table 9.1)
  const std::array measured_x = {301.5,  298.23, 297.83, 300.42, 301.94, 299.5,  305.98, 301.25, 299.73,
                                 299.2,  298.62, 301.84, 299.6,  295.3,  299.3,  301.95, 296.3,  295.11,
                                 295.12, 289.9,  283.51, 276.42, 264.22, 250.25, 236.66, 217.47, 199.75,
                                 179.7,  160.,   140.92, 113.53, 93.68,  69.71,  45.93,  20.87};
  const std::array measured_y = {-401.46, -375.44, -346.15, -320.2, -300.08, -274.12, -253.45, -226.4, -200.65,
                                 -171.62, -152.11, -125.19, -93.4,  -74.79,  -49.12,  -28.73,  2.99,   25.65,
                                 49.86,   72.87,   96.34,   120.4,  144.69,  168.06,  184.99,  205.11, 221.82,
                                 238.3,   253.02,  267.19,  270.71, 285.86,  288.48,  292.9,   298.77};

  // iteration zero: the initialization and the prediction
  // we know nothing about the vehicle, so we start from zeros with a high uncertainty
  const state initial{position{0. * m}, 0. * m / s, 0. * m / s2, position{0. * m}, 0. * m / s, 0. * m / s2};  // x̂0,0
  const kalman::matrix axis_initial_covariance{kalman::vector{500. * m2, 0. * m2 / s, 0. * m2 / s2},
                                               kalman::vector{0. * m2 / s, 500. * m2 / s2, 0. * (m2 / s3)},
                                               kalman::vector{0. * m2 / s2, 0. * (m2 / s3), 500. * (m2 / pow<4>(s))}};
  const kalman::matrix initial_covariance =
    kalman::block_diagonal(axis_initial_covariance, axis_initial_covariance);  // P0,0

  print_header();
  state prediction = kalman::state_extrapolation(initial, transition);                                           // x̂1,0
  auto prediction_covariance = kalman::covariance_extrapolation(initial_covariance, transition, process_noise);  // P1,0
  for (std::size_t step = 1; step <= measured_x.size(); ++step) {
    // Step 1: measure
    const kalman::vector measured{position{measured_x[step - 1] * m}, position{measured_y[step - 1] * m}};  // zn

    // Step 2: update
    const auto gain = kalman::kalman_gain(prediction_covariance, observation, measurement_covariance);  // (9.21)
    const state estimate = kalman::state_update(prediction, measured, observation, gain);               // (9.23)
    const auto estimate_covariance =
      kalman::covariance_update(prediction_covariance, gain, observation, measurement_covariance);  // (9.24)

    // Step 3: predict
    prediction = kalman::state_extrapolation(estimate, transition);                                            // (9.2)
    prediction_covariance = kalman::covariance_extrapolation(estimate_covariance, transition, process_noise);  // (9.12)
    print(step, measured, estimate, gain, estimate_covariance);
  }
}
