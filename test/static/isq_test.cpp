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

#include <mp-units/framework.h>
#include <mp-units/math.h>
#include <mp-units/systems/iec.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>

// at global scope, so that one name sorts before `mp_units::isq` and the other after it
QUANTITY_SPEC(aaa_isq_test_climb, mp_units::isq::height / mp_units::isq::time);
QUANTITY_SPEC(zzz_isq_test_climb, mp_units::isq::height / mp_units::isq::time);
// twins for the common quantity specification: equal-length names, one sorting before
// `mp_units::isq` and one after, so that no tie-break on a type name can hide behind them
QUANTITY_SPEC(aaa_isq_test_area, pow<2>(mp_units::isq::length));
QUANTITY_SPEC(zzz_isq_test_area, pow<2>(mp_units::isq::length));
QUANTITY_SPEC(aaa_isq_test_volu, pow<3>(mp_units::isq::length));
QUANTITY_SPEC(zzz_isq_test_volu, pow<3>(mp_units::isq::length));

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using namespace mp_units::iec::unit_symbols;
inline constexpr quantity_character scalar{quantity_tensor_order::scalar};
inline constexpr quantity_character complex_scalar{quantity_field::complex};
inline constexpr quantity_character vector{quantity_tensor_order::vector};
inline constexpr quantity_character tensor{quantity_tensor_order::tensor};

// Checks every property of a quantity specification in one place: its character, whether its domain
// is the half-line, and each unit it must accept. Passing `non_negative` asserts the tag is present;
// omitting it asserts the quantity is signed.
[[nodiscard]] consteval bool verify(QuantitySpec auto q, quantity_character ch, Unit auto... units)
{
  return detail::admits_only(detail::admitted_character(q), ch) && !is_non_negative(q) &&
         (... && requires { q[units]; });
}

[[nodiscard]] consteval bool verify(QuantitySpec auto q, quantity_character ch, struct non_negative, Unit auto... units)
{
  return detail::admits_only(detail::admitted_character(q), ch) && is_non_negative(q) &&
         (... && requires { q[units]; });
}

// space and time
static_assert(verify(isq::length, scalar, non_negative, m));
static_assert(verify(isq::width, scalar, non_negative, m));
static_assert(verify(isq::breadth, scalar, non_negative, m));
static_assert(verify(isq::height, scalar, non_negative, m));
static_assert(verify(isq::altitude, scalar, m));
static_assert(verify(isq::depth, scalar, m));
static_assert(verify(isq::thickness, scalar, non_negative, m));
static_assert(verify(isq::diameter, scalar, non_negative, m));
static_assert(verify(isq::radius, scalar, non_negative, m));
static_assert(verify(isq::path_length, scalar, non_negative, m));
static_assert(verify(isq::arc_length, scalar, non_negative, m));
static_assert(verify(isq::distance, scalar, non_negative, m));
static_assert(verify(isq::radial_distance, scalar, non_negative, m));
static_assert(verify(isq::position_vector, vector, m));
static_assert(verify(isq::displacement, vector, m));
static_assert(verify(isq::radius_of_curvature, scalar, non_negative, m));
static_assert(verify(isq::curvature, scalar, non_negative, one / m));
static_assert(verify(isq::area, scalar, non_negative, m2));
static_assert(verify(isq::volume, scalar, non_negative, m3));
static_assert(verify(isq::angular_measure, scalar, rad, one));
static_assert(verify(isq::rotational_displacement, scalar, rad, one));
static_assert(verify(isq::angular_displacement, scalar, rad, one));
static_assert(verify(isq::phase_angle, scalar, rad, one));
static_assert(verify(isq::solid_angular_measure, scalar, non_negative, sr, one));
static_assert(verify(isq::duration, scalar, non_negative, s));
static_assert(verify(isq::velocity, vector, m / s));
static_assert(verify(isq::speed, scalar, non_negative, m / s));
static_assert(verify(isq::acceleration, vector, m / s2));
static_assert(verify(isq::angular_velocity, vector, rad / s, one / s));
static_assert(verify(isq::angular_acceleration, vector, rad / s2, one / s2));
static_assert(verify(isq::period_duration, scalar, non_negative, s));
static_assert(verify(isq::duration, scalar, non_negative, s));
static_assert(verify(isq::time_constant, scalar, non_negative, s));
static_assert(verify(isq::rotation, scalar, one));
static_assert(verify(isq::frequency, scalar, non_negative, Hz, one / s));
static_assert(verify(isq::rotational_frequency, scalar, one / s));
static_assert(verify(isq::angular_frequency, scalar, rad / s, one / s));
static_assert(verify(isq::wavelength, scalar, non_negative, m));
static_assert(verify(isq::repetency, scalar, non_negative, one / m));
static_assert(verify(isq::wavenumber, scalar, non_negative, one / m));
static_assert(verify(isq::angular_repetency, scalar, non_negative, one / m));
static_assert(verify(isq::wave_vector, vector, one / m));
static_assert(verify(isq::angular_wavenumber, scalar, non_negative, one / m));
static_assert(verify(isq::phase_speed, scalar, non_negative, m / s));
static_assert(verify(isq::group_speed, scalar, m / s));
static_assert(verify(isq::damping_coefficient, scalar, one / s));
static_assert(verify(isq::logarithmic_decrement, scalar, one));
static_assert(verify(isq::attenuation, scalar, non_negative, one / m));
static_assert(verify(isq::extinction, scalar, non_negative, one / m));
static_assert(verify(isq::phase_coefficient, scalar, rad / m, one / m));
static_assert(verify(isq::propagation_coefficient, complex_scalar, one / m));

// mechanics
static_assert(verify(isq::mass, scalar, non_negative, kg));
static_assert(verify(isq::mass_density, scalar, non_negative, kg / m3));
static_assert(verify(isq::density, scalar, non_negative, kg / m3));
static_assert(verify(isq::specific_volume, scalar, non_negative, m3 / kg));
static_assert(verify(isq::relative_mass_density, scalar, non_negative, one));
static_assert(verify(isq::relative_density, scalar, non_negative, one));
static_assert(verify(isq::surface_mass_density, scalar, non_negative, kg / m2));
static_assert(verify(isq::surface_density, scalar, non_negative, kg / m2));
static_assert(verify(isq::linear_mass_density, scalar, non_negative, kg / m));
static_assert(verify(isq::linear_density, scalar, non_negative, kg / m));
static_assert(verify(isq::moment_of_inertia, tensor, kg* m2));
static_assert(verify(isq::momentum, vector, kg* m / s));
static_assert(verify(isq::force, vector, N, kg* m / s2));
static_assert(verify(isq::weight, vector, N, kg* m / s2));
static_assert(verify(isq::static_friction_force, vector, N, kg* m / s2));
static_assert(verify(isq::static_friction, vector, N, kg* m / s2));
static_assert(verify(isq::kinetic_friction_force, vector, N, kg* m / s2));
static_assert(verify(isq::dynamic_friction_force, vector, N, kg* m / s2));
static_assert(verify(isq::rolling_resistance, vector, N, kg* m / s2));
static_assert(verify(isq::rolling_drag, vector, N, kg* m / s2));
static_assert(verify(isq::rolling_friction_force, vector, N, kg* m / s2));
static_assert(verify(isq::drag_force, vector, N, kg* m / s2));
static_assert(verify(isq::impulse, vector, N* s, kg* m / s));
static_assert(verify(isq::angular_momentum, vector, kg* m2 / s));
static_assert(verify(isq::moment_of_force, vector, N* m, kg* m2 / s2));
static_assert(verify(isq::torque, scalar, N* m, kg* m2 / s2));
static_assert(verify(isq::angular_impulse, vector, N * m * s, kg* m2 / s));
static_assert(verify(isq::pressure, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::gauge_pressure, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::stress, tensor, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::normal_stress, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::shear_stress, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::strain, tensor, one));
static_assert(verify(isq::relative_linear_strain, scalar, one));
static_assert(verify(isq::shear_strain, scalar, one));
static_assert(verify(isq::relative_volume_strain, scalar, one));
static_assert(verify(isq::Poisson_number, scalar, one));
static_assert(verify(isq::modulus_of_elasticity, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::Young_modulus, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::modulus_of_rigidity, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::shear_modulus, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::modulus_of_compression, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::bulk_modulus, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::compressibility, scalar, one / Pa, m* s2 / kg));
static_assert(verify(isq::second_axial_moment_of_area, scalar, non_negative, m4));
static_assert(verify(isq::second_polar_moment_of_area, scalar, non_negative, m4));
static_assert(verify(isq::section_modulus, scalar, non_negative, m3));
static_assert(verify(isq::static_friction_coefficient, scalar, non_negative, one));
static_assert(verify(isq::static_friction_factor, scalar, non_negative, one));
static_assert(verify(isq::coefficient_of_static_friction, scalar, non_negative, one));
static_assert(verify(isq::kinetic_friction_factor, scalar, non_negative, one));
static_assert(verify(isq::dynamic_friction_factor, scalar, non_negative, one));
static_assert(verify(isq::rolling_resistance_factor, scalar, non_negative, one));
static_assert(verify(isq::drag_coefficient, scalar, non_negative, one));
static_assert(verify(isq::drag_factor, scalar, non_negative, one));
static_assert(verify(isq::dynamic_viscosity, scalar, Pa* s, kg / m / s));
static_assert(verify(isq::kinematic_viscosity, scalar, m2 / s));
static_assert(verify(isq::surface_tension, scalar, non_negative, N / m, kg / s2));
static_assert(verify(isq::power, scalar, W, N* m / s, kg* m2 / s3));
static_assert(verify(isq::potential_energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::kinetic_energy, scalar, non_negative, J, kg* m2 / s2));
static_assert(verify(isq::mechanical_energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::mechanical_work, scalar, J, kg* m2 / s2));
static_assert(verify(isq::work, scalar, J, kg* m2 / s2));
static_assert(verify(isq::mechanical_efficiency, scalar, non_negative, one));
static_assert(verify(isq::mass_flow, vector, kg / m2 / s));
static_assert(verify(isq::mass_flow_rate, scalar, kg / s));
static_assert(verify(isq::mass_change_rate, scalar, non_negative, kg / s));
static_assert(verify(isq::volume_flow_rate, scalar, m3 / s));
static_assert(verify(isq::action, scalar, non_negative, J* s, kg* m2 / s));

// thermodynamics
static_assert(verify(isq::thermodynamic_temperature, scalar, non_negative, K));
static_assert(verify(isq::linear_expansion_coefficient, scalar, one / K));
static_assert(verify(isq::cubic_expansion_coefficient, scalar, one / K));
static_assert(verify(isq::relative_pressure_coefficient, scalar, one / K));
static_assert(verify(isq::pressure_coefficient, scalar, Pa / K, kg / m / s2 / K));
static_assert(verify(isq::isothermal_compressibility, scalar, one / Pa, m* s2 / kg));
static_assert(verify(isq::isentropic_compressibility, scalar, one / Pa, m* s2 / kg));
static_assert(verify(isq::heat, scalar, J, kg* m2 / s2));
static_assert(verify(isq::amount_of_heat, scalar, J, kg* m2 / s2));
static_assert(verify(isq::latent_heat, scalar, J, kg* m2 / s2));
static_assert(verify(isq::heat_flow_rate, scalar, non_negative, W, J / s, kg* m2 / s3));
static_assert(verify(isq::density_of_heat_flow_rate, scalar, non_negative, W / m2, kg / s3));
static_assert(verify(isq::thermal_conductivity, scalar, non_negative, W / (m * K), kg* m / s3 / K));
static_assert(verify(isq::coefficient_of_heat_transfer, scalar, non_negative, W / (m2 * K), kg / s3 / K));
static_assert(verify(isq::surface_coefficient_of_heat_transfer, scalar, non_negative, W / (m2 * K), kg / s3 / K));
static_assert(verify(isq::thermal_insulance, scalar, non_negative, m2* K / W, s3* K / kg));
static_assert(verify(isq::thermal_resistance, scalar, non_negative, K / W, s3* K / kg / m2));
static_assert(verify(isq::thermal_conductance, scalar, non_negative, W / K, kg* m2 / s3 / K));
static_assert(verify(isq::thermal_diffusivity, scalar, non_negative, m2 / s));
static_assert(verify(isq::heat_capacity, scalar, non_negative, J / K, kg* m2 / s2 / K));
static_assert(verify(isq::specific_heat_capacity, scalar, non_negative, J / (kg * K), m2 / s2 / K));
static_assert(verify(isq::specific_heat_capacity_at_constant_pressure, scalar, non_negative, J / (kg * K),
                     m2 / s2 / K));
static_assert(verify(isq::specific_heat_capacity_at_constant_volume, scalar, non_negative, J / (kg * K), m2 / s2 / K));
static_assert(verify(isq::specific_heat_capacity_at_saturated_vapour_pressure, scalar, non_negative, J / (kg * K),
                     m2 / s2 / K));
static_assert(verify(isq::ratio_of_specific_heat_capacities, scalar, non_negative, one));
static_assert(verify(isq::isentropic_exponent, scalar, one));
static_assert(verify(isq::isentropic_expansion_factor, scalar, one));
static_assert(verify(isq::entropy, scalar, non_negative, J / K, kg* m2 / s2 / K));
static_assert(verify(isq::specific_entropy, scalar, non_negative, J / (kg * K), m2 / s2 / K));
static_assert(verify(isq::energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::internal_energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::thermodynamic_energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::enthalpy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::Helmholtz_energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::Helmholtz_function, scalar, J, kg* m2 / s2));
static_assert(verify(isq::Gibbs_energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::Gibbs_function, scalar, J, kg* m2 / s2));
static_assert(verify(isq::specific_energy, scalar, J / kg, m2 / s2));
static_assert(verify(isq::specific_internal_energy, scalar, J / kg, m2 / s2));
static_assert(verify(isq::specific_thermodynamic_energy, scalar, J / kg, m2 / s2));
static_assert(verify(isq::specific_enthalpy, scalar, J / kg, m2 / s2));
static_assert(verify(isq::specific_Helmholtz_energy, scalar, J / kg, m2 / s2));
static_assert(verify(isq::specific_Helmholtz_function, scalar, J / kg, m2 / s2));
static_assert(verify(isq::specific_Gibbs_energy, scalar, J / kg, m2 / s2));
static_assert(verify(isq::specific_Gibbs_function, scalar, J / kg, m2 / s2));
static_assert(verify(isq::Massieu_function, scalar, J / K, kg* m2 / s2 / K));
static_assert(verify(isq::Planck_function, scalar, J / K, kg* m2 / s2 / K));
static_assert(verify(isq::Joule_Thomson_coefficient, scalar, K / Pa, m * s2 * K / kg));
static_assert(verify(isq::thermodynamic_efficiency, scalar, one));
static_assert(verify(isq::maximum_efficiency, scalar, non_negative, one));
static_assert(verify(isq::specific_gas_constant, scalar, non_negative, J / (kg * K), m2 / s2 / K));
static_assert(verify(isq::mass_concentration_of_water, scalar, non_negative, kg / m3));
static_assert(verify(isq::mass_concentration_of_water_vapour, scalar, non_negative, kg / m3));
static_assert(verify(isq::mass_ratio_of_water_to_dry_matter, scalar, non_negative, one));
static_assert(verify(isq::mass_ratio_of_water_vapour_to_dry_gas, scalar, non_negative, one));
static_assert(verify(isq::mass_fraction_of_water, scalar, non_negative, one));
static_assert(verify(isq::mass_fraction_of_dry_matter, scalar, non_negative, one));
static_assert(verify(isq::relative_humidity, scalar, one));
static_assert(verify(isq::relative_mass_concentration_of_vapour, scalar, non_negative, one));
static_assert(verify(isq::relative_mass_ratio_of_vapour, scalar, non_negative, one));
static_assert(verify(isq::dew_point_temperature, scalar, non_negative, K));

// electromagnetism
static_assert(verify(isq::electric_current, scalar, A));
static_assert(verify(isq::electric_charge, scalar, C, A* s));
static_assert(verify(isq::elementary_charge, scalar, C, A* s));
static_assert(verify(isq::electric_charge_density, scalar, C / m3, s* A / m3));
static_assert(verify(isq::volume_electric_charge, scalar, C / m3, s* A / m3));
static_assert(verify(isq::volumic_charge, scalar, C / m3, s* A / m3));
static_assert(verify(isq::surface_density_of_electric_charge, scalar, C / m2, s* A / m2));
static_assert(verify(isq::areic_electric_charge, scalar, C / m2, s* A / m2));
static_assert(verify(isq::areic_charge, scalar, C / m2, s* A / m2));
static_assert(verify(isq::linear_density_of_electric_charge, scalar, C / m, s* A / m));
static_assert(verify(isq::lineic_electric_charge, scalar, C / m, s* A / m));
static_assert(verify(isq::lineic_charge, scalar, C / m, s* A / m));
static_assert(verify(isq::electric_dipole_moment, vector, C* m, m * s * A));
static_assert(verify(isq::electric_polarization, vector, C / m2, s* A / m2));
static_assert(verify(isq::electric_current_density, vector, A / m2));
static_assert(verify(isq::linear_electric_current_density, vector, A / m));
static_assert(verify(isq::electric_field_strength, vector, V / m, kg* m / (s3 * A)));
static_assert(verify(isq::electric_potential, scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::electric_potential_difference, scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::voltage, scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::electric_tension, scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::induced_voltage, scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::electric_flux_density, vector, C / m2, s* A / m2));
static_assert(verify(isq::electric_displacement, vector, C / m2, s* A / m2));
static_assert(verify(isq::capacitance, scalar, non_negative, F, pow<4>(s) * square(A) / (kg * m2)));
static_assert(verify(isq::electric_constant, scalar, F / m, pow<4>(s) * square(A) / (kg * m3)));
static_assert(verify(isq::permittivity_of_vacuum, scalar, F / m, pow<4>(s) * square(A) / (kg * m3)));
static_assert(verify(isq::permittivity, scalar, F / m, pow<4>(s) * square(A) / (kg * m3)));
static_assert(verify(isq::relative_permittivity, scalar, one));
static_assert(verify(isq::electric_susceptibility, scalar, one));
static_assert(verify(isq::electric_flux, scalar, C, s* A));
static_assert(verify(isq::displacement_current_density, vector, A / m2));
static_assert(verify(isq::displacement_current, scalar, A));
static_assert(verify(isq::total_current, scalar, A));
static_assert(verify(isq::total_current_density, vector, A / m2));
static_assert(verify(isq::magnetic_flux_density, vector, T, kg / (s2 * A)));
static_assert(verify(isq::magnetic_flux, scalar, Wb, kg* m2 / (s2 * A)));
static_assert(verify(isq::protoflux, scalar, Wb, kg* m2 / (s2 * A)));
static_assert(verify(isq::linked_magnetic_flux, scalar, Wb, kg* m2 / (s2 * A)));
static_assert(verify(isq::total_magnetic_flux, scalar, Wb, kg* m2 / (s2 * A)));
static_assert(verify(isq::magnetic_moment, vector, A* m2));
static_assert(verify(isq::magnetic_area_moment, vector, A* m2));
static_assert(verify(isq::magnetization, vector, A / m));
static_assert(verify(isq::magnetic_field_strength, vector, A / m));
static_assert(verify(isq::magnetizing_field, vector, A / m));
static_assert(verify(isq::magnetic_constant, scalar, H / m, kg* m / (s2 * square(A))));
static_assert(verify(isq::permeability_of_vacuum, scalar, H / m, kg* m / (s2 * square(A))));
static_assert(verify(isq::permeability, scalar, H / m, kg* m / (s2 * square(A))));
static_assert(verify(isq::relative_permeability, scalar, one));
static_assert(verify(isq::magnetic_susceptibility, scalar, one));
static_assert(verify(isq::magnetic_polarization, vector, T, Wb / m2, kg / (s2 * A)));
static_assert(verify(isq::magnetic_dipole_moment, vector, Wb* m, kg* m3 / (s2 * A)));
static_assert(verify(isq::coercivity, scalar, A / m));
static_assert(verify(isq::coercive_field_strength, scalar, A / m));
static_assert(verify(isq::magnetic_vector_potential, vector, J / (A * m), kg* m / (s2 * A)));
static_assert(verify(isq::electromagnetic_energy_density, scalar, non_negative, J / m3, kg / (m * s2)));
static_assert(verify(isq::Poynting_vector, vector, W / m2, kg / s3));
static_assert(verify(isq::phase_speed_of_electromagnetic_waves, scalar, non_negative, m / s));
static_assert(verify(isq::speed_of_light_in_vacuum, scalar, non_negative, m / s));
static_assert(verify(isq::light_speed_in_vacuum, scalar, non_negative, m / s));
static_assert(verify(isq::luminal_speed, scalar, non_negative, m / s));
static_assert(verify(isq::source_voltage, scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::source_tension, scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::magnetic_potential, scalar, A));
static_assert(verify(isq::magnetic_tension, scalar, A));
static_assert(verify(isq::magnetomotive_force, scalar, A));
static_assert(verify(isq::number_of_turns_in_a_winding, scalar, non_negative, one));
static_assert(verify(isq::reluctance, scalar, one / H, s2* square(A) / (kg * m2)));
static_assert(verify(isq::permeance, scalar, H, kg* m2 / (s2 * square(A))));
static_assert(verify(isq::inductance, scalar, H, kg* m2 / (s2 * square(A))));
static_assert(verify(isq::self_inductance, scalar, H, kg* m2 / (s2 * square(A))));
static_assert(verify(isq::mutual_inductance, scalar, H, kg* m2 / (s2 * square(A))));
static_assert(verify(isq::coupling_factor, scalar, non_negative, one));
static_assert(verify(isq::leakage_factor, scalar, non_negative, one));
static_assert(verify(isq::conductivity, scalar, S / m, s3* square(A) / (kg * m3)));
static_assert(verify(isq::resistivity, scalar, Ω* m, kg* m3 / (s3 * square(A))));
static_assert(verify(isq::electromagnetism_power, scalar, W, kg* m2 / s3));
static_assert(verify(isq::instantaneous_power, scalar, W, kg* m2 / s3));
static_assert(verify(isq::resistance, scalar, Ω, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::conductance, scalar, S, s3* square(A) / (kg * m2)));
static_assert(verify(isq::phase_difference, scalar, rad, one));
static_assert(verify(isq::electric_current_phasor, complex_scalar, A));
static_assert(verify(isq::voltage_phasor, complex_scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::electric_tension_phasor, complex_scalar, V, kg* m2 / (s3 * A)));
static_assert(verify(isq::impedance, complex_scalar, Ω, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::complex_impedance, complex_scalar, Ω, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::impedance_of_vacuum, complex_scalar, V / A, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::wave_impedance_in_vacuum, complex_scalar, V / A, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::resistance_to_alternating_current, scalar, Ω, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::reactance, scalar, Ω, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::apparent_impedance, scalar, Ω, kg* m2 / (s3 * square(A))));
static_assert(verify(isq::admittance, complex_scalar, S, s3* square(A) / (kg * m2)));
static_assert(verify(isq::complex_admittance, complex_scalar, S, s3* square(A) / (kg * m2)));
static_assert(verify(isq::admittance_of_vacuum, complex_scalar, A / V, s3* square(A) / (kg * m2)));
static_assert(verify(isq::conductance_for_alternating_current, scalar, S, s3* square(A) / (kg * m2)));
static_assert(verify(isq::susceptance, scalar, S, s3* square(A) / (kg * m2)));
static_assert(verify(isq::apparent_admittance, scalar, S, s3* square(A) / (kg * m2)));
static_assert(verify(isq::quality_factor, scalar, one));
static_assert(verify(isq::loss_factor, scalar, one));
static_assert(verify(isq::loss_angle, scalar, rad, one));
static_assert(verify(isq::active_power, scalar, W, kg* m2 / s3));
static_assert(verify(isq::apparent_power, scalar, V* A, kg* m2 / s3));
static_assert(verify(isq::power_factor, scalar, one));
static_assert(verify(isq::complex_power, complex_scalar, V* A, kg* m2 / s3));
static_assert(verify(isq::reactive_power, scalar, var, V* A, kg* m2 / s3));
static_assert(verify(isq::non_active_power, scalar, non_negative, V* A, kg* m2 / s3));  // a principal root
static_assert(verify(isq::active_energy, scalar, J, W* s, kg* m2 / s2));

// light and radiation
static_assert(verify(isq::speed_of_light_in_a_medium, scalar, non_negative, m / s));
static_assert(verify(isq::refractive_index, scalar, non_negative, one));
static_assert(verify(isq::radiant_energy, scalar, non_negative, J, kg* m2 / s2));
static_assert(verify(isq::spectral_radiant_energy, scalar, non_negative, J / nm, kg* m / s2));
static_assert(verify(isq::radiant_energy_density, scalar, non_negative, J / m3, kg / m / s2));
static_assert(verify(isq::spectral_radiant_energy_density_in_terms_of_wavelength, scalar, non_negative, J / (m3 * nm),
                     kg / m2 / s2));
static_assert(verify(isq::spectral_radiant_energy_density_in_terms_of_wavenumber, scalar, non_negative, J / m2,
                     kg / s2));
static_assert(verify(isq::radiant_flux, scalar, non_negative, W, kg* m2 / s3));
static_assert(verify(isq::radiant_power, scalar, non_negative, W, kg* m2 / s3));
static_assert(verify(isq::spectral_radiant_flux, scalar, non_negative, W / nm, kg* m / s3));
static_assert(verify(isq::spectral_radiant_power, scalar, non_negative, W / nm, kg* m / s3));
static_assert(verify(isq::radiant_intensity, scalar, non_negative, W / sr, kg* m2 / s3 / sr));
static_assert(verify(isq::spectral_radiant_intensity, scalar, non_negative, W / (sr * nm), kg* m / s3 / sr));
static_assert(verify(isq::radiance, scalar, non_negative, W / (sr * m2), kg / s3 / sr));
static_assert(verify(isq::spectral_radiance, scalar, non_negative, W / (sr * m2 * nm), kg / m / s3 / sr));
static_assert(verify(isq::irradiance, scalar, non_negative, W / m2, kg / s3));
static_assert(verify(isq::spectral_irradiance, scalar, non_negative, W / (m2 * nm), kg / m / s3));
static_assert(verify(isq::radiant_exitance, scalar, non_negative, W / m2, kg / s3));
static_assert(verify(isq::spectral_radiant_exitance, scalar, non_negative, W / (m2 * nm), kg / m / s3));
static_assert(verify(isq::radiant_exposure, scalar, non_negative, J / m2, kg / s2));
static_assert(verify(isq::spectral_radiant_exposure, scalar, non_negative, J / (m2 * nm), kg / m / s2));
static_assert(verify(isq::luminous_flux, scalar, non_negative, lm, cd* sr));
static_assert(verify(isq::illuminance, scalar, non_negative, lx, lm / m2));
static_assert(verify(isq::luminous_efficacy, scalar, non_negative, lm / W));
static_assert(verify(isq::luminous_efficacy_of_radiation, scalar, non_negative, lm / W));
static_assert(verify(isq::spectral_luminous_efficacy, scalar, non_negative, lm / W));
static_assert(verify(isq::maximum_luminous_efficacy, scalar, non_negative, lm / W));
static_assert(verify(isq::luminous_efficacy_of_source, scalar, non_negative, lm / W));
static_assert(verify(isq::luminous_efficiency, scalar, non_negative, one));
static_assert(verify(isq::spectral_luminous_efficiency, scalar, non_negative, one));
static_assert(verify(isq::luminous_energy, scalar, non_negative, lm* s));
static_assert(verify(isq::luminance, scalar, non_negative, cd / m2));
static_assert(verify(isq::luminous_exitance, scalar, non_negative, lm / m2));
static_assert(verify(isq::luminous_exposure, scalar, non_negative, lx* s));
static_assert(verify(isq::photon_energy, scalar, non_negative, J, kg* m2 / s2));
static_assert(verify(isq::photon_number, scalar, non_negative, one));
static_assert(verify(isq::photon_flux, scalar, non_negative, one / s));
static_assert(verify(isq::photon_intensity, scalar, non_negative, one / (sr * s)));
static_assert(verify(isq::photon_radiance, scalar, non_negative, one / (sr * s * m2)));
static_assert(verify(isq::photon_irradiance, scalar, non_negative, one / (s * m2)));
static_assert(verify(isq::photon_exitance, scalar, non_negative, one / (s * m2)));
static_assert(verify(isq::photon_exposure, scalar, non_negative, one / m2));
static_assert(verify(isq::colour_temperature, scalar, non_negative, K));
static_assert(verify(isq::correlated_colour_temperature, scalar, non_negative, K));
static_assert(verify(isq::emissivity, scalar, non_negative, one));
static_assert(verify(isq::spectral_emissivity, scalar, non_negative, one));
static_assert(verify(isq::absorptance, scalar, non_negative, one));
static_assert(verify(isq::luminous_absorptance, scalar, non_negative, one));
static_assert(verify(isq::reflectance, scalar, non_negative, one));
static_assert(verify(isq::luminous_reflectance, scalar, non_negative, one));
static_assert(verify(isq::transmittance, scalar, non_negative, one));
static_assert(verify(isq::luminous_transmittance, scalar, non_negative, one));
static_assert(verify(isq::radiance_factor, scalar, non_negative, one));
static_assert(verify(isq::luminance_factor, scalar, non_negative, one));
static_assert(verify(isq::reflectance_factor, scalar, non_negative, one));
static_assert(verify(isq::linear_attenuation_coefficient, scalar, non_negative, one / m));
static_assert(verify(isq::linear_absorption_coefficient, scalar, non_negative, one / m));
static_assert(verify(isq::mass_attenuation_coefficient, scalar, non_negative, m2 / kg));
static_assert(verify(isq::mass_absorption_coefficient, scalar, non_negative, m2 / kg));
static_assert(verify(isq::molar_absorption_coefficient, scalar, non_negative, m2 / mol));

// acoustics
static_assert(verify(isq::static_pressure, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::sound_pressure, scalar, Pa, N / m2, kg / m / s2));
static_assert(verify(isq::sound_particle_displacement, vector, m));
static_assert(verify(isq::sound_particle_velocity, vector, m / s));
static_assert(verify(isq::sound_particle_acceleration, vector, m / s2));
static_assert(verify(isq::volume_velocity, scalar, m3 / s));
static_assert(verify(isq::sound_energy_density, scalar, non_negative, J / m3, kg / m / s2));
static_assert(verify(isq::sound_energy, scalar, non_negative, J, kg* m2 / s2));
static_assert(verify(isq::sound_intensity, vector, W / m2, kg / s3));
static_assert(verify(isq::sound_power, scalar, W, kg* m2 / s3));
static_assert(verify(isq::characteristic_impedance_of_a_medium, scalar, non_negative, Pa* s / m, kg / (m2 * s)));
static_assert(verify(isq::acoustic_impedance, scalar, non_negative, Pa* s / m3, kg / (m4 * s)));
static_assert(verify(isq::sound_exposure, scalar, non_negative, square(Pa) * s, square(kg) / m2 / s3));
static_assert(verify(isq::reverberation_time, scalar, non_negative, s));

// physical chemistry and molecular physics
static_assert(verify(isq::molar_mass, scalar, non_negative, kg / mol));
static_assert(verify(isq::molar_volume, scalar, non_negative, m3 / mol));
static_assert(verify(isq::molar_internal_energy, scalar, J / mol, kg* m2 / (s2 * mol)));
static_assert(verify(isq::molar_enthalpy, scalar, J / mol, kg* m2 / (s2 * mol)));
static_assert(verify(isq::molar_Helmholtz_energy, scalar, J / mol, kg* m2 / (s2 * mol)));
static_assert(verify(isq::molar_Gibbs_energy, scalar, J / mol, kg* m2 / (s2 * mol)));
static_assert(verify(isq::molar_heat_capacity, scalar, non_negative, J / (mol * K), kg* m2 / (s2 * mol * K)));
static_assert(verify(isq::molar_entropy, scalar, non_negative, J / (mol * K), kg* m2 / (s2 * mol * K)));
static_assert(verify(isq::particle_concentration, scalar, non_negative, one / m3));
static_assert(verify(isq::molecular_concentration, scalar, non_negative, one / m3));
static_assert(verify(isq::mass_concentration, scalar, non_negative, kg / m3, g / l));
static_assert(verify(isq::mass_fraction, scalar, non_negative, one));
static_assert(verify(isq::amount_of_substance_concentration, scalar, non_negative, mol / m3, mol / l));
static_assert(verify(isq::standard_amount_of_substance_concentration, scalar, non_negative, mol / m3, mol / l));
static_assert(verify(isq::amount_of_substance_fraction, scalar, non_negative, one));
static_assert(verify(isq::molality, scalar, non_negative, mol / kg));
static_assert(verify(isq::catalytic_activity, scalar, non_negative, kat, mol / s));

// atomic and nuclear physics
static_assert(verify(isq::activity, scalar, non_negative, Bq, one / s));
static_assert(verify(isq::absorbed_dose, scalar, non_negative, Gy, J / kg, m2 / s2));
static_assert(verify(isq::ionizing_radiation_quality_factor, scalar, non_negative, one));
static_assert(verify(isq::dose_equivalent, scalar, non_negative, Sv, J / kg, m2 / s2));
static_assert(verify(isq::specific_energy_imparted, scalar, non_negative, Gy, J / kg, m2 / s2));
static_assert(verify(isq::kerma, scalar, non_negative, Gy, J / kg, m2 / s2));
static_assert(verify(isq::atomic_number, scalar, non_negative, one));
static_assert(verify(isq::proton_number, scalar, non_negative, one));
static_assert(verify(isq::neutron_number, scalar, non_negative, one));
static_assert(verify(isq::nucleon_number, scalar, non_negative, one));
static_assert(verify(isq::mass_number, scalar, non_negative, one));
static_assert(verify(isq::rest_mass, scalar, non_negative, kg));
static_assert(verify(isq::proper_mass, scalar, non_negative, kg));
static_assert(verify(isq::rest_energy, scalar, non_negative, J, eV, kg* m2 / s2));
static_assert(verify(isq::atomic_mass, scalar, non_negative, kg, non_si::dalton));
static_assert(verify(isq::nuclidic_mass, scalar, non_negative, kg, non_si::dalton));
static_assert(verify(isq::unified_atomic_mass_constant, scalar, non_negative, kg, non_si::dalton));
static_assert(verify(isq::charge_number, scalar, one));
static_assert(verify(isq::ionization_number, scalar, one));
static_assert(verify(isq::Bohr_radius, scalar, non_negative, m));
static_assert(verify(isq::Rydberg_constant, scalar, non_negative, one / m));
static_assert(verify(isq::Hartree_energy, scalar, non_negative, J, eV, kg* m2 / s2));
static_assert(verify(isq::Bohr_magneton, scalar, non_negative, m2* A));
static_assert(verify(isq::nuclear_magneton, scalar, non_negative, m2* A));
static_assert(verify(isq::spin, vector, kg* m2 / s));
static_assert(verify(isq::total_angular_momentum, vector, kg* m2 / s));
static_assert(verify(isq::gyromagnetic_ratio, scalar, A* s / kg));
static_assert(verify(isq::magnetogyric_ratio, scalar, A* s / kg));
static_assert(verify(isq::gyromagnetic_coefficient, scalar, A* s / kg));
static_assert(verify(isq::gyromagnetic_ratio_of_the_electron, scalar, A* s / kg));
static_assert(verify(isq::magnetogyric_ratio_of_the_electron, scalar, A* s / kg));
static_assert(verify(isq::gyromagnetic_coefficient_of_the_electron, scalar, A* s / kg));
static_assert(verify(isq::Larmor_angular_frequency, scalar, non_negative, rad / s));
static_assert(verify(isq::Larmor_frequency, scalar, non_negative, Hz));
static_assert(verify(isq::nuclear_precession_angular_frequency, scalar, rad / s));
static_assert(verify(isq::cyclotron_angular_frequency, scalar, rad / s));
static_assert(verify(isq::gyroradius, scalar, non_negative, m));
static_assert(verify(isq::Larmor_radius, scalar, non_negative, m));
static_assert(verify(isq::nuclear_radius, scalar, non_negative, m));
static_assert(verify(isq::electron_radius, scalar, non_negative, m));
static_assert(verify(isq::Compton_wavelength, scalar, non_negative, m));
static_assert(verify(isq::mass_excess, scalar, kg));
static_assert(verify(isq::mass_defect, scalar, non_negative, kg));
static_assert(verify(isq::relative_mass_excess, scalar, one));
static_assert(verify(isq::relative_mass_defect, scalar, non_negative, one));
static_assert(verify(isq::packing_fraction, scalar, one));
static_assert(verify(isq::binding_fraction, scalar, non_negative, one));
static_assert(verify(isq::decay_constant, scalar, non_negative, one / s));
static_assert(verify(isq::disintegration_constant, scalar, non_negative, one / s));
static_assert(verify(isq::mean_duration_of_life, scalar, non_negative, s));
static_assert(verify(isq::mean_life_time, scalar, non_negative, s));
static_assert(verify(isq::level_width, scalar, non_negative, J, eV, kg* m2 / s2));
static_assert(verify(isq::specific_activity, scalar, non_negative, Bq / kg, one / (s * kg)));
static_assert(verify(isq::massic_activity, scalar, non_negative, Bq / kg, one / (s * kg)));
static_assert(verify(isq::activity_density, scalar, non_negative, Bq / m3, one / (s * m3)));
static_assert(verify(isq::volumic_activity, scalar, non_negative, Bq / m3, one / (s * m3)));
static_assert(verify(isq::activity_concentration, scalar, non_negative, Bq / m3, one / (s * m3)));
static_assert(verify(isq::surface_activity_density, scalar, non_negative, Bq / m2, one / (s * m2)));
static_assert(verify(isq::half_life, scalar, non_negative, s));
static_assert(verify(isq::alpha_disintegration_energy, scalar, non_negative, J, eV, kg* m2 / s2));
static_assert(verify(isq::maximum_beta_particle_energy, scalar, non_negative, J, eV, kg* m2 / s2));
static_assert(verify(isq::beta_disintegration_energy, scalar, non_negative, J, eV, kg* m2 / s2));
static_assert(verify(isq::internal_conversion_factor, scalar, non_negative, one));
static_assert(verify(isq::reaction_energy, scalar, J, kg* m2 / s2));
static_assert(verify(isq::resonance_energy, scalar, non_negative, J, kg* m2 / s2));
static_assert(verify(isq::cross_section, scalar, non_negative, m2));
static_assert(verify(isq::total_cross_section, scalar, non_negative, m2));
static_assert(verify(isq::direction_distribution_of_cross_section, scalar, non_negative, m2 / sr));
static_assert(verify(isq::energy_distribution_of_cross_section, scalar, non_negative, m2 / J, s2 / kg));
static_assert(verify(isq::direction_and_energy_distribution_of_cross_section, scalar, non_negative, m2 / (sr * J),
                     s2 / (sr * kg)));
static_assert(verify(isq::half_value_thickness, scalar, non_negative, m));
static_assert(verify(isq::total_linear_stopping_power, scalar, non_negative, J / m, kg* m / s2));
static_assert(verify(isq::linear_stopping_power, scalar, non_negative, J / m, kg* m / s2));
static_assert(verify(isq::total_mass_stopping_power, scalar, non_negative, J* m2 / kg, m4 / s2));
static_assert(verify(isq::mass_stopping_power, scalar, non_negative, J* m2 / kg, m4 / s2));
static_assert(verify(isq::mean_linear_range, scalar, non_negative, m));
static_assert(verify(isq::mean_mass_range, scalar, non_negative, kg / m2));
static_assert(verify(isq::linear_ionization, scalar, non_negative, one / m));
static_assert(verify(isq::total_ionization, scalar, non_negative, one));
static_assert(verify(isq::average_energy_loss_per_elementary_charge_produced, scalar, non_negative, J, eV,
                     kg* m2 / s2));
static_assert(verify(isq::mobility, scalar, non_negative, m2 / (V * s), A* s2 / kg));
static_assert(verify(isq::resonance_escape_probability, scalar, non_negative, one));
static_assert(verify(isq::slowing_down_area, scalar, non_negative, m2));
static_assert(verify(isq::diffusion_area, scalar, non_negative, m2));
static_assert(verify(isq::migration_area, scalar, non_negative, m2));
static_assert(verify(isq::slowing_down_length, scalar, non_negative, m));
static_assert(verify(isq::diffusion_length, scalar, non_negative, m));
static_assert(verify(isq::migration_length, scalar, non_negative, m));
static_assert(verify(isq::neutron_yield_per_fission, scalar, non_negative, one));
static_assert(verify(isq::neutron_yield_per_absorption, scalar, non_negative, one));
static_assert(verify(isq::fast_fission_factor, scalar, non_negative, one));
static_assert(verify(isq::thermal_utilization_factor, scalar, non_negative, one));
static_assert(verify(isq::non_leakage_probability, scalar, non_negative, one));
static_assert(verify(isq::multiplication_factor, scalar, non_negative, one));
static_assert(verify(isq::infinite_multiplication_factor, scalar, non_negative, one));
static_assert(verify(isq::reactor_time_constant, scalar, non_negative, s));

static_assert(verify(isq::energy_imparted, scalar, J, kg* m2 / s2));
static_assert(verify(isq::mean_energy_imparted, scalar, J, kg* m2 / s2));
static_assert(verify(isq::dose_equivalent_rate, scalar, non_negative, Sv / s, J / (kg * s), m2 / s3));
static_assert(verify(isq::absorbed_dose_rate, scalar, non_negative, Gy / s, J / (kg * s), m2 / s3));
static_assert(verify(isq::kerma_rate, scalar, non_negative, Gy / s, J / (kg * s), m2 / s3));
static_assert(verify(isq::ionizing_radiation_exposure, scalar, non_negative, C / kg, A* s / kg));
static_assert(verify(isq::ionizing_radiation_exposure_rate, scalar, non_negative, C / (kg * s), A / kg));

// information science and technology
static_assert(verify(isq::traffic_intensity, scalar, non_negative, E));
static_assert(verify(isq::traffic_offered_intensity, scalar, non_negative, E));
static_assert(verify(isq::traffic_carried_intensity, scalar, non_negative, E));
static_assert(verify(isq::traffic_load, scalar, non_negative, E));
static_assert(verify(isq::mean_queue_length, scalar, non_negative, one));
static_assert(verify(isq::loss_probability, scalar, non_negative, one));
static_assert(verify(isq::waiting_probability, scalar, non_negative, one));
static_assert(verify(isq::call_intensity, scalar, non_negative, one / s));
static_assert(verify(isq::calling_rate, scalar, non_negative, one / s));
static_assert(verify(isq::completed_call_intensity, scalar, non_negative, one / s));
static_assert(verify(isq::storage_capacity, scalar, non_negative, one, bit, o, B));
static_assert(verify(isq::storage_size, scalar, non_negative, one, bit, o, B));
static_assert(verify(isq::equivalent_binary_storage_capacity, scalar, non_negative, one, bit));
static_assert(verify(isq::transfer_rate, scalar, non_negative, one / s, o / s, B / s));
static_assert(verify(isq::period_of_data_elements, scalar, non_negative, s));
static_assert(verify(isq::binary_digit_rate, scalar, non_negative, one / s, bit / s));
static_assert(verify(isq::bit_rate, scalar, non_negative, one / s, bit / s));
static_assert(verify(isq::period_of_binary_digits, scalar, non_negative, s));
static_assert(verify(isq::bit_period, scalar, non_negative, s));
static_assert(verify(isq::equivalent_binary_digit_rate, scalar, non_negative, one / s, bit / s));
static_assert(verify(isq::equivalent_bit_rate, scalar, non_negative, one / s, bit / s));
static_assert(verify(isq::modulation_rate, scalar, non_negative, one / s, Bd));
static_assert(verify(isq::line_digit_rate, scalar, non_negative, one / s, Bd));
static_assert(verify(isq::quantizing_distortion_power, scalar, non_negative, W));
static_assert(verify(isq::carrier_power, scalar, non_negative, W));
static_assert(verify(isq::signal_energy_per_binary_digit, scalar, non_negative, J));
static_assert(verify(isq::error_probability, scalar, non_negative, one));
static_assert(verify(isq::Hamming_distance, scalar, non_negative, one));
static_assert(verify(isq::clock_frequency, scalar, non_negative, Hz));
static_assert(verify(isq::clock_rate, scalar, non_negative, Hz));
static_assert(verify(isq::decision_content, scalar, non_negative, one));

// condensed matter physics
static_assert(verify(isq::lattice_vector, vector, m));
static_assert(verify(isq::fundamental_lattice_vector, vector, m));
static_assert(verify(isq::angular_reciprocal_lattice_vector, vector, one / m));
static_assert(verify(isq::fundamental_reciprocal_lattice_vector, vector, one / m));
static_assert(verify(isq::lattice_plane_spacing, scalar, non_negative, m));
static_assert(verify(isq::Bragg_angle, scalar, one, rad));
static_assert(verify(isq::short_range_order_parameter, scalar, one));
static_assert(verify(isq::long_range_order_parameter, scalar, one));
static_assert(verify(isq::atomic_scattering_factor, complex_scalar, one));
static_assert(verify(isq::structure_factor, complex_scalar, one));
static_assert(verify(isq::Burgers_vector, vector, m));
static_assert(verify(isq::particle_position_vector, vector, m));
static_assert(verify(isq::equilibrium_position_vector, vector, m));
static_assert(verify(isq::atomic_displacement_vector, vector, m));
static_assert(verify(isq::Debye_Waller_factor, scalar, non_negative, one));
static_assert(verify(isq::Fermi_angular_wavenumber, scalar, non_negative, one / m));
static_assert(verify(isq::Fermi_angular_repetency, scalar, non_negative, one / m));
static_assert(verify(isq::Debye_angular_wavenumber, scalar, non_negative, one / m));
static_assert(verify(isq::Debye_angular_repetency, scalar, non_negative, one / m));
static_assert(verify(isq::Debye_angular_frequency, scalar, one / s, rad / s));
static_assert(verify(isq::Debye_temperature, scalar, non_negative, K));
static_assert(verify(isq::number_of_vibrational_modes, scalar, non_negative, one));
static_assert(verify(isq::number_of_states, scalar, non_negative, one));
static_assert(verify(isq::density_of_vibrational_states, scalar, non_negative, s / m3));
static_assert(verify(isq::thermodynamic_Gruneisen_parameter, scalar, one));
static_assert(verify(isq::Gruneisen_parameter, scalar, one));
static_assert(verify(isq::mean_free_path, scalar, non_negative, m));
static_assert(verify(isq::mean_free_path_of_phonons, scalar, non_negative, m));
static_assert(verify(isq::mean_free_path_of_electrons, scalar, non_negative, m));
static_assert(verify(isq::energy_density_of_states, scalar, non_negative, one / (m3 * J)));
static_assert(verify(isq::residual_resistivity, scalar, ohm* m));
static_assert(verify(isq::Lorenz_coefficient, scalar, V* V / (K * K)));
static_assert(verify(isq::Hall_coefficient, scalar, m3 / C));
static_assert(verify(isq::thermoelectric_voltage, scalar, V));
static_assert(verify(isq::Seebeck_coefficient, scalar, V / K));
static_assert(verify(isq::thermoelectric_power, scalar, V / K));
static_assert(verify(isq::Peltier_coefficient, scalar, V));
static_assert(verify(isq::Thomson_coefficient, scalar, V / K));
static_assert(verify(isq::work_function, scalar, non_negative, J));
static_assert(verify(isq::ionization_energy, scalar, non_negative, J));
static_assert(verify(isq::electron_affinity, scalar, J));
static_assert(verify(isq::Richardson_constant, scalar, A / (m2 * K * K)));
static_assert(verify(isq::Fermi_energy, scalar, J));
static_assert(verify(isq::gap_energy, scalar, non_negative, J));
static_assert(verify(isq::Fermi_temperature, scalar, non_negative, K));
static_assert(verify(isq::number_density, scalar, non_negative, one / m3));
static_assert(verify(isq::electron_density, scalar, non_negative, one / m3));
static_assert(verify(isq::hole_density, scalar, non_negative, one / m3));
static_assert(verify(isq::intrinsic_carrier_density, scalar, non_negative, one / m3));
static_assert(verify(isq::donor_density, scalar, non_negative, one / m3));
static_assert(verify(isq::acceptor_density, scalar, non_negative, one / m3));
static_assert(verify(isq::effective_mass, scalar, kg));
static_assert(verify(isq::relaxation_time, scalar, non_negative, s));
static_assert(verify(isq::carrier_lifetime, scalar, non_negative, s));
static_assert(verify(isq::exchange_integral, scalar, J));
static_assert(verify(isq::critical_thermodynamic_temperature, scalar, non_negative, K));
static_assert(verify(isq::Curie_temperature, scalar, non_negative, K));
static_assert(verify(isq::Neel_temperature, scalar, non_negative, K));
static_assert(verify(isq::superconduction_transition_temperature, scalar, non_negative, K));
static_assert(verify(isq::critical_magnetic_flux_density, scalar, T));
static_assert(verify(isq::thermodynamic_critical_magnetic_flux_density, scalar, non_negative, T));  // a principal root
static_assert(verify(isq::lower_critical_magnetic_flux_density, scalar, T));
static_assert(verify(isq::upper_critical_magnetic_flux_density, scalar, T));
static_assert(verify(isq::superconductor_energy_gap, scalar, non_negative, J));
static_assert(verify(isq::London_penetration_depth, scalar, non_negative, m));
static_assert(verify(isq::coherence_length, scalar, non_negative, m));

// electromagnetism hierarchy relations
// U_i = –dΨ_p/dt, or –dΦ/dt along a closed path (IEC 80000-6, item 6-11.4)
static_assert(utility::explicitly_convertible(isq::protoflux / isq::time, isq::induced_voltage));
static_assert(utility::explicitly_convertible(isq::magnetic_flux / isq::time, isq::induced_voltage));
// H = –grad V_m (IEC 80000-6, item 6-37.1)
static_assert(utility::implicitly_convertible(isq::magnetic_field_strength * isq::position_vector,
                                              isq::magnetic_potential));

// light and radiation hierarchy relations
// attenuation is caused by absorption and scattering (ISO 80000-7, items 7-35 and 7-36), so an
// absorption coefficient is a part of the corresponding attenuation coefficient and the two add
static_assert(utility::implicitly_convertible(isq::linear_absorption_coefficient, isq::linear_attenuation_coefficient));
static_assert(utility::implicitly_convertible(isq::mass_absorption_coefficient, isq::mass_attenuation_coefficient));
static_assert(!utility::implicitly_convertible(isq::linear_attenuation_coefficient,
                                               isq::linear_absorption_coefficient));
static_assert(get_kind(isq::linear_absorption_coefficient) == get_kind(isq::linear_attenuation_coefficient));
static_assert(requires { isq::linear_absorption_coefficient(1. / m) + isq::linear_attenuation_coefficient(1. / m); });
static_assert(requires { isq::linear_absorption_coefficient(1. / m) < isq::linear_attenuation_coefficient(1. / m); });

// the sum of absorptance, reflectance, and transmittance is one, so they have to stay mixable
static_assert(get_kind(isq::absorptance) == get_kind(isq::reflectance));
static_assert(get_kind(isq::reflectance) == get_kind(isq::transmittance));
static_assert(requires { isq::absorptance(0.3 * one) + isq::reflectance(0.2 * one); });

// acoustics hierarchy relations
static_assert(utility::implicitly_convertible(isq::static_pressure, isq::pressure));
static_assert(utility::implicitly_convertible(isq::sound_pressure, isq::pressure));
static_assert(get_kind(isq::sound_pressure) == get_kind(isq::static_pressure));

template<typename First, typename Second>
concept can_add_quantities = requires(First first, Second second) { first + second; };

static_assert(can_add_quantities<decltype(isq::static_pressure(1. * Pa)), decltype(isq::sound_pressure(1. * Pa))>);
static_assert(utility::implicitly_convertible(isq::sound_intensity * isq::area, isq::sound_power));
static_assert(utility::implicitly_convertible(isq::sound_power, isq::power));
static_assert(utility::implicitly_convertible(isq::sound_pressure / isq::volume_velocity, isq::acoustic_impedance));
static_assert(utility::explicitly_convertible(isq::mass_density * isq::speed,
                                              isq::characteristic_impedance_of_a_medium));
static_assert(!utility::implicitly_convertible(isq::mass_density * isq::speed,
                                               isq::characteristic_impedance_of_a_medium));

// ISO 80000-1 calls mutually comparable quantities quantities of the same kind. ISO 80000-10 equates
// the mean specific energy imparted in a small domain with the absorbed dose (item 10-81.1), and a
// kerma is compared with the absorbed dose it produces, so both are of the kind of absorbed dose. A
// dose equivalent is also J/kg, but the sievert carries the radiation quality factor, so it is a
// different kind and doesn't add to kerma
static_assert(get_kind(isq::specific_energy_imparted) == get_kind(isq::absorbed_dose));
static_assert(get_kind(isq::kerma) == get_kind(isq::absorbed_dose));
static_assert(get_kind(isq::kerma) != get_kind(isq::dose_equivalent));
static_assert(isq::kerma(1. * Gy) == isq::absorbed_dose(1. * Gy));
static_assert(isq::specific_energy_imparted(1. * Gy) == isq::absorbed_dose(1. * Gy));
static_assert(requires { isq::kerma(1. * Gy) + isq::absorbed_dose(1. * Gy); });
template<template<auto, typename> typename Q>
concept kerma_adds_to_dose_equivalent =
  requires { Q<isq::kerma[Gy], double>(1. * Gy) + Q<isq::dose_equivalent[Sv], double>(1. * Sv); };
static_assert(!kerma_adds_to_dose_equivalent<quantity>);

static_assert(utility::implicitly_convertible(isq::mass, isq::rest_mass));
static_assert(utility::implicitly_convertible(isq::mass * pow<2>(isq::speed_of_light_in_vacuum), isq::rest_energy));
static_assert(utility::implicitly_convertible(pow<2>(isq::elementary_charge) /
                                                (isq::electric_constant * isq::Bohr_radius),
                                              isq::Hartree_energy));
// a magneton is a magnitude of a magnetic moment, and spin and total angular momentum are both
// angular momenta, but different ones
static_assert(utility::implicitly_convertible(isq::Bohr_magneton, isq::magnetic_moment));
static_assert(utility::implicitly_convertible(isq::nuclear_magneton, isq::magnetic_moment));
static_assert(utility::implicitly_convertible(isq::spin, isq::angular_momentum));
static_assert(utility::implicitly_convertible(isq::total_angular_momentum, isq::angular_momentum));
static_assert(!utility::implicitly_convertible(isq::spin, isq::total_angular_momentum));
static_assert(!utility::implicitly_convertible(isq::total_angular_momentum, isq::spin));
// μ = γ J (ISO 80000-10 item 10-12.1), for a spin or for a total angular momentum
static_assert(utility::implicitly_convertible(isq::magnetic_moment / isq::spin, isq::gyromagnetic_ratio));
static_assert(utility::implicitly_convertible(isq::magnetic_moment / isq::total_angular_momentum,
                                              isq::gyromagnetic_ratio));
// ω_c = q B / m carries no phase angle, so it reaches an angular frequency only explicitly
static_assert(utility::explicitly_convertible(isq::electric_charge * isq::magnetic_flux_density / isq::mass,
                                              isq::cyclotron_angular_frequency));
static_assert(!utility::implicitly_convertible(isq::electric_charge * isq::magnetic_flux_density / isq::mass,
                                               isq::cyclotron_angular_frequency));
static_assert(get_kind(isq::mass_excess) == get_kind(isq::mass));
static_assert(utility::implicitly_convertible(isq::mass_excess, isq::mass));

// A = Z + N (ISO 80000-10, item 10-1.3): the atomic and the neutron number are nucleon numbers, but
// neither is the other, and a nucleon number counts particles, so it doesn't mix with a photon number
static_assert(utility::implicitly_convertible(isq::atomic_number, isq::nucleon_number));
static_assert(utility::implicitly_convertible(isq::neutron_number, isq::nucleon_number));
static_assert(!utility::implicitly_convertible(isq::atomic_number, isq::neutron_number));
static_assert(!utility::implicitly_convertible(isq::neutron_number, isq::atomic_number));
static_assert(!utility::implicitly_convertible(isq::nucleon_number, isq::atomic_number));
static_assert(get_kind(isq::nucleon_number) != get_kind(isq::photon_number));
static_assert((isq::atomic_number(1 * one) + isq::neutron_number(1 * one)).quantity_spec == isq::nucleon_number);
static_assert(utility::implicitly_convertible(isq::electric_charge / isq::elementary_charge, isq::charge_number));
static_assert(utility::implicitly_convertible(isq::mass_excess / isq::unified_atomic_mass_constant,
                                              isq::relative_mass_excess));
static_assert(utility::implicitly_convertible(isq::relative_mass_excess / isq::nucleon_number, isq::packing_fraction));

// a decay constant shares the unit 1/s with an activity and a frequency, but an activity is a decay
// constant times a number of nuclei, so the decay constant is a root of its own and mixes with neither
static_assert(get_kind(isq::decay_constant) != get_kind(isq::activity));
static_assert(get_kind(isq::decay_constant) != get_kind(isq::frequency));
static_assert(!utility::implicitly_convertible(isq::decay_constant, isq::activity));
static_assert(!utility::implicitly_convertible(isq::activity, isq::decay_constant));
static_assert(!utility::implicitly_convertible(isq::decay_constant, isq::frequency));
static_assert(!utility::implicitly_convertible(isq::frequency, isq::decay_constant));
static_assert(!UnitOf<struct si::becquerel, isq::decay_constant>);
static_assert(utility::implicitly_convertible(inverse(isq::decay_constant), isq::mean_duration_of_life));
static_assert(utility::implicitly_convertible(isq::activity / isq::mass, isq::specific_activity));

// a cross section has the dimension of an area, but it is an effective target area for a nuclear
// reaction (ISO 80000-10, item 10-38.1), so it is a strict kind and does not mix with plain area;
// a total cross section sums partial cross sections and stays in the same kind
static_assert(get_kind(isq::cross_section) != get_kind(isq::area));
static_assert(!utility::implicitly_convertible(isq::cross_section, isq::area));
static_assert(!utility::implicitly_convertible(isq::area, isq::cross_section));
static_assert(utility::explicitly_convertible(isq::cross_section, isq::area));
template<template<auto, typename> typename Q>
concept cross_section_adds_to_area =
  requires(Q<isq::cross_section[m2], double> lhs, Q<isq::area[m2], double> rhs) { lhs + rhs; };
static_assert(!cross_section_adds_to_area<quantity>);
static_assert(get_kind(isq::total_cross_section) == get_kind(isq::cross_section));
static_assert(utility::implicitly_convertible(isq::total_cross_section, isq::cross_section));
static_assert(requires { isq::total_cross_section(1. * m2) + isq::cross_section(1. * m2); });
static_assert(get_kind(isq::kerma_rate) == get_kind(isq::absorbed_dose_rate));
static_assert(get_kind(isq::kerma_rate) != get_kind(isq::dose_equivalent_rate));
static_assert(isq::kerma_rate(1. * Gy / s) == isq::absorbed_dose_rate(1. * Gy / s));
static_assert(requires { isq::kerma_rate(1. * Gy / s) + isq::absorbed_dose_rate(1. * Gy / s); });
static_assert(utility::implicitly_convertible(isq::kerma_rate, isq::absorbed_dose_rate));
template<template<auto, typename> typename Q>
concept kerma_rate_adds_to_dose_equivalent_rate = requires {
  Q<isq::kerma_rate[Gy / s], double>(1. * Gy / s) + Q<isq::dose_equivalent_rate[Sv / s], double>(1. * Sv / s);
};
static_assert(!kerma_rate_adds_to_dose_equivalent_rate<quantity>);

// an infinite multiplication factor is the multiplication factor of an infinite medium. For a thermal
// reactor only, it is the product of four factors (the four-factor formula), so the product needs a cast
static_assert(get_kind(isq::infinite_multiplication_factor) == get_kind(isq::multiplication_factor));
static_assert(utility::implicitly_convertible(isq::infinite_multiplication_factor, isq::multiplication_factor));
static_assert(!utility::implicitly_convertible(isq::multiplication_factor, isq::infinite_multiplication_factor));
inline constexpr auto four_factor_product = isq::neutron_yield_per_absorption * isq::fast_fission_factor *
                                            isq::resonance_escape_probability * isq::thermal_utilization_factor;
static_assert(utility::castable(four_factor_product, isq::infinite_multiplication_factor));
static_assert(!utility::implicitly_convertible(four_factor_product, isq::infinite_multiplication_factor));

// not every neutron absorbed in the fuel causes a fission, so the two neutron yields differ
static_assert(!utility::implicitly_convertible(isq::neutron_yield_per_fission, isq::neutron_yield_per_absorption));

static_assert(utility::implicitly_convertible(isq::reactor_time_constant, isq::time_constant));

// the stopping powers, ionization, and mobility follow from their definitions
static_assert(utility::implicitly_convertible(isq::energy / isq::distance, isq::total_linear_stopping_power));
static_assert(utility::implicitly_convertible(isq::total_linear_stopping_power / isq::mass_density,
                                              isq::total_mass_stopping_power));
static_assert(utility::implicitly_convertible(isq::electric_charge / isq::elementary_charge, isq::total_ionization));
static_assert(utility::implicitly_convertible(isq::kinetic_energy / isq::total_ionization,
                                              isq::average_energy_loss_per_elementary_charge_produced));
static_assert(utility::implicitly_convertible(isq::speed / isq::electric_field_strength, isq::mobility));

// the migration area is the sum of the slowing-down and diffusion areas, which no recipe can express,
// so their sum is a plain area and reaches the migration area only explicitly
static_assert(utility::implicitly_convertible(pow<1, 2>(isq::slowing_down_area), isq::slowing_down_length));
static_assert(utility::implicitly_convertible(pow<1, 2>(isq::diffusion_area), isq::diffusion_length));
static_assert(utility::implicitly_convertible(pow<1, 2>(isq::migration_area), isq::migration_length));
static_assert(!utility::implicitly_convertible(isq::slowing_down_area, isq::diffusion_area));
static_assert(!utility::implicitly_convertible(isq::diffusion_area, isq::slowing_down_area));
inline constexpr quantity migration_area_sum = isq::slowing_down_area(1. * m2) + isq::diffusion_area(2. * m2);
static_assert(migration_area_sum.quantity_spec == isq::area);
static_assert(!utility::implicitly_convertible(migration_area_sum.quantity_spec, isq::migration_area));
static_assert(utility::explicitly_convertible(migration_area_sum.quantity_spec, isq::migration_area));
static_assert(!utility::implicitly_convertible(isq::area, isq::migration_area));
static_assert(utility::explicitly_convertible(isq::area, isq::migration_area));

// a photon number counts photons, so it does not mix with plain ratios (as `isq::storage_capacity`)
static_assert(get_kind(isq::photon_number) != get_kind(isq::absorptance));
static_assert(!utility::implicitly_convertible(isq::photon_number, dimensionless));
static_assert(get_kind(isq::photon_flux) != get_kind(isq::frequency));
static_assert(get_kind(isq::photon_flux) != get_kind(isq::activity));

// ISO 80000-3 item 3-22 and ISO 80000-12 item 12-9.1: k = 2π/λ, so the wave vector roots in
// angular repetency, not repetency
static_assert(utility::implicitly_convertible(isq::wave_vector, isq::angular_repetency));
static_assert(!utility::implicitly_convertible(isq::wave_vector, isq::repetency));

// every count of discrete entities shares the `number_of_entities` root (itself a kind, so counts
// do not mix with plain ratios), and a photon count is additionally a kind of its own below it
static_assert(!utility::implicitly_convertible(dimensionless, isq::number_of_entities));
static_assert(!utility::implicitly_convertible(isq::photon_number, isq::number_of_entities));
static_assert(utility::explicitly_convertible(isq::photon_number, isq::number_of_entities));

// the energy densities of ISO 80000 parts 6, 7, and 8 share a common root
static_assert(utility::implicitly_convertible(isq::radiant_energy_density, isq::energy_density));
static_assert(utility::implicitly_convertible(isq::electromagnetic_energy_density, isq::energy_density));
static_assert(detail::find_common_quantity_spec(isq::radiant_energy_density, isq::electromagnetic_energy_density) ==
              isq::energy_density);
static_assert(utility::implicitly_convertible(isq::sound_energy_density, isq::energy_density));
static_assert(detail::find_common_quantity_spec(isq::radiant_energy_density, isq::sound_energy_density) ==
              isq::energy_density);
static_assert(detail::find_common_quantity_spec(isq::electromagnetic_energy_density, isq::sound_energy_density) ==
              isq::energy_density);

// physical chemistry and molecular physics hierarchy relations
static_assert(utility::implicitly_convertible(isq::mass / isq::amount_of_substance, isq::molar_mass));
static_assert(utility::implicitly_convertible(isq::amount_of_substance / isq::volume,
                                              isq::amount_of_substance_concentration));
// the molar energies follow the tree of the energies they divide
static_assert(utility::implicitly_convertible(isq::enthalpy / isq::amount_of_substance, isq::molar_enthalpy));
static_assert(utility::implicitly_convertible(isq::molar_Gibbs_energy, isq::molar_internal_energy));
static_assert(!utility::implicitly_convertible(isq::molar_internal_energy, isq::molar_Gibbs_energy));
static_assert(!utility::implicitly_convertible(isq::molar_Helmholtz_energy, isq::molar_enthalpy));
static_assert(utility::implicitly_convertible(isq::molecular_concentration, isq::number_density));
// the mass of one substance per volume of a mixture is not the density of the mixture
static_assert(!utility::implicitly_convertible(isq::mass_concentration, isq::mass_density));
static_assert(!utility::implicitly_convertible(isq::mass_density, isq::mass_concentration));

// condensed matter physics hierarchy relations
// Bloch's theorem adds a reciprocal lattice vector to a wave vector, so item 12-2.1 has to be a
// wave vector; both scale with 2π, which is why the wave vector roots in angular repetency
static_assert(utility::implicitly_convertible(isq::angular_reciprocal_lattice_vector, isq::wave_vector));
static_assert(get_kind(isq::angular_reciprocal_lattice_vector) == get_kind(isq::wave_vector));
static_assert(utility::implicitly_convertible(isq::Fermi_angular_wavenumber, isq::angular_repetency));
static_assert(!utility::implicitly_convertible(isq::Fermi_angular_wavenumber, isq::repetency));

// the carrier densities of item 12-29 share one kind, because `n * p == pow<2>(n_i)` relates them
// across species (ISO 80000-12 item 12-29.3)
static_assert(detail::find_common_quantity_spec(isq::electron_density, isq::hole_density) == isq::number_density);
static_assert(utility::implicitly_convertible(isq::electron_density * isq::hole_density, pow<2>(isq::number_density)));
static_assert(utility::explicitly_convertible(pow<1, 2>(isq::electron_density * isq::hole_density),
                                              isq::intrinsic_carrier_density));

// a quantity converts implicitly from and to its own equation also when that equation names its parent:
// pairing the modulus with the stress would leave the strain without a partner
static_assert(utility::implicitly_convertible(isq::normal_stress / isq::relative_linear_strain,
                                              isq::modulus_of_elasticity));
static_assert(utility::implicitly_convertible(isq::modulus_of_elasticity,
                                              isq::normal_stress / isq::relative_linear_strain));
static_assert(utility::implicitly_convertible(isq::shear_stress / isq::shear_strain, isq::modulus_of_rigidity));
static_assert(utility::implicitly_convertible(isq::pressure / isq::relative_volume_strain,
                                              isq::modulus_of_compression));

// vibrational modes and electronic states are both counts, but adding one to the other is
// meaningless, so each is a kind of its own below the shared count parent
static_assert(!utility::implicitly_convertible(isq::number_of_states, isq::number_of_vibrational_modes));
static_assert(!utility::implicitly_convertible(dimensionless, isq::number_of_states));
static_assert(utility::explicitly_convertible(isq::number_of_states, isq::number_of_entities));

// an atomic scattering factor is an amplitude relative to a single electron, not a ratio of two
// quantities of the same kind
static_assert(!utility::implicitly_convertible(dimensionless, isq::atomic_scattering_factor));
static_assert(utility::implicitly_convertible(isq::structure_factor, isq::atomic_scattering_factor));

// the transition temperatures and critical flux densities compare through their shared parents
static_assert(detail::find_common_quantity_spec(isq::Curie_temperature, isq::Neel_temperature) ==
              isq::critical_thermodynamic_temperature);
static_assert(detail::find_common_quantity_spec(isq::lower_critical_magnetic_flux_density,
                                                isq::upper_critical_magnetic_flux_density) ==
              isq::critical_magnetic_flux_density);


// distinct roots of one dimension stay apart inside products unless an equation relates them
static_assert(!utility::castable(isq::frequency * isq::width, isq::activity* isq::length));
static_assert(utility::implicitly_convertible(isq::radiant_intensity * isq::solid_angular_measure, isq::radiant_flux));
static_assert(!utility::castable(isq::irradiance / isq::wavelength, isq::spectral_radiant_exitance));
// radiance is radiant intensity per area, and radiant intensity is radiant flux per solid angle. The
// solid angle doesn't drop out, as between `illuminance` and `cd/m²`
static_assert(!utility::castable(isq::radiance, isq::radiant_flux / isq::area));

// a twin, defined as a quantity of another tree times a dimensionless remainder with a strict kind
// (ω = 2π f, modeled as `phase_angle * frequency`), stays apart from that tree unless the other side
// brings the kind or the twin's own side cancels it
static_assert(!utility::castable(pow<2>(isq::frequency), pow<2>(isq::angular_frequency)));
static_assert(!utility::castable(isq::frequency / isq::length, isq::angular_frequency / isq::width));
static_assert(!utility::castable(pow<2>(isq::angular_frequency), kind_of<pow<2>(isq::frequency)>));
static_assert(!utility::castable(isq::illuminance, kind_of<isq::luminous_intensity / pow<2>(isq::length)>));
// also where only a named target's equation brings the twin in
static_assert(!UnitOf<decltype(one / (Hz * m3)), isq::density_of_vibrational_states>);
static_assert(UnitOf<decltype(s / m3), isq::density_of_vibrational_states>);
static_assert(utility::explicitly_convertible(isq::angular_measure * isq::frequency, isq::angular_frequency));
static_assert(utility::implicitly_convertible(isq::frequency * isq::wavelength, isq::phase_speed));
static_assert(utility::implicitly_convertible(isq::luminous_intensity * isq::solid_angular_measure,
                                              isq::luminous_flux));

// a kind of `frequency` doesn't take an angle beside it, so the two-step route from it to `angular_frequency`
// through `phase_angle * frequency` is closed, also for the kind factor of a mixed source
static_assert(!utility::castable(kind_of<isq::frequency>, isq::phase_angle* isq::frequency));
static_assert(!utility::castable(isq::phase_angle * isq::frequency, kind_of<isq::frequency>));
static_assert(utility::implicitly_convertible(isq::phase_angle * isq::frequency, isq::angular_frequency));
static_assert(!utility::castable(kind_of<isq::frequency> * isq::mass, isq::angular_measure / isq::time * isq::mass));

// trading one strict kind for another is not a conversion
static_assert(!utility::castable(isq::photon_flux / isq::solid_angular_measure, isq::transfer_rate));

// the unit of a product measures the product: `kg m² rad/s` carries one angle, and `angular_velocity *
// moment_of_inertia` carries one and takes one away again (a moment of inertia is defined over an
// angular velocity), so for a kind source the target's angles are compared before they net out
static_assert(
  utility::implicitly_convertible(kind_of<isq::angular_measure * isq::mass * pow<2>(isq::length) / isq::time>,
                                  isq::angular_velocity* isq::moment_of_inertia));
// from a kind, a sibling pairing that would refuse waits while a remaining factor mentions the tree, however
// deep: the angle of `rad/s` is for the `angular_displacement` inside `angular_velocity`, not for the
// `rotation` beside it, and inside `angular_acceleration` it sits two equations down
static_assert(utility::implicitly_convertible(kind_of<isq::angular_measure / isq::time>,
                                              isq::rotation* isq::angular_velocity));
static_assert(utility::implicitly_convertible(kind_of<isq::angular_measure / pow<2>(isq::time)>,
                                              isq::rotation* isq::angular_acceleration));
// the factor that brings the angle is expanded before a deeper one that would cancel it: the
// `angular_velocity` in `angular_velocity * moment_of_inertia * rotation` is the one the angle of
// `kg m² rad/s` belongs to, and the `rotation` beside it is only a number
static_assert(
  utility::implicitly_convertible(kind_of<isq::angular_measure * isq::mass * pow<2>(isq::length) / isq::time>,
                                  isq::angular_velocity* isq::moment_of_inertia* isq::rotation));
static_assert(
  utility::implicitly_convertible(kind_of<isq::angular_measure * isq::mass * pow<2>(isq::length) / isq::time>,
                                  isq::rotation* isq::moment_of_inertia* isq::angular_velocity* isq::rotation));
// a typed product too: `angular_velocity` pairs with nothing, so its equation is expanded, and the
// `rotation` beside the angle is only a number, as in the spelled-out form
static_assert(utility::implicitly_convertible(isq::rotation * isq::angular_velocity, isq::angular_measure / isq::time));
static_assert(utility::implicitly_convertible(isq::rotation * isq::angular_displacement / isq::duration,
                                              isq::angular_measure / isq::time));
// a duration over a duration is a plain number, so the equation of `logarithmic_decrement` becomes a
// power factor explicitly, as `dimensionless` does, while the named quantities are siblings
static_assert(utility::explicitly_convertible(isq::damping_coefficient * isq::period_duration, isq::power_factor));
static_assert(!utility::implicitly_convertible(isq::damping_coefficient * isq::period_duration, isq::power_factor));
static_assert(!utility::explicitly_convertible(isq::logarithmic_decrement, isq::power_factor));
static_assert(utility::castable(isq::logarithmic_decrement, isq::power_factor));
// at any depth: the factor that brings the angle in can sit a second equation down
// (`angular_acceleration` is defined over `angular_velocity`), repeat, or come with several numbers
static_assert(
  utility::implicitly_convertible(kind_of<isq::angular_measure * isq::mass * pow<2>(isq::length) / pow<2>(isq::time)>,
                                  isq::angular_acceleration* isq::moment_of_inertia* isq::rotation));
static_assert(utility::implicitly_convertible(
  kind_of<pow<2>(isq::angular_measure) * pow<2>(isq::mass) * pow<4>(isq::length) / pow<2>(isq::time)>,
  pow<2>(isq::angular_velocity) * pow<2>(isq::moment_of_inertia) * isq::rotation));
static_assert(utility::implicitly_convertible(
  kind_of<isq::angular_measure * isq::mass * pow<2>(isq::length) / isq::time>,
  isq::rotation* isq::rotation* isq::rotation* isq::angular_velocity* isq::moment_of_inertia));
// an angle the user divides by, or a solid angle in place of the angle, is still not matched
static_assert(!utility::implicitly_convertible(
  kind_of<isq::angular_measure * isq::mass * pow<2>(isq::length) / isq::time>,
  isq::angular_velocity* isq::moment_of_inertia* isq::rotation / isq::angular_measure));
static_assert(!utility::castable(kind_of<isq::solid_angular_measure * isq::mass * pow<2>(isq::length) / isq::time>,
                                 isq::angular_velocity* isq::moment_of_inertia* isq::rotation));
// neither reading lets a quantity of another tree in
static_assert(!utility::castable(kind_of<isq::energy * isq::mass>, isq::torque* isq::mass));
static_assert(!utility::castable(kind_of<isq::frequency * isq::duration>, isq::activity* isq::period_duration));

// angular repetency carries the angle like angular frequency does (k = 2π/λ), so a phase speed
// converts to `length / time` implicitly and a plain 1/λ is only explicitly an angular repetency
static_assert(utility::implicitly_convertible(isq::phase_speed, isq::length / isq::time));
static_assert(utility::implicitly_convertible(isq::angular_frequency / isq::angular_repetency, isq::speed));
static_assert(!utility::implicitly_convertible(inverse(isq::wavelength), isq::angular_repetency));
static_assert(utility::explicitly_convertible(inverse(isq::wavelength), isq::angular_repetency));

// phase speed and group speed are speeds (ISO 80000-3 3-23.1, 3-23.2), so they reach `speed` implicitly,
// a speed reaches them explicitly, and one is the other only by a cast; the phase speed of
// electromagnetic waves (IEC 80000-6 6-35.1) is a phase speed
static_assert(utility::implicitly_convertible(isq::phase_speed, isq::speed));
static_assert(utility::implicitly_convertible(isq::group_speed, isq::speed));
static_assert(!utility::implicitly_convertible(isq::speed, isq::group_speed));
static_assert(utility::explicitly_convertible(isq::speed, isq::group_speed));
static_assert(!utility::explicitly_convertible(isq::phase_speed, isq::group_speed));
static_assert(utility::castable(isq::phase_speed, isq::group_speed));
static_assert(utility::implicitly_convertible(kind_of<isq::speed>, isq::phase_speed));
static_assert(utility::implicitly_convertible(isq::phase_speed_of_electromagnetic_waves, isq::phase_speed));

// inductance and reluctance are defined over the total magnetic flux (IEC 80000-6 6-41.1, 6-39), so
// an inductance's equation is a permeance's only explicitly (magnetic tension is a child of current)
static_assert(utility::implicitly_convertible(isq::total_magnetic_flux / isq::electric_current, isq::inductance));
static_assert(!utility::implicitly_convertible(isq::inductance, isq::permeance));
static_assert(utility::explicitly_convertible(isq::total_magnetic_flux / isq::electric_current, isq::permeance));

// entropy is defined over heat (the thermodynamic definition dS = δQ/T, and ISO 80000-5 item 5-15
// gives heat capacity as dQ/dT), so entropy has the same equation as heat capacity but a different
// root
static_assert(utility::implicitly_convertible(isq::heat / isq::thermodynamic_temperature, isq::entropy));
static_assert(utility::implicitly_convertible(isq::heat / isq::thermodynamic_temperature, isq::heat_capacity));
static_assert(!utility::castable(isq::entropy, isq::heat_capacity));

// the magnetic and electric constants are the vacuum values of permeability and permittivity
// (IEC 80000-6 6-26.1, 6-14.1), so the relative quantities are ratios inside one tree
static_assert(utility::implicitly_convertible(isq::magnetic_constant, isq::permeability));
static_assert(!utility::implicitly_convertible(isq::permeability, isq::magnetic_constant));
static_assert(utility::explicitly_convertible(isq::permeability, isq::magnetic_constant));
static_assert(utility::implicitly_convertible(isq::electric_constant, isq::permittivity));
static_assert(utility::implicitly_convertible(isq::permeability / isq::magnetic_constant, isq::relative_permeability));
static_assert(!utility::implicitly_convertible(isq::magnetic_flux_density, isq::magnetic_constant* isq::magnetization));

// the propagation coefficient is the complex parent of attenuation and phase coefficient (ISO 80000-3 3-26)
static_assert(utility::implicitly_convertible(isq::attenuation, isq::propagation_coefficient));
// the phase coefficient's equation carries a phase angle that the propagation coefficient doesn't,
// so even this upcast is explicit: a strict kind is left explicitly on every path
static_assert(!utility::implicitly_convertible(isq::phase_coefficient, isq::propagation_coefficient));
static_assert(utility::explicitly_convertible(isq::phase_coefficient, isq::propagation_coefficient));
static_assert(!utility::implicitly_convertible(isq::phase_coefficient * isq::path_length, dimensionless));
static_assert(!utility::implicitly_convertible(pow<2>(isq::phase_coefficient), pow<2>(isq::propagation_coefficient)));
static_assert(!utility::explicitly_convertible(isq::attenuation, isq::phase_coefficient));
static_assert(utility::castable(isq::attenuation, isq::phase_coefficient));
static_assert(utility::castable(inverse(isq::repetency), isq::height));
static_assert(!utility::explicitly_convertible(inverse(isq::repetency), isq::height));
static_assert(utility::implicitly_convertible(isq::phase_angle / isq::path_length, isq::phase_coefficient));

// a product's unit may carry more angles than its quantity specification (moment of inertia is
// defined as angular_momentum / angular_velocity). The units are equivalent, so the explicit
// constructor keeps the value as is
static_assert(quantity<isq::kinetic_energy[J]>(isq::moment_of_inertia(2. * kg * m2) *
                                               isq::angular_velocity(3. * rad / s) *
                                               isq::angular_velocity(3. * rad / s))
                .numerical_value_in(J) == 18.);
static_assert(
  quantity<isq::power[W]>(isq::torque(3. * N * m) * isq::angular_velocity(2. * rad / s)).numerical_value_in(W) == 6.);

// rotational mechanics under plain isq needs an explicit conversion. Torque has no angle and angular
// velocity has one.
static_assert(!utility::implicitly_convertible(isq::torque * isq::angular_velocity, isq::power));
static_assert(utility::explicitly_convertible(isq::torque * isq::angular_velocity, isq::power));

// so does the work of a torque, W = τ·θ. Torque and energy are of one dimension and of different
// trees, but the angle left beside them relates them, so the conversion isn't refused. Without the
// angle the two stay apart.
static_assert(!utility::implicitly_convertible(isq::torque * isq::angular_measure, isq::energy));
static_assert(utility::explicitly_convertible(isq::torque * isq::angular_measure, isq::energy));
static_assert(utility::explicitly_convertible(isq::torque * isq::angular_measure, isq::mechanical_work));
static_assert(utility::explicitly_convertible(isq::torque * isq::rotational_displacement, isq::mechanical_work));
static_assert(utility::explicitly_convertible(isq::energy, isq::torque* isq::angular_measure));
static_assert(utility::explicitly_convertible(isq::torque * isq::angular_measure / isq::duration,
                                              isq::energy / isq::duration));
static_assert(utility::explicitly_convertible(isq::torque * isq::angular_measure / isq::duration, isq::power));
static_assert(utility::explicitly_convertible(isq::force * isq::radius * isq::angular_measure, isq::energy));
static_assert(utility::explicitly_convertible(isq::energy / isq::angular_measure, isq::torque));
static_assert(!utility::castable(isq::torque, isq::energy));
static_assert(!utility::castable(isq::torque * dimensionless, isq::energy));
static_assert(!utility::castable(isq::torque * isq::storage_capacity, isq::energy));
static_assert(quantity<isq::mechanical_work[J]>(isq::torque(3. * N * m) * isq::angular_measure(2. * rad))
                .numerical_value_in(J) == 6.);

// a domain quantity defined as the work of a torque; the angle in its equation makes it a quantity
// that reaches its parent only explicitly
QUANTITY_SPEC(rotational_work, isq::mechanical_work, isq::torque* isq::angular_measure);
static_assert(utility::implicitly_convertible(isq::torque * isq::angular_measure, rotational_work));
static_assert(!utility::implicitly_convertible(rotational_work, isq::mechanical_work));
static_assert(utility::explicitly_convertible(rotational_work, isq::mechanical_work));
static_assert(rotational_work(isq::torque(3. * N * m) * isq::angular_measure(2. * rad)).numerical_value_in(J) == 6.);

// a factor common to both sides doesn't change how they relate
static_assert(!utility::implicitly_convertible(isq::phase_coefficient * isq::mass,
                                               isq::propagation_coefficient* isq::mass));
static_assert(utility::explicitly_convertible(isq::phase_coefficient * isq::mass,
                                              isq::propagation_coefficient* isq::mass));
static_assert(!utility::castable(isq::radiant_intensity * isq::mass, isq::radiant_flux* isq::mass));
static_assert(utility::implicitly_convertible(isq::velocity * isq::length / isq::time, isq::velocity* isq::speed));

// special cases: each one is a deliberate rule described in the user's guide chapter "Quantity
// Specification Conversions". A simplification of the engine must keep every line below.

// `dimensionless` is a named quantity, so the tree rule decides before any factor cancels
static_assert(utility::implicitly_convertible(isq::rotation, dimensionless));
static_assert(!utility::implicitly_convertible(isq::angular_measure, dimensionless));
static_assert(utility::explicitly_convertible(isq::angular_measure, dimensionless));

// a strict kind behaves much like a dimension: it doesn't convert to its inverse
static_assert(!utility::castable(isq::angular_measure, inverse(isq::angular_measure)));

// the library defines a solid angle (ISO 80000-3 3-8) as an area over the square of a radius, which
// the square of an angle (arc length over radius) reaches, so an angle squared is a solid angle explicitly and
// `rad * rad` measures one; a single angle and the cube of an angle are not
static_assert(utility::explicitly_convertible(pow<2>(isq::angular_measure), isq::solid_angular_measure));
static_assert(!utility::implicitly_convertible(pow<2>(isq::angular_measure), isq::solid_angular_measure));
static_assert(utility::explicitly_convertible(isq::solid_angular_measure, pow<2>(isq::angular_measure)));
static_assert(UnitOf<decltype(rad * rad), isq::solid_angular_measure>);
static_assert(UnitOf<decltype(deg * deg), isq::solid_angular_measure>);
static_assert(!UnitOf<decltype(sr), pow<2>(isq::angular_measure)>);
static_assert(!utility::castable(isq::angular_measure, isq::solid_angular_measure));
static_assert(!UnitOf<decltype(rad), isq::solid_angular_measure>);
static_assert(!UnitOf<decltype(sr), isq::angular_measure>);
static_assert(!utility::castable(pow<3>(isq::angular_measure), isq::solid_angular_measure));
static_assert(!UnitOf<decltype(rad * rad * rad), isq::solid_angular_measure>);
static_assert(utility::explicitly_convertible(pow<2>(isq::phase_angle), isq::solid_angular_measure));
static_assert(utility::explicitly_convertible(pow<2>(isq::rotational_displacement), isq::solid_angular_measure));

// one strict kind lost and another gained is `none`, even with a factor common to both sides
static_assert(!utility::castable(isq::angular_measure * isq::length, isq::solid_angular_measure* isq::length));

// the kind boundary nets each side first: an angle in the numerator and one in the denominator
// of the source cancel, so nothing is lost
static_assert(!utility::implicitly_convertible(isq::angular_velocity * isq::radius / isq::speed, dimensionless));
static_assert(utility::explicitly_convertible(isq::angular_velocity * isq::radius / isq::speed, dimensionless));
static_assert(utility::implicitly_convertible(isq::angular_velocity * isq::radius / isq::angular_measure / isq::speed,
                                              dimensionless));

// a source kind is exempt from the cap on a kind gained in an equation: `kg m²` is a unit of
// `moment_of_inertia`, which is defined over `angular_velocity`
static_assert(utility::implicitly_convertible(kind_of<isq::mass * pow<2>(isq::length)>, isq::moment_of_inertia));

// but a sub-kind is another kind, so a kind of its parent reaches it only explicitly, whether the
// sub-kind is the target or a factor of it
static_assert(!utility::implicitly_convertible(kind_of<dimensionless>, isq::angular_measure));
static_assert(utility::explicitly_convertible(kind_of<dimensionless>, isq::angular_measure));
static_assert(!utility::implicitly_convertible(kind_of<isq::mass_density>, isq::mass_concentration_of_water));
static_assert(!utility::implicitly_convertible(kind_of<isq::mass / pow<3>(isq::length)>,
                                               isq::mass_concentration_of_water));
static_assert(!utility::implicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_measure / isq::time));
static_assert(utility::explicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_measure / isq::time));

// a phase angle is an angle, not a kind of its own, so `rad` reaches it and the quantities defined over it
static_assert(utility::implicitly_convertible(kind_of<isq::angular_measure>, isq::phase_angle));
static_assert(utility::implicitly_convertible(kind_of<isq::angular_measure / isq::time>, isq::angular_frequency));
static_assert(utility::implicitly_convertible(kind_of<isq::angular_measure / isq::length>, isq::angular_repetency));
static_assert(!utility::implicitly_convertible(kind_of<isq::angular_measure>, isq::loss_angle));

// angular frequency is defined as ω = 2π f, the phase angle of one cycle times the frequency, so a
// phase angle times an activity is no angular frequency, and a typed phase angle per duration reaches it
// only explicitly
static_assert(utility::implicitly_convertible(isq::phase_angle * isq::frequency, isq::angular_frequency));
static_assert(!utility::castable(isq::phase_angle * isq::activity, isq::angular_frequency));
static_assert(!utility::implicitly_convertible(isq::phase_angle / isq::duration, isq::angular_frequency));
static_assert(utility::explicitly_convertible(isq::phase_angle / isq::duration, isq::angular_frequency));

// a kind that gains a strict kind while the target doesn't reach the tree of a named factor of the
// kind has no conversion: 50 Hz is not 50 rad/s, while `1/s` becomes `rad/s` explicitly
static_assert(!utility::castable(kind_of<isq::frequency>, isq::angular_measure / isq::time));
static_assert(!utility::castable(kind_of<isq::activity>, isq::angular_measure / isq::time));
static_assert(utility::explicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_measure / isq::time));
static_assert(utility::implicitly_convertible(kind_of<isq::frequency>, inverse(isq::time)));

// and the other way round, into a kind: a kind that loses a strict kind while it doesn't reach the
// tree of a named factor of the target kind has no conversion either, so `rad/s` is no `Hz`
static_assert(!utility::castable(kind_of<isq::angular_measure / isq::time>, kind_of<isq::frequency>));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure / isq::time>, inverse(isq::time)));

// the engine can't tell a cycle from a radian, so a kind target without the angle is out of reach also
// where no 2π is involved; a unit without the angle, or a typed target, still gets there
static_assert(!utility::castable(kind_of<isq::force * isq::length * isq::angular_measure>, kind_of<isq::energy>));
static_assert(!utility::castable(kind_of<isq::angular_measure * isq::length / isq::time>, kind_of<isq::speed>));
static_assert(!utility::castable(kind_of<isq::angular_measure * isq::mass * isq::length / isq::time>,
                                 kind_of<isq::momentum>));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure * isq::length / isq::time>,
                                              kind_of<isq::length / isq::time>));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure * isq::length / isq::time>, isq::speed));

// a typed target names the quantity it wants, so dropping the angle into it stays explicit, also where
// the ISQ definition has no angle, as for angular momentum
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure / isq::time>, isq::frequency));
static_assert(utility::explicitly_convertible(
  kind_of<isq::mass * pow<2>(isq::length) * isq::angular_measure / isq::time>, isq::angular_momentum));
static_assert(!utility::implicitly_convertible(
  kind_of<isq::mass * pow<2>(isq::length) * isq::angular_measure / isq::time>, isq::angular_momentum));
static_assert(
  utility::explicitly_convertible(kind_of<isq::mass * pow<2>(isq::length) * isq::angular_measure / isq::time>,
                                  kind_of<isq::mass * pow<2>(isq::length) / isq::time>));
static_assert(utility::implicitly_convertible(kind_of<isq::mass * pow<2>(isq::length) / isq::time>,
                                              isq::angular_momentum));

// the factors that the equations of a kind bring in pair as kinds of their kind roots, so the
// wavelength inside `repetency` is any length for `height`, while in the typed quotient it is a
// sibling of `height`
static_assert(utility::implicitly_convertible(kind_of<inverse(isq::repetency)>, isq::height));
static_assert(utility::castable(inverse(isq::repetency), isq::height));
static_assert(!utility::explicitly_convertible(inverse(isq::repetency), isq::height));
// a plain number inside an equation stays what it is: the quality factor of `dose_equivalent` is no
// strain, so `Sv` doesn't measure an absorbed dose times a strain
static_assert(!utility::explicitly_convertible(kind_of<isq::dose_equivalent>,
                                               isq::absorbed_dose* isq::relative_linear_strain));
static_assert(!UnitOf<decltype(Sv), isq::absorbed_dose * isq::relative_linear_strain>);
// also as a kind factor beside a typed one, so that a common factor doesn't change the verdict
static_assert(!utility::explicitly_convertible(kind_of<isq::dose_equivalent> * isq::mass,
                                               isq::absorbed_dose* isq::relative_linear_strain* isq::mass));
static_assert(utility::castable(kind_of<isq::dose_equivalent> * isq::mass,
                                isq::absorbed_dose* isq::relative_linear_strain* isq::mass));

// different roots of one dimension stay apart unless an equation of one mentions the other's tree
static_assert(!utility::castable(isq::frequency * isq::width, isq::activity* isq::length));
static_assert(utility::implicitly_convertible(isq::radiant_intensity * isq::solid_angular_measure, isq::radiant_flux));

// expanding a target quantity ranks as the downcast from its defining ancestor: `frequency` defines
// its equation, and `time` meets `period_duration` as a downcast
static_assert(utility::implicitly_convertible(inverse(isq::period_duration), isq::frequency));
static_assert(!utility::implicitly_convertible(inverse(isq::time), isq::frequency));
static_assert(utility::explicitly_convertible(inverse(isq::time), isq::frequency));
static_assert(utility::implicitly_convertible(isq::frequency, inverse(isq::time)));

// The verdict doesn't depend on the names of the quantities. `speed` and a climb rate tie as the
// deepest factors, and a name decides which one expands first. Twins that differ only in their names,
// one sorting before `mp_units::isq` and one after it, must convert alike, with the best rank over
// every order of expansion.
inline constexpr auto width_by_height_rate = isq::width * isq::height / pow<2>(isq::time);

static_assert(utility::explicitly_convertible(isq::speed * ::aaa_isq_test_climb, width_by_height_rate));
static_assert(!utility::implicitly_convertible(isq::speed * ::aaa_isq_test_climb, width_by_height_rate));
static_assert(utility::explicitly_convertible(isq::speed * ::zzz_isq_test_climb, width_by_height_rate));
static_assert(!utility::implicitly_convertible(isq::speed * ::zzz_isq_test_climb, width_by_height_rate));
static_assert(utility::implicitly_convertible(width_by_height_rate, isq::speed* ::aaa_isq_test_climb));
static_assert(utility::implicitly_convertible(width_by_height_rate, isq::speed* ::zzz_isq_test_climb));
static_assert(utility::explicitly_convertible(inverse(isq::speed * ::aaa_isq_test_climb),
                                              inverse(width_by_height_rate)));
static_assert(utility::explicitly_convertible(inverse(isq::speed * ::zzz_isq_test_climb),
                                              inverse(width_by_height_rate)));

// the common quantity specification never depends on a name or on the argument order, and both
// operands always reach it implicitly
template<auto Q1, auto Q2, auto R>
concept common_quantity_spec_is =
  requires { detail::find_common_quantity_spec(Q1, Q2); } && (detail::find_common_quantity_spec(Q1, Q2) == R) &&
  (detail::find_common_quantity_spec(Q2, Q1) == R) && utility::implicitly_convertible(Q1, R) &&
  utility::implicitly_convertible(Q2, R);
template<auto T1, auto T2>
concept no_common_quantity_spec = requires {
  requires !requires { detail::find_common_quantity_spec(T1, T2); };
  requires !requires { detail::find_common_quantity_spec(T2, T1); };
};

// two interconvertible derived forms fold toward each other: `N * eq(M)` and `eq(N) * M` meet at
// `N * M`, whichever side of `mp_units::isq` the names sort on
static_assert(
  common_quantity_spec_is<::aaa_isq_test_area * pow<3>(isq::length), pow<2>(isq::length) * ::aaa_isq_test_volu,
                          ::aaa_isq_test_area* ::aaa_isq_test_volu>);
static_assert(
  common_quantity_spec_is<::zzz_isq_test_area * pow<3>(isq::length), pow<2>(isq::length) * ::zzz_isq_test_volu,
                          ::zzz_isq_test_area* ::zzz_isq_test_volu>);
// a named root against its own equation is the root, in both argument orders and for both names
static_assert(common_quantity_spec_is<::aaa_isq_test_climb, isq::height / isq::duration, ::aaa_isq_test_climb>);
static_assert(common_quantity_spec_is<::zzz_isq_test_climb, isq::height / isq::duration, ::zzz_isq_test_climb>);
// a result one operand reaches only explicitly is no result: the angle carried by
// `phase_coefficient` and the `storage_capacity` carried by `signal_energy_per_binary_digit` would
// be dropped by the kind root
static_assert(
  no_common_quantity_spec<isq::phase_coefficient * isq::path_length, isq::propagation_coefficient * isq::length>);
static_assert(no_common_quantity_spec<isq::signal_energy_per_binary_digit, isq::Fermi_energy>);
static_assert(no_common_quantity_spec<isq::angular_impulse, isq::energy * isq::time>);
// the engine expands the deeper side first, so `moment_of_force * time` reaches `action` (both
// expand to `mass * length² / time`) although it never reaches `energy * time` (a torque is no
// energy). The common specification follows the engine: `action`
static_assert(utility::implicitly_convertible(isq::moment_of_force * isq::time, isq::action));
static_assert(!utility::explicitly_convertible(isq::moment_of_force * isq::time, isq::energy* isq::time));
static_assert(common_quantity_spec_is<isq::action, isq::moment_of_force * isq::time, isq::action>);
// the kind root of a derived operand can be more specific than a named ancestor of the other
static_assert(common_quantity_spec_is<isq::area * isq::displacement_current_density, isq::magnetic_tension,
                                      isq::area * isq::electric_current_density>);
// a named ancestor reached through an equation beats the kind root
static_assert(common_quantity_spec_is<isq::potential_energy, isq::force * isq::displacement, isq::mechanical_energy>);
// two interconvertible derived forms that neither fold into each other nor differ in depth sum or
// factor count meet at their expansion
static_assert(common_quantity_spec_is<isq::duration * isq::electromagnetism_power, isq::force * isq::displacement,
                                      isq::mass * pow<2>(isq::length) / pow<2>(isq::duration)>);
// a shared factor with a fractional exponent is not canceled by the join (`sqrt(n * p)` against
// `n` meets at the kind root, not at `n^½ * number_density^½`), an integral one is
static_assert(common_quantity_spec_is<pow<1, 2>(isq::electron_density* isq::hole_density), isq::electron_density,
                                      isq::number_density>);
static_assert(
  common_quantity_spec_is<isq::arc_length / isq::radius, isq::area / pow<2>(isq::radius), isq::length / isq::radius>);

// The kind boundary lowers every verdict of the tree rule and of the kind rules, so a strict kind
// carried only by an equation is never dropped or gained implicitly. A child whose equation lacks
// its parent's angle is reached from the parent, or from a kind of it, and reaches the parent, only
// explicitly. Two siblings that each carry a strict kind the other lacks don't convert, bare,
// squared or in a product, while a sibling that carries one more kind than the other stays a cast.
// A strict-kind child on a hierarchy edge gains its own kind and lacks the angle, yet stays
// explicit both ways, and from a kind of the parent: the edge is not a trade between unrelated
// kinds.
QUANTITY_SPEC(turn_rate, isq::angular_velocity, inverse(isq::duration));
QUANTITY_SPEC(turn_rate_kind, isq::angular_velocity, inverse(isq::duration), strict_kind);
QUANTITY_SPEC(plain_ratio, dimensionless, isq::length / isq::width);
QUANTITY_SPEC(angled_ratio, dimensionless, isq::angular_measure* isq::length / isq::width);
QUANTITY_SPEC(solid_angled_ratio, dimensionless, isq::solid_angular_measure* isq::length / isq::width);

static_assert(!utility::implicitly_convertible(kind_of<isq::angular_velocity>, turn_rate));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_velocity>, turn_rate));
static_assert(!utility::implicitly_convertible(kind_of<isq::angular_velocity * isq::mass>, turn_rate* isq::mass));
static_assert(!utility::implicitly_convertible(kind_of<pow<2>(isq::angular_velocity)>, pow<2>(turn_rate)));
static_assert(!utility::implicitly_convertible(isq::angular_velocity, turn_rate));
static_assert(utility::explicitly_convertible(isq::angular_velocity, turn_rate));
static_assert(!utility::implicitly_convertible(turn_rate, isq::angular_velocity));
static_assert(utility::explicitly_convertible(turn_rate, isq::angular_velocity));
static_assert(!utility::castable(angled_ratio, solid_angled_ratio));
static_assert(!utility::castable(angled_ratio * isq::mass, solid_angled_ratio* isq::mass));
static_assert(!utility::castable(pow<2>(angled_ratio), pow<2>(solid_angled_ratio)));
static_assert(utility::castable(plain_ratio, angled_ratio));
static_assert(!utility::explicitly_convertible(plain_ratio, angled_ratio));
static_assert(utility::castable(pow<2>(plain_ratio), pow<2>(angled_ratio)));
// no common quantity specification either: `dimensionless`, their only shared ancestor and kind root,
// is reached by `plain_ratio` but only explicitly by a sibling that carries a strict kind, and a
// candidate one operand converts to only explicitly is never the result (engine note §9 item 12)
static_assert(no_common_quantity_spec<angled_ratio, solid_angled_ratio>);
static_assert(no_common_quantity_spec<plain_ratio, angled_ratio>);
static_assert(no_common_quantity_spec<pow<2>(plain_ratio), pow<2>(angled_ratio)>);
static_assert(no_common_quantity_spec<angled_ratio * isq::mass, solid_angled_ratio * isq::mass>);
static_assert(utility::explicitly_convertible(turn_rate_kind, isq::angular_velocity));
static_assert(!utility::implicitly_convertible(turn_rate_kind, isq::angular_velocity));
static_assert(utility::explicitly_convertible(isq::angular_velocity, turn_rate_kind));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_velocity>, turn_rate_kind));
static_assert(!utility::implicitly_convertible(kind_of<isq::angular_velocity>, turn_rate_kind));

// the child's own kind and the angle its parent carries are related kinds, so their trade is explicit
// wherever the two quantities meet: squared, in a product, in a quotient, and against the parent's
// equation. A trade with an unrelated kind stays `none`.
static_assert(utility::explicitly_convertible(pow<2>(turn_rate_kind), pow<2>(isq::angular_velocity)));
static_assert(!utility::implicitly_convertible(pow<2>(turn_rate_kind), pow<2>(isq::angular_velocity)));
static_assert(utility::explicitly_convertible(pow<2>(isq::angular_velocity), pow<2>(turn_rate_kind)));
static_assert(utility::explicitly_convertible(turn_rate_kind * isq::mass, isq::angular_velocity* isq::mass));
static_assert(utility::explicitly_convertible(turn_rate_kind / isq::length, isq::angular_velocity / isq::width));
static_assert(utility::explicitly_convertible(isq::angular_velocity / isq::width, turn_rate_kind / isq::length));
static_assert(utility::explicitly_convertible(turn_rate_kind, isq::angular_measure / isq::time));
static_assert(utility::explicitly_convertible(isq::angular_measure / isq::time, turn_rate_kind));
static_assert(!utility::castable(turn_rate_kind, isq::solid_angular_measure / isq::time));
static_assert(!utility::castable(isq::solid_angular_measure / isq::time, turn_rate_kind));
// the parent carries the angle in its numerator, so an angle gained in the other part is unrelated
static_assert(!utility::castable(turn_rate_kind, inverse(isq::duration* isq::angular_measure)));
static_assert(!utility::castable(inverse(isq::duration * isq::angular_measure), turn_rate_kind));
static_assert(!utility::castable(pow<2>(isq::angular_measure), pow<2>(isq::solid_angular_measure)));

// an ancestor and its descendant convert explicitly also when the kinds they trade are unrelated: the
// grandchild's own equation carries a count, and only its grandparent carries the angle
QUANTITY_SPEC(count_rate, turn_rate, isq::number_of_entities / isq::duration);
static_assert(utility::explicitly_convertible(count_rate, turn_rate));
static_assert(utility::explicitly_convertible(count_rate, isq::angular_velocity));
static_assert(utility::explicitly_convertible(isq::angular_velocity, count_rate));
static_assert(!utility::implicitly_convertible(count_rate, isq::angular_velocity));

// ISO 80000-3 item 3-1.3: a depth is measured downwards, opposite to an altitude, and to a height,
// which is a child of altitude in V2
static_assert(!utility::castable(isq::depth, isq::altitude));
static_assert(!utility::castable(isq::altitude, isq::depth));
static_assert(!utility::castable(isq::height, isq::depth));
static_assert(utility::implicitly_convertible(isq::depth, isq::length));
static_assert(utility::explicitly_convertible(isq::length, isq::depth));
static_assert(to_opposite<isq::depth>(isq::altitude(-10 * m)) == isq::depth(10 * m));
static_assert(to_opposite<isq::altitude>(isq::depth(10 * m)) == isq::altitude(-10 * m));

}  // namespace
