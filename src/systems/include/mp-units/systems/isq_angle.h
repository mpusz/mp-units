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
#include <mp-units/systems/angular.h>
#include <mp-units/systems/isq.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#include <mp-units/framework/reference.h>
#endif
// IWYU pragma: end_exports

/**
 * The ISQ with _angle_ as a base quantity
 *
 * Experimental. Every quantity of @ref isq that involves an angle is redefined here with an
 * _angle_ dimension, so that _torque_ and _angular momentum_, for example, carry one. All other
 * quantities are the ones of @ref isq.
 *
 * @code{.cpp}
 * using angular::unit_symbols::deg;
 * using angular::unit_symbols::rad;
 *
 * const quantity lever = isq_angle::position_vector(20 * cm);
 * const quantity force = isq_angle::force(500 * N);
 * const quantity angle = isq_angle::angular_measure(90. * deg);
 * const quantity torque =
 *   isq_angle::torque(lever * force * angular::sin(angle) / (1 * isq_angle::cotes_angle));
 * std::cout << torque.in(N * m / rad) << '\n';  // 100 m N/rad
 * @endcode
 *
 * @see [Strong Angular System](docs:users_guide/systems/strong_angular_system) in the User's Guide
 * @see [ISQ Angle System](docs:reference/systems_reference/systems/isq_angle) for every entity it defines
 */
MP_UNITS_EXPORT
namespace mp_units::isq_angle {

// Each quantity below has the recipe, character, and flags of its @ref isq counterpart, but with an
// angle dimension. Three things differ from @ref isq on purpose.
// - `angular_measure` and `solid_angular_measure` are not subkinds. In @ref isq the subkind keeps
//   them apart from dimensionless quantities, and here their dimension does it.
// - `rotation` (a number of revolutions) and `rotational_frequency` keep their @ref isq definitions
//   without an angle, so `rotational_frequency` (1/s) and `angular_velocity` (rad/s) have different
//   dimensions.
// - `propagation_coefficient` and `attenuation` keep their @ref isq definitions, as _attenuation_
//   carries no angle. `phase_coefficient` carries one, so it can't be the imaginary part of the
//   complex `propagation_coefficient` and is a kind of its own.

// space and time
QUANTITY_SPEC(cotes_angle_constant, angular::angle);  // 1 rad
QUANTITY_SPEC(angular_measure, angular::angle, cotes_angle_constant* isq::arc_length / isq::radius, possibly_negative);
QUANTITY_SPEC(solid_angular_measure, angular::solid_angle,
              pow<2>(cotes_angle_constant) * isq::area / pow<2>(isq::radius), non_negative);
QUANTITY_SPEC(rotational_displacement, angular_measure, cotes_angle_constant* isq::path_length / isq::radius,
              possibly_negative);
inline constexpr auto angular_displacement = rotational_displacement;
QUANTITY_SPEC(phase_angle, angular_measure);
QUANTITY_SPEC(angular_velocity, angular_displacement / isq::duration, quantity_tensor_order::vector);
QUANTITY_SPEC(angular_acceleration, angular_velocity / isq::duration);
QUANTITY_SPEC(angular_frequency, phase_angle* isq::frequency);  // ω = 2π f (ISO 80000-3 defines it as dφ/dt)
QUANTITY_SPEC(angular_repetency, phase_angle / isq::wavelength, non_negative);
inline constexpr auto angular_wavenumber = angular_repetency;
QUANTITY_SPEC(wave_vector, angular_repetency, quantity_tensor_order::vector);
QUANTITY_SPEC(phase_speed, isq::speed, angular_frequency / angular_repetency);
QUANTITY_SPEC(group_speed, isq::speed, angular_frequency / angular_repetency,
              possibly_negative);  // ISO: dω/dk, negative in backward-wave media
QUANTITY_SPEC(phase_coefficient, phase_angle / isq::path_length);

// mechanics
QUANTITY_SPEC(angular_momentum, isq::position_vector* isq::momentum / cotes_angle_constant);  // vector
QUANTITY_SPEC(moment_of_inertia, angular_momentum / angular_velocity, quantity_tensor_order::tensor);
QUANTITY_SPEC(moment_of_force, isq::position_vector* isq::force / cotes_angle_constant);  // vector
QUANTITY_SPEC(torque, moment_of_force, quantity_tensor_order::scalar);
QUANTITY_SPEC(angular_impulse, angular_momentum, moment_of_force* isq::time);  // vector

// electromagnetism
QUANTITY_SPEC(phase_speed_of_electromagnetic_waves, phase_speed);
QUANTITY_SPEC(phase_difference, phase_angle);
QUANTITY_SPEC(loss_angle, angular_measure, subkind);

// light and radiation
QUANTITY_SPEC(radiant_intensity, isq::radiant_flux / solid_angular_measure, non_negative);
QUANTITY_SPEC(spectral_radiant_intensity, radiant_intensity / isq::wavelength, non_negative);
QUANTITY_SPEC(radiance, radiant_intensity / isq::area, non_negative);
QUANTITY_SPEC(spectral_radiance, radiance / isq::wavelength, non_negative);
QUANTITY_SPEC(radiance_factor, radiance / radiance, non_negative);
QUANTITY_SPEC(photon_intensity, isq::photon_flux / solid_angular_measure, non_negative);
QUANTITY_SPEC(photon_radiance, photon_intensity / isq::area, non_negative);

MP_UNITS_PHOTOMETRIC_QSPEC(luminous_flux, isq::luminous_intensity_of<Condition>* solid_angular_measure, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(illuminance, luminous_flux_of<Condition> / isq::area, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_efficacy, luminous_flux_of<Condition> / isq::power, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_efficacy_of_radiation, luminous_efficacy_of<Condition>,
                           luminous_flux_of<Condition> / isq::radiant_flux, subkind, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(spectral_luminous_efficacy, luminous_efficacy_of_radiation_of<Condition>);
MP_UNITS_PHOTOMETRIC_QSPEC(maximum_luminous_efficacy, luminous_efficacy_of_radiation_of<Condition>);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_efficacy_of_source, luminous_efficacy_of<Condition>, subkind, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_efficiency,
                           luminous_efficacy_of_radiation_of<Condition> / luminous_efficacy_of_radiation_of<Condition>,
                           non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(spectral_luminous_efficiency, luminous_efficiency_of<Condition>);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_energy, luminous_flux_of<Condition>* isq::time, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_exitance, luminous_flux_of<Condition> / isq::area, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_exposure, illuminance_of<Condition>* isq::time, non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_absorptance, luminous_flux_of<Condition> / luminous_flux_of<Condition>,
                           non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_reflectance, luminous_flux_of<Condition> / luminous_flux_of<Condition>,
                           non_negative);
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_transmittance, luminous_flux_of<Condition> / luminous_flux_of<Condition>,
                           non_negative);

// condensed matter physics
QUANTITY_SPEC(angular_reciprocal_lattice_vector, wave_vector);
QUANTITY_SPEC(fundamental_reciprocal_lattice_vector, angular_reciprocal_lattice_vector);
QUANTITY_SPEC(Bragg_angle, angular_measure);
QUANTITY_SPEC(Fermi_angular_wavenumber, angular_repetency);
inline constexpr auto Fermi_angular_repetency = Fermi_angular_wavenumber;
QUANTITY_SPEC(Debye_angular_wavenumber, angular_repetency);
inline constexpr auto Debye_angular_repetency = Debye_angular_wavenumber;
QUANTITY_SPEC(Debye_angular_frequency, angular_frequency);
QUANTITY_SPEC(density_of_vibrational_states, isq::number_of_vibrational_modes / (isq::volume * angular_frequency),
              non_negative);

// constants
inline constexpr auto cotes_angle = cotes_angle_constant[angular::radian];

using namespace isq;

}  // namespace mp_units::isq_angle
