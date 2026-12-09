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
#include <mp-units/systems/isq/shared_quantities.h>
#include <mp-units/systems/isq/space_and_time.h>

// IWYU pragma: begin_exports
#include <mp-units/systems/isq/si_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

// mechanics (ISO 80000-4:2019)
// `mass_density` (item 4-2) and its `density` alias live in `shared_quantities.h`
QUANTITY_SPEC(specific_volume, inverse(mass_density));              // 4-3
QUANTITY_SPEC(relative_mass_density, mass_density / mass_density);  // 4-4
inline constexpr auto relative_density = relative_mass_density;
QUANTITY_SPEC(surface_mass_density, mass / area);  // 4-5
inline constexpr auto surface_density = surface_mass_density;
QUANTITY_SPEC(linear_mass_density, mass / length);  // 4-6
inline constexpr auto linear_density = linear_mass_density;
QUANTITY_SPEC(momentum, mass* velocity);                        // 4-8  // vector
QUANTITY_SPEC(weight, force, mass* acceleration_of_free_fall);  // 4-9.2  // vector  // differs from ISO 80000
QUANTITY_SPEC(static_friction_force, force);                    // 4-9.3  // vector
inline constexpr auto static_friction = static_friction_force;
QUANTITY_SPEC(kinetic_friction_force, force);  // 4-9.4  // vector
inline constexpr auto dynamic_friction_force = kinetic_friction_force;
QUANTITY_SPEC(rolling_resistance, force);  // 4-9.5  // vector
inline constexpr auto rolling_drag = rolling_resistance;
inline constexpr auto rolling_friction_force = rolling_resistance;
QUANTITY_SPEC(drag_force, force);                            // 4-9.6  // vector
QUANTITY_SPEC(impulse, momentum, force* time);               // 4-10  // vector
QUANTITY_SPEC(angular_momentum, position_vector* momentum);  // 4-11  // vector
QUANTITY_SPEC(moment_of_inertia, angular_momentum / angular_velocity, quantity_tensor_order::tensor);  // 4-7
QUANTITY_SPEC(moment_of_force, position_vector* force);                     // 4-12.1  // vector
QUANTITY_SPEC(torque, moment_of_force, quantity_tensor_order::scalar);      // 4-12.2
QUANTITY_SPEC(angular_impulse, angular_momentum, moment_of_force* time);    // 4-13  // vector
QUANTITY_SPEC(gauge_pressure, pressure);                                    // 4-14.2
QUANTITY_SPEC(stress, pressure, quantity_tensor_order::tensor);             // 4-15
QUANTITY_SPEC(normal_stress, stress, quantity_tensor_order::scalar);        // 4-16.1
QUANTITY_SPEC(shear_stress, stress, quantity_tensor_order::scalar);         // 4-16.2
QUANTITY_SPEC(strain, dimensionless, quantity_tensor_order::tensor);        // 4-17.1
QUANTITY_SPEC(relative_linear_strain, length / length, possibly_negative);  // 4-17.2
QUANTITY_SPEC(shear_strain, dimensionless, displacement / thickness, quantity_tensor_order::scalar);  // 4-17.3
QUANTITY_SPEC(relative_volume_strain, volume / volume, possibly_negative);                            // 4-17.4
QUANTITY_SPEC(Poisson_number, dimensionless, width / length);                                         // 4-18
QUANTITY_SPEC(modulus_of_elasticity, normal_stress, normal_stress / relative_linear_strain);          // 4-19.1
inline constexpr auto Young_modulus = modulus_of_elasticity;
QUANTITY_SPEC(modulus_of_rigidity, shear_stress, shear_stress / shear_strain);  // 4-19.2
inline constexpr auto shear_modulus = modulus_of_rigidity;
QUANTITY_SPEC(modulus_of_compression, pressure, pressure / relative_volume_strain);  // 4-19.3
inline constexpr auto bulk_modulus = modulus_of_compression;
QUANTITY_SPEC(compressibility, inverse(volume) * (volume / pressure));          // 4-20
QUANTITY_SPEC(second_axial_moment_of_area, pow<2>(radial_distance) * area);     // 4-21.1
QUANTITY_SPEC(second_polar_moment_of_area, pow<2>(radial_distance) * area);     // 4-21.2
QUANTITY_SPEC(section_modulus, second_axial_moment_of_area / radial_distance);  // 4-22
QUANTITY_SPEC(static_friction_coefficient, dimensionless, static_friction_force / force, quantity_tensor_order::scalar,
              non_negative);  // 4-23.1
inline constexpr auto static_friction_factor = static_friction_coefficient;
inline constexpr auto coefficient_of_static_friction = static_friction_coefficient;
QUANTITY_SPEC(kinetic_friction_factor, dimensionless, kinetic_friction_force / force, quantity_tensor_order::scalar,
              non_negative);  // 4-23.2
inline constexpr auto dynamic_friction_factor = kinetic_friction_factor;
QUANTITY_SPEC(rolling_resistance_factor, force / force, quantity_tensor_order::scalar);  // 4-23.3
QUANTITY_SPEC(drag_coefficient, dimensionless, drag_force / (mass_density * pow<2>(speed) * area),
              quantity_tensor_order::scalar, non_negative);  // 4-23.4
inline constexpr auto drag_factor = drag_coefficient;
QUANTITY_SPEC(dynamic_viscosity, shear_stress* length / velocity, quantity_tensor_order::scalar);  // 4-24
QUANTITY_SPEC(kinematic_viscosity, dynamic_viscosity / mass_density);                              // 4-25
QUANTITY_SPEC(surface_tension, force / length,
              quantity_tensor_order::scalar);  // 4-26  // TODO what is a correct equation here?
QUANTITY_SPEC(mechanical_power, power, force* velocity, quantity_tensor_order::scalar);      // 4-27
QUANTITY_SPEC(mechanical_work, energy, force* displacement, quantity_tensor_order::scalar);  // 4-28.4
inline constexpr auto work = mechanical_work;
QUANTITY_SPEC(mechanical_energy, mechanical_work,
              mass* pow<2>(length) / pow<2>(time));  // 4-28.3  // differs from ISO 80000
QUANTITY_SPEC(potential_energy, mechanical_energy);  // 4-28.1  // differs from ISO 80000
QUANTITY_SPEC(kinetic_energy, mechanical_energy,
              mass* pow<2>(speed), non_negative);    // 4-28.2  // differs from ISO 80000
QUANTITY_SPEC(mechanical_efficiency, mechanical_power / mechanical_power, non_negative);  // 4-29
QUANTITY_SPEC(mass_flow, mass_density* velocity);                                         // 4-30.1  // vector
QUANTITY_SPEC(mass_flow_rate, mass_flow* area, quantity_tensor_order::scalar);            // 4-30.2
QUANTITY_SPEC(mass_change_rate, mass / time);                                             // 4-30.3
QUANTITY_SPEC(volume_flow_rate, velocity* area, quantity_tensor_order::scalar);           // 4-31
QUANTITY_SPEC(action, energy* time, non_negative);                                        // 4-32

}  // namespace mp_units::isq
