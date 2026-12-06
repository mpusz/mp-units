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

// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! Before you commit any changes to this file please make sure to check if it !!!
// !!! renders correctly in the documentation "Examples" section.                 !!!
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <iostream>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/si.h>
#endif

int main()
{
  using namespace mp_units;
  using namespace mp_units::si;
  // selected unit symbols only, as `si::unit_symbols::h` (hour) would collide with the Planck constant below
  using si::unit_symbols::C;
  using si::unit_symbols::Hz;
  using si::unit_symbols::J;
  using si::unit_symbols::K;
  using si::unit_symbols::lm;
  using si::unit_symbols::m;
  using si::unit_symbols::mol;
  using si::unit_symbols::s;
  using si::unit_symbols::W;

  constexpr quantity Delta_nu_Cs = 1. * hyperfine_structure_transition_frequency_of_cs;
  constexpr quantity c = 1. * speed_of_light_in_vacuum;
  constexpr quantity h = 1. * planck_constant;
  constexpr quantity e = 1. * elementary_charge;
  constexpr quantity k = 1. * boltzmann_constant;
  constexpr quantity N_A = 1. * avogadro_constant;
  constexpr quantity K_cd = 1. * luminous_efficacy;

  std::cout << "The seven defining constants of the SI and their values in SI units:\n";
  std::cout << MP_UNITS_STD_FMT::format("- hyperfine transition frequency of Cs: {} = {}\n", Delta_nu_Cs,
                                        Delta_nu_Cs.in(Hz));
  std::cout << MP_UNITS_STD_FMT::format("- speed of light in vacuum:             {} = {}\n", c, c.in(m / s));
  std::cout << MP_UNITS_STD_FMT::format("- Planck constant:                      {} = {}\n", h, h.in(J * s));
  std::cout << MP_UNITS_STD_FMT::format("- elementary charge:                    {} = {}\n", e, e.in(C));
  std::cout << MP_UNITS_STD_FMT::format("- Boltzmann constant:                   {} = {}\n", k, k.in(J / K));
  std::cout << MP_UNITS_STD_FMT::format("- Avogadro constant:                    {} = {}\n", N_A, N_A.in(inverse(mol)));
  std::cout << MP_UNITS_STD_FMT::format("- luminous efficacy:                    {} = {}\n", K_cd, K_cd.in(lm / W));
}
