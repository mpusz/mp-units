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

// Example 10 of "Kalman Filter from the Ground Up", section 9.2: estimating the altitude of a rocket
// from an altimeter, with an accelerometer as the control input
// (also at https://www.kalmanfilter.net/multiExamples.html#ex10)

using namespace mp_units;

// The rocket climbs vertically, so its velocity and acceleration are rates of its altitude.
inline constexpr auto vertical_velocity = isq::altitude / isq::duration;
inline constexpr auto vertical_acceleration = vertical_velocity / isq::duration;

void print_header()
{
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>8} | {:>11} | {:>21} | {:>15} | {:>33}\n", "n", "zn", "an", "x̂n,n",
                                        "Kn", "Pn,n (px, pxv, pv)");
}

void print(std::size_t step, const auto& measured, const auto& acceleration, const auto& estimate, const auto& gain,
           const auto& covariance)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "{:2} | {:8} | {:11} | {:21:0[:N[.2f]]1[:N[.2f]]} | {:4:N[.2f]} {:10:N[.3f]} | {:9:N[.1f]} {:11:N[.1f]} "
    "{:11:N[.1f]}\n",
    step, measured, acceleration, estimate, get<0, 0>(gain), get<1, 0>(gain), get<0, 0>(covariance),
    get<0, 1>(covariance), get<1, 1>(covariance));
}

int main()
{
  using namespace mp_units::si::unit_symbols;
  using altitude = quantity_point<isq::altitude[m]>;
  using state = kalman::vector<altitude, quantity<vertical_velocity[m / s]>>;

  // the filter parameters
  const quantity dt = 0.25 * s;                                   // Δt
  const quantity gravity = vertical_acceleration(-9.8 * m / s2);  // g (9.25)
  const quantity epsilon = vertical_acceleration(0.1 * m / s2);   // ϵ, the accelerometer error
  const quantity sigma_xm = isq::altitude(20. * m);               // σxm, the altimeter error

  const kalman::matrix transition{kalman::vector{1. * one, dt},  // F (9.29)
                                  kalman::vector{0. / s, 1. * one}};
  const kalman::vector control{pow<2>(dt) / 2, dt};                                   // G (9.30)
  const kalman::matrix process_noise =                                                // Q (9.35)
    pow<2>(epsilon) * kalman::matrix{kalman::vector{pow<4>(dt) / 4, pow<3>(dt) / 2},  //
                                     kalman::vector{pow<3>(dt) / 2, pow<2>(dt)}};
  const kalman::matrix observation{kalman::vector{1. * one, 0. * s}};  // H (9.41): the altimeter measures the altitude
  const kalman::matrix measurement_covariance{kalman::vector{pow<2>(sigma_xm)}};  // R (9.42)

  // the measurements: the altitude hn and the acceleration an (Table 9.2)
  const std::array measured_altitude = {6.43,   1.3,    39.43,  45.89,  41.44,  48.7,   78.06,  80.08,  61.77,  75.15,
                                        110.39, 127.83, 158.75, 156.55, 213.32, 229.82, 262.8,  297.57, 335.69, 367.92,
                                        377.19, 411.18, 460.7,  468.39, 553.9,  583.97, 655.15, 723.09, 736.85, 787.22};
  const std::array measured_acceleration = {39.81, 39.67, 39.81, 39.84, 40.05, 39.85, 39.78, 39.65, 39.67, 39.78,
                                            39.59, 39.87, 39.85, 39.59, 39.84, 39.9,  39.63, 39.59, 39.76, 39.79,
                                            39.73, 39.93, 39.83, 39.85, 39.94, 39.86, 39.76, 39.86, 39.74, 39.94};

  // iteration zero: the initialization and the prediction
  const state initial{altitude{0. * m}, 0. * m / s};                                       // x̂0,0
  const kalman::matrix initial_covariance{kalman::vector{500. * m2, 0. * m2 / s},          // P0,0
                                          kalman::vector{0. * m2 / s, 500. * (m2 / s2)}};  //
  const quantity initial_input = vertical_acceleration(0. * m / s2);                       // u0

  print_header();
  state prediction = kalman::state_extrapolation(initial, transition, control, initial_input);                   // x̂1,0
  auto prediction_covariance = kalman::covariance_extrapolation(initial_covariance, transition, process_noise);  // P1,0
  for (std::size_t step = 1; step <= measured_altitude.size(); ++step) {
    // Step 1: measure
    const kalman::vector measured{altitude{measured_altitude[step - 1] * m}};                       // zn
    const quantity acceleration = vertical_acceleration(measured_acceleration[step - 1] * m / s2);  // an

    // Step 2: update
    const auto gain = kalman::kalman_gain(prediction_covariance, observation, measurement_covariance);  // (9.44)
    const state estimate = kalman::state_update(prediction, measured, observation, gain);               // (9.46)
    const auto estimate_covariance =
      kalman::covariance_update(prediction_covariance, gain, observation, measurement_covariance);  // (9.47)

    // Step 3: predict, with the control input un = an + g (9.31)
    prediction = kalman::state_extrapolation(estimate, transition, control, acceleration + gravity);
    prediction_covariance = kalman::covariance_extrapolation(estimate_covariance, transition, process_noise);  // (9.36)
    print(step, get<0>(measured), acceleration, estimate, gain, estimate_covariance);
  }
}
