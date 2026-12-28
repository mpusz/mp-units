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
#include <mp-units/systems/isq/electromagnetism.h>
#include <mp-units/systems/isq/mechanics.h>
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

// nucleon numbers, rest mass, and atomic and nuclear scales (ISO 80000-10:2019, items 10-1.1 to 10-23.2)
// a nucleon number doesn't mix with other counts; protons and neutrons are both nucleons, so A = Z + N
QUANTITY_SPEC(nucleon_number, number_of_entities, strict_kind);  // 10-1.3
inline constexpr auto mass_number = nucleon_number;
QUANTITY_SPEC(atomic_number, nucleon_number);  // 10-1.1
inline constexpr auto proton_number = atomic_number;
QUANTITY_SPEC(neutron_number, nucleon_number);  // 10-1.2
// ISO 80000-4 has no relativistic mass, so the mass of a particle at rest is its mass
inline constexpr auto rest_mass = mass;  // 10-2
inline constexpr auto proper_mass = mass;
QUANTITY_SPEC(rest_energy, energy, mass* pow<2>(speed_of_light_in_vacuum), non_negative);  // 10-3
QUANTITY_SPEC(atomic_mass, mass);                                                          // 10-4.1
QUANTITY_SPEC(nuclidic_mass, mass);                                                        // 10-4.2
QUANTITY_SPEC(unified_atomic_mass_constant, mass);                                         // 10-4.3
QUANTITY_SPEC(charge_number, dimensionless, electric_charge / elementary_charge);          // 10-5.2
inline constexpr auto ionization_number = charge_number;
QUANTITY_SPEC(Bohr_radius, radius);          // 10-6
QUANTITY_SPEC(Rydberg_constant, repetency);  // 10-7
QUANTITY_SPEC(Hartree_energy, energy, pow<2>(elementary_charge) / (electric_constant * Bohr_radius),
              non_negative);  // 10-8
// item 10-9.1 (magnetic moment) is `magnetic_moment` of IEC 80000-6 item 6-23
QUANTITY_SPEC(Bohr_magneton, magnetic_moment, quantity_tensor_order::scalar, non_negative);     // 10-9.2
QUANTITY_SPEC(nuclear_magneton, magnetic_moment, quantity_tensor_order::scalar, non_negative);  // 10-9.3
QUANTITY_SPEC(spin, angular_momentum);                                                          // 10-10
QUANTITY_SPEC(total_angular_momentum, angular_momentum);                                        // 10-11
QUANTITY_SPEC(gyromagnetic_ratio, magnetic_moment / angular_momentum,
              quantity_tensor_order::scalar);  // 10-12.1
inline constexpr auto magnetogyric_ratio = gyromagnetic_ratio;
inline constexpr auto gyromagnetic_coefficient = gyromagnetic_ratio;
QUANTITY_SPEC(gyromagnetic_ratio_of_the_electron, gyromagnetic_ratio);  // 10-12.2
inline constexpr auto magnetogyric_ratio_of_the_electron = gyromagnetic_ratio_of_the_electron;
inline constexpr auto gyromagnetic_coefficient_of_the_electron = gyromagnetic_ratio_of_the_electron;
QUANTITY_SPEC(Larmor_angular_frequency, angular_frequency, non_negative);  // 10-15.1
QUANTITY_SPEC(Larmor_frequency, frequency, Larmor_angular_frequency / phase_angle,
              non_negative);                                             // 10-15.2
QUANTITY_SPEC(nuclear_precession_angular_frequency, angular_frequency);  // 10-15.3
QUANTITY_SPEC(cyclotron_angular_frequency, angular_frequency);           // 10-16
QUANTITY_SPEC(gyroradius, radius, mass* speed / (electric_charge * magnetic_flux_density),
              quantity_tensor_order::scalar, non_negative);  // 10-17
inline constexpr auto Larmor_radius = gyroradius;
QUANTITY_SPEC(nuclear_radius, radius);  // 10-19.1
QUANTITY_SPEC(electron_radius, radius, pow<2>(elementary_charge) / (electric_constant * rest_energy),
              non_negative);                                                                     // 10-19.2
QUANTITY_SPEC(Compton_wavelength, wavelength);                                                   // 10-20
QUANTITY_SPEC(mass_excess, mass, possibly_negative);                                             // 10-21.1
QUANTITY_SPEC(mass_defect, mass);                                                                // 10-21.2
QUANTITY_SPEC(relative_mass_excess, dimensionless, mass_excess / unified_atomic_mass_constant);  // 10-22.1
QUANTITY_SPEC(relative_mass_defect, dimensionless, mass_defect / unified_atomic_mass_constant,
              non_negative);                                                                          // 10-22.2
QUANTITY_SPEC(packing_fraction, dimensionless, relative_mass_excess / nucleon_number);                // 10-23.1
QUANTITY_SPEC(binding_fraction, dimensionless, relative_mass_defect / nucleon_number, non_negative);  // 10-23.2

// radioactivity (ISO 80000-10:2019, items 10-24 to 10-35)
QUANTITY_SPEC(decay_constant, inverse(duration));  // 10-24
inline constexpr auto disintegration_constant = decay_constant;
QUANTITY_SPEC(mean_duration_of_life, duration, inverse(decay_constant));  // 10-25
inline constexpr auto mean_life_time = mean_duration_of_life;
QUANTITY_SPEC(level_width, energy, non_negative);   // 10-26
QUANTITY_SPEC(specific_activity, activity / mass);  // 10-28
inline constexpr auto massic_activity = specific_activity;
QUANTITY_SPEC(activity_density, activity / volume);  // 10-29
inline constexpr auto volumic_activity = activity_density;
inline constexpr auto activity_concentration = activity_density;
QUANTITY_SPEC(surface_activity_density, activity / area);                // 10-30
QUANTITY_SPEC(half_life, duration);                                      // 10-31
QUANTITY_SPEC(alpha_disintegration_energy, kinetic_energy);              // 10-32
QUANTITY_SPEC(maximum_beta_particle_energy, kinetic_energy);             // 10-33
QUANTITY_SPEC(beta_disintegration_energy, energy, non_negative);         // 10-34
QUANTITY_SPEC(internal_conversion_factor, dimensionless, non_negative);  // 10-35

// reaction energy and cross sections (ISO 80000-10:2019, items 10-37.1 to 10-41)
QUANTITY_SPEC(reaction_energy, energy);                                                         // 10-37.1
QUANTITY_SPEC(resonance_energy, kinetic_energy);                                                // 10-37.2
QUANTITY_SPEC(cross_section, area, strict_kind);                                                // 10-38.1
QUANTITY_SPEC(total_cross_section, cross_section);                                              // 10-38.2
QUANTITY_SPEC(direction_distribution_of_cross_section, cross_section / solid_angular_measure);  // 10-39
QUANTITY_SPEC(energy_distribution_of_cross_section, cross_section / energy, non_negative);      // 10-40
QUANTITY_SPEC(direction_and_energy_distribution_of_cross_section, cross_section / (solid_angular_measure * energy),
              non_negative);  // 10-41
// item 10-49 (linear attenuation coefficient) is `linear_attenuation_coefficient` of ISO 80000-7 item 7-35.1
// item 10-50 (mass attenuation coefficient) is `mass_attenuation_coefficient` of ISO 80000-7 item 7-36.1

// stopping power, ionization, and mobility (ISO 80000-10:2019, items 10-53 to 10-61)
QUANTITY_SPEC(half_value_thickness, thickness);                               // 10-53
QUANTITY_SPEC(total_linear_stopping_power, energy / distance, non_negative);  // 10-54
inline constexpr auto linear_stopping_power = total_linear_stopping_power;
QUANTITY_SPEC(total_mass_stopping_power, total_linear_stopping_power / mass_density);  // 10-55
inline constexpr auto mass_stopping_power = total_mass_stopping_power;
QUANTITY_SPEC(mean_linear_range, path_length);                                                        // 10-56
QUANTITY_SPEC(mean_mass_range, mean_linear_range* mass_density);                                      // 10-57
QUANTITY_SPEC(linear_ionization, electric_charge / (elementary_charge * path_length), non_negative);  // 10-58
QUANTITY_SPEC(total_ionization, dimensionless, electric_charge / elementary_charge, non_negative);    // 10-59
QUANTITY_SPEC(average_energy_loss_per_elementary_charge_produced, energy, kinetic_energy / total_ionization,
              non_negative);                                                                            // 10-60
QUANTITY_SPEC(mobility, speed / electric_field_strength, quantity_tensor_order::scalar, non_negative);  // 10-61

// neutron multiplication in a reactor (ISO 80000-10:2019, items 10-68 to 10-79)
QUANTITY_SPEC(resonance_escape_probability, dimensionless, non_negative);  // 10-68
// item 10-71 (mean free path) is `mean_free_path` of ISO 80000-9 item 9-38
QUANTITY_SPEC(slowing_down_area, area);  // 10-72.1
QUANTITY_SPEC(diffusion_area, area);     // 10-72.2
// ISO 80000-10 defines the migration area as the sum of the slowing-down and diffusion areas; a recipe
// can't express the sum, so it takes only the area parent
QUANTITY_SPEC(migration_area, area);                                       // 10-72.3
QUANTITY_SPEC(slowing_down_length, length, pow<1, 2>(slowing_down_area));  // 10-73.1
QUANTITY_SPEC(diffusion_length, length, pow<1, 2>(diffusion_area));        // 10-73.2
QUANTITY_SPEC(migration_length, length, pow<1, 2>(migration_area));        // 10-73.3
QUANTITY_SPEC(neutron_yield_per_fission, dimensionless, non_negative);     // 10-74.1
QUANTITY_SPEC(neutron_yield_per_absorption, dimensionless, non_negative);  // 10-74.2
QUANTITY_SPEC(fast_fission_factor, dimensionless, non_negative);           // 10-75
QUANTITY_SPEC(thermal_utilization_factor, dimensionless, non_negative);    // 10-76
QUANTITY_SPEC(non_leakage_probability, dimensionless, non_negative);       // 10-77
QUANTITY_SPEC(multiplication_factor, dimensionless, non_negative);         // 10-78.1
// the four-factor formula (10-74.2, 10-75, 10-68, and 10-76) holds only for a thermal reactor, so it is
// not a defining equation of the infinite multiplication factor
QUANTITY_SPEC(infinite_multiplication_factor, multiplication_factor);  // 10-78.2
QUANTITY_SPEC(reactor_time_constant, time_constant);                   // 10-79

// ionizing radiation (ISO 80000-10:2019, items 10-80.1 to 10-89)
// Kerma is defined from the mean sum of the initial kinetic energies of the liberated
// charged particles, which ISO 80000-10 doesn't list as a quantity of its own
QUANTITY_SPEC(energy_imparted, energy);                                                        // 10-80.1
QUANTITY_SPEC(mean_energy_imparted, energy_imparted);                                          // 10-80.2
QUANTITY_SPEC(specific_energy_imparted, absorbed_dose, energy_imparted / mass, non_negative);  // 10-81.2
QUANTITY_SPEC(dose_equivalent_rate, dose_equivalent / time);                                   // 10-83.2
QUANTITY_SPEC(absorbed_dose_rate, absorbed_dose / time);                                       // 10-84
QUANTITY_SPEC(kerma, absorbed_dose);                                                           // 10-86.1
QUANTITY_SPEC(kerma_rate, absorbed_dose_rate, kerma / time);                                   // 10-86.2
QUANTITY_SPEC(ionizing_radiation_exposure, electric_charge / mass, non_negative);              // 10-88
QUANTITY_SPEC(ionizing_radiation_exposure_rate, ionizing_radiation_exposure / time);           // 10-89
}  // namespace mp_units::isq
