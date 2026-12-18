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
#include <string>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/math.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si/unit_symbols.h>
#endif

// Example 4 of "Kalman Filter from the Ground Up", section 3.4: tracking an accelerating aircraft
// with the α-β-γ filter (also at https://www.kalmanfilter.net/alphabeta.html#ex4)

using namespace mp_units;

template<QuantityPoint P, Quantity V, Quantity A>
struct state {
  P position;      // x̂
  V velocity;      // ẋ̂
  A acceleration;  // ẍ̂
};

void print_header(const auto& initial)
{
  std::cout << MP_UNITS_STD_FMT::format("Initial: {} {} {}\n", initial.position, initial.velocity,
                                        initial.acceleration);
  std::cout << MP_UNITS_STD_FMT::format("{:>2} | {:>8} | {:>35} | {:>35}\n", "N", "Measured", "Curr. Estimate",
                                        "Next Estimate");
}

std::string to_text(const auto& estimate)
{
  return MP_UNITS_STD_FMT::format("{::N[.2f]} {::N[.2f]} {::N[.2f]}", estimate.position, estimate.velocity,
                                  estimate.acceleration);
}

void print(int step, QuantityPoint auto measured, const auto& estimate, const auto& prediction)
{
  std::cout << MP_UNITS_STD_FMT::format("{:2} | {:8} | {:>35} | {:>35}\n", step, measured, to_text(estimate),
                                        to_text(prediction));
}

int main()
{
  using namespace mp_units::si::unit_symbols;
  using qp = quantity_point<isq::displacement[m]>;
  using aircraft = state<qp, quantity<isq::velocity[m / s]>, quantity<isq::acceleration[m / s2]>>;

  const quantity interval = 5. * s;                             // Δt
  const quantity alpha_gain = 0.5 * one;                        // α
  const quantity beta_gain = 0.4 * one;                         // β
  const quantity gamma_gain = 0.1 * one;                        // γ
  const aircraft initial{qp{30 * km}, 50 * m / s, 0 * m / s2};  // x̂0,0, ẋ̂0,0, ẍ̂0,0
  const std::array measurements = {qp{30'221 * m}, qp{30'453 * m}, qp{30'906 * m}, qp{30'999 * m}, qp{31'368 * m},
                                   qp{31'978 * m}, qp{32'526 * m}, qp{33'379 * m}, qp{34'698 * m}, qp{36'275 * m}};

  // State Extrapolation Equations for constant acceleration (3.11)
  auto extrapolate = [&](const aircraft& estimate) {
    return aircraft{estimate.position + estimate.velocity * interval + estimate.acceleration * pow<2>(interval) / 2,
                    estimate.velocity + estimate.acceleration * interval,  //
                    estimate.acceleration};
  };

  print_header(initial);
  aircraft prediction = extrapolate(initial);
  for (int step = 1; const auto& measurement : measurements) {
    // Step 1: measure (zn), Step 2: State Update Equations (3.12)
    const quantity residual = measurement - prediction.position;  // zn - x̂n,n-1
    const aircraft estimate{kalman::state_update(prediction.position, measurement, alpha_gain),
                            prediction.velocity + beta_gain * residual / interval,
                            prediction.acceleration + gamma_gain * residual / (pow<2>(interval) / 2)};
    // Step 3: predict
    prediction = extrapolate(estimate);
    print(step++, measurement, estimate, prediction);
  }
}
