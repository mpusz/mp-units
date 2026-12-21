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

#pragma once

#include <mp-units/bits/module_macros.h>
#include <mp-units/systems/isq/mechanics.h>
#include <mp-units/systems/isq/shared_quantities.h>
#include <mp-units/systems/isq/si_quantities.h>
#include <mp-units/systems/isq/space_and_time.h>


// IWYU pragma: begin_exports
#include <mp-units/systems/isq/base_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

// acoustics (ISO 80000-8:2020)

QUANTITY_SPEC(static_pressure, pressure);                                                      // 8-2.1
QUANTITY_SPEC(sound_pressure, pressure);                                                       // 8-2.2
QUANTITY_SPEC(sound_particle_displacement, displacement);                                      // 8-3
QUANTITY_SPEC(sound_particle_velocity, velocity, sound_particle_displacement / duration);      // 8-4
QUANTITY_SPEC(sound_particle_acceleration, acceleration, sound_particle_velocity / duration);  // 8-5
QUANTITY_SPEC(volume_velocity, volume_flow_rate, sound_particle_velocity* area, quantity_tensor_order::scalar);  // 8-6
QUANTITY_SPEC(sound_energy_density, energy_density, non_negative);                                               // 8-7
QUANTITY_SPEC(sound_energy, energy, sound_energy_density* volume, non_negative);                                 // 8-8
QUANTITY_SPEC(sound_intensity, sound_pressure* sound_particle_velocity);                                         // 8-10
QUANTITY_SPEC(sound_power, power, sound_intensity* area, quantity_tensor_order::scalar);                         // 8-9
QUANTITY_SPEC(sound_exposure, pow<2>(sound_pressure) * duration);                                                // 8-11
QUANTITY_SPEC(characteristic_impedance_of_a_medium, sound_pressure / sound_particle_velocity,
              quantity_tensor_order::scalar, non_negative);                         // 8-12
QUANTITY_SPEC(acoustic_impedance, sound_pressure / volume_velocity, non_negative);  // 8-13
QUANTITY_SPEC(reverberation_time, duration);                                        // 8-17

}  // namespace mp_units::isq
