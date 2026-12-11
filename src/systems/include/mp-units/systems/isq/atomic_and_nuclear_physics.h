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
#include <mp-units/systems/isq/electromagnetism.h>
#include <mp-units/systems/isq/si_quantities.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::isq {

QUANTITY_SPEC(energy_imparted, energy);
QUANTITY_SPEC(mean_energy_imparted, energy_imparted);
QUANTITY_SPEC(specific_energy_imparted, absorbed_dose, energy_imparted / mass, non_negative);
QUANTITY_SPEC(kerma, absorbed_dose);
QUANTITY_SPEC(dose_equivalent_rate, dose_equivalent / time);
QUANTITY_SPEC(absorbed_dose_rate, absorbed_dose / time);
QUANTITY_SPEC(kerma_rate, absorbed_dose_rate, kerma / time);
QUANTITY_SPEC(ionizing_radiation_exposure, electric_charge / mass, non_negative);
QUANTITY_SPEC(ionizing_radiation_exposure_rate, ionizing_radiation_exposure / time);
}  // namespace mp_units::isq
