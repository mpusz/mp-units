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
#include <mp-units/systems/isq/space_and_time.h>

// IWYU pragma: begin_exports
#include <mp-units/systems/isq/si_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

// thermodynamics (ISO 80000-5:2019)
// Celsius_temperature is defined in ISQ but explicitly not supported (depends on SI units, breaks non-negativity)
// QUANTITY_SPEC(Celsius_temperature, thermodynamic_temperature);
QUANTITY_SPEC(linear_expansion_coefficient, inverse(length) * (length / thermodynamic_temperature),
              possibly_negative);  // 5-3.1
QUANTITY_SPEC(cubic_expansion_coefficient, inverse(volume) * (volume / thermodynamic_temperature),
              possibly_negative);                                                                          // 5-3.2
QUANTITY_SPEC(relative_pressure_coefficient, inverse(pressure) * (pressure / thermodynamic_temperature));  // 5-3.3
QUANTITY_SPEC(pressure_coefficient, pressure / thermodynamic_temperature);                                 // 5-4
QUANTITY_SPEC(isothermal_compressibility, compressibility,
              inverse(volume) * (volume / pressure));  // 5-5.1  // TODO how to handle "negative" part
QUANTITY_SPEC(isentropic_compressibility, compressibility,
              inverse(volume) * (volume / pressure));  // 5-5.2  // TODO how to handle "negative" part
// energy definition moved to mechanics
QUANTITY_SPEC(internal_energy, energy);  // 5-20.2  // differs from ISO 80000
QUANTITY_SPEC(heat, internal_energy);    // 5-6.1
inline constexpr auto amount_of_heat = heat;
QUANTITY_SPEC(latent_heat, heat);                                 // 5-6.2  // TODO what is a correct equation here?
QUANTITY_SPEC(heat_flow_rate, heat / time, non_negative);         // 5-7
QUANTITY_SPEC(density_of_heat_flow_rate, heat_flow_rate / area);  // 5-8
QUANTITY_SPEC(thermal_conductivity, density_of_heat_flow_rate*(length / thermodynamic_temperature));         // 5-9
QUANTITY_SPEC(coefficient_of_heat_transfer, density_of_heat_flow_rate / thermodynamic_temperature);          // 5-10.1
QUANTITY_SPEC(surface_coefficient_of_heat_transfer, density_of_heat_flow_rate / thermodynamic_temperature);  // 5-10.2
QUANTITY_SPEC(thermal_insulance, inverse(coefficient_of_heat_transfer));                                     // 5-11
inline constexpr auto coefficient_of_thermal_insulance = thermal_insulance;
QUANTITY_SPEC(thermal_resistance, thermodynamic_temperature / heat_flow_rate);               // 5-12
QUANTITY_SPEC(thermal_conductance, inverse(thermal_resistance));                             // 5-13
QUANTITY_SPEC(heat_capacity, heat / thermodynamic_temperature, non_negative);                // 5-15
QUANTITY_SPEC(specific_heat_capacity, heat_capacity / mass);                                 // 5-16.1
QUANTITY_SPEC(specific_heat_capacity_at_constant_pressure, specific_heat_capacity);          // 5-16.2
QUANTITY_SPEC(specific_heat_capacity_at_constant_volume, specific_heat_capacity);            // 5-16.3
QUANTITY_SPEC(specific_heat_capacity_at_saturated_vapour_pressure, specific_heat_capacity);  // 5-16.4
QUANTITY_SPEC(thermal_diffusivity,
              thermal_conductivity / (mass_density * specific_heat_capacity_at_constant_pressure));  // 5-14
QUANTITY_SPEC(ratio_of_specific_heat_capacities, dimensionless,
              specific_heat_capacity_at_constant_pressure / specific_heat_capacity_at_constant_volume,
              non_negative);  // 5-17.1
QUANTITY_SPEC(isentropic_exponent,
              volume / pressure * (pressure / volume));  // 5-17.2  // TODO how to handle "negative" part
inline constexpr auto isentropic_expansion_factor = isentropic_exponent;
QUANTITY_SPEC(entropy, heat / thermodynamic_temperature, non_negative);  // 5-18
QUANTITY_SPEC(specific_entropy, entropy / mass);                         // 5-19
QUANTITY_SPEC(enthalpy, internal_energy);                                // 5-20.3  // differs from ISO 80000
inline constexpr auto thermodynamic_energy = internal_energy;
QUANTITY_SPEC(Helmholtz_energy, internal_energy);  // 5-20.4
inline constexpr auto Helmholtz_function = Helmholtz_energy;
QUANTITY_SPEC(Gibbs_energy, enthalpy);  // 5-20.5
inline constexpr auto Gibbs_function = Gibbs_energy;
QUANTITY_SPEC(specific_energy, energy / mass);                                     // 5-21.1
QUANTITY_SPEC(specific_internal_energy, specific_energy, internal_energy / mass);  // 5-21.2
inline constexpr auto specific_thermodynamic_energy = specific_internal_energy;
QUANTITY_SPEC(specific_enthalpy, specific_internal_energy, enthalpy / mass);                  // 5-21.3
QUANTITY_SPEC(specific_Helmholtz_energy, specific_internal_energy, Helmholtz_energy / mass);  // 5-21.4
inline constexpr auto specific_Helmholtz_function = specific_Helmholtz_energy;
QUANTITY_SPEC(specific_Gibbs_energy, specific_enthalpy, Gibbs_energy / mass);  // 5-21.5
inline constexpr auto specific_Gibbs_function = specific_Gibbs_energy;
QUANTITY_SPEC(Massieu_function, Helmholtz_energy / thermodynamic_temperature);   // 5-22  // can be negative: J = –A/T
QUANTITY_SPEC(Planck_function, Gibbs_energy / thermodynamic_temperature);        // 5-23  // can be negative: Y = –G/T
QUANTITY_SPEC(Joule_Thomson_coefficient, thermodynamic_temperature / pressure);  // 5-24
QUANTITY_SPEC(thermodynamic_efficiency, dimensionless, work / heat);             // 5-25.1
// ISO 80000-5 defines it as 1 - T_c/T_h; a recipe can't express the difference, so this one
// encodes only the dimension
QUANTITY_SPEC(maximum_efficiency, thermodynamic_temperature / thermodynamic_temperature);     // 5-25.2
QUANTITY_SPEC(specific_gas_constant, entropy / mass);                                         // 5-26
QUANTITY_SPEC(mass_concentration_of_water, mass_density, mass / volume, strict_kind);         // 5-27
QUANTITY_SPEC(mass_concentration_of_water_vapour, mass_density, mass / volume, strict_kind);  // 5-28
QUANTITY_SPEC(mass_ratio_of_water_to_dry_matter, mass / mass);                                // 5-29
QUANTITY_SPEC(mass_ratio_of_water_vapour_to_dry_gas, mass / mass);                            // 5-30
// ISO 80000-5 defines it as u/(1 + u); a recipe can't express the sum, so this one encodes only
// the dimension
QUANTITY_SPEC(mass_fraction_of_water, mass_ratio_of_water_to_dry_matter / mass_ratio_of_water_to_dry_matter);  // 5-31
QUANTITY_SPEC(mass_fraction_of_dry_matter, mass_fraction_of_water);                                            // 5-32
QUANTITY_SPEC(relative_humidity, pressure / pressure);                                                         // 5-33
QUANTITY_SPEC(relative_mass_concentration_of_vapour,
              mass_concentration_of_water_vapour / mass_concentration_of_water_vapour);  // 5-34
QUANTITY_SPEC(relative_mass_ratio_of_vapour,
              mass_ratio_of_water_vapour_to_dry_gas / mass_ratio_of_water_vapour_to_dry_gas);  // 5-35
QUANTITY_SPEC(dew_point_temperature, thermodynamic_temperature);                               // 5-36

}  // namespace mp_units::isq
