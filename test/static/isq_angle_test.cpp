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

#include <mp-units/systems/isq_angle.h>
#include <mp-units/systems/si.h>

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using namespace mp_units::angular::unit_symbols;
using mp_units::angular::unit_symbols::deg;
using mp_units::angular::unit_symbols::rad;
using mp_units::angular::unit_symbols::sr;
inline constexpr quantity_character scalar{quantity_tensor_order::scalar};
inline constexpr quantity_character vector{quantity_tensor_order::vector};
inline constexpr quantity_character tensor{quantity_tensor_order::tensor};

[[nodiscard]] consteval bool verify(QuantitySpec auto q, quantity_character ch, Unit auto... units)
{
  return detail::admits_only(detail::admitted_character(q), ch) && (... && requires { q[units]; });
}

// space and time
static_assert(verify(isq_angle::cotes_angle_constant, scalar, rad));
static_assert(verify(isq_angle::angular_measure, scalar, rad, deg));
static_assert(verify(isq_angle::solid_angular_measure, scalar, sr, rad2));
static_assert(verify(isq_angle::rotational_displacement, scalar, rad));
static_assert(verify(isq_angle::angular_displacement, scalar, rad));
static_assert(verify(isq_angle::phase_angle, scalar, rad));
static_assert(verify(isq_angle::angular_velocity, vector, rad / s));
static_assert(verify(isq_angle::angular_acceleration, vector, rad / s2));
static_assert(verify(isq_angle::angular_frequency, scalar, rad / s));
static_assert(verify(isq_angle::angular_repetency, scalar, rad / m));
static_assert(verify(isq_angle::angular_wavenumber, scalar, rad / m));
static_assert(verify(isq_angle::wave_vector, vector, rad / m));
static_assert(verify(isq_angle::phase_speed, scalar, m / s));
static_assert(verify(isq_angle::group_speed, scalar, m / s));
static_assert(verify(isq_angle::phase_coefficient, scalar, rad / m));
static_assert(verify(isq_angle::rotation, scalar, one));
static_assert(verify(isq_angle::rotational_frequency, scalar, one / s));

// mechanics
static_assert(verify(isq_angle::angular_momentum, vector, J* s / rad));
static_assert(verify(isq_angle::moment_of_inertia, tensor, kg* m2 / rad2));
static_assert(verify(isq_angle::moment_of_force, vector, J / rad));
static_assert(verify(isq_angle::torque, scalar, J / rad, N* m / rad));
static_assert(verify(isq_angle::angular_impulse, vector, J* s / rad));

// electromagnetism
static_assert(verify(isq_angle::phase_speed_of_electromagnetic_waves, scalar, m / s));
static_assert(verify(isq_angle::phase_difference, scalar, rad));
static_assert(verify(isq_angle::loss_angle, scalar, rad));

// light and radiation
static_assert(verify(isq_angle::radiant_intensity, scalar, W / sr));
static_assert(verify(isq_angle::spectral_radiant_intensity, scalar, W / (sr * m)));
static_assert(verify(isq_angle::radiance, scalar, W / (sr * m2)));
static_assert(verify(isq_angle::spectral_radiance, scalar, W / (sr * m3)));
static_assert(verify(isq_angle::radiance_factor, scalar, one));
static_assert(verify(isq_angle::photon_intensity, scalar, one / (s * sr)));
static_assert(verify(isq_angle::photon_radiance, scalar, one / (s * sr * m2)));
static_assert(verify(isq_angle::luminous_flux, scalar, cd* sr));
static_assert(verify(isq_angle::luminous_flux_of<isq::scotopic_vision>, scalar,
                     si::candela_of<isq::scotopic_vision>* sr));
static_assert(verify(isq_angle::illuminance, scalar, cd* sr / m2));
static_assert(verify(isq_angle::luminous_efficacy, scalar, cd* sr / W));
static_assert(verify(isq_angle::luminous_efficacy_of_radiation, scalar, cd* sr / W));
static_assert(verify(isq_angle::spectral_luminous_efficacy, scalar, cd* sr / W));
static_assert(verify(isq_angle::maximum_luminous_efficacy, scalar, cd* sr / W));
static_assert(verify(isq_angle::luminous_efficacy_of_source, scalar, cd* sr / W));
static_assert(verify(isq_angle::luminous_efficiency, scalar, one));
static_assert(verify(isq_angle::spectral_luminous_efficiency, scalar, one));
static_assert(verify(isq_angle::luminous_energy, scalar, cd * sr * s));
static_assert(verify(isq_angle::luminous_exitance, scalar, cd* sr / m2));
static_assert(verify(isq_angle::luminous_exposure, scalar, cd * sr * s / m2));
static_assert(verify(isq_angle::luminous_absorptance, scalar, one));
static_assert(verify(isq_angle::luminous_reflectance, scalar, one));
static_assert(verify(isq_angle::luminous_transmittance, scalar, one));

// condensed matter physics
static_assert(verify(isq_angle::angular_reciprocal_lattice_vector, vector, rad / m));
static_assert(verify(isq_angle::fundamental_reciprocal_lattice_vector, vector, rad / m));
static_assert(verify(isq_angle::Bragg_angle, scalar, rad));
static_assert(verify(isq_angle::Fermi_angular_wavenumber, scalar, rad / m));
static_assert(verify(isq_angle::Debye_angular_wavenumber, scalar, rad / m));
static_assert(verify(isq_angle::Debye_angular_frequency, scalar, rad / s));
static_assert(verify(isq_angle::density_of_vibrational_states, scalar, s / (rad * m3)));


// each redefinition has the character and the `non_negative` flag of its ISQ counterpart, and it is
// a kind of its own (a strict kind) exactly when the ISQ one is
template<QuantitySpec auto A, QuantitySpec auto I>
inline constexpr bool mirrors = detail::admitted_character(A).order == detail::admitted_character(I).order &&
                                detail::admitted_character(A).field == detail::admitted_character(I).field &&
                                is_non_negative(A) == is_non_negative(I) &&
                                (detail::get_kind_tree_root(A) == A) == (detail::get_kind_tree_root(I) == I);

// isq_angle::angular_measure and isq_angle::solid_angular_measure are not strict kinds, as their dimension
// separates them from dimensionless quantities, and isq_angle::phase_coefficient is a kind of its own
static_assert(!mirrors<isq_angle::angular_measure, isq::angular_measure>);
static_assert(!mirrors<isq_angle::solid_angular_measure, isq::solid_angular_measure>);
static_assert(!mirrors<isq_angle::phase_coefficient, isq::phase_coefficient>);

static_assert(mirrors<isq_angle::rotational_displacement, isq::rotational_displacement>);
static_assert(mirrors<isq_angle::phase_angle, isq::phase_angle>);
static_assert(mirrors<isq_angle::angular_velocity, isq::angular_velocity>);
static_assert(mirrors<isq_angle::angular_acceleration, isq::angular_acceleration>);
static_assert(mirrors<isq_angle::angular_frequency, isq::angular_frequency>);
static_assert(mirrors<isq_angle::angular_repetency, isq::angular_repetency>);
static_assert(mirrors<isq_angle::wave_vector, isq::wave_vector>);
static_assert(mirrors<isq_angle::phase_speed, isq::phase_speed>);
static_assert(mirrors<isq_angle::group_speed, isq::group_speed>);
static_assert(mirrors<isq_angle::angular_momentum, isq::angular_momentum>);
static_assert(mirrors<isq_angle::moment_of_inertia, isq::moment_of_inertia>);
static_assert(mirrors<isq_angle::moment_of_force, isq::moment_of_force>);
static_assert(mirrors<isq_angle::torque, isq::torque>);
static_assert(mirrors<isq_angle::angular_impulse, isq::angular_impulse>);
static_assert(mirrors<isq_angle::phase_speed_of_electromagnetic_waves, isq::phase_speed_of_electromagnetic_waves>);
static_assert(mirrors<isq_angle::phase_difference, isq::phase_difference>);
static_assert(mirrors<isq_angle::loss_angle, isq::loss_angle>);
static_assert(mirrors<isq_angle::radiant_intensity, isq::radiant_intensity>);
static_assert(mirrors<isq_angle::spectral_radiant_intensity, isq::spectral_radiant_intensity>);
static_assert(mirrors<isq_angle::radiance, isq::radiance>);
static_assert(mirrors<isq_angle::spectral_radiance, isq::spectral_radiance>);
static_assert(mirrors<isq_angle::radiance_factor, isq::radiance_factor>);
static_assert(mirrors<isq_angle::photon_intensity, isq::photon_intensity>);
static_assert(mirrors<isq_angle::photon_radiance, isq::photon_radiance>);
static_assert(mirrors<isq_angle::luminous_flux, isq::luminous_flux>);
static_assert(mirrors<isq_angle::illuminance, isq::illuminance>);
static_assert(mirrors<isq_angle::luminous_efficacy, isq::luminous_efficacy>);
static_assert(mirrors<isq_angle::luminous_efficacy_of_radiation, isq::luminous_efficacy_of_radiation>);
static_assert(mirrors<isq_angle::spectral_luminous_efficacy, isq::spectral_luminous_efficacy>);
static_assert(mirrors<isq_angle::maximum_luminous_efficacy, isq::maximum_luminous_efficacy>);
static_assert(mirrors<isq_angle::luminous_efficacy_of_source, isq::luminous_efficacy_of_source>);
static_assert(mirrors<isq_angle::luminous_efficiency, isq::luminous_efficiency>);
static_assert(mirrors<isq_angle::spectral_luminous_efficiency, isq::spectral_luminous_efficiency>);
static_assert(mirrors<isq_angle::luminous_energy, isq::luminous_energy>);
static_assert(mirrors<isq_angle::luminous_exitance, isq::luminous_exitance>);
static_assert(mirrors<isq_angle::luminous_exposure, isq::luminous_exposure>);
static_assert(mirrors<isq_angle::luminous_absorptance, isq::luminous_absorptance>);
static_assert(mirrors<isq_angle::luminous_reflectance, isq::luminous_reflectance>);
static_assert(mirrors<isq_angle::luminous_transmittance, isq::luminous_transmittance>);
static_assert(mirrors<isq_angle::angular_reciprocal_lattice_vector, isq::angular_reciprocal_lattice_vector>);
static_assert(mirrors<isq_angle::fundamental_reciprocal_lattice_vector, isq::fundamental_reciprocal_lattice_vector>);
static_assert(mirrors<isq_angle::Bragg_angle, isq::Bragg_angle>);
static_assert(mirrors<isq_angle::Fermi_angular_wavenumber, isq::Fermi_angular_wavenumber>);
static_assert(mirrors<isq_angle::Debye_angular_wavenumber, isq::Debye_angular_wavenumber>);
static_assert(mirrors<isq_angle::Debye_angular_frequency, isq::Debye_angular_frequency>);
static_assert(mirrors<isq_angle::density_of_vibrational_states, isq::density_of_vibrational_states>);


// the strict kinds of ISQ keep the angles of the same dimension apart
static_assert(!utility::implicitly_convertible(isq_angle::phase_angle, isq_angle::rotational_displacement));
static_assert(!utility::implicitly_convertible(isq_angle::rotational_displacement, isq_angle::phase_angle));
static_assert(!utility::implicitly_convertible(isq_angle::loss_angle, isq_angle::phase_angle));
static_assert(utility::implicitly_convertible(isq_angle::Bragg_angle, isq_angle::angular_measure));
static_assert(utility::implicitly_convertible(isq_angle::phase_difference, isq_angle::phase_angle));
static_assert(utility::implicitly_convertible(isq_angle::angular_reciprocal_lattice_vector, isq_angle::wave_vector));
static_assert(!utility::implicitly_convertible(isq_angle::luminous_efficacy_of_source,
                                               isq_angle::luminous_efficacy_of_radiation));

// the angle dimension separates quantities that have the same dimension in ISQ
static_assert(!utility::implicitly_convertible(isq_angle::angular_measure, dimensionless));
static_assert(!utility::implicitly_convertible(dimensionless, isq_angle::angular_measure));
static_assert(!utility::explicitly_convertible(isq_angle::torque, isq::energy));
static_assert(!utility::explicitly_convertible(isq_angle::angular_frequency, isq::frequency));
static_assert(!utility::explicitly_convertible(isq_angle::angular_velocity, isq_angle::rotational_frequency));
static_assert(!utility::explicitly_convertible(isq_angle::radiant_intensity, isq::radiant_flux));
static_assert(!utility::explicitly_convertible(isq_angle::luminous_flux, isq::luminous_intensity));
static_assert(!utility::explicitly_convertible(isq_angle::torque * isq::frequency,
                                               isq::power));  // τf misses the 2π of P = τω

// the rotational formulas convert implicitly
static_assert(utility::implicitly_convertible(isq_angle::torque * isq_angle::angular_measure, isq::energy));
static_assert(utility::implicitly_convertible(isq_angle::torque * isq_angle::angular_velocity, isq::power));
static_assert(utility::implicitly_convertible(isq_angle::angular_momentum * isq_angle::angular_measure, isq::action));
static_assert(utility::implicitly_convertible(isq_angle::moment_of_inertia * isq_angle::angular_velocity,
                                              isq_angle::angular_momentum));
static_assert(utility::implicitly_convertible(isq_angle::angular_measure * isq_angle::angular_measure,
                                              isq_angle::solid_angular_measure));
static_assert(utility::implicitly_convertible(isq_angle::radiant_intensity * isq_angle::solid_angular_measure,
                                              isq::radiant_flux));
static_assert(utility::implicitly_convertible(isq_angle::luminous_flux / isq_angle::solid_angular_measure,
                                              isq::luminous_intensity));
static_assert(utility::implicitly_convertible(isq::radius * isq_angle::angular_measure /
                                                isq_angle::cotes_angle_constant,
                                              isq::arc_length));
static_assert(utility::implicitly_convertible(isq_angle::angular_frequency / isq_angle::angular_repetency, isq::speed));

// angular frequency is defined as ω = 2π f, as in `isq`: a phase angle times a frequency reaches it, a
// phase angle times an activity doesn't, and a typed phase angle per duration only explicitly
static_assert(utility::implicitly_convertible(isq_angle::phase_angle * isq::frequency, isq_angle::angular_frequency));
static_assert(!utility::castable(isq_angle::phase_angle * isq::activity, isq_angle::angular_frequency));
static_assert(!utility::implicitly_convertible(isq_angle::phase_angle / isq::duration, isq_angle::angular_frequency));
static_assert(utility::explicitly_convertible(isq_angle::phase_angle / isq::duration, isq_angle::angular_frequency));
static_assert(utility::implicitly_convertible(kind_of<angular::angle / isq::time>, isq_angle::angular_frequency));

}  // namespace
