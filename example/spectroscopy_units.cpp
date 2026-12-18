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
#include <tuple>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#endif

// This example implements a table of units provided in the following article
// http://cds.cern.ch/record/1481609/files/978-3-642-18018-7_BookBackMatter.pdf

using namespace mp_units;

// import selected unit symbols only
using mp_units::si::unit_symbols::cm;
using mp_units::si::unit_symbols::eV;
using mp_units::si::unit_symbols::K;
using mp_units::si::unit_symbols::THz;
using mp_units::si::unit_symbols::um;

// ISO 80000-7 (Introduction) gives the wavelength of light in vacuum, c0/ν, and in a medium, shorter by
// the refractive index. The same light has different values of the two, so each is a strict kind of its own.
QUANTITY_SPEC(vacuum_wavelength, isq::wavelength, isq::speed_of_light_in_vacuum / isq::frequency, strict_kind);
QUANTITY_SPEC(vacuum_wavenumber, isq::wavenumber, inverse(vacuum_wavelength), strict_kind);
QUANTITY_SPEC(air_wavelength, isq::wavelength, vacuum_wavelength / isq::refractive_index, strict_kind);

// physical constants
constexpr auto c = 1 * si::speed_of_light_in_vacuum;
constexpr auto h = 1 * si::planck_constant;
constexpr auto kb = 1 * si::boltzmann_constant;

// prints quantities in the resulting unit
template<QuantityOf<isq::energy> T1, QuantityOf<vacuum_wavenumber> T2, QuantityOf<isq::frequency> T3,
         QuantityOf<isq::thermodynamic_temperature> T4, QuantityOf<vacuum_wavelength> T5>
void print_line(const std::tuple<T1, T2, T3, T4, T5>& t)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "| {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} |\n",
    std::get<0>(t), std::get<1>(t), std::get<2>(t), std::get<3>(t), std::get<4>(t));
}

// prints quantities in SI units and in units accepted for use with the SI (eV)
template<QuantityOf<isq::energy> T1, QuantityOf<vacuum_wavenumber> T2, QuantityOf<isq::frequency> T3,
         QuantityOf<isq::thermodynamic_temperature> T4, QuantityOf<vacuum_wavelength> T5>
void print_line_si(const std::tuple<T1, T2, T3, T4, T5>& t)
{
  std::cout << MP_UNITS_STD_FMT::format(
    "| {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} | {:<15:N[.6]U[n]} |\n",
    std::get<0>(t).in(eV), std::get<1>(t).in(one / cm), std::get<2>(t).in(THz), std::get<3>(t).in(K),
    std::get<4>(t).in(um));
}

int main()
{
  const quantity q1 = 1. * isq::energy[eV];
  // ISO 80000-3 3-17.1 defines frequency as the inverse of period duration, and E/h is the inverse of a plain duration
  const auto t1 = std::make_tuple(q1, vacuum_wavenumber(q1 / (h * c)), isq::frequency(q1 / h), q1 / kb,
                                  vacuum_wavelength(h * c / q1));

  const quantity q2 = 1. * vacuum_wavenumber[one / cm];
  const auto t2 = std::make_tuple(isq::energy(h * c * q2), q2, isq::frequency(c * q2),
                                  isq::thermodynamic_temperature(h * c * q2 / kb), vacuum_wavelength(1 / q2));

  const quantity q3 = 1. * isq::frequency[THz];
  const auto t3 = std::make_tuple(h * q3, vacuum_wavenumber(q3 / c), q3, h * q3 / kb, vacuum_wavelength(c / q3));

  // T = E/k is an absolute temperature. A point can't be multiplied by `kb`, so a delta is the nearest fit
  const quantity q4 = delta<isq::thermodynamic_temperature[K]>(1.);
  const auto t4 = std::make_tuple(kb * q4, vacuum_wavenumber(kb * q4 / (h * c)), kb * q4 / h, q4,
                                  vacuum_wavelength(h * c / (kb * q4)));

  const quantity q5 = 1. * vacuum_wavelength[um];
  const auto t5 = std::make_tuple(isq::energy(h * c / q5), vacuum_wavenumber(1 / q5), isq::frequency(c / q5),
                                  isq::thermodynamic_temperature(h * c / (kb * q5)), q5);

  std::cout << MP_UNITS_STD_FMT::format("| {:<15} | {:<15} | {:<15} | {:<15} | {:<15} |\n", "Energy", "Wavenumber",
                                        "Frequency", "Temperature", "Wavelength");
  std::cout << MP_UNITS_STD_FMT::format("| {0:-^15} | {0:-^15} | {0:-^15} | {0:-^15} | {0:-^15} |\n", "");
  print_line(t1);
  print_line(t2);
  print_line(t3);
  print_line(t4);
  print_line(t5);

  std::cout << MP_UNITS_STD_FMT::format("| {0:-^15} | {0:-^15} | {0:-^15} | {0:-^15} | {0:-^15} |\n", "");
  print_line_si(t1);
  print_line_si(t2);
  print_line_si(t3);
  print_line_si(t4);
  print_line_si(t5);

  // the refractive index of standard air (15 °C, 101.325 kPa) at a vacuum wavelength of 1 µm (Edlén, 1966)
  const quantity n_air = isq::refractive_index(1.000'274 * one);
  const quantity air = air_wavelength(q5 / n_air);
  // const quantity wrong = q5 - air;  // ❌ a vacuum and an air wavelength don't mix
  std::cout << MP_UNITS_STD_FMT::format("\nThe light of {} in vacuum has {::N[.6f]} in air.\n", q5, air.in(um));
}
