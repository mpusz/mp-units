// The MIT License (MIT)
//
// Copyright (c) 2021 Mateusz Pusz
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
#include <mp-units/systems/codata/codata2018_essential.h>
#include <mp-units/systems/codata/codata2022_essential.h>
#include <mp-units/systems/hep/units.h>

// IWYU pragma: begin_exports
#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/unit.h>
#endif
// IWYU pragma: end_exports

MP_UNITS_EXPORT
namespace mp_units::hep {

// Physical constants for High Energy Physics
//
// This file provides fundamental physical constants organized by CODATA release:
// - codata2014: CODATA 2014 values (used by some older HEP frameworks)
// - codata2018: CODATA 2018 values (inline namespace, default - used by CLHEP, Gaudi, Geant4)
// - codata2022: CODATA 2022 values (used by ROOT and most recent software)
//
// Usage:
//   using namespace hep;           // Uses CODATA 2018 by default (inline namespace)
//   auto E = m * c2;               // Uses CODATA 2018 constants
//
//   using namespace hep::codata2022;  // Opt into CODATA 2022 values
//   auto E = m * c2;                  // Uses CODATA 2022 constants
//
// Key differences between CODATA releases:
// - Boltzmann constant: 8.6173303e-11 (2014) vs 8.617333262e-11 (2018/2022) MeV/K
// - Electron mass:      0.5109989461 (2014) vs 0.51099895000 (2018) vs 0.51099895069 (2022) MeV
// - Proton mass:        938.2720813 (2014) vs 938.27208816 (2018) vs 938.27208943 (2022) MeV
// - Fine structure:     7.2973525664e-3 (2014) vs 7.2973525693e-3 (2018) vs 7.2973525643e-3 (2022)
// - Vacuum permeability: exactly 4π × 10⁻⁷ (2014) vs measured (2018/2022), see below
//
// References:
// - CODATA 2014: https://physics.nist.gov/cuu/Constants/archive2014.html
// - CODATA 2018: https://physics.nist.gov/cuu/Constants/archive2018.html
// - CODATA 2022: https://physics.nist.gov/cuu/Constants/ (current)

// Constants that are exact and identical across all CODATA releases
// clang-format off

// Avogadro constant (exact since 2019 SI redefinition)
inline constexpr struct avogadro_constant final :
    named_constant<"N_A", mag_ratio<602'214'076, 100'000'000> * mag_power<10, 23> / mole> {} avogadro_constant;

// Speed of light (exact since 1983)
inline constexpr struct speed_of_light_in_vacuum final :
    named_constant<"c", mag<299'792'458> * meter / second> {} speed_of_light_in_vacuum;

// Planck constant (exact since 2019 SI redefinition)
inline constexpr struct planck_constant final :
    named_constant<"h", mag_ratio<662'607'015, 100'000'000> * mag_power<10, -34> * joule * second> {} planck_constant;

// Elementary charge (exact since 2019 SI redefinition)
inline constexpr struct elementary_charge final :
    named_constant<"e", eplus> {} elementary_charge;

// Standard conditions
inline constexpr struct standard_temperature final :
    named_constant<"T_STP", mag_ratio<27'315, 100> * kelvin> {} standard_temperature;

inline constexpr struct standard_pressure final :
    named_constant<"P_STP", atmosphere> {} standard_pressure;

// Gas threshold (CLHEP convention)
inline constexpr struct gas_threshold final :
    named_constant<"gas_threshold", mag<10> * si::milli<gram> / cubic(si::centi<meter>)> {} gas_threshold;

// Universe mean density (cosmological)
inline constexpr struct universe_mean_density final :
    named_constant<symbol_text{u8"ρ_universe", "rho_universe"}, mag_power<10, -25> * gram / cubic(si::centi<meter>)> {} universe_mean_density;

// clang-format on

/**
 * The HEP physical constants with their CODATA 2014 values
 *
 * Used by some older HEP frameworks.
 */
namespace codata2014 {

// clang-format off

// Vacuum magnetic permeability (CODATA 2014: exactly 4π × 10⁻⁷ N/A²)
// Before the 2019 SI redefinition the ampere was defined through this constant, which made it
// exact by definition. It became a measured quantity when the ampere was redefined via `e`.
inline constexpr struct permeability_of_vacuum final :
    named_constant<symbol_text{u8"μ₀", "mu_0"}, mag<4> * mag_power<10, -7> * π * henry / meter> {} permeability_of_vacuum;

// Boltzmann constant (CODATA 2014: 8.617 3303(50) e-11 MeV/K, from the eV/K table entry)
inline constexpr struct boltzmann_constant final :
    named_constant<"k_B", mag_ratio<86'173'303, 10'000'000> * mag_power<10, -11> * si::mega<electronvolt> / kelvin, uncertainty{mag_ratio<50, 10> * mag_power<10, -17> * si::mega<electronvolt> / kelvin}> {} boltzmann_constant;

// Particle masses (CODATA 2014)
// Electron mass (CODATA 2014: 0.510 998 9461(31) MeV/c²)
inline constexpr struct electron_mass final :
    named_constant<"m_e", mag_ratio<5'109'989'461, 10'000'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<31, 10> * mag_power<10, -9> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} electron_mass;

// Proton mass (CODATA 2014: 938.272 0813(58) MeV/c²)
inline constexpr struct proton_mass final :
    named_constant<"m_p", mag_ratio<9'382'720'813, 10'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<58, 10> * mag_power<10, -6> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} proton_mass;

// Neutron mass (CODATA 2014: 939.565 4133(58) MeV/c²)
inline constexpr struct neutron_mass final :
    named_constant<"m_n", mag_ratio<9'395'654'133, 10'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<58, 10> * mag_power<10, -6> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} neutron_mass;

// Atomic mass unit (CODATA 2014: 931.494 0954(57) MeV/c²)
inline constexpr struct atomic_mass_unit final :
    named_constant<"u", mag_ratio<9'314'940'954, 10'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<57, 10> * mag_power<10, -6> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} atomic_mass_unit;

// Fine structure constant (CODATA 2014: 7.297 352 5664(17) e-3)
inline constexpr struct fine_structure_constant final :
    named_constant<symbol_text{u8"α", "alpha"}, mag_ratio<72'973'525'664, 10'000'000'000> * mag_power<10, -3> * one, uncertainty{mag_ratio<17, 10> * mag_power<10, -12> * one}> {} fine_structure_constant;

// Classical electron radius (CODATA 2014: 2.817 940 3227(19) e-15 m)
inline constexpr struct classical_electron_radius final :
    named_constant<"r_e", mag_ratio<28'179'403'227, 10'000'000'000> * mag_power<10, -15> * meter, uncertainty{mag_ratio<19, 10> * mag_power<10, -24> * meter}> {} classical_electron_radius;

// Electron Compton wavelength (CODATA 2014: 2.426 310 2367(11) e-12 m)
inline constexpr struct electron_compton_wavelength final :
    named_constant<symbol_text{u8"λ_C", "lambda_C"}, mag_ratio<24'263'102'367, 10'000'000'000> * mag_power<10, -12> * meter, uncertainty{mag_ratio<11, 10> * mag_power<10, -21> * meter}> {} electron_compton_wavelength;

// Bohr radius (CODATA 2014: 5.291 772 1067(12) e-11 m)
inline constexpr struct bohr_radius final :
    named_constant<"a_0", mag_ratio<52'917'721'067, 10'000'000'000> * mag_power<10, -11> * meter, uncertainty{mag_ratio<12, 10> * mag_power<10, -21> * meter}> {} bohr_radius;

// Bohr magneton (CODATA 2014: 9.274 009 994(57) e-24 J/T)
inline constexpr struct bohr_magneton final :
    named_constant<symbol_text{u8"μ_B", "mu_B"}, mag_ratio<9'274'009'994, 1'000'000'000> * mag_power<10, -24> * joule / tesla, uncertainty{mag_ratio<57, 10> * mag_power<10, -32> * joule / tesla}> {} bohr_magneton;

// Nuclear magneton (CODATA 2014: 5.050 783 699(31) e-27 J/T)
inline constexpr struct nuclear_magneton final :
    named_constant<symbol_text{u8"μ_N", "mu_N"}, mag_ratio<5'050'783'699, 1'000'000'000> * mag_power<10, -27> * joule / tesla, uncertainty{mag_ratio<31, 10> * mag_power<10, -35> * joule / tesla}> {} nuclear_magneton;

// clang-format on

}  // namespace codata2014

/**
 * The HEP physical constants with their CODATA 2018 values
 *
 * The default, used by CLHEP, Gaudi, and Geant4: the namespace is inline, so
 * `hep::electron_mass` names its value.
 */
inline namespace codata2018 {

// clang-format off

// Vacuum magnetic permeability (CODATA 2018: 1.256 637 062 12(19) × 10⁻⁶ N/A²)
// No longer exact: the 2019 SI redefinition fixed `e` instead, so μ₀ is now measured.
inline constexpr struct permeability_of_vacuum final :
    named_constant<symbol_text{u8"μ₀", "mu_0"}, mag_ratio<125'663'706'212, 100'000'000'000> * mag_power<10, -6> * henry / meter, uncertainty{mag_ratio<19, 10> * mag_power<10, -16> * henry / meter}> {} permeability_of_vacuum;

// Boltzmann constant (CODATA 2018: 8.617333262e-11 MeV/K)
// No `relative_uncertainty`: since the 2019 SI redefinition both k_B and the elementary
// charge are exact, so k_B in MeV/K is an exact ratio and the digits above are merely truncated.
// Its imprecision is decimal rounding, not measurement uncertainty. The CODATA 2014 value above,
// from before the redefinition, was genuinely measured and is annotated accordingly.
inline constexpr struct boltzmann_constant final :
    named_constant<"k_B", mag_ratio<8'617'333'262, 1'000'000'000> * mag_power<10, -11> * si::mega<electronvolt> / kelvin> {} boltzmann_constant;

// Particle masses (CODATA 2018)
// Electron mass (CODATA 2018: 0.510 998 950 00(15) MeV/c²)
inline constexpr struct electron_mass final :
    named_constant<"m_e", mag_ratio<51'099'895, 100'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<15, 10> * mag_power<10, -10> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} electron_mass;

// Proton mass (CODATA 2018: 938.272 088 16(29) MeV/c²)
inline constexpr struct proton_mass final :
    named_constant<"m_p", mag_ratio<938'272'08816, 100'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<29, 10> * mag_power<10, -7> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} proton_mass;

// Neutron mass (CODATA 2018: 939.565 420 52(54) MeV/c²)
inline constexpr struct neutron_mass final :
    named_constant<"m_n", mag_ratio<93'956'542'052, 100'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<54, 10> * mag_power<10, -7> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} neutron_mass;

// Atomic mass unit (CODATA 2018: 931.494 102 42(28) MeV/c²)
inline constexpr struct atomic_mass_unit final :
    named_constant<"u", mag_ratio<93'149'410'242, 100'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<28, 10> * mag_power<10, -7> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} atomic_mass_unit;

// Fine structure constant (CODATA 2018: 7.297 352 5693(11) e-3)
inline constexpr struct fine_structure_constant final :
    named_constant<symbol_text{u8"α", "alpha"}, mag_ratio<72'973'525'693, 10'000'000'000> * mag_power<10, -3> * one, uncertainty{mag_ratio<11, 10> * mag_power<10, -12> * one}> {} fine_structure_constant;

// Classical electron radius (CODATA 2018: 2.817 940 3262(13) e-15 m)
inline constexpr struct classical_electron_radius final :
    named_constant<"r_e", mag_ratio<28'179'403'262, 10'000'000'000> * mag_power<10, -15> * meter, uncertainty{mag_ratio<13, 10> * mag_power<10, -24> * meter}> {} classical_electron_radius;

// Electron Compton wavelength (CODATA 2018: 2.426 310 238 67(73) e-12 m)
inline constexpr struct electron_compton_wavelength final :
    named_constant<symbol_text{u8"λ_C", "lambda_C"}, mag_ratio<242'631'023'867, 100'000'000'000> * mag_power<10, -12> * meter, uncertainty{mag_ratio<73, 10> * mag_power<10, -22> * meter}> {} electron_compton_wavelength;

// Bohr radius (CODATA 2018: 5.291 772 109 03(80) e-11 m)
inline constexpr struct bohr_radius final :
    named_constant<"a_0", mag_ratio<529'177'210'903, 100'000'000'000> * mag_power<10, -11> * meter, uncertainty{mag_ratio<80, 10> * mag_power<10, -21> * meter}> {} bohr_radius;

// Bohr magneton (CODATA 2018: 9.274 010 0783(28) e-24 J/T)
inline constexpr struct bohr_magneton final :
    named_constant<symbol_text{u8"μ_B", "mu_B"}, mag_ratio<92'740'100'783, 10'000'000'000> * mag_power<10, -24> * joule / tesla, uncertainty{mag_ratio<28, 10> * mag_power<10, -33> * joule / tesla}> {} bohr_magneton;

// Nuclear magneton (CODATA 2018: 5.050 783 7461(15) e-27 J/T)
inline constexpr struct nuclear_magneton final :
    named_constant<symbol_text{u8"μ_N", "mu_N"}, mag_ratio<50'507'837'461, 10'000'000'000> * mag_power<10, -27> * joule / tesla, uncertainty{mag_ratio<15, 10> * mag_power<10, -36> * joule / tesla}> {} nuclear_magneton;

// clang-format on

}  // namespace codata2018

/**
 * The HEP physical constants with their CODATA 2022 values
 *
 * Used by ROOT and most recent HEP software.
 */
namespace codata2022 {

// clang-format off

// Boltzmann constant (CODATA 2022: 8.617333262e-11 MeV/K, exact - same as 2018)
using codata2018::boltzmann_constant;

// Vacuum magnetic permeability (CODATA 2022: 1.256 637 061 27(20) × 10⁻⁶ N/A²)
inline constexpr struct permeability_of_vacuum final :
    named_constant<symbol_text{u8"μ₀", "mu_0"}, mag_ratio<125'663'706'127, 100'000'000'000> * mag_power<10, -6> * henry / meter, uncertainty{mag_ratio<20, 10> * mag_power<10, -16> * henry / meter}> {} permeability_of_vacuum;

// Particle masses (CODATA 2022)
// Electron mass (CODATA 2022: 0.510 998 950 69(16) MeV/c²)
inline constexpr struct electron_mass final :
    named_constant<"m_e", mag_ratio<51'099'895'069, 100'000'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<16, 10> * mag_power<10, -10> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} electron_mass;

// Proton mass (CODATA 2022: 938.272 089 43(29) MeV/c²)
inline constexpr struct proton_mass final :
    named_constant<"m_p", mag_ratio<93'827'208'943, 100'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<29, 10> * mag_power<10, -7> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} proton_mass;

// Neutron mass (CODATA 2022: 939.565 421 94(48) MeV/c²)
inline constexpr struct neutron_mass final :
    named_constant<"m_n", mag_ratio<93'956'542'194, 100'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<48, 10> * mag_power<10, -7> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} neutron_mass;

// Atomic mass unit (CODATA 2022: 931.494 103 72(29) MeV/c²)
inline constexpr struct atomic_mass_unit final :
    named_constant<"u", mag_ratio<93'149'410'372, 100'000'000> * si::mega<electronvolt> / square(speed_of_light_in_vacuum), uncertainty{mag_ratio<29, 10> * mag_power<10, -7> * si::mega<electronvolt> / square(speed_of_light_in_vacuum)}> {} atomic_mass_unit;

// Fine structure constant (CODATA 2022: 7.297 352 5643(11) e-3)
inline constexpr struct fine_structure_constant final :
    named_constant<symbol_text{u8"α", "alpha"}, mag_ratio<72'973'525'643, 10'000'000'000> * mag_power<10, -3> * one, uncertainty{mag_ratio<11, 10> * mag_power<10, -12> * one}> {} fine_structure_constant;

// Classical electron radius (CODATA 2022: 2.817 940 3205(13) e-15 m)
inline constexpr struct classical_electron_radius final :
    named_constant<"r_e", mag_ratio<28'179'403'205, 10'000'000'000> * mag_power<10, -15> * meter, uncertainty{mag_ratio<13, 10> * mag_power<10, -24> * meter}> {} classical_electron_radius;

// Electron Compton wavelength (CODATA 2022: 2.426 310 235 38(76) e-12 m)
// The 2022 adjustment shifted this value, so it is NOT the 2018 one under a new name.
inline constexpr struct electron_compton_wavelength final :
    named_constant<symbol_text{u8"λ_C", "lambda_C"}, mag_ratio<242'631'023'538, 100'000'000'000> * mag_power<10, -12> * meter, uncertainty{mag_ratio<76, 10> * mag_power<10, -22> * meter}> {} electron_compton_wavelength;

// Bohr radius (CODATA 2022: 5.291 772 105 44(82) e-11 m)
inline constexpr struct bohr_radius final :
    named_constant<"a_0", mag_ratio<529'177'210'544, 100'000'000'000> * mag_power<10, -11> * meter, uncertainty{mag_ratio<82, 10> * mag_power<10, -21> * meter}> {} bohr_radius;

// Bohr magneton (CODATA 2022: 9.274 010 0657(29) e-24 J/T)
inline constexpr struct bohr_magneton final :
    named_constant<symbol_text{u8"μ_B", "mu_B"}, mag_ratio<92'740'100'657, 10'000'000'000> * mag_power<10, -24> * joule / tesla, uncertainty{mag_ratio<29, 10> * mag_power<10, -33> * joule / tesla}> {} bohr_magneton;

// Nuclear magneton (CODATA 2022: 5.050 783 7393(16) e-27 J/T)
inline constexpr struct nuclear_magneton final :
    named_constant<symbol_text{u8"μ_N", "mu_N"}, mag_ratio<50'507'837'393, 10'000'000'000> * mag_power<10, -27> * joule / tesla, uncertainty{mag_ratio<16, 10> * mag_power<10, -36> * joule / tesla}> {} nuclear_magneton;

// clang-format on

}  // namespace codata2022

// Convenient symbols namespace (uses CODATA 2018 values by default)
// This matches the values in CLHEP, Gaudi, and Geant4
namespace unit_symbols {

// Speed of light symbols
inline constexpr auto c = speed_of_light_in_vacuum;
inline constexpr auto c2 = square(speed_of_light_in_vacuum);

// Planck constant symbols
inline constexpr auto h = planck_constant;
inline constexpr auto hbar = planck_constant / (mag<2> * π);

// Elementary charge symbol
inline constexpr auto e = elementary_charge;

// Particle mass symbols
inline constexpr auto m_e = electron_mass;
inline constexpr auto m_p = proton_mass;
inline constexpr auto m_n = neutron_mass;
inline constexpr auto u = atomic_mass_unit;

// Other constants
inline constexpr auto N_A = avogadro_constant;
inline constexpr auto k_B = boltzmann_constant;
inline constexpr auto mu_0 = permeability_of_vacuum;
inline constexpr auto alpha = fine_structure_constant;
inline constexpr auto r_e = classical_electron_radius;
inline constexpr auto lambda_C = electron_compton_wavelength;
inline constexpr auto a_0 = bohr_radius;
inline constexpr auto mu_B = bohr_magneton;
inline constexpr auto mu_N = nuclear_magneton;

}  // namespace unit_symbols
}  // namespace mp_units::hep

// BEGIN generated by scripts/codata_constants.py: measured_constant_factors
//
// The sources the measured CODATA 2018 and 2022 constants above share with each other and
// with the constants of `mp_units::codata` of the same adjustment, from the correlation
// coefficients NIST publishes for them. The CODATA 2014 constants stay independent.
namespace mp_units {

// clang-format off
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::permeability_of_vacuum> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, 1.0}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::electron_mass> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, -0.999961464},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, 0.00642985319},
  measured_constant_factor{codata::codata2018::detail::electron_magnetic_moment_to_nuclear_magneton_ratio_residual, 0.00267495292},
  measured_constant_factor{codata::codata2018::detail::hartree_atomic_mass_unit_relationship_residual, -0.0010908054},
  measured_constant_factor{codata::codata2018::detail::muon_neutron_mass_ratio_residual, 0.00346084629},
  measured_constant_factor{codata::codata2018::detail::electron_neutron_magnetic_moment_ratio_residual, 0.00194378609},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, -0.00340971818}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::proton_mass> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, -0.980559367},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, 0.00396972557},
  measured_constant_factor{codata::codata2018::detail::electron_relative_atomic_mass_residual, -0.0948345765},
  measured_constant_factor{codata::codata2018::detail::proton_relative_atomic_mass_residual, 0.171635962},
  measured_constant_factor{codata::codata2018::detail::shielded_proton_magnetic_moment_to_nuclear_magneton_ratio_residual, 0.00154620192},
  measured_constant_factor{codata::codata2018::detail::muon_neutron_mass_ratio_residual, 0.00204908455},
  measured_constant_factor{codata::codata2018::detail::electron_neutron_magnetic_moment_ratio_residual, 0.00218558364},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, -0.00486854151}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::neutron_mass> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, -0.527086206},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, 0.0034208822},
  measured_constant_factor{codata::codata2018::detail::electron_relative_atomic_mass_residual, -0.0509641783},
  measured_constant_factor{codata::codata2018::detail::proton_relative_atomic_mass_residual, -0.038016623},
  measured_constant_factor{codata::codata2018::detail::neutron_relative_atomic_mass_residual, 0.847329911},
  measured_constant_factor{codata::codata2018::detail::electron_magnetic_moment_to_nuclear_magneton_ratio_residual, 0.00215730962},
  measured_constant_factor{codata::codata2018::detail::muon_neutron_mass_ratio_residual, -0.00231169041},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, 0.012159013}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::atomic_mass_unit> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, -0.995311485},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, 0.00575016431},
  measured_constant_factor{codata::codata2018::detail::electron_relative_atomic_mass_residual, -0.0961734133},
  measured_constant_factor{codata::codata2018::detail::shielded_proton_magnetic_moment_to_nuclear_magneton_ratio_residual, 0.00097991907},
  measured_constant_factor{codata::codata2018::detail::electron_magnetic_moment_to_nuclear_magneton_ratio_residual, 0.00291569508},
  measured_constant_factor{codata::codata2018::detail::electron_neutron_magnetic_moment_ratio_residual, 0.00126729062},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, 0.00784793034}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::fine_structure_constant> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, 1.0}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::classical_electron_radius> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, 0.999990327},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, -0.00428998989},
  measured_constant_factor{codata::codata2018::detail::hartree_atomic_mass_unit_relationship_residual, 0.000970278757}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::electron_compton_wavelength> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, 0.999961464},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, -0.00642985319},
  measured_constant_factor{codata::codata2018::detail::electron_magnetic_moment_to_nuclear_magneton_ratio_residual, -0.00267495292},
  measured_constant_factor{codata::codata2018::detail::hartree_atomic_mass_unit_relationship_residual, 0.0010908054},
  measured_constant_factor{codata::codata2018::detail::muon_neutron_mass_ratio_residual, -0.00346084629},
  measured_constant_factor{codata::codata2018::detail::electron_neutron_magnetic_moment_ratio_residual, -0.00194378609},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, 0.00340971818}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::bohr_radius> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, 0.999893466},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, -0.0128595207},
  measured_constant_factor{codata::codata2018::detail::electron_magnetic_moment_to_nuclear_magneton_ratio_residual, -0.00214763164},
  measured_constant_factor{codata::codata2018::detail::hartree_atomic_mass_unit_relationship_residual, -0.00102326108},
  measured_constant_factor{codata::codata2018::detail::muon_neutron_mass_ratio_residual, -0.00435354017},
  measured_constant_factor{codata::codata2018::detail::electron_neutron_magnetic_moment_ratio_residual, -0.00288491938},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, -0.00384109828}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::bohr_magneton> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, 0.999961464},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, -0.00642985319},
  measured_constant_factor{codata::codata2018::detail::electron_magnetic_moment_to_nuclear_magneton_ratio_residual, -0.00267495292},
  measured_constant_factor{codata::codata2018::detail::hartree_atomic_mass_unit_relationship_residual, 0.0010908054},
  measured_constant_factor{codata::codata2018::detail::muon_neutron_mass_ratio_residual, -0.00346084629},
  measured_constant_factor{codata::codata2018::detail::electron_neutron_magnetic_moment_ratio_residual, -0.00194378609},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, 0.00340971818}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2018::nuclear_magneton> = std::array{
  measured_constant_factor{codata::codata2018::detail::fine_structure_constant_source, 0.980559367},
  measured_constant_factor{codata::codata2018::detail::rydberg_constant_residual, -0.00396972557},
  measured_constant_factor{codata::codata2018::detail::electron_relative_atomic_mass_residual, 0.0948345765},
  measured_constant_factor{codata::codata2018::detail::proton_relative_atomic_mass_residual, -0.171635962},
  measured_constant_factor{codata::codata2018::detail::shielded_proton_magnetic_moment_to_nuclear_magneton_ratio_residual, -0.00154620192},
  measured_constant_factor{codata::codata2018::detail::muon_neutron_mass_ratio_residual, -0.00204908455},
  measured_constant_factor{codata::codata2018::detail::electron_neutron_magnetic_moment_ratio_residual, -0.00218558364},
  measured_constant_factor{codata::codata2018::detail::classical_electron_radius_residual, 0.00486854151}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::permeability_of_vacuum> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, 1.0}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::electron_mass> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, -0.999964267},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, 0.00349990017},
  measured_constant_factor{codata::codata2022::detail::deuteron_proton_mass_ratio_residual, -0.00313066794},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, 0.00541059446},
  measured_constant_factor{codata::codata2022::detail::shielded_proton_magnetic_moment_to_nuclear_magneton_ratio_residual, -0.000950651274},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, -0.00438578547}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::proton_mass> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, -0.998411946},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, 0.00579789161},
  measured_constant_factor{codata::codata2022::detail::electron_relative_atomic_mass_residual, -0.0493329215},
  measured_constant_factor{codata::codata2022::detail::proton_relative_atomic_mass_residual, 0.0254784592},
  measured_constant_factor{codata::codata2022::detail::deuteron_proton_mass_ratio_residual, -0.00380124251},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, 0.00412541248},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, -0.00506102671}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::neutron_mass> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, -0.611980076},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, 0.0035349782},
  measured_constant_factor{codata::codata2022::detail::electron_relative_atomic_mass_residual, -0.0315824656},
  measured_constant_factor{codata::codata2022::detail::proton_relative_atomic_mass_residual, 0.00831948333},
  measured_constant_factor{codata::codata2022::detail::neutron_relative_atomic_mass_residual, 0.79018947},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, 0.00135144784}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::atomic_mass_unit> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, -0.998376912},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, 0.00562796199},
  measured_constant_factor{codata::codata2022::detail::electron_relative_atomic_mass_residual, -0.0566189998},
  measured_constant_factor{codata::codata2022::detail::deuteron_proton_mass_ratio_residual, -0.00229842547},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, 0.000935255132}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::fine_structure_constant> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, 1.0}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::classical_electron_radius> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, 0.99999289},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, -0.00232998525},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, -0.00155254154},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, 0.00252587705}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::electron_compton_wavelength> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, 0.999964267},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, -0.00349990017},
  measured_constant_factor{codata::codata2022::detail::deuteron_proton_mass_ratio_residual, 0.00313066794},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, -0.00541059446},
  measured_constant_factor{codata::codata2022::detail::shielded_proton_magnetic_moment_to_nuclear_magneton_ratio_residual, 0.000950651274},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, 0.00438578547}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::bohr_radius> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, 0.999972498},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, -0.00699992795},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, 0.00114734699},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, -0.00216536441}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::bohr_magneton> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, 0.999964267},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, -0.00349990017},
  measured_constant_factor{codata::codata2022::detail::deuteron_proton_mass_ratio_residual, 0.00313066794},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, -0.00541059446},
  measured_constant_factor{codata::codata2022::detail::shielded_proton_magnetic_moment_to_nuclear_magneton_ratio_residual, 0.000950651274},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, 0.00438578547}};
template<>
inline constexpr auto measured_constant_factors<hep::codata2022::nuclear_magneton> = std::array{
  measured_constant_factor{codata::codata2022::detail::fine_structure_constant_source, 0.998411946},
  measured_constant_factor{codata::codata2022::detail::rydberg_constant_residual, -0.00579789161},
  measured_constant_factor{codata::codata2022::detail::electron_relative_atomic_mass_residual, 0.0493329215},
  measured_constant_factor{codata::codata2022::detail::proton_relative_atomic_mass_residual, -0.0254784592},
  measured_constant_factor{codata::codata2022::detail::deuteron_proton_mass_ratio_residual, 0.00380124251},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_gradient_residual, -0.00412541248},
  measured_constant_factor{codata::codata2022::detail::atomic_unit_of_electric_field_residual, 0.00506102671}};
// clang-format on

}  // namespace mp_units
// END generated by scripts/codata_constants.py: measured_constant_factors
