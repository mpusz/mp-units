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
#include <mp-units/systems/si/math.h>
#include <mp-units/systems/si/unit_symbols.h>
#endif

// Example 14 of "Kalman Filter from the Ground Up", section 14.10: the pendulum of Example 12,
// with an unscented Kalman filter and the modified sigma points algorithm

using namespace mp_units;

void print_header()
{
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>8} | {:>23} | {:>28} | {:>38}\n", "n", "zn", "x̂n,n (θ, θ̇)",
                                        "Kn (θ, θ̇)", "Pn,n (pθ, pθθ̇, pθ̇)");
}

void print(std::size_t step, const auto& measured, const auto& estimate, const auto& gain, const auto& covariance)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "{:2} | {:8:N[.3f]} | {:23:0[:N[.4f]]1[:N[.4f]]} | {:11:N[.4f]} {:16:N[.4f]} | {:11:N[.5f]} {:13:N[.5f]} "
    "{:12:N[.3f]}\n",
    step, measured, estimate, get<0, 0>(gain), get<1, 0>(gain), get<0, 0>(covariance), get<0, 1>(covariance),
    get<1, 1>(covariance));
}

int main()
{
  using namespace mp_units::si::unit_symbols;
  // the state vector (14.25): the angle of the pendulum and its angular velocity
  using state = kalman::vector<quantity<isq::angular_measure[rad]>, quantity<isq::angular_velocity[rad / s]>>;

  // the filter parameters of Example 12
  const quantity dt = 0.05 * s;                                       // Δt
  const quantity length = isq::length(0.5 * m);                       // L, the length of the string
  const quantity gravity = isq::acceleration(9.8 * m / s2);           // g
  const quantity sigma_a = isq::angular_acceleration(1. * rad / s2);  // σa, the random angular acceleration
  const quantity sigma_xm = isq::displacement(0.01 * m);              // σxm, the sensor error

  // the dynamic model f(x) (14.28)
  auto dynamic_model = [&](const state& state_vec) {
    const auto& [theta, omega] = std::tie(get<0>(state_vec), get<1>(state_vec));
    return state{theta + omega * dt, omega - gravity / length * si::sin(theta) * rad * dt};
  };
  const kalman::matrix process_noise =                                                // Q (14.32)
    pow<2>(sigma_a) * kalman::matrix{kalman::vector{pow<4>(dt) / 4, pow<3>(dt) / 2},  //
                                     kalman::vector{pow<3>(dt) / 2, pow<2>(dt)}};

  // the measurement model h(x) (14.31): the horizontal position of the bob
  auto measurement_model = [&](const state& state_vec) { return kalman::vector{length * si::sin(get<0>(state_vec))}; };
  const kalman::matrix measurement_covariance{kalman::vector{pow<2>(sigma_xm)}};  // R (14.33)

  // N = 2 state variables and 2N + 1 = 5 sigma points; with α = 0.1, β = 2, and κ = 0,
  // λ = -1.98, w0 = -99 in the mean, w0 = -96.01 in the covariance, and wi = 25
  const kalman::sigma_point_weights weights = kalman::modified_weights<state::size>(0.1);  // (14.21, 14.24)

  // the measurements (Table 14.6), the same as in Example 12
  const std::array measured_position = {0.119, 0.113, 0.12, 0.101, 0.099, 0.063, 0.008, -0.017, -0.037, -0.05};

  // iteration zero: the initialization and the prediction
  const state initial{(5. * deg).in(rad), 0. * rad / s};                                             // x̂0,0
  const kalman::matrix initial_covariance{kalman::vector{5. * pow<2>(rad), 0. * (pow<2>(rad) / s)},  // P0,0
                                          kalman::vector{0. * (pow<2>(rad) / s), 5. * (pow<2>(rad) / s2)}};

  print_header();
  // the sigma points X0,0 (14.23) through the dynamic model give X1,0 (14.7)
  auto points = kalman::propagate(kalman::sigma_points(initial, initial_covariance, weights), dynamic_model);
  auto prediction = kalman::unscented_transform(points, weights, process_noise);  // x̂1,0, P1,0 (14.9)
  for (std::size_t step = 1; step <= measured_position.size(); ++step) {
    // Step 1: measure
    const kalman::vector measured{isq::displacement(measured_position[step - 1] * m)};  // zn

    // Step 2: update
    const auto measurement_points = kalman::propagate(points, measurement_model);  // Zn (14.14)
    const auto predicted_measurement =
      kalman::unscented_transform(measurement_points, weights, measurement_covariance);  // z̄n, Pzn (14.15, 14.19)
    const auto cross_covariance = kalman::cross_covariance(points, prediction.mean, measurement_points,
                                                           predicted_measurement.mean, weights);  // Pxzn (14.19)
    const auto gain = kalman::kalman_gain(cross_covariance, predicted_measurement);               // (14.18)
    const state estimate = kalman::state_update(prediction.mean, measured, predicted_measurement, gain);  // (14.16)
    const auto estimate_covariance =
      kalman::covariance_update(prediction.covariance, gain, predicted_measurement);  // (14.20)

    // Step 3: predict
    points = kalman::propagate(kalman::sigma_points(estimate, estimate_covariance, weights),
                               dynamic_model);                                 // Xn+1,n (14.23, 14.7)
    prediction = kalman::unscented_transform(points, weights, process_noise);  // (14.9)
    print(step, get<0>(measured), estimate, gain, estimate_covariance);
  }
}
