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
#include <mp-units/systems/isq/base_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

// space and time
QUANTITY_SPEC(width, length);  // 3-1.2
inline constexpr auto breadth = width;
QUANTITY_SPEC(radius, width);        // 3-1.6  // differs from ISO 80000
QUANTITY_SPEC(path_length, length);  // 3-1.7
inline constexpr auto arc_length = path_length;
QUANTITY_SPEC(area, pow<2>(length));                                                                    // 3-3
QUANTITY_SPEC(angular_measure, dimensionless, arc_length / radius, strict_kind);                        // 3-5
QUANTITY_SPEC(solid_angular_measure, dimensionless, area / pow<2>(radius), strict_kind, non_negative);  // 3-8
QUANTITY_SPEC(period_duration, duration);                                                               // 3-14
inline constexpr auto period = period_duration;
QUANTITY_SPEC(frequency, inverse(period_duration));  // 3-17.1

// mechanics
// not non_negative: thermodynamic potentials, work done against a force, and released heat are all
// negative, so the genuinely non-negative energies carry the tag individually instead
QUANTITY_SPEC(energy, mass* pow<2>(length) / pow<2>(time), possibly_negative);     // 5-20.1  // differs from ISO 80000
QUANTITY_SPEC(force, mass* length / pow<2>(time), quantity_tensor_order::vector);  // 4-9.1
QUANTITY_SPEC(pressure, force / area, quantity_tensor_order::scalar);              // 4-14.1

// electromagnetism
QUANTITY_SPEC(electric_potential, energy / (electric_current * time), quantity_tensor_order::scalar);
QUANTITY_SPEC(capacitance, electric_current* time / electric_potential, non_negative);
QUANTITY_SPEC(impedance, electric_potential / electric_current, quantity_field::complex);  // complex
QUANTITY_SPEC(admittance, inverse(impedance), quantity_field::complex);                    // complex
QUANTITY_SPEC(magnetic_flux_density, mass / (electric_current * pow<2>(time)), quantity_tensor_order::vector);
QUANTITY_SPEC(reactive_power, mass* pow<2>(length) / pow<3>(duration), possibly_negative);  // separate kind; signed

// light_and_radiation
MP_UNITS_PHOTOMETRIC_QSPEC(luminous_flux, luminous_intensity_of<Condition>* solid_angular_measure);
MP_UNITS_PHOTOMETRIC_QSPEC(illuminance, luminous_flux_of<Condition> / area);

// physical_chemistry
QUANTITY_SPEC(catalytic_activity, amount_of_substance / time);

// atomic_and_nuclear_physics
QUANTITY_SPEC(activity, inverse(duration));
QUANTITY_SPEC(absorbed_dose, energy / mass, non_negative);
QUANTITY_SPEC(ionizing_radiation_quality_factor, dimensionless, non_negative);
QUANTITY_SPEC(dose_equivalent, absorbed_dose* ionizing_radiation_quality_factor);

}  // namespace mp_units::isq
