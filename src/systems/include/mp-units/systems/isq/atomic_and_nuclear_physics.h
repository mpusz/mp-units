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

// IWYU pragma: begin_exports
#include <mp-units/systems/isq/si_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

// reaction energy and cross sections (ISO 80000-10:2019, items 10-37.1 to 10-41)
QUANTITY_SPEC(reaction_energy, energy);
QUANTITY_SPEC(resonance_energy, kinetic_energy);
QUANTITY_SPEC(cross_section, area, strict_kind);
QUANTITY_SPEC(total_cross_section, cross_section);
QUANTITY_SPEC(direction_distribution_of_cross_section, cross_section / solid_angular_measure);
QUANTITY_SPEC(energy_distribution_of_cross_section, cross_section / energy, non_negative);
QUANTITY_SPEC(direction_and_energy_distribution_of_cross_section, cross_section / (solid_angular_measure * energy),
              non_negative);

// ionizing radiation (ISO 80000-10:2019, items 10-81.2 and 10-86.1)
// TODO ISO 80000-10 defines specific energy imparted as `energy_imparted / mass`, and the recipe
// awaits `energy_imparted` (item 10-80.1). Kerma is defined from the mean sum of the initial kinetic
// energies of the liberated charged particles, which ISO 80000-10 doesn't list as a quantity of its own
QUANTITY_SPEC(specific_energy_imparted, absorbed_dose);
QUANTITY_SPEC(kerma, absorbed_dose);

}  // namespace mp_units::isq
