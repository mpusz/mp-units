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

// Example 12 of "Kalman Filter from the Ground Up", section 13.8: estimating the angle of a pendulum
// from its horizontal position, with an extended Kalman filter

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
  // the state vector (13.74): the angle of the pendulum and its angular velocity
  using state = kalman::vector<quantity<isq::angular_measure[rad]>, quantity<isq::angular_velocity[rad / s]>>;

  // the filter parameters
  const quantity dt = 0.05 * s;                                       // Δt
  const quantity length = isq::length(0.5 * m);                       // L, the length of the string
  const quantity gravity = isq::acceleration(9.8 * m / s2);           // g
  const quantity sigma_a = isq::angular_acceleration(1. * rad / s2);  // σa, the random angular acceleration
  const quantity sigma_xm = isq::displacement(0.01 * m);              // σxm, the sensor error

  // the dynamic model f(x) (13.77): the angular acceleration of the pendulum is -(g/L) sin θ;
  // sin θ is a number, so the radian states that the result accelerates an angle
  auto dynamic_model = [&](const state& state_vec) {
    const auto& [theta, omega] = std::tie(get<0>(state_vec), get<1>(state_vec));
    return state{theta + omega * dt, omega - gravity / length * si::sin(theta) * rad * dt};
  };
  // the Jacobian of f(x) (13.78) takes the place of F in the covariance extrapolation
  auto dynamic_jacobian = [&](const state& state_vec) {
    return kalman::matrix{kalman::vector{1. * one, dt},  //
                          kalman::vector{-gravity / length * si::cos(get<0>(state_vec)) * dt, 1. * one}};
  };
  const kalman::matrix process_noise =                                                // Q (13.89)
    pow<2>(sigma_a) * kalman::matrix{kalman::vector{pow<4>(dt) / 4, pow<3>(dt) / 2},  //
                                     kalman::vector{pow<3>(dt) / 2, pow<2>(dt)}};

  // the measurement model h(x) (13.83): the sensor measures the horizontal position of the bob
  auto measurement_model = [&](const state& state_vec) { return kalman::vector{length * si::sin(get<0>(state_vec))}; };
  // the Jacobian of h(x) (13.84) takes the place of H in the covariance equations; the derivative
  // of sin θ by an angle is cos θ per radian
  auto measurement_jacobian = [&](const state& state_vec) {
    return kalman::matrix{kalman::vector{length * si::cos(get<0>(state_vec)) / rad, 0. * (m * s / rad)}};
  };
  const kalman::matrix measurement_covariance{kalman::vector{pow<2>(sigma_xm)}};  // R (13.90)

  // the measurements (Table 13.3)
  const std::array measured_position = {0.119, 0.113, 0.12, 0.101, 0.099, 0.063, 0.008, -0.017, -0.037, -0.05};

  // iteration zero: the initialization and the prediction
  // a guess of the angle, which includes an error, and no velocity, with a high uncertainty
  const state initial{(5. * deg).in(rad), 0. * rad / s};                                             // x̂0,0
  const kalman::matrix initial_covariance{kalman::vector{5. * pow<2>(rad), 0. * (pow<2>(rad) / s)},  // P0,0
                                          kalman::vector{0. * (pow<2>(rad) / s), 5. * (pow<2>(rad) / s2)}};

  print_header();
  state prediction = kalman::state_extrapolation(initial, dynamic_model);  // x̂1,0
  auto prediction_covariance =
    kalman::covariance_extrapolation(initial_covariance, dynamic_jacobian(initial), process_noise);  // P1,0
  for (std::size_t step = 1; step <= measured_position.size(); ++step) {
    // Step 1: measure
    const kalman::vector measured{isq::displacement(measured_position[step - 1] * m)};  // zn

    // Step 2: update
    const kalman::matrix jacobian = measurement_jacobian(prediction);
    const auto gain = kalman::kalman_gain(prediction_covariance, jacobian, measurement_covariance);  // (13.86)
    const state estimate = kalman::state_update(prediction, measured, measurement_model, gain);      // (13.87)
    const auto estimate_covariance =
      kalman::covariance_update(prediction_covariance, gain, jacobian, measurement_covariance);  // (13.88)

    // Step 3: predict
    prediction = kalman::state_extrapolation(estimate, dynamic_model);  // (13.75)
    prediction_covariance =
      kalman::covariance_extrapolation(estimate_covariance, dynamic_jacobian(estimate), process_noise);  // (13.79)
    print(step, get<0>(measured), estimate, gain, estimate_covariance);
  }
}
