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

// Example 11 of "Kalman Filter from the Ground Up", section 13.7: estimating the location of a vehicle
// on the XY plane from a radar that measures its range and bearing, with an extended Kalman filter

using namespace mp_units;

void print_header()
{
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>18} | {:>69} | {:>22} | {:>26}\n", "n", "zn (r, φ)",
                                        "x̂n,n (x, ẋ, ẍ, y, ẏ, ÿ)", "Kn (x, r), (x, φ)", "Pn,n (px, pxy, py)");
}

void print(std::size_t step, const auto& measured, const auto& estimate, const auto& gain, const auto& covariance)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "{:2} | {:18:0[:N[.2f]]1[:N[.4f]]} | {:9:N[.2f]} {:10:N[.2f]} {:11:N[.2f]} {:9:N[.2f]} {:10:N[.2f]} {:11:N[.2f]} | "
    "{:5:N[.3f]} {:16:N[.2f]} | {:7:N[.2f]} {:8:N[.2f]} {:8:N[.2f]}\n",
    step, measured, get<0>(estimate), get<1>(estimate), get<2>(estimate), get<3>(estimate), get<4>(estimate),
    get<5>(estimate), get<0, 0>(gain), get<0, 1>(gain), get<0, 0>(covariance), get<0, 3>(covariance),
    get<3, 3>(covariance));
}

int main()
{
  using namespace mp_units::si::unit_symbols;
  using position = quantity_point<isq::displacement[m]>;
  using velocity = quantity<isq::velocity[m / s]>;
  using acceleration = quantity<isq::acceleration[m / s2]>;
  // the state vector (13.58): the position, the velocity, and the acceleration on the X and Y axes
  using state = kalman::vector<position, velocity, acceleration, position, velocity, acceleration>;

  // the filter parameters
  const quantity dt = 1. * s;                                // Δt
  const quantity sigma_a = isq::acceleration(0.2 * m / s2);  // σa, the random acceleration
  const quantity sigma_r = isq::distance(5. * m);            // σrm, the range error
  const quantity sigma_phi = (0.5 * deg).in(rad);            // σφm ≈ 0.0087 rad, the bearing error
  const position radar{0. * m};                              // the radar stands at the origin of both axes

  // the dynamic model is linear: the constant acceleration model of Example 9 on both axes
  const kalman::matrix axis_transition{kalman::vector{1. * one, dt, pow<2>(dt) / 2},  //
                                       kalman::vector{0. / s, 1. * one, dt},          //
                                       kalman::vector{0. / s2, 0. / s, 1. * one}};
  const kalman::matrix axis_process_noise =
    pow<2>(sigma_a) * kalman::matrix{kalman::vector{pow<4>(dt) / 4, pow<3>(dt) / 2, pow<2>(dt) / 2},  //
                                     kalman::vector{pow<3>(dt) / 2, pow<2>(dt), dt},                  //
                                     kalman::vector{pow<2>(dt) / 2, dt, 1. * one}};
  const kalman::matrix transition = kalman::block_diagonal(axis_transition, axis_transition);           // F (13.59)
  const kalman::matrix process_noise = kalman::block_diagonal(axis_process_noise, axis_process_noise);  // Q (13.62)

  // the measurement model h(x) is not linear: it gives the range (13.65) and the bearing (13.66)
  auto measurement_model = [&](const state& state_vec) {
    const quantity dx = get<0>(state_vec) - radar;
    const quantity dy = get<3>(state_vec) - radar;
    return kalman::vector{hypot(dx, dy), si::atan2(dy, dx)};
  };
  // the Jacobian of h(x) (13.69) takes the place of H in the covariance equations
  auto measurement_jacobian = [&](const state& state_vec) {
    const quantity dx = get<0>(state_vec) - radar;
    const quantity dy = get<3>(state_vec) - radar;
    const quantity range = hypot(dx, dy);
    return kalman::matrix{kalman::vector{dx / range, 0. * s, 0. * s2, dy / range, 0. * s, 0. * s2},
                          kalman::vector{-dy / pow<2>(range) * rad, 0. * (rad * s / m), 0. * (rad * s2 / m),
                                         dx / pow<2>(range) * rad, 0. * (rad * s / m), 0. * (rad * s2 / m)}};
  };
  const kalman::matrix measurement_covariance{kalman::vector{pow<2>(sigma_r), 0. * (m * rad)},  // R (13.70)
                                              kalman::vector{0. * (m * rad), pow<2>(sigma_phi)}};

  // the measurements (Table 13.2)
  const std::array measured_range = {502.55, 477.34, 457.21, 442.94, 427.27, 406.05, 400.73, 377.32, 360.27,
                                     345.93, 333.34, 328.07, 315.48, 301.41, 302.87, 304.25, 294.46, 294.29,
                                     299.38, 299.37, 300.68, 304.1,  301.96, 300.3,  301.9,  296.7,  297.07,
                                     295.29, 296.31, 300.62, 292.3,  298.11, 298.07, 298.92, 298.04};
  const std::array measured_bearing = {-0.9316, -0.8977, -0.8512, -0.8114, -0.7853, -0.7392, -0.7052, -0.6478, -0.59,
                                       -0.5183, -0.4698, -0.3952, -0.3026, -0.2445, -0.1626, -0.0937, 0.0085,  0.0856,
                                       0.1675,  0.2467,  0.329,   0.4149,  0.504,   0.5934,  0.667,   0.7537,  0.8354,
                                       0.9195,  1.0039,  1.0923,  1.1546,  1.2564,  1.3274,  1.409,   1.5011};

  // iteration zero: the initialization and the prediction
  // a rough guess of the position, about 100 m away from the vehicle, with a high uncertainty
  const state initial{position{400. * m},  0. * m / s, 0. * m / s2,
                      position{-300. * m}, 0. * m / s, 0. * m / s2};  // x̂0,0
  const kalman::matrix axis_initial_covariance{kalman::vector{500. * m2, 0. * m2 / s, 0. * m2 / s2},
                                               kalman::vector{0. * m2 / s, 500. * m2 / s2, 0. * (m2 / s3)},
                                               kalman::vector{0. * m2 / s2, 0. * (m2 / s3), 500. * (m2 / pow<4>(s))}};
  const kalman::matrix initial_covariance =
    kalman::block_diagonal(axis_initial_covariance, axis_initial_covariance);  // P0,0

  print_header();
  state prediction = kalman::state_extrapolation(initial, transition);                                           // x̂1,0
  auto prediction_covariance = kalman::covariance_extrapolation(initial_covariance, transition, process_noise);  // P1,0
  for (std::size_t step = 1; step <= measured_range.size(); ++step) {
    // Step 1: measure
    const kalman::vector measured{measured_range[step - 1] * m, measured_bearing[step - 1] * rad};  // zn

    // Step 2: update
    const kalman::matrix jacobian = measurement_jacobian(prediction);
    const auto gain = kalman::kalman_gain(prediction_covariance, jacobian, measurement_covariance);  // (13.71)
    const state estimate = kalman::state_update(prediction, measured, measurement_model, gain);      // (13.72)
    const auto estimate_covariance =
      kalman::covariance_update(prediction_covariance, gain, jacobian, measurement_covariance);  // (13.73)

    // Step 3: predict
    prediction = kalman::state_extrapolation(estimate, transition);  // (13.57)
    prediction_covariance =
      kalman::covariance_extrapolation(estimate_covariance, transition, process_noise);  // (13.60)
    print(step, measured, estimate, gain, estimate_covariance);
  }
}
