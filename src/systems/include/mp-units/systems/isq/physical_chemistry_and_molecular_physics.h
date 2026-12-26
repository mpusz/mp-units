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
#include <mp-units/systems/isq/thermodynamics.h>

// IWYU pragma: begin_exports
#include <mp-units/systems/isq/base_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

// physical chemistry and molecular physics (ISO 80000-9:2019)
// item 9-1 is `number_of_entities` and item 9-9.1 is `number_density`, both in `shared_quantities.h`
// item 9-2 is `amount_of_substance` in `base_quantities.h`
QUANTITY_SPEC(molar_mass, mass / amount_of_substance);      // 9-4
QUANTITY_SPEC(molar_volume, volume / amount_of_substance);  // 9-5
// the molar energies form the same tree as the specific energies of ISO 80000-5 item 5-21
QUANTITY_SPEC(molar_internal_energy, internal_energy / amount_of_substance);                           // 9-6.1
QUANTITY_SPEC(molar_enthalpy, molar_internal_energy, enthalpy / amount_of_substance);                  // 9-6.2
QUANTITY_SPEC(molar_Helmholtz_energy, molar_internal_energy, Helmholtz_energy / amount_of_substance);  // 9-6.3
QUANTITY_SPEC(molar_Gibbs_energy, molar_enthalpy, Gibbs_energy / amount_of_substance);                 // 9-6.4
QUANTITY_SPEC(molar_heat_capacity, heat_capacity / amount_of_substance);                               // 9-7
QUANTITY_SPEC(molar_entropy, entropy / amount_of_substance);                                           // 9-8
QUANTITY_SPEC(molecular_concentration, number_density);                                                // 9-9.2
// the mass of one substance per volume of a mixture, not the density of the mixture, so the two
// must not mix
QUANTITY_SPEC(mass_concentration, mass_density, mass / volume, strict_kind);                   // 9-10
QUANTITY_SPEC(mass_fraction, mass / mass);                                                     // 9-11
QUANTITY_SPEC(amount_of_substance_concentration, amount_of_substance / volume);                // 9-12.1
QUANTITY_SPEC(standard_amount_of_substance_concentration, amount_of_substance_concentration);  // 9-12.2
QUANTITY_SPEC(amount_of_substance_fraction, amount_of_substance / amount_of_substance);        // 9-13
QUANTITY_SPEC(molality, amount_of_substance / mass);                                           // 9-15

}  // namespace mp_units::isq
