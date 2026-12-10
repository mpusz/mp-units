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

// IWYU pragma: begin_exports
#include <mp-units/systems/isq/si_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

// space and time (ISO 80000-3:2019)

// WORKAROUND for V2: altitude and depth are signed vertical coordinates (position above/below
// a reference plane), while height is the unsigned magnitude. The correct V3 hierarchy would be
// length -> height -> point_for<height> {altitude, depth}, but V2 lacks point_for<>.
// To avoid special-case overrides and enable implicit height->altitude conversions in affine
// space operations, we temporarily reverse the hierarchy: altitude and depth are children of
// length (signed coordinates), and height is a child of altitude (explicitly non-negative).
// This will be corrected in V3 when point_for<> becomes available.
QUANTITY_SPEC(altitude, length, possibly_negative);  // 3-1.3  // a signed vertical coordinate
// ISO 80000-3 item 3-1.3 gives height, depth, and altitude one definition and leaves the sign to
// convention. The library counts an altitude upwards and a depth downwards, so a depth is the
// opposite of an altitude.
QUANTITY_SPEC(depth, length, possibly_negative, opposite_of<altitude>);  // 3-1.3
QUANTITY_SPEC(height, altitude,
              non_negative);  // 3-1.3  // unsigned magnitude; child of altitude for implicit conversion

QUANTITY_SPEC(thickness, width);                                                // 3-1.4
QUANTITY_SPEC(diameter, width);                                                 // 3-1.5
QUANTITY_SPEC(distance, path_length);                                           // 3-1.8
QUANTITY_SPEC(radial_distance, distance);                                       // 3-1.9
QUANTITY_SPEC(displacement, length, quantity_tensor_order::vector);             // 3-1.11
QUANTITY_SPEC(position_vector, displacement);                                   // 3-1.10
QUANTITY_SPEC(radius_of_curvature, radius);                                     // 3-1.12
QUANTITY_SPEC(curvature, inverse(radius_of_curvature));                         // 3-2
QUANTITY_SPEC(volume, pow<3>(length));                                          // 3-4
QUANTITY_SPEC(rotational_displacement, angular_measure, path_length / radius);  // 3-6
inline constexpr auto angular_displacement = rotational_displacement;
QUANTITY_SPEC(phase_angle, angular_measure);              // 3-7
QUANTITY_SPEC(speed, length / time);                      // 3-10.2  // differs from ISO 80000
QUANTITY_SPEC(velocity, speed, displacement / duration);  // 3-10.1  // vector  // differs from ISO 80000
QUANTITY_SPEC(acceleration, velocity / duration);         // 3-11  // vector
QUANTITY_SPEC(acceleration_of_free_fall, acceleration);   // not in ISO 80000
QUANTITY_SPEC(angular_velocity, angular_displacement / duration, quantity_tensor_order::vector);  // 3-12
QUANTITY_SPEC(angular_acceleration, angular_velocity / duration);                                 // 3-13
QUANTITY_SPEC(time_constant, duration);                                                           // 3-15
QUANTITY_SPEC(rotation, dimensionless);                                                           // 3-16
QUANTITY_SPEC(rotational_frequency, rotation / duration);                                         // 3-17.2
QUANTITY_SPEC(angular_frequency, phase_angle* frequency);  // 3-18  // ω = 2π f (ISO 80000-3 defines it as dφ/dt)
QUANTITY_SPEC(wavelength, length);                         // 3-19
QUANTITY_SPEC(repetency, inverse(wavelength));             // 3-20
inline constexpr auto wavenumber = repetency;
QUANTITY_SPEC(angular_repetency, phase_angle / wavelength, non_negative);  // 3-22  // k = 2π/λ, like angular_frequency
inline constexpr auto angular_wavenumber = angular_repetency;
// ISO 80000-3 defines the wave vector twice (item 3-21 roots it in repetency, item 3-22 in angular
// repetency). ISO 80000-12 item 12-9.1 and the relation k = p/ħ side with 3-22, so we root it there.
QUANTITY_SPEC(wave_vector, angular_repetency, quantity_tensor_order::vector);            // 3-21
QUANTITY_SPEC(phase_speed, speed, angular_frequency / angular_repetency, non_negative);  // 3-23.1
QUANTITY_SPEC(group_speed, speed,
              angular_frequency / angular_repetency);  // 3-23.2  // ISO: dω/dk, negative in backward-wave media
// δ is the inverse of the time constant of an exponentially varying quantity (ISO 80000-3, 3-24), negative
// for a growing one such as a self-excited oscillation. ISO describes the time constant itself (3-15) for a
// decaying quantity, so it stays non-negative.
QUANTITY_SPEC(damping_coefficient, inverse(time_constant), possibly_negative);              // 3-24
QUANTITY_SPEC(logarithmic_decrement, dimensionless, damping_coefficient* period_duration);  // 3-25
// γ = α + iβ (3-26.3), with α the attenuation and β the phase coefficient of a plane wave
QUANTITY_SPEC(propagation_coefficient, inverse(length), quantity_field::complex);                            // 3-26.3
QUANTITY_SPEC(attenuation, propagation_coefficient, inverse(distance), quantity_field::real, non_negative);  // 3-26.1
inline constexpr auto extinction = attenuation;
QUANTITY_SPEC(phase_coefficient, propagation_coefficient, phase_angle / path_length, quantity_field::real);  // 3-26.2

}  // namespace mp_units::isq
