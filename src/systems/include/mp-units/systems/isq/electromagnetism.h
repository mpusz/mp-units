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
#include <mp-units/systems/isq/base_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

QUANTITY_SPEC(electric_charge, electric_current* time);
QUANTITY_SPEC(elementary_charge, electric_charge);
QUANTITY_SPEC(electric_charge_density, electric_charge / volume);
inline constexpr auto volume_electric_charge = electric_charge_density;
inline constexpr auto volumic_charge = electric_charge_density;
QUANTITY_SPEC(surface_density_of_electric_charge, electric_charge / area);
inline constexpr auto areic_electric_charge = surface_density_of_electric_charge;
inline constexpr auto areic_charge = surface_density_of_electric_charge;
QUANTITY_SPEC(linear_density_of_electric_charge, electric_charge / length);
inline constexpr auto lineic_electric_charge = linear_density_of_electric_charge;
inline constexpr auto lineic_charge = linear_density_of_electric_charge;
QUANTITY_SPEC(electric_dipole_moment, electric_charge* displacement);                          // vector
QUANTITY_SPEC(electric_polarization, electric_dipole_moment / volume);                         // vector
QUANTITY_SPEC(electric_current_density, electric_charge_density* velocity);                    // vector
QUANTITY_SPEC(linear_electric_current_density, surface_density_of_electric_charge* velocity);  // vector
QUANTITY_SPEC(electric_field_strength, force / electric_charge);                               // vector
QUANTITY_SPEC(electric_potential_difference, electric_potential, quantity_tensor_order::scalar);
QUANTITY_SPEC(voltage, electric_potential);
inline constexpr auto electric_tension = voltage;
// 6-11.4: U_i = –dΨ_p/dt, or –dΦ/dt along a closed path. It has no recipe, so that both convert to it
// explicitly.
QUANTITY_SPEC(induced_voltage, voltage);
QUANTITY_SPEC(electric_flux_density, electric_polarization);  // vector
inline constexpr auto electric_displacement = electric_flux_density;
QUANTITY_SPEC(phase_speed_of_electromagnetic_waves, phase_speed);
// `speed_of_light_in_vacuum` (item 6-35.2) and its aliases live in `shared_quantities.h`
QUANTITY_SPEC(permittivity, electric_flux_density / electric_field_strength, quantity_tensor_order::scalar);
QUANTITY_SPEC(electric_flux, electric_flux_density* area, quantity_tensor_order::scalar);
QUANTITY_SPEC(displacement_current_density, electric_current_density, electric_flux_density / time);  // vector
QUANTITY_SPEC(displacement_current, electric_current, displacement_current_density* area,
              quantity_tensor_order::scalar);
QUANTITY_SPEC(total_current, electric_current);
QUANTITY_SPEC(total_current_density, electric_current_density);  // vector
QUANTITY_SPEC(magnetic_flux, magnetic_flux_density* area, quantity_tensor_order::scalar);
QUANTITY_SPEC(magnetic_vector_potential, magnetic_flux_density* length);  // 6-32  // vector, B = rot A
QUANTITY_SPEC(protoflux, magnetic_vector_potential* displacement, quantity_tensor_order::scalar);
QUANTITY_SPEC(linked_magnetic_flux, magnetic_flux);
QUANTITY_SPEC(total_magnetic_flux, magnetic_flux);
QUANTITY_SPEC(magnetic_moment, electric_current* area, quantity_tensor_order::vector);
inline constexpr auto magnetic_area_moment = magnetic_moment;
QUANTITY_SPEC(magnetization, magnetic_moment / volume);  // vector
QUANTITY_SPEC(magnetic_field_strength, magnetization);   // vector
inline constexpr auto magnetizing_field = magnetic_field_strength;
QUANTITY_SPEC(permeability, magnetic_flux_density / magnetic_field_strength, quantity_tensor_order::scalar);
QUANTITY_SPEC(magnetic_constant, permeability);  // IEC 80000-6 6-26.1: permeability of vacuum
inline constexpr auto permeability_of_vacuum = magnetic_constant;
QUANTITY_SPEC(electric_constant, permittivity,
              inverse(magnetic_constant* pow<2>(speed_of_light_in_vacuum)));  // 6-14.1: permittivity of vacuum
inline constexpr auto permittivity_of_vacuum = electric_constant;
QUANTITY_SPEC(relative_permittivity, dimensionless, permittivity / electric_constant);
QUANTITY_SPEC(electric_susceptibility, dimensionless,
              electric_polarization / electric_constant / electric_field_strength, quantity_tensor_order::scalar);
QUANTITY_SPEC(relative_permeability, dimensionless, permeability / magnetic_constant);
QUANTITY_SPEC(magnetic_susceptibility, dimensionless, magnetization / magnetic_field_strength,
              quantity_tensor_order::scalar);
QUANTITY_SPEC(magnetic_polarization, magnetic_flux_density, magnetic_constant* magnetization);  // vector
QUANTITY_SPEC(magnetic_dipole_moment, magnetic_constant* magnetic_moment);                      // vector
QUANTITY_SPEC(coercivity, magnetic_field_strength, quantity_tensor_order::scalar);
inline constexpr auto coercive_field_strength = coercivity;
QUANTITY_SPEC(electromagnetic_energy_density, energy_density, electric_field_strength* electric_flux_density,
              quantity_tensor_order::scalar, non_negative);
QUANTITY_SPEC(Poynting_vector, electric_field_strength* magnetic_field_strength);  // vector
QUANTITY_SPEC(source_voltage, voltage);
inline constexpr auto source_tension = source_voltage;
QUANTITY_SPEC(magnetic_potential, electric_current, magnetic_field_strength* position_vector,
              quantity_tensor_order::scalar);  // 6-37.1  // H = –grad V_m
QUANTITY_SPEC(magnetic_tension, electric_current, magnetic_field_strength* position_vector,
              quantity_tensor_order::scalar);
QUANTITY_SPEC(magnetomotive_force, electric_current, magnetic_field_strength* position_vector,
              quantity_tensor_order::scalar);
QUANTITY_SPEC(number_of_turns_in_a_winding, dimensionless, non_negative);
QUANTITY_SPEC(reluctance, magnetic_tension / total_magnetic_flux);
QUANTITY_SPEC(permeance, inverse(reluctance));
QUANTITY_SPEC(inductance, total_magnetic_flux / electric_current);
inline constexpr auto self_inductance = inductance;
QUANTITY_SPEC(mutual_inductance, inductance, total_magnetic_flux / electric_current);
QUANTITY_SPEC(coupling_factor, dimensionless, mutual_inductance / pow<1, 2>(pow<2>(self_inductance)), non_negative);
QUANTITY_SPEC(leakage_factor, dimensionless, pow<2>(coupling_factor), non_negative);
QUANTITY_SPEC(conductivity, electric_current_density / electric_field_strength, quantity_tensor_order::scalar);
QUANTITY_SPEC(resistivity, inverse(conductivity));
QUANTITY_SPEC(electromagnetism_power, power, voltage* electric_current);  // different name than in ISQ
inline constexpr auto instantaneous_power = electromagnetism_power;
QUANTITY_SPEC(phase_difference, phase_angle);
QUANTITY_SPEC(electric_current_phasor, electric_current, quantity_field::complex);
QUANTITY_SPEC(voltage_phasor, voltage, quantity_field::complex);
inline constexpr auto electric_tension_phasor = voltage_phasor;
inline constexpr auto complex_impedance = impedance;                   // complex
QUANTITY_SPEC(impedance_of_vacuum, impedance);                         // complex
inline constexpr auto wave_impedance_in_vacuum = impedance_of_vacuum;  // complex
QUANTITY_SPEC(resistance, impedance, voltage / electric_current);
QUANTITY_SPEC(resistance_to_alternating_current, impedance,
              quantity_field::real);  // called resistance in the latest ISQ (we use the old name to avoid ambiguity)
QUANTITY_SPEC(reactance, impedance, quantity_field::real);
QUANTITY_SPEC(apparent_impedance, impedance, quantity_field::real);
inline constexpr auto complex_admittance = admittance;                          // complex
QUANTITY_SPEC(admittance_of_vacuum, admittance, inverse(impedance_of_vacuum));  // complex
QUANTITY_SPEC(conductance, admittance, inverse(resistance));
QUANTITY_SPEC(
  conductance_for_alternating_current, conductance,
  quantity_tensor_order::scalar);  // called conductance in the latest ISQ (we use the old name to avoid ambiguity)
QUANTITY_SPEC(susceptance, admittance, quantity_field::real);
QUANTITY_SPEC(apparent_admittance, admittance, quantity_field::real);
QUANTITY_SPEC(quality_factor, dimensionless, reactance / resistance);
QUANTITY_SPEC(loss_factor, dimensionless, inverse(quality_factor));
QUANTITY_SPEC(loss_angle, angular_measure, strict_kind);
QUANTITY_SPEC(active_power, isq::power, inverse(period) * (instantaneous_power * time));
QUANTITY_SPEC(complex_power, voltage_phasor* electric_current_phasor);  // complex // separate kind
QUANTITY_SPEC(apparent_power, complex_power, quantity_field::real);
QUANTITY_SPEC(power_factor, dimensionless, active_power / apparent_power);
// reactive_power is in si_quantities.h: the var of the SI Brochure (Table 8) is its unit
// ISO 80000-6 defines it as sqrt(S² - P²); a recipe can't express the difference, so this one
// encodes only the dimension
QUANTITY_SPEC(non_active_power, pow<1, 2>(pow<2>(apparent_power)));  // separate kind
QUANTITY_SPEC(active_energy, energy, instantaneous_power* time);

}  // namespace mp_units::isq
