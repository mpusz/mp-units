#!/usr/bin/env python3
# The MIT License (MIT)
#
# Copyright (c) 2018 Mateusz Pusz
#
# Permission is hereby granted, free of charge, to any person obtaining a copy
# of this software and associated documentation files (the "Software"), to deal
# in the Software without restriction, including without limitation the rights
# to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
# copies of the Software, and to permit persons to whom the Software is
# furnished to do so, subject to the following conditions:
#
# The above copyright notice and this permission notice shall be included in all
# copies or substantial portions of the Software.
#
# THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
# IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
# FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
# AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
# LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
# OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
# SOFTWARE.

"""Generate `src/systems/include/mp-units/systems/codata.h` from the NIST tables.

The source of truth are the fixed-width "allascii" tables published by NIST for each
CODATA adjustment, checked in verbatim under `scripts/codata/`. Every row of every
table must be accounted for in exactly one way:

- generated as a constant transcribing the row's value and standard uncertainty,
- generated from a curated defining relation (rows printed truncated with `...` are
  exact but non-terminating decimals, so copying their digits would define an inexact
  constant while labelling it exact - the symbolic expression is the correct value),
- emitted as an alias of another constant (a row that restates an entity that already
  has a home, either in `si` or earlier in the same namespace),
- skipped as a unit variant of another row (the tabulated forms restate one constant in
  different units, a use-time choice in a library where constants are units), or
- skipped for a curated, documented reason.

An unaccounted row is an error, so adding a new adjustment cannot silently drop data.

After emission the generated header is verified independently: each constant's
expression is re-parsed and re-evaluated numerically in the row's own unit and compared
against the printed digits (exactly for transcribed rows, by decimal prefix for the
truncated exact ones). That check is the point of generating rather than transcribing
by hand.

The measured constants of the 2018 and 2022 adjustments are correlated, because CODATA
derives them in one least-squares adjustment. NIST publishes the correlation coefficient of
every pair of them, checked in under `scripts/codata/` as CSV (see the README there). The
generator splits each constant into a few independent sources shared with the constants
correlated with it, and specializes `measured_constant_factors` with them, for the
constants of `mp_units::codata` and for the measured constants of `mp_units::hep`. The
library has no such table for the 2014 adjustment, and its constants stay independent.

Usage:
    python3 scripts/codata_constants.py            # regenerate + verify
    python3 scripts/codata_constants.py --report   # per-row disposition report
    python3 scripts/codata_constants.py --check    # verify; fail if the file differs
"""

from __future__ import annotations

import argparse
import csv
import math
import re
import sys
from dataclasses import dataclass, field
from fractions import Fraction
from pathlib import Path
from typing import Callable, Optional

REPO_ROOT = Path(__file__).resolve().parent.parent
DATA_DIR = Path(__file__).resolve().parent / "codata"
SYSTEMS_DIR = REPO_ROOT / "src/systems/include/mp-units/systems"

ADJUSTMENTS = ("2014", "2018", "2022")
INLINE_ADJUSTMENT = "2022"

# 50 digits of pi as an exact Fraction, plenty for comparing against <=15 printed digits
PI = Fraction(31415926535897932384626433832795028841971693993751, 10**49)

# Solutions of the Wien displacement transcendental equations `x = n (1 - exp(-x))`,
# for n = 5 (wavelength form) and n = 3 (frequency form), to 50 significant digits.
# They are exact mathematical constants (like pi), which is what makes the Wien rows
# "(exact)" in the post-2019 tables.
WIEN_X_WAVELENGTH = Fraction(
    496511423174427630369875913132289394405558498679725, 10**50
)
WIEN_X_FREQUENCY = Fraction(282143937212207889340319133029448519534588174407311, 10**50)


# --------------------------------------------------------------------------------------
# Table parsing
# --------------------------------------------------------------------------------------


@dataclass
class Row:
    name: str
    value: str  # verbatim value column
    uncertainty: str  # verbatim uncertainty column ("(exact)" for exact rows)
    unit: str  # verbatim unit column ("" for dimensionless)

    @property
    def exact(self) -> bool:
        return self.uncertainty == "(exact)"

    @property
    def truncated(self) -> bool:
        return "..." in self.value


def parse_table(adjustment: str) -> list[Row]:
    lines = (DATA_DIR / f"allascii_{adjustment}.txt").read_text().splitlines()
    start = next(i for i, line in enumerate(lines) if line.startswith("----"))
    rows = []
    for line in lines[start + 1 :]:
        if not line.strip():
            continue
        rows.append(
            Row(
                name=line[:60].strip(),
                value=line[60:85].strip(),
                uncertainty=line[85:110].strip(),
                unit=line[110:].strip(),
            )
        )
    return rows


# --------------------------------------------------------------------------------------
# Number handling
# --------------------------------------------------------------------------------------


def split_number(text: str) -> tuple[str, int]:
    """Split a table number into its digit string (spaces removed) and base-10 exponent.

    `"6.674 30 e-11"` becomes `("6.67430", -11)`. The digit string keeps the printed
    precision (trailing zeros included), which is what the emitted magnitude transcribes.
    """
    text = text.replace("...", "").strip()
    match = re.fullmatch(r"([-0-9. ]+?)(?:\s*e(-?\d+))?", text)
    if not match:
        raise ValueError(f"unparsable number: {text!r}")
    return match.group(1).replace(" ", ""), int(match.group(2) or 0)


def number_fraction(text: str) -> Fraction:
    digits, exp = split_number(text)
    return Fraction(digits) * Fraction(10) ** exp


def group_digits(number: int) -> str:
    """Format an integer with C++ digit separators (`'`), matching the repo style."""
    sign, digits = ("-", str(-number)) if number < 0 else ("", str(number))
    grouped = []
    while len(digits) > 3:
        grouped.append(digits[-3:])
        digits = digits[:-3]
    grouped.append(digits)
    return sign + "'".join(reversed(grouped))


def magnitude_expr(text: str) -> str:
    """Spell a table number as an exact magnitude expression.

    The printed mantissa becomes a `mag_ratio` (or a plain `mag` when integral) and the
    printed exponent a `mag_power<10, N>`, so the emitted definition transcribes the row
    digit for digit.
    """
    digits, exp = split_number(text)
    negative = digits.startswith("-")
    if negative:
        digits = digits[1:]
    if "." in digits:
        integral, fraction = digits.split(".")
        numerator = int(integral + fraction)
        denominator = 10 ** len(fraction)
        mag = f"mag_ratio<{group_digits(numerator)}, {group_digits(denominator)}>"
    else:
        mag = f"mag<{group_digits(int(digits))}>"
    if exp != 0:
        mag += f" * mag_power<10, {exp}>"
    return f"-{mag}" if negative else mag


def uncertainty_magnitude_expr(text: str) -> str:
    """Spell an uncertainty as a normalized-scientific exact magnitude.

    Uncertainties are published to two significant digits; `"0.000 15 e-11"` becomes
    `mag_ratio<15, 10> * mag_power<10, -15>` (1.5 x 10^-15).
    """
    digits, exp = split_number(text)
    if "." in digits:
        integral, fraction = digits.split(".")
        exp -= len(fraction)
        digits = integral + fraction
    significant = digits.lstrip("0")
    exp += len(significant) - 1
    if len(significant) == 1:
        mag = f"mag<{significant}>"
    else:
        denominator = 10 ** (len(significant) - 1)
        mag = (
            f"mag_ratio<{group_digits(int(significant))}, {group_digits(denominator)}>"
        )
    if exp != 0:
        mag += f" * mag_power<10, {exp}>"
    return mag


# --------------------------------------------------------------------------------------
# Unit handling
# --------------------------------------------------------------------------------------

# Token -> (C++ unit expression, SI factor as a Fraction). The factors serve validation
# only; every value comparison happens in the row's own unit, so only the ratio of the
# two factors matters and epoch-dependent choices (the eV) cancel exactly.
UNIT_TOKENS: dict[str, tuple[str, Fraction]] = {
    "m": ("si::metre", Fraction(1)),
    "kg": ("si::kilogram", Fraction(1)),
    "s": ("si::second", Fraction(1)),
    "A": ("si::ampere", Fraction(1)),
    "K": ("si::kelvin", Fraction(1)),
    "mol": ("si::mole", Fraction(1)),
    "C": ("si::coulomb", Fraction(1)),
    "J": ("si::joule", Fraction(1)),
    "N": ("si::newton", Fraction(1)),
    "T": ("si::tesla", Fraction(1)),
    "V": ("si::volt", Fraction(1)),
    "F": ("si::farad", Fraction(1)),
    "W": ("si::watt", Fraction(1)),
    "Pa": ("si::pascal", Fraction(1)),
    "Hz": ("si::hertz", Fraction(1)),
    "S": ("si::siemens", Fraction(1)),
    "ohm": ("si::ohm", Fraction(1)),
    "Wb": ("si::weber", Fraction(1)),
    "H": ("si::henry", Fraction(1)),
    "lm": ("si::lumen", Fraction(1)),
    "sr": ("si::steradian", Fraction(1)),
    "eV": ("non_si::electronvolt", Fraction(1_602_176_634, 10**28)),
    "GeV": ("si::giga<non_si::electronvolt>", Fraction(1_602_176_634, 10**19)),
    "u": ("dalton", Fraction(166_053_906_892, 10**38)),
}


def parse_unit(unit: str) -> list[tuple[str, int]]:
    """Parse a table unit string into `(token, exponent)` pairs."""
    if not unit:
        return []
    factors = []
    for token in unit.split():
        match = re.fullmatch(r"([A-Za-z_]+)(?:\^(-?\d+))?", token)
        if not match:
            raise ValueError(f"unparsable unit token {token!r} in {unit!r}")
        symbol, exp = match.group(1), int(match.group(2) or 1)
        if symbol not in UNIT_TOKENS:
            raise ValueError(f"unknown unit token {symbol!r} in {unit!r}")
        factors.append((symbol, exp))
    return factors


def unit_power_expr(cpp: str, exp: int) -> str:
    if exp == 1:
        return cpp
    if exp == 2:
        return f"square({cpp})"
    if exp == 3:
        return f"cubic({cpp})"
    return f"pow<{exp}>({cpp})"


def unit_expr(unit: str) -> str:
    """Spell a table unit string as a C++ unit expression (`"one"` when dimensionless)."""
    factors = parse_unit(unit)
    if not factors:
        return "one"
    numerator = [unit_power_expr(UNIT_TOKENS[t][0], e) for t, e in factors if e > 0]
    denominator = [unit_power_expr(UNIT_TOKENS[t][0], -e) for t, e in factors if e < 0]
    parts = numerator if numerator else ["one"]
    return " * ".join(parts) + "".join(f" / {d}" for d in denominator)


def unit_si_factor(unit: str) -> Fraction:
    factor = Fraction(1)
    for token, exp in parse_unit(unit):
        factor *= UNIT_TOKENS[token][1] ** exp
    return factor


# --------------------------------------------------------------------------------------
# Curated knowledge
# --------------------------------------------------------------------------------------

# Rows that restate another row in a different unit or with an exact numeric factor
# (2 pi). In a library where constants are units, those forms are a use-time choice, so
# they carry no extra information here - exactly the policy `hep` follows.
VARIANT_RE = re.compile(
    r"("
    r" energy equivalent( in MeV)?$"
    r"| in u$| in MeV$| in GeV$| in eV$| in K$| in Hz$| in J$| in kg$"
    r"| in eV s$| in eV/K$| in Hz/K$| in eV/T$| in Hz/T$| in K/T$| in MHz/T$"
    r"| in eV/Hz$| in MeV/c$| in MeV fm$"
    r"| in inverse meters? per (kelvin|tesla)$"
    r"| in inverse meter$"
    r"|^(atomic mass unit|electron volt|hartree|hertz|inverse meter|joule|kelvin"
    r"|kilogram)-.* relationship$"
    r"| over 2 pi( times c in MeV fm)?$"
    r")"
)

# The NIST "Frequently used constants" selection (plus the free `si` aliases). These rows
# form the `codataYYYY_essential.h` tier: a cheap-to-compile subset with the constants most
# code actually names, included by the full per-adjustment header (so both spell the same
# types) and by `iau.h`. Curated relations referenced by these rows must be essential too.
ESSENTIAL_ROWS = {
    "atomic mass constant",
    "Avogadro constant",
    "Bohr magneton",
    "Bohr radius",
    "Boltzmann constant",
    "Compton wavelength",
    "conductance quantum",
    "electron mass",
    "elementary charge",
    "Faraday constant",
    "fine-structure constant",
    "Hartree energy",
    "hyperfine transition frequency of Cs-133",
    "inverse fine-structure constant",
    "Josephson constant",
    "luminous efficacy",
    "mag. constant",
    "mag. flux quantum",
    "molar gas constant",
    "muon mass",
    "neutron mass",
    "Newtonian constant of gravitation",
    "nuclear magneton",
    "Planck constant",
    "Planck constant over 2 pi",
    "proton mass",
    "proton-electron mass ratio",
    "reduced Planck constant",
    "Rydberg constant",
    "speed of light in vacuum",
    "standard acceleration of gravity",
    "Stefan-Boltzmann constant",
    "electric constant",
    "vacuum electric permittivity",
    "vacuum mag. permeability",
    "von Klitzing constant",
}

# The rows of the `codataYYYY_dalton.h` tier, below the essential one: the atomic mass
# constant and the dalton defined through it. The SI Brochure takes the value of the dalton
# from the current adjustment (Table 8, note (i)), so `si/non_si.h` includes this header.
# It is kept apart from the essential tier because every `si.h` user pays for what
# `si/non_si.h` includes, and the dalton costs nothing measurable while the essential tier
# does.
DALTON_ROWS = {"atomic mass constant"}
DALTON_DEFINITION = (
    "// dalton (SI Brochure, Table 8): 1 Da = m_u, the atomic mass constant\n"
    'inline constexpr struct dalton final : named_unit<"Da", atomic_mass_constant> {} dalton;'
)

# Rows deliberately not represented in one specific adjustment only (currently none).
YEAR_SKIPS: dict[tuple[str, str], str] = {}

# Rows deliberately not represented, with the reason recorded in the report.
CURATED_SKIPS = {
    "Newtonian constant of gravitation over h-bar c": (
        "a natural-units presentation of G; comes free as G / (hbar c) at use time"
    ),
    "Faraday constant for conventional electric current": (
        "expressed in the conventional coulomb C_90, a unit this library does not define"
    ),
    "electron volt": "provided as the unit non_si::electronvolt",
}

# Rows from NIST's "adopted values" category that are identical in every adjustment
# (conventional values fixed by CGPM/CIPM resolutions rather than measured). They are
# emitted once, directly in `mp_units::codata` (in `codata/adopted_values.h`), so a unit
# defined through one of them (e.g. `yard_pound`'s `pound_force` through the standard
# gravity) keeps a single stable type that does not drift when the inline adjustment
# namespace moves. The generator verifies the rows really are identical across all tables.
ADOPTED_VALUES = {
    "standard acceleration of gravity": "standard_gravity",
    "standard atmosphere": "standard_atmosphere",
    "standard-state pressure": "standard_state_pressure",
    "conventional value of Josephson constant": "conventional_value_of_josephson_constant",
    "conventional value of von Klitzing constant": "conventional_value_of_von_klitzing_constant",
}

# Rows that alias an entity that already has a home in the `si` system. The expected
# exact value pins the equivalence; a table that disagreed would fail generation.
SI_ALIASES = {
    "speed of light in vacuum": ("si::si2019::speed_of_light_in_vacuum", "299 792 458"),
    "Planck constant": ("si::si2019::planck_constant", "6.626 070 15 e-34"),
    "elementary charge": ("si::si2019::elementary_charge", "1.602 176 634 e-19"),
    "Boltzmann constant": ("si::si2019::boltzmann_constant", "1.380 649 e-23"),
    "Avogadro constant": ("si::si2019::avogadro_constant", "6.022 140 76 e23"),
    "luminous efficacy": ("si::si2019::luminous_efficacy", "683"),
    "hyperfine transition frequency of Cs-133": (
        "si::si2019::hyperfine_structure_transition_frequency_of_cs",
        "9 192 631 770",
    ),
}
# Rows that alias an exact `si` constant only where they are themselves exact; in
# CODATA 2014 h, e, k, and N_A were measured and get transcribed instead.
SI_ALIASES_MEASURED_IN_2014 = {
    "Planck constant",
    "elementary charge",
    "Boltzmann constant",
    "Avogadro constant",
}

# Rows whose value/uncertainty/unit exactly duplicate another row of the same
# adjustment: the name is an alias for the very same entity, and re-declaring it would
# create a second constant type whose uncertainty the conversion engine would wrongly
# treat as independent. Candidate target names are tried in order; when none is present
# (or the row disagrees with every candidate), the row is transcribed on its own.
DUPLICATE_ALIASES: dict[str, tuple[str, ...]] = {
    "atomic unit of action": ("reduced Planck constant", "Planck constant over 2 pi"),
    "natural unit of action": ("reduced Planck constant", "Planck constant over 2 pi"),
    "atomic unit of charge": ("elementary charge",),
    "atomic unit of length": ("Bohr radius",),
    "atomic unit of mass": ("electron mass",),
    "atomic unit of energy": ("Hartree energy",),
    "natural unit of mass": ("electron mass",),
    "natural unit of length": ("reduced Compton wavelength",),
    "natural unit of velocity": ("speed of light in vacuum",),
    "unified atomic mass unit": ("atomic mass constant",),
}

# Identifier overrides where plain normalization of the printed name is not wanted. A
# row named here is never classified as a unit variant.
IDENTIFIER_OVERRIDES = {
    "vacuum mag. permeability": "magnetic_constant",
    "mag. constant": "magnetic_constant",
    "electric constant": "vacuum_electric_permittivity",
    "Planck constant over 2 pi": "reduced_planck_constant",
    "fine-structure constant": "fine_structure_constant",
    "inverse fine-structure constant": "inverse_fine_structure_constant",
    "Compton wavelength": "electron_compton_wavelength",
    "reduced Compton wavelength": "reduced_electron_compton_wavelength",
    "{220} lattice spacing of silicon": "lattice_spacing_of_silicon_220",
    "lattice spacing of ideal Si (220)": "lattice_spacing_of_silicon_220",
    "Cu x unit": "copper_x_unit",
    "Mo x unit": "molybdenum_x_unit",
    "atomic unit of mom.um": "atomic_unit_of_momentum",
    "natural unit of mom.um": "natural_unit_of_momentum",
    "molar volume of ideal gas (273.15 K, 100 kPa)": "molar_volume_of_ideal_gas_stp",
    "molar volume of ideal gas (273.15 K, 101.325 kPa)": "molar_volume_of_ideal_gas_atm",
    "Loschmidt constant (273.15 K, 100 kPa)": "loschmidt_constant_stp",
    "Loschmidt constant (273.15 K, 101.325 kPa)": "loschmidt_constant_atm",
    "Sackur-Tetrode constant (1 K, 100 kPa)": "sackur_tetrode_constant_100_kpa",
    "Sackur-Tetrode constant (1 K, 101.325 kPa)": "sackur_tetrode_constant_101_325_kpa",
    "standard acceleration of gravity": "standard_gravity",
}

# Display symbols for constants with a conventional one; everything else falls back to
# its identifier, which is verbose but unambiguous (precedent: hep::gas_threshold).
# A single string is used verbatim; a pair is (unicode, ascii).
SYMBOLS: dict[str, object] = {
    "alpha_particle_mass": ("m_α", "m_alpha"),
    "atomic_mass_constant": "m_u",
    "bohr_magneton": ("μ_B", "mu_B"),
    "bohr_radius": "a_0",
    "boltzmann_constant": "k",
    "avogadro_constant": "N_A",
    "planck_constant": "h",
    "elementary_charge": "e",
    "characteristic_impedance_of_vacuum": "Z_0",
    "classical_electron_radius": "r_e",
    "electron_compton_wavelength": ("λ_C", "lambda_C"),
    "reduced_electron_compton_wavelength": ("ƛ_C", "lambdabar_C"),
    "conductance_quantum": "G_0",
    "deuteron_g_factor": "g_d",
    "deuteron_mass": "m_d",
    "deuteron_magnetic_moment": ("μ_d", "mu_d"),
    "electron_g_factor": "g_e",
    "electron_gyromagnetic_ratio": ("γ_e", "gamma_e"),
    "electron_magnetic_moment": ("μ_e", "mu_e"),
    "electron_mass": "m_e",
    "faraday_constant": "F",
    "fine_structure_constant": ("α", "alpha"),
    "first_radiation_constant": "c_1",
    "first_radiation_constant_for_spectral_radiance": "c_1L",
    "hartree_energy": "E_h",
    "helion_g_factor": "g_h",
    "helion_mass": "m_h",
    "josephson_constant": "K_J",
    "conventional_value_of_josephson_constant": "K_J-90",
    "conventional_value_of_von_klitzing_constant": "R_K-90",
    "loschmidt_constant_stp": "n_0",
    "magnetic_constant": ("μ₀", "u_0"),
    "magnetic_flux_quantum": ("Φ₀", "Phi_0"),
    "molar_gas_constant": "R",
    "molar_mass_constant": "M_u",
    "molar_planck_constant": "N_Ah",
    "muon_g_factor": ("g_μ", "g_mu"),
    "muon_mass": ("m_μ", "m_mu"),
    "muon_magnetic_moment": ("μ_μ", "mu_mu"),
    "neutron_g_factor": "g_n",
    "neutron_gyromagnetic_ratio": ("γ_n", "gamma_n"),
    "neutron_magnetic_moment": ("μ_n", "mu_n"),
    "neutron_mass": "m_n",
    "newtonian_constant_of_gravitation": "G",
    "nuclear_magneton": ("μ_N", "mu_N"),
    "planck_length": "l_P",
    "planck_mass": "m_P",
    "planck_temperature": "T_P",
    "planck_time": "t_P",
    "proton_g_factor": "g_p",
    "proton_gyromagnetic_ratio": ("γ_p", "gamma_p"),
    "proton_magnetic_moment": ("μ_p", "mu_p"),
    "proton_mass": "m_p",
    "proton_rms_charge_radius": "r_p",
    "deuteron_rms_charge_radius": "r_d",
    "reduced_planck_constant": ("ℏ", "hbar"),
    "rydberg_constant": ("R_∞", "R_inf"),
    "second_radiation_constant": "c_2",
    "speed_of_light_in_vacuum": "c",
    "stefan_boltzmann_constant": ("σ", "sigma"),
    "standard_atmosphere": "atm",
    "standard_gravity": ("g₀", "g_0"),
    "tau_mass": ("m_τ", "m_tau"),
    "thomson_cross_section": ("σ_e", "sigma_e"),
    "triton_g_factor": "g_t",
    "triton_mass": "m_t",
    "triton_magnetic_moment": ("μ_t", "mu_t"),
    "vacuum_electric_permittivity": ("ε₀", "eps_0"),
    "von_klitzing_constant": "R_K",
    "wien_wavelength_displacement_law_constant": "b",
    "wien_frequency_displacement_law_constant": ("b′", "b_prime"),
}


@dataclass
class Relation:
    """A curated defining relation for an exact but non-terminating table value."""

    # C++ expression referencing units and previously emitted constants
    cpp: str
    # numeric equivalent in the row's own unit; receives a dict of previously computed
    # constant values (each in the SI-coherent value of its own row's unit)
    value: Callable[[dict[str, Fraction]], Fraction]
    # extra comment lines to emit above the definition
    note: str = ""


def _v90(v: dict[str, Fraction]) -> Fraction:
    """K_J-90 / K_J: the conventional-to-actual Josephson ratio (the volt-90 in V)."""
    return v["conventional_value_of_josephson_constant"] / v["josephson_constant"]


def _o90(v: dict[str, Fraction]) -> Fraction:
    """R_K / R_K-90: the actual-to-conventional von Klitzing ratio (the ohm-90 in ohm)."""
    return v["von_klitzing_constant"] / v["conventional_value_of_von_klitzing_constant"]


# Defining relations, keyed by row name; each applies in every adjustment where the row
# is exact and printed truncated. Order matters: a relation may reference constants
# defined by earlier relations of the same adjustment.
RELATIONS: dict[str, Relation] = {
    "mag. constant": Relation(
        cpp="mag<4> * mag_power<10, -7> * π * si::henry / si::metre",
        value=lambda v: 4 * PI * Fraction(10) ** -7,
        note=(
            "Exact by definition: until the 2019 redefinition the ampere was defined"
            " through this constant."
        ),
    ),
    "electric constant": Relation(
        cpp="one / magnetic_constant / square(speed_of_light_in_vacuum)",
        value=lambda v: 1
        / (v["magnetic_constant"] * v["speed_of_light_in_vacuum"] ** 2),
    ),
    "characteristic impedance of vacuum": Relation(
        cpp="magnetic_constant * speed_of_light_in_vacuum",
        value=lambda v: v["magnetic_constant"] * v["speed_of_light_in_vacuum"],
    ),
    "reduced Planck constant": Relation(
        cpp="planck_constant / (mag<2> * π)",
        value=lambda v: v["planck_constant"] / (2 * PI),
    ),
    "atomic unit of permittivity": Relation(
        cpp="mag<4> * π / magnetic_constant / square(speed_of_light_in_vacuum)",
        value=lambda v: 4
        * PI
        / (v["magnetic_constant"] * v["speed_of_light_in_vacuum"] ** 2),
        note="4 π ε₀; exact only while μ₀ was exact, hence a relation only pre-2019.",
    ),
    "elementary charge over h-bar": Relation(
        cpp="elementary_charge / reduced_planck_constant",
        value=lambda v: v["elementary_charge"] / v["reduced_planck_constant"],
    ),
    "Josephson constant": Relation(
        cpp="mag<2> * elementary_charge / planck_constant",
        value=lambda v: 2 * v["elementary_charge"] / v["planck_constant"],
    ),
    "von Klitzing constant": Relation(
        cpp="planck_constant / square(elementary_charge)",
        value=lambda v: v["planck_constant"] / v["elementary_charge"] ** 2,
    ),
    "conductance quantum": Relation(
        cpp="mag<2> * square(elementary_charge) / planck_constant",
        value=lambda v: 2 * v["elementary_charge"] ** 2 / v["planck_constant"],
    ),
    "inverse of conductance quantum": Relation(
        cpp="planck_constant / (mag<2> * square(elementary_charge))",
        value=lambda v: v["planck_constant"] / (2 * v["elementary_charge"] ** 2),
    ),
    "mag. flux quantum": Relation(
        cpp="planck_constant / (mag<2> * elementary_charge)",
        value=lambda v: v["planck_constant"] / (2 * v["elementary_charge"]),
    ),
    "Faraday constant": Relation(
        cpp="avogadro_constant * elementary_charge",
        value=lambda v: v["avogadro_constant"] * v["elementary_charge"],
    ),
    "molar gas constant": Relation(
        cpp="avogadro_constant * boltzmann_constant",
        value=lambda v: v["avogadro_constant"] * v["boltzmann_constant"],
    ),
    "molar Planck constant": Relation(
        cpp="avogadro_constant * planck_constant",
        value=lambda v: v["avogadro_constant"] * v["planck_constant"],
    ),
    "first radiation constant": Relation(
        cpp="mag<2> * π * planck_constant * square(speed_of_light_in_vacuum)",
        value=lambda v: 2
        * PI
        * v["planck_constant"]
        * v["speed_of_light_in_vacuum"] ** 2,
    ),
    "first radiation constant for spectral radiance": Relation(
        cpp="mag<2> * planck_constant * square(speed_of_light_in_vacuum) / si::steradian",
        value=lambda v: 2 * v["planck_constant"] * v["speed_of_light_in_vacuum"] ** 2,
    ),
    "second radiation constant": Relation(
        cpp="planck_constant * speed_of_light_in_vacuum / boltzmann_constant",
        value=lambda v: v["planck_constant"]
        * v["speed_of_light_in_vacuum"]
        / v["boltzmann_constant"],
    ),
    "Stefan-Boltzmann constant": Relation(
        cpp=(
            "mag_ratio<2, 15> * pow<5>(π) * pow<4>(boltzmann_constant) /"
            " cubic(planck_constant) / square(speed_of_light_in_vacuum)"
        ),
        value=lambda v: Fraction(2, 15)
        * PI**5
        * v["boltzmann_constant"] ** 4
        / v["planck_constant"] ** 3
        / v["speed_of_light_in_vacuum"] ** 2,
    ),
    "Wien wavelength displacement law constant": Relation(
        cpp="second_radiation_constant / wien_x_wavelength",
        value=lambda v: v["second_radiation_constant"] / WIEN_X_WAVELENGTH,
        note=(
            "b = c₂ / x, where x solves the transcendental equation x = 5 (1 - e^-x);"
            " see `wien_x_wavelength` above."
        ),
    ),
    "Wien frequency displacement law constant": Relation(
        cpp="wien_x_frequency * boltzmann_constant / planck_constant",
        value=lambda v: WIEN_X_FREQUENCY
        * v["boltzmann_constant"]
        / v["planck_constant"],
        note=(
            "b' = x k / h, where x solves the transcendental equation x = 3 (1 - e^-x);"
            " see `wien_x_frequency` above."
        ),
    ),
    "Loschmidt constant (273.15 K, 100 kPa)": Relation(
        cpp="mag_ratio<10'000'000, 27'315> * si::pascal / boltzmann_constant / si::kelvin",
        value=lambda v: Fraction(10_000_000, 27_315) / v["boltzmann_constant"],
    ),
    "Loschmidt constant (273.15 K, 101.325 kPa)": Relation(
        cpp="mag_ratio<10'132'500, 27'315> * si::pascal / boltzmann_constant / si::kelvin",
        value=lambda v: Fraction(10_132_500, 27_315) / v["boltzmann_constant"],
    ),
    "molar volume of ideal gas (273.15 K, 100 kPa)": Relation(
        cpp=(
            "mag_ratio<27'315, 10'000'000> * avogadro_constant * boltzmann_constant *"
            " si::kelvin / si::pascal"
        ),
        value=lambda v: Fraction(27_315, 10_000_000)
        * v["avogadro_constant"]
        * v["boltzmann_constant"],
    ),
    "molar volume of ideal gas (273.15 K, 101.325 kPa)": Relation(
        cpp=(
            "mag_ratio<27'315, 10'132'500> * avogadro_constant * boltzmann_constant *"
            " si::kelvin / si::pascal"
        ),
        value=lambda v: Fraction(27_315, 10_132_500)
        * v["avogadro_constant"]
        * v["boltzmann_constant"],
    ),
    "conventional value of ampere-90": Relation(
        cpp=(
            "conventional_value_of_josephson_constant / josephson_constant *"
            " conventional_value_of_von_klitzing_constant / von_klitzing_constant *"
            " si::ampere"
        ),
        value=lambda v: _v90(v) / _o90(v),
        note="A_90 = V_90 / Ω_90 = (K_J-90/K_J) (R_K-90/R_K) A.",
    ),
    "conventional value of coulomb-90": Relation(
        cpp=(
            "conventional_value_of_josephson_constant / josephson_constant *"
            " conventional_value_of_von_klitzing_constant / von_klitzing_constant *"
            " si::coulomb"
        ),
        value=lambda v: _v90(v) / _o90(v),
    ),
    "conventional value of farad-90": Relation(
        cpp=(
            "conventional_value_of_von_klitzing_constant / von_klitzing_constant *"
            " si::farad"
        ),
        value=lambda v: 1 / _o90(v),
    ),
    "conventional value of henry-90": Relation(
        cpp=(
            "von_klitzing_constant / conventional_value_of_von_klitzing_constant *"
            " si::henry"
        ),
        value=_o90,
    ),
    "conventional value of ohm-90": Relation(
        cpp=(
            "von_klitzing_constant / conventional_value_of_von_klitzing_constant *"
            " si::ohm"
        ),
        value=_o90,
    ),
    "conventional value of volt-90": Relation(
        cpp="conventional_value_of_josephson_constant / josephson_constant * si::volt",
        value=_v90,
    ),
    "conventional value of watt-90": Relation(
        cpp=(
            "square(conventional_value_of_josephson_constant / josephson_constant) *"
            " conventional_value_of_von_klitzing_constant / von_klitzing_constant *"
            " si::watt"
        ),
        value=lambda v: _v90(v) ** 2 / _o90(v),
        note="W_90 = V_90 A_90 = (K_J-90/K_J)² (R_K-90/R_K) W.",
    ),
}

# Prose notes preserved on specific transcribed constants.
NOTES = {
    ("2018", "vacuum mag. permeability"): (
        "Measured since the 2019 SI redefinition fixed `e` instead of the ampere."
    ),
    (
        "2022",
        "Newtonian constant of gravitation",
    ): "Unchanged from the 2018 adjustment.",
}


# --------------------------------------------------------------------------------------
# Name normalization
# --------------------------------------------------------------------------------------


def identifier(name: str) -> str:
    if name in IDENTIFIER_OVERRIDES:
        return IDENTIFIER_OVERRIDES[name]
    text = name
    text = text.replace("mom.um", "momentum")
    text = text.replace("mag.", "magnetic")
    text = text.replace("mom.", "moment")
    return re.sub(r"[^A-Za-z0-9]+", "_", text).strip("_").lower()


def symbol_expr(ident: str) -> str:
    sym = SYMBOLS.get(ident, ident)
    if isinstance(sym, tuple):
        unicode_sym, ascii_sym = sym
        return f'symbol_text{{u8"{unicode_sym}", "{ascii_sym}"}}'
    return f'"{sym}"'


# --------------------------------------------------------------------------------------
# Generation
# --------------------------------------------------------------------------------------


@dataclass
class Emitted:
    ident: str
    kind: str  # "constant" | "relation" | "alias" | "si-alias"
    row: Optional[Row]
    lines: list[str] = field(default_factory=list)

    @property
    def tier(self) -> str:
        if self.row is not None and self.row.name in DALTON_ROWS:
            return "dalton"
        if self.row is not None and self.row.name in ESSENTIAL_ROWS:
            return "essential"
        return "full"


@dataclass
class Disposition:
    generated: list[str] = field(default_factory=list)
    aliases: list[str] = field(default_factory=list)
    variants: list[str] = field(default_factory=list)
    skips: list[tuple[str, str]] = field(default_factory=list)


def row_comment(row: Row) -> str:
    unit = f" {row.unit}" if row.unit else ""
    if row.exact:
        return f"// {row.name}: {row.value}{unit} (exact)"
    return f"// {row.name}: {row.value}{unit}, u = {row.uncertainty}{unit}"


def emit_adjustment(
    rows: list[Row], adjustment: str
) -> tuple[list[Emitted], Disposition]:
    emitted: list[Emitted] = []
    seen_idents: set[str] = set()
    disposition = Disposition()
    by_name = {row.name: row for row in rows}
    values: dict[str, Fraction] = {
        "wien_x_wavelength": WIEN_X_WAVELENGTH,
        "wien_x_frequency": WIEN_X_FREQUENCY,
    }
    idents: dict[str, str] = {}  # row name -> emitted identifier

    def add(entry: Emitted):
        if entry.ident in seen_idents:
            raise ValueError(
                f"identifier collision in codata{adjustment}: {entry.ident}"
            )
        seen_idents.add(entry.ident)
        emitted.append(entry)

    def si_alias(row: Row) -> bool:
        if row.name not in SI_ALIASES:
            return False
        if adjustment == "2014" and row.name in SI_ALIASES_MEASURED_IN_2014:
            return False
        target, expected_value = SI_ALIASES[row.name]
        if not row.exact or row.value != expected_value:
            raise ValueError(
                f"si alias mismatch for {row.name} ({adjustment}): {row.value!r}"
            )
        ident = target.rsplit("::", 1)[1]
        entry = Emitted(ident=ident, kind="si-alias", row=row)
        entry.lines = [row_comment(row), f"using {target};"]
        add(entry)
        values[ident] = number_fraction(row.value)
        idents[row.name] = ident
        disposition.aliases.append(f"{row.name} -> {target}")
        return True

    def duplicate_alias(row: Row) -> bool:
        for target_name in DUPLICATE_ALIASES.get(row.name, ()):
            target_row = by_name.get(target_name)
            if target_row is None or target_name not in idents:
                continue
            if (row.value, row.uncertainty, row.unit) != (
                target_row.value,
                target_row.uncertainty,
                target_row.unit,
            ):
                raise ValueError(
                    f"rows {row.name!r} and {target_name!r} differ in {adjustment};"
                    " the duplicate-alias curation is stale"
                )
            target_ident = idents[target_name]
            ident = identifier(row.name)
            entry = Emitted(ident=ident, kind="alias", row=row)
            entry.lines = [
                row_comment(row),
                f"inline constexpr auto {ident} = {target_ident};",
            ]
            add(entry)
            values[ident] = values[target_ident]
            idents[row.name] = ident
            disposition.aliases.append(f"{row.name} -> {target_ident}")
            return True
        return False

    def relation(row: Row) -> bool:
        rel = RELATIONS.get(row.name)
        if rel is None or not row.exact:
            return False
        ident = identifier(row.name)
        value = rel.value(values)
        entry = Emitted(ident=ident, kind="relation", row=row)
        lines = [row_comment(row)]
        if rel.note:
            lines += [f"// {rel.note}"]
        lines += [
            f"inline constexpr struct {ident} final :",
            f"    named_constant<{symbol_expr(ident)}, {rel.cpp}> {{}} {ident};",
        ]
        entry.lines = lines
        add(entry)
        values[ident] = value
        idents[row.name] = ident
        disposition.generated.append(f"{row.name} (relation)")
        return True

    def transcribed(row: Row):
        ident = identifier(row.name)
        definition = f"{magnitude_expr(row.value)} * {unit_expr(row.unit)}"
        entry = Emitted(ident=ident, kind="constant", row=row)
        lines = [row_comment(row)]
        note = NOTES.get((adjustment, row.name))
        if note:
            lines += [f"// {note}"]
        if row.exact:
            lines += [
                f"inline constexpr struct {ident} final :",
                f"    named_constant<{symbol_expr(ident)}, {definition}> {{}} {ident};",
            ]
        else:
            unc = (
                f"{uncertainty_magnitude_expr(row.uncertainty)} * {unit_expr(row.unit)}"
            )
            lines += [
                f"inline constexpr struct {ident} final :",
                f"    named_constant<{symbol_expr(ident)}, {definition},"
                f" uncertainty{{{unc}}}> {{}} {ident};",
            ]
        entry.lines = lines
        add(entry)
        values[ident] = number_fraction(row.value)
        idents[row.name] = ident
        disposition.generated.append(row.name)

    # Pass 1: literal rows (measured and exact non-truncated) plus si aliases, in table
    # order. Deferred rows (relations and duplicate aliases) may reference these.
    deferred: list[Row] = []
    for row in rows:
        if row.name in ADOPTED_VALUES:
            # emitted once in codata/adopted_values.h; register the identifier so relations
            # and duplicate aliases of this adjustment may reference it
            ident = ADOPTED_VALUES[row.name]
            values[ident] = number_fraction(row.value)
            idents[row.name] = ident
            disposition.aliases.append(
                f"{row.name} -> codata::{ident} (adopted, shared)"
            )
        elif (adjustment, row.name) in YEAR_SKIPS:
            disposition.skips.append((row.name, YEAR_SKIPS[(adjustment, row.name)]))
        elif row.name in CURATED_SKIPS:
            disposition.skips.append((row.name, CURATED_SKIPS[row.name]))
        elif VARIANT_RE.search(row.name) and row.name not in IDENTIFIER_OVERRIDES:
            disposition.variants.append(row.name)
        elif si_alias(row):
            pass
        elif any(by_name.get(t) for t in DUPLICATE_ALIASES.get(row.name, ())):
            deferred.append(row)
        elif row.exact and row.truncated:
            deferred.append(row)
        else:
            transcribed(row)

    # Pass 2: relations in curated order, then duplicate aliases.
    deferred_names = {row.name for row in deferred}
    for name in RELATIONS:
        if name in deferred_names and relation(by_name[name]):
            deferred_names.discard(name)
    for row in deferred:
        if row.name in deferred_names and duplicate_alias(row):
            deferred_names.discard(row.name)
    if deferred_names:
        raise ValueError(
            f"unaccounted rows in codata{adjustment}: {sorted(deferred_names)};"
            " add a relation, alias, or curated skip"
        )

    return emitted, disposition


LICENSE = """\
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

// This file is GENERATED by `scripts/codata_constants.py` from the NIST "allascii"
// tables checked in under `scripts/codata/`. Do not edit it manually; rerun the script.
"""

MATH_CONSTANTS_HEADER = LICENSE + """\
//
// Solutions of the Wien displacement transcendental equations `x = n (1 - exp(-x))`
// (n = 5 for the wavelength form, n = 3 for the frequency form). Like `π`, they are
// exact mathematical constants; the truncated literals below are the approximations
// used when a conversion factor is materialized into a representation type. The Wien
// displacement law constants of the post-2019 adjustments are defined through them.

#include <mp-units/bits/config.h>
#include <mp-units/bits/module_macros.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/unit.h>
#endif

/**
 * The CODATA recommended values of the fundamental physical constants
 *
 * One nested namespace per supported adjustment. The latest one, 2022, is inline, so
 * `codata::magnetic_constant` names its value and `codata::codata2018::magnetic_constant`
 * pins an older one. Values fixed by convention rather than measured, such as the standard
 * acceleration of gravity, live directly in this namespace.
 *
 * @code{.cpp}
 * #include <mp-units/systems/codata.h>
 * #include <mp-units/systems/si.h>
 *
 * using namespace mp_units;
 *
 * quantity electron_mass = 1. * codata::electron_mass;                   // CODATA 2022
 * quantity electron_mass_2018 = 1. * codata::codata2018::electron_mass;  // CODATA 2018
 * @endcode
 *
 * @see [CODATA Fundamental Physical Constants](docs:users_guide/systems/codata) in the User's Guide
 * @see [CODATA System](docs:reference/systems_reference/systems/codata) for every entity it defines
 */
MP_UNITS_EXPORT
namespace mp_units::codata {

// clang-format off
#if !MP_UNITS_HAS_FLOATING_POINT_NTTP
inline constexpr struct wien_x_wavelength_c final : mag_constant<symbol_text{u8"x_λ", "x_lambda"}> {
  static constexpr auto _value_ = 4.965114231744276303698759131322893944L;
} wien_x_wavelength_c;
inline constexpr struct wien_x_frequency_c final : mag_constant<symbol_text{u8"x_ν", "x_nu"}> {
  static constexpr auto _value_ = 2.821439372122078893403191330294485195L;
} wien_x_frequency_c;
#else
inline constexpr struct wien_x_wavelength_c final :
    mag_constant<symbol_text{u8"x_λ", "x_lambda"}, 4.965114231744276303698759131322893944L> {} wien_x_wavelength_c;
inline constexpr struct wien_x_frequency_c final :
    mag_constant<symbol_text{u8"x_ν", "x_nu"}, 2.821439372122078893403191330294485195L> {} wien_x_frequency_c;
#endif
inline constexpr struct wien_x_wavelength final :
    named_constant<symbol_text{u8"x_λ", "x_lambda"}, mag<wien_x_wavelength_c> * one> {} wien_x_wavelength;
inline constexpr struct wien_x_frequency final :
    named_constant<symbol_text{u8"x_ν", "x_nu"}, mag<wien_x_frequency_c> * one> {} wien_x_frequency;
// clang-format on

}  // namespace mp_units::codata
"""

UMBRELLA_HEADER = LICENSE + """\
//
// The CODATA recommended values of the fundamental physical constants, expressed in SI
// units, with one namespace (and one header) per adjustment. Include this umbrella for
// all of them, or `mp-units/systems/codata/codataYYYY.h` for a single adjustment.
//
// This is a system of its own rather than a part of `si`. The SI fixes exactly seven
// constants (see `si2019` in `si/constants.h`, aliased in every adjustment namespace);
// everything CODATA publishes beyond those is *measured*, so its value carries a
// standard uncertainty and shifts with each adjustment. Keeping them out of `si` means
// `mp-units/systems/si.h`, which is what most translation units reach for, does not pay
// for constants that most of them never name.
//
// Measured constants declare the absolute standard uncertainty exactly as the table
// publishes it (`uncertainty`); exact-by-definition values printed by NIST as
// truncated non-terminating decimals ("...") are defined by their exact symbolic
// relation instead, so nothing in these headers is rounded by us. Rows that restate a
// constant in other units ("... in MeV", "energy equivalent", unit relationships) are
// not repeated: constants are units in this library, so those forms are a conversion at
// the point of use.
//
// The measured constants of the 2018 and 2022 adjustments are correlated, as NIST publishes
// them. Each specializes `measured_constant_factors` with the sources it shares with the
// others, so a conversion through two of them combines their uncertainties through those
// sources. The 2014 constants are independent of each other.
//
// The most recent adjustment is `inline`, so `codata::magnetic_constant` is the current
// value and `codata::codata2018::magnetic_constant` pins a specific one. Moving that
// `inline` to a newer adjustment is a deliberate, documented change of the default.
//
// NOTE: these are *not* interchangeable with the constants of the same name in
// `mp_units::hep`. HEP declares its own system of quantities (base dimensions L, T, Q,
// E, ...; energy is a base quantity and there is no mass dimension), so its constants
// are unrelated types. The published uncertainties differ too: before the 2019
// redefinition the elementary charge was itself measured, so a mass expressed in kg and
// the same mass expressed in MeV/c² are separate CODATA table entries with different
// uncertainties.

#include <mp-units/systems/codata/codata2014.h>
#include <mp-units/systems/codata/codata2018.h>
#include <mp-units/systems/codata/codata2022.h>
"""

ADJUSTMENT_DOC = {
    "2014": "// The CODATA 2014 adjustment: the last one before the 2019 SI"
    " redefinition, so h, e,\n// k, and N_A are measured here and μ₀ is exact.",
    "2018": "// The CODATA 2018 adjustment: the basis of the 2019 SI redefinition,"
    " whose defining\n// constants are aliased from `si::si2019`.",
    "2022": "// The CODATA 2022 adjustment (the current one, hence the `inline`"
    " namespace).",
}

# The doc comment of an adjustment namespace, read by MrDocs. It goes in the `essential`
# header only, because a namespace may carry one comment.
NAMESPACE_DOC = {
    "2014": "/**\n * The CODATA 2014 recommended values\n *\n * The last regular adjustment"
    " before the 2019 SI redefinition, so the Planck constant, the\n * elementary charge, the"
    " Boltzmann constant, and the Avogadro constant are measured values here.\n *\n * The"
    " library has no correlation data for this adjustment, so its measured constants are\n *"
    " independent of each other.\n */",
    "2018": "/**\n * The CODATA 2018 recommended values\n *\n * The first adjustment after the"
    " 2019 SI redefinition, so it takes the defining constants exactly\n * from the SI.\n */",
    "2022": "/**\n * The CODATA 2022 recommended values\n *\n * The current adjustment and the"
    " default: the namespace is inline, so `codata::electron_mass`\n * names its value.\n */",
}

ESSENTIAL_DOC = (
    '// This is the `essential` tier: the NIST "Frequently used constants" selection,'
    " kept in its\n// own header because the complete table costs two orders of"
    " magnitude more to compile. The\n// full <mp-units/systems/codata/codataYYYY.h>"
    " includes this header, so both spell the very\n// same constant types and may be"
    " mixed freely."
)


DALTON_DOC = (
    "// This is the `dalton` tier: the atomic mass constant and the dalton defined through"
    " it. The\n// SI Brochure takes the value of the dalton from the current adjustment, so"
    " the `non_si`\n// units in <mp-units/systems/si/non_si.h> include the tier of the"
    " current adjustment.\n// Every <mp-units/systems/si.h> user pays for that one, hence"
    " the separate header. The\n// essential tier includes this one, so both spell the"
    " very same types."
)


def adjustment_header(
    adjustment: str,
    body: str,
    uses_wien: bool,
    tier: str,
    factors: str = "",
    sources: str = "",
) -> str:
    includes = ["#include <mp-units/bits/module_macros.h>"]
    if tier == "essential":
        includes.append("#include <mp-units/systems/codata/adopted_values.h>")
        includes.append(
            f"#include <mp-units/systems/codata/codata{adjustment}_dalton.h>"
        )
    if tier == "full":
        includes.append(
            f"#include <mp-units/systems/codata/codata{adjustment}_essential.h>"
        )
    if uses_wien:
        includes.append("#include <mp-units/systems/codata/math_constants.h>")
    if tier != "dalton":
        includes.append("#include <mp-units/systems/si/constants.h>")
    if tier == "full":
        includes.append("#include <mp-units/systems/si/non_si.h>")
    includes.append("#include <mp-units/systems/si/units.h>")
    inline = "inline " if adjustment == INLINE_ADJUSTMENT else ""
    doc = ADJUSTMENT_DOC[adjustment]
    if tier == "essential":
        doc += "\n//\n" + ESSENTIAL_DOC
    if tier == "dalton":
        doc += "\n//\n" + DALTON_DOC
    return (
        LICENSE
        + "//\n"
        + doc
        + "\n"
        + "// See <mp-units/systems/codata.h> for the full description of the system.\n"
        + "\n"
        + "\n".join(includes)
        + "\n\n#ifndef MP_UNITS_IN_MODULE_INTERFACE\n"
        + "#include <mp-units/framework/unit.h>\n"
        + "#endif\n"
        + "\nMP_UNITS_EXPORT\nnamespace mp_units::codata {\n"
        + ("\n" + NAMESPACE_DOC[adjustment] if tier == "essential" else "")
        + f"\n{inline}namespace codata{adjustment} {{\n"
        + "\n// clang-format off"
        + sources
        + body
        + "\n// clang-format on\n"
        + f"\n}}  // namespace codata{adjustment}\n"
        + "\n}  // namespace mp_units::codata\n"
        + factors
    )


ADOPTED_DOC = (
    "//\n"
    '// The NIST "adopted values": conventional constants fixed by CGPM/CIPM resolutions'
    " rather\n// than measured, identical in every CODATA adjustment (the generator verifies"
    " that). They\n// live directly in `mp_units::codata`, outside the adjustment namespaces,"
    " so entities\n// defined through them (e.g. `yard_pound`'s `pound_force` through the"
    " standard gravity)\n// keep a single stable type that does not change when the inline"
    " adjustment namespace\n// moves to a newer release."
)


def emit_adopted_values() -> str:
    tables = {adjustment: parse_table(adjustment) for adjustment in ADJUSTMENTS}
    rows_2022 = {row.name: row for row in tables["2022"]}
    entries = []
    for name, ident in ADOPTED_VALUES.items():
        row = rows_2022[name]
        for adjustment, rows in tables.items():
            other = next((r for r in rows if r.name == name), None)
            if other is None or (other.value, other.uncertainty, other.unit) != (
                row.value,
                row.uncertainty,
                row.unit,
            ):
                raise ValueError(
                    f"adopted value {name!r} differs (or is missing) in {adjustment};"
                    " it must not be shared"
                )
        assert row.exact and not row.truncated
        definition = f"{magnitude_expr(row.value)} * {unit_expr(row.unit)}"
        entries.append(
            f"{row_comment(row)}\n"
            f"inline constexpr struct {ident} final :\n"
            f"    named_constant<{symbol_expr(ident)}, {definition}> {{}} {ident};"
        )
    return (
        LICENSE
        + ADOPTED_DOC
        + "\n\n#include <mp-units/bits/module_macros.h>\n"
        + "#include <mp-units/systems/si/units.h>\n"
        + "\n#ifndef MP_UNITS_IN_MODULE_INTERFACE\n"
        + "#include <mp-units/framework/unit.h>\n"
        + "#endif\n"
        + "\nMP_UNITS_EXPORT\nnamespace mp_units::codata {\n"
        + "\n// clang-format off\n\n"
        + "\n\n".join(entries)
        + "\n// clang-format on\n"
        + "\n}  // namespace mp_units::codata\n"
    )


def generate() -> tuple[dict[str, str], dict[str, Disposition]]:
    files: dict[str, str] = {
        "codata/adopted_values.h": emit_adopted_values(),
        "codata/math_constants.h": MATH_CONSTANTS_HEADER,
        "codata.h": UMBRELLA_HEADER,
    }
    dispositions: dict[str, Disposition] = {}
    hep_factors: list[str] = []
    for adjustment in ADJUSTMENTS:
        rows = parse_table(adjustment)
        emitted, disposition = emit_adjustment(rows, adjustment)
        dispositions[adjustment] = disposition
        factors: dict[str, list[tuple[str, float]]] = {}
        names: dict[str, str] = {}
        if adjustment in CORRELATED_ADJUSTMENTS:
            factors, names = correlation_factors(adjustment, emitted)
        defined: set[str] = set()
        for tier in ("dalton", "essential", "full"):
            entries = [e for e in emitted if e.tier == tier]
            body = "".join("\n\n" + "\n".join(entry.lines) for entry in entries)
            if tier == "dalton":
                body += "\n\n" + DALTON_DEFINITION
            uses_wien = "wien_x_" in body
            suffix = "" if tier == "full" else f"_{tier}"
            specializations = [
                factor_specialization(
                    f"codata::codata{adjustment}::{entry.ident}",
                    adjustment,
                    factors[entry.ident],
                )
                for entry in entries
                if entry.ident in factors
            ]
            # a source is defined in the first header of the chain that names it
            used = {
                source
                for entry in entries
                if entry.ident in factors
                for source, _ in factors[entry.ident]
            }
            first = {name: names[name] for name in used - defined}
            defined |= used
            files[f"codata/codata{adjustment}{suffix}.h"] = adjustment_header(
                adjustment,
                body,
                uses_wien,
                tier,
                factors_block(adjustment, specializations, "the constants above"),
                sources_block(adjustment, first),
            )
        hep_sources = {
            source
            for ident in HEP_SYMBOLS
            if (key := f"hep::{ident}") in factors
            for source, _ in factors[key]
        }
        if hep_sources - defined:
            raise ValueError(
                f"codata{adjustment}: hep names sources no codata constant does"
            )
        hep_factors += [
            factor_specialization(
                f"hep::codata{adjustment}::{ident}", adjustment, factors[key]
            )
            for ident in HEP_SYMBOLS
            if (key := f"hep::{ident}") in factors
        ]
    files[HEP_CONSTANTS] = with_hep_factors(
        (SYSTEMS_DIR / HEP_CONSTANTS).read_text(), hep_factors
    )
    return files, dispositions


# --------------------------------------------------------------------------------------
# Correlations between the measured constants
# --------------------------------------------------------------------------------------

# The adjustments the library has correlation coefficients for. NIST serves the coefficients
# only one pair at a time, through a web form. scripts/codata/README.md says where the CSV comes
# from.
CORRELATED_ADJUSTMENTS = ("2018", "2022")

# The constants that become the sources first, when the pivoted Cholesky decomposition below
# picks them. They are the inputs of the adjustment that most other constants are derived from,
# so a source keeps a physical meaning: the fine-structure constant, the Rydberg constant, the
# relative atomic masses, the muon and tau masses, the Newtonian constant of gravitation and
# the proton and deuteron radii, in this order.
FACTOR_BASIS = (
    "alph", "ryd", "are", "arp", "arn", "ard", "arh", "aral",
    "mmuu", "mtauu", "bg", "rp", "rd",
)  # fmt: skip

# A constant keeps the fewest sources that carry all but this fraction of its variance. Its
# weights are then rescaled to a unit norm, so its standard uncertainty stays exact and only
# the correlations are approximated, with an error bounded by `CORRELATION_ERROR_BOUND`.
FACTOR_TOLERANCE = 1e-6
CORRELATION_ERROR_BOUND = 0.001
RATIO_ERROR_BOUND = 2.5

# `detail::max_measured_constant_sources` in `framework/unit_definitions.h`
MAX_FACTORS = 16

# The measured constants of `mp_units::hep` and the NIST symbols of their rows. The masses are
# the "energy equivalent in MeV" rows, which are what HEP declares.
HEP_CONSTANTS = "hep/constants.h"
HEP_SYMBOLS = {
    "permeability_of_vacuum": "mu0",
    "electron_mass": "mec2mev",
    "proton_mass": "mpc2mev",
    "neutron_mass": "mnc2mev",
    "atomic_mass_unit": "muc2mev",
    "fine_structure_constant": "alph",
    "classical_electron_radius": "re",
    "electron_compton_wavelength": "ecomwl",
    "bohr_radius": "bohrrada0",
    "bohr_magneton": "mub",
    "nuclear_magneton": "mun",
}
HEP_BEGIN = (
    "// BEGIN generated by scripts/codata_constants.py: measured_constant_factors"
)
HEP_END = "// END generated by scripts/codata_constants.py: measured_constant_factors"


def nist_quantity(name: str) -> str:
    """The quantity name of an allascii row as the NIST correlation form spells it."""
    for short, full in (
        ("mag.", "magnetic"),
        ("mom.", "moment"),
        ("gyromag.", "gyromagnetic"),
    ):
        name = re.sub(rf"\b{re.escape(short)}", full, name)
    return name


@dataclass
class CorrelationTable:
    symbols: list[str]  # the constants with an uncertainty, in the order of the CSV
    symbol_of: dict[str, str]  # quantity name -> symbol
    value: dict[str, float]
    uncertainty: dict[str, float]
    correlation: dict[tuple[str, str], float]  # both orders, missing pairs are 0

    def r(self, first: str, second: str) -> float:
        if first == second:
            return 1.0
        return self.correlation.get((first, second), 0.0)


def load_correlations(adjustment: str) -> CorrelationTable:
    with open(DATA_DIR / f"codata_{adjustment}_constants.csv", newline="") as file:
        constants = list(csv.DictReader(file))
    table = CorrelationTable(
        symbols=[c["symbol"] for c in constants if float(c["uncertainty"]) > 0],
        symbol_of={c["quantity"]: c["symbol"] for c in constants},
        value={c["symbol"]: float(c["value"]) for c in constants},
        uncertainty={c["symbol"]: float(c["uncertainty"]) for c in constants},
        correlation={},
    )
    with open(DATA_DIR / f"codata_{adjustment}_correlations.csv", newline="") as file:
        for pair in csv.DictReader(file):
            first, second = pair["symbol_1"], pair["symbol_2"]
            coefficient = float(pair["correlation"])
            table.correlation[(first, second)] = coefficient
            table.correlation[(second, first)] = coefficient
    return table


def pivoted_cholesky(
    table: CorrelationTable,
) -> tuple[list[str], dict[str, list[float]]]:
    """The sources and every constant's loadings on them.

    The correlation matrix is decomposed as L Lᵀ, pivoting on a constant of `FACTOR_BASIS`
    while one has variance left, and then on the constant with the most variance left. It
    stops where no constant has more than 1e-8 of its variance left, which is below the
    rounding of the published coefficients (five decimals).
    """
    names = table.symbols
    count = len(names)
    residual = [[table.r(a, b) for b in names] for a in names]
    pivots: list[int] = []
    columns: list[list[float]] = []
    while True:
        diagonal = [-1.0 if i in pivots else residual[i][i] for i in range(count)]
        preferred = [
            names.index(symbol)
            for symbol in FACTOR_BASIS
            if names.index(symbol) not in pivots
            and diagonal[names.index(symbol)] > 1e-8
        ]
        pivot = (
            preferred[0] if preferred else max(range(count), key=diagonal.__getitem__)
        )
        if diagonal[pivot] <= 1e-8:
            break
        scale = math.sqrt(residual[pivot][pivot])
        column = [
            0.0 if i in pivots else residual[i][pivot] / scale for i in range(count)
        ]
        for i in range(count):
            if column[i] != 0.0:
                row = residual[i]
                for j in range(count):
                    row[j] -= column[i] * column[j]
        pivots.append(pivot)
        columns.append(column)
    loadings = {name: [column[i] for column in columns] for i, name in enumerate(names)}
    return [names[p] for p in pivots], loadings


def truncated_factors(
    sources: list[str], loadings: list[float]
) -> list[tuple[str, float]]:
    """The fewest sources that carry all but `FACTOR_TOLERANCE` of the variance, rescaled."""
    order = sorted(range(len(loadings)), key=lambda k: -(loadings[k] ** 2))
    total = sum(weight**2 for weight in loadings)
    kept: list[int] = []
    carried = 0.0
    for k in order:
        kept.append(k)
        carried += loadings[k] ** 2
        if carried >= (1 - FACTOR_TOLERANCE) * total:
            break
    norm = math.sqrt(sum(loadings[k] ** 2 for k in kept))
    return [(sources[k], loadings[k] / norm) for k in sorted(kept)]


def correlation_factors(
    adjustment: str, emitted: list[Emitted]
) -> tuple[dict[str, list[tuple[str, float]]], dict[str, str]]:
    """The factors of every measured constant of the adjustment, `codata` and `hep`, and the
    identifiers of their sources.

    The keys are the identifiers in `codata::codataYYYY` and `hep::<identifier>` for the
    HEP constants, and each factor names its source by the identifier of a `measured_source`
    in `codata::codataYYYY::detail`. A constant whose only source no other constant shares is
    left out: it is independent of the others, which is what a constant without factors
    already is.
    """
    table = load_correlations(adjustment)
    measured = {
        entry.ident: table.symbol_of[nist_quantity(entry.row.name)]
        for entry in emitted
        if entry.kind == "constant" and not entry.row.exact
    }
    measured |= {f"hep::{ident}": symbol for ident, symbol in HEP_SYMBOLS.items()}
    sources, loadings = pivoted_cholesky(table)
    factors = {
        key: truncated_factors(sources, loadings[symbol])
        for key, symbol in measured.items()
    }
    users: dict[str, int] = {}
    for kept in factors.values():
        for source, _ in kept:
            users[source] = users.get(source, 0) + 1
    factors = {
        key: kept
        for key, kept in factors.items()
        if len(kept) > 1 or users[kept[0][0]] > 1
    }
    for key, kept in factors.items():
        if len(kept) > MAX_FACTORS:
            raise ValueError(
                f"codata{adjustment}: {key} needs {len(kept)} sources, more than"
                f" {MAX_FACTORS}; raise detail::max_measured_constant_sources"
            )
    names = source_identifiers(table, measured, sources, loadings)
    return {
        key: [(names[source], weight) for source, weight in kept]
        for key, kept in factors.items()
    }, {names[source]: source for kept in factors.values() for source, _ in kept}


def source_identifiers(
    table: CorrelationTable,
    measured: dict[str, str],
    sources: list[str],
    loadings: dict[str, list[float]],
) -> dict[str, str]:
    """The C++ identifier of each source, after the constant it was pivoted on.

    The first source the decomposition pivots on is the whole error of that constant, and so
    is a later one when the constant keeps no other source. It is `<constant>_source` then.
    Any other source is what is left of its constant's error once the earlier sources are
    taken out, `<constant>_residual`. The constant is named by its `codata` identifier, or by
    its NIST quantity name when the library does not define it.
    """
    identifier_of = {
        symbol: key for key, symbol in measured.items() if not key.startswith("hep::")
    }
    quantity_of = {symbol: quantity for quantity, symbol in table.symbol_of.items()}
    names = {}
    for source in sources:
        base = identifier_of.get(source) or re.sub(
            r"[^0-9a-z]+", "_", quantity_of[source].lower()
        ).strip("_")
        whole = len(truncated_factors(sources, loadings[source])) == 1
        names[source] = f"{base}_{'source' if whole else 'residual'}"
    if len(set(names.values())) != len(names):
        raise ValueError("two sources got the same identifier")
    return names


def factor_specialization(
    constant: str, adjustment: str, factors: list[tuple[str, float]]
) -> str:
    def literal(weight: float) -> str:
        text = f"{weight:.9g}"
        return text if any(c in text for c in ".e") else text + ".0"

    entries = ",\n".join(
        f"  measured_constant_factor{{codata::codata{adjustment}::detail::{source}, {literal(weight)}}}"
        for source, weight in factors
    )
    return (
        f"template<>\ninline constexpr auto measured_constant_factors<{constant}> = std::array{{\n"
        f"{entries}}};"
    )


def sources_block(adjustment: str, names: dict[str, str]) -> str:
    """The sources a header defines first, in `codata::codataYYYY::detail`.

    Each is named after the constant the decomposition of the correlation matrix pivoted on:
    `_source` for the whole error of that constant, and `_residual` for what is left of it once
    the earlier sources are taken out. The comment gives the NIST symbol of the constant.
    """
    if not names:
        return ""
    entries = "\n".join(
        f"inline constexpr struct {name} final : measured_source {{}} {name};  // {symbol}"
        for name, symbol in sorted(names.items())
    )
    return (
        "\n\n// The independent sources the correlated constants share, named after the constant the"
        "\n// decomposition of the correlation matrix pivoted on: `_source` for its whole error, and"
        "\n// `_residual` for what is left of it once the earlier sources are taken out. The comment"
        "\n// gives the NIST symbol of the constant.\nnamespace detail {\n\n"
        + entries
        + "\n\n}  // namespace detail"
    )


def factors_block(adjustment: str, specializations: list[str], what: str) -> str:
    if not specializations:
        return ""
    return (
        f"\n// The sources {what} share with the correlated constants of CODATA {adjustment},"
        "\n// from the correlation coefficients NIST publishes for them\n"
        "namespace mp_units {\n\n// clang-format off\n"
        + "\n".join(specializations)
        + "\n// clang-format on\n\n}  // namespace mp_units\n"
    )


def with_hep_factors(header: str, specializations: list[str]) -> str:
    """`hep/constants.h` with its generated region replaced (or appended)."""
    if HEP_BEGIN in header:
        header = header[: header.index(HEP_BEGIN)].rstrip("\n") + "\n"
    block = (
        f"\n{HEP_BEGIN}\n"
        "//\n// The sources the measured CODATA 2018 and 2022 constants above share with each"
        " other and\n// with the constants of `mp_units::codata` of the same adjustment, from the"
        " correlation\n// coefficients NIST publishes for them. The CODATA 2014 constants stay"
        " independent.\n"
        "namespace mp_units {\n\n// clang-format off\n"
        + "\n".join(specializations)
        + "\n// clang-format on\n\n}  // namespace mp_units\n"
        + f"{HEP_END}\n"
    )
    return header + block


SPECIALIZATION_RE = re.compile(
    r"measured_constant_factors<(?:codata|hep)::codata(\d{4})::(\w+)> =\s*"
    r"std::array\{(.*?)\};",
    re.DOTALL,
)
FACTOR_RE = re.compile(
    r"measured_constant_factor\{codata::codata\d{4}::detail::(\w+), ([^}]+)\}"
)


def magnitude_value(expr: str) -> float:
    """The number a `mag_ratio<a, b> [* mag_power<10, e>]` prefix of a unit expression spells."""
    match = re.match(
        r"\s*mag_ratio<([\d']+), ([\d']+)>(?: \* mag_power<10, (-?\d+)>)?", expr
    )
    if match is None:
        raise ValueError(f"no magnitude in {expr!r}")
    numerator, denominator, exponent = match.groups()
    value = Fraction(int(numerator.replace("'", "")), int(denominator.replace("'", "")))
    return float(value * Fraction(10) ** int(exponent or 0))


def verify_correlations(files: dict[str, str]) -> list[str]:
    """Check the emitted factors against the published coefficients.

    The weights of each constant have a unit norm and at most `MAX_FACTORS` entries, and the
    correlation they imply for every pair of measured constants, the ones left without factors
    included, is within `CORRELATION_ERROR_BOUND` of the published one. The HEP constants are
    also checked to state the value and the uncertainty of the row they are mapped to.
    """
    errors = []
    for adjustment in CORRELATED_ADJUSTMENTS:
        table = load_correlations(adjustment)
        rows = rows_by_identifier(adjustment)
        symbols: dict[str, str] = {}  # qualified C++ name -> NIST symbol
        for name in (
            f"codata/codata{adjustment}{tier}.h"
            for tier in ("_dalton", "_essential", "")
        ):
            for match in CONSTANT_RE.finditer(files[name]):
                if "uncertainty{" in match.group(2):
                    row = rows[match.group(1)]
                    symbol = table.symbol_of[nist_quantity(row.name)]
                    symbols[f"codata::{match.group(1)}"] = symbol
                    # matched by name, so the row and the CSV must state the same constant
                    if not math.isclose(
                        float(number_fraction(row.value)),
                        table.value[symbol],
                        rel_tol=1e-12,
                    ) or not math.isclose(
                        float(number_fraction(row.uncertainty)),
                        table.uncertainty[symbol],
                        rel_tol=1e-9,
                    ):
                        errors.append(
                            f"{adjustment}: {row.name!r} is not the {symbol!r} row"
                        )
        symbols |= {f"hep::{ident}": symbol for ident, symbol in HEP_SYMBOLS.items()}
        weights: dict[str, dict[str, float]] = {}
        for name, content in files.items():
            for match in SPECIALIZATION_RE.finditer(content):
                if match.group(1) != adjustment:
                    continue
                key = ("hep::" if name == HEP_CONSTANTS else "codata::") + match.group(
                    2
                )
                entries = {
                    source: float(weight)
                    for source, weight in FACTOR_RE.findall(match.group(3))
                }
                norm = sum(weight**2 for weight in entries.values())
                if (
                    key not in symbols
                    or len(entries) > MAX_FACTORS
                    or abs(norm - 1) > 1e-6
                ):
                    errors.append(f"{adjustment}: factors of {key} (norm {norm})")
                weights[key] = entries

        # a constant without factors is a source of its own
        def implied(first: str, second: str) -> float:
            lhs, rhs = weights.get(first, {}), weights.get(second, {})
            return sum(weight * rhs.get(source, 0.0) for source, weight in lhs.items())

        keys = sorted(symbols)
        worst = (0.0, "", "")
        for i, first in enumerate(keys):
            for second in keys[i + 1 :]:
                published = table.r(symbols[first], symbols[second])
                error = abs(implied(first, second) - published)
                if error > worst[0]:
                    worst = (error, first, second)
        if worst[0] > CORRELATION_ERROR_BOUND:
            errors.append(
                f"{adjustment}: correlation of {worst[1]} and {worst[2]} is off by {worst[0]:.4f}"
            )

        # A small error in a coefficient close to ±1 is a large error in the uncertainty of
        # the ratio (or the product) of the two constants, u_r² = u₁² + u₂² ∓ 2 r u₁ u₂. Check
        # it wherever the five published decimals determine it, 1 − |r| ≥ 2e-5.
        relative = {
            symbol: table.uncertainty[symbol] / abs(table.value[symbol])
            for symbol in set(symbols.values())
        }
        for i, first in enumerate(keys):
            for second in keys[i + 1 :]:
                lhs, rhs = relative[symbols[first]], relative[symbols[second]]
                published = table.r(symbols[first], symbols[second])
                for sign in (1, -1):
                    if 1 - abs(published) < 2e-5 and sign * published > 0:
                        continue
                    expected = lhs**2 + rhs**2 - 2 * sign * published * lhs * rhs
                    implied_variance = (
                        lhs**2 + rhs**2 - 2 * sign * implied(first, second) * lhs * rhs
                    )
                    ratio = math.sqrt(max(implied_variance, 0) / expected)
                    if not 1 / RATIO_ERROR_BOUND <= ratio <= RATIO_ERROR_BOUND:
                        errors.append(
                            f"{adjustment}: the uncertainty of {first} {'/' if sign > 0 else '*'}"
                            f" {second} is off by a factor of {ratio:.3g}"
                        )

        # the HEP constants restate their rows
        hep = files[HEP_CONSTANTS]
        start = hep.index(f"namespace codata{adjustment} {{")
        body = hep[start : hep.index(f"}}  // namespace codata{adjustment}", start)]
        for ident, symbol in HEP_SYMBOLS.items():
            match = re.search(
                r'named_constant<(?:symbol_text\{[^}]*\}|"[^"]*"), (.+?), '
                rf"uncertainty\{{(.+?)\}}> \{{\}} {ident};",
                body,
            )
            if match is None:
                errors.append(f"hep {adjustment}: no measured {ident}")
                continue
            value, uncertainty = (magnitude_value(group) for group in match.groups())
            if not math.isclose(
                value, table.value[symbol], rel_tol=1e-12
            ) or not math.isclose(uncertainty, table.uncertainty[symbol], rel_tol=1e-9):
                errors.append(
                    f"hep {adjustment}: {ident} is not the {symbol!r} row"
                    f" ({value} ± {uncertainty})"
                )
    return errors


# --------------------------------------------------------------------------------------
# Verification: re-parse the generated header and recompute every value
# --------------------------------------------------------------------------------------


def evaluate_cpp_expression(expr: str, values: dict[str, Fraction]) -> Fraction:
    """Numerically evaluate an emitted C++ unit/magnitude expression.

    Coherent SI units evaluate to 1, so the result of a definition is the value in the
    row's own unit once the caller divides by the row unit's factor.
    """
    text = expr.replace("'", "")
    text = re.sub(r"mag_ratio<([^>]+)>", r"__ratio(\1)", text)
    text = re.sub(r"mag_power<10,\s*(-?\d+)>", r"(Fraction(10) ** (\1))", text)
    text = re.sub(r"mag<(\d+)>", r"Fraction(\1)", text)
    text = text.replace("π", "PI")
    text = re.sub(r"pow<(\d+)>\(", r"__pow(\1, ", text)
    text = text.replace("square(", "__pow(2, ")
    text = text.replace("cubic(", "__pow(3, ")
    for token in sorted(UNIT_TOKENS.values(), key=lambda entry: -len(entry[0])):
        cpp, factor = token
        text = text.replace(cpp, f"Fraction({factor.numerator}, {factor.denominator})")

    def ident_sub(match: re.Match) -> str:
        name = match.group(0)
        if name in ("Fraction", "PI", "__ratio", "__pow"):
            return name
        if name == "one":
            return "Fraction(1)"
        if name in values:
            return f"values[{name!r}]"
        raise ValueError(f"unknown identifier {name!r} in expression {expr!r}")

    text = re.sub(r"(?<![\w'\"])[A-Za-z_π][A-Za-z0-9_:]*", ident_sub, text)

    namespace = {
        "Fraction": Fraction,
        "PI": PI,
        "__ratio": lambda num, den=1: Fraction(num, den),
        "__pow": lambda exp, base: base**exp,
        "values": values,
    }
    return eval(text, {"__builtins__": {}}, namespace)  # noqa: S307


CONSTANT_RE = re.compile(
    r"inline constexpr struct (\w+) final :\s*named_constant<(.+?)>\s*\{\s*\}\s*\1;",
    re.DOTALL,
)
ALIAS_RE = re.compile(r"inline constexpr auto (\w+) = (\w+);")
USING_RE = re.compile(r"using si::(?:\w+::)?(\w+);")

SI_EXACT_VALUES = {
    "speed_of_light_in_vacuum": Fraction(299_792_458),
    "planck_constant": Fraction(662_607_015, 10**8) * Fraction(10) ** -34,
    "elementary_charge": Fraction(1_602_176_634, 10**9) * Fraction(10) ** -19,
    "boltzmann_constant": Fraction(1_380_649, 10**6) * Fraction(10) ** -23,
    "avogadro_constant": Fraction(602_214_076, 10**8) * Fraction(10) ** 23,
    "luminous_efficacy": Fraction(683),
    "hyperfine_structure_transition_frequency_of_cs": Fraction(9_192_631_770),
}


def split_named_constant_args(args: str) -> list[str]:
    parts = []
    depth = 0
    current: list[str] = []
    for char in args:
        if char in "<{(":
            depth += 1
        elif char in ">})":
            depth -= 1
        if char == "," and depth == 0:
            parts.append("".join(current).strip())
            current = []
        else:
            current.append(char)
    parts.append("".join(current).strip())
    return parts


def rows_by_identifier(adjustment: str) -> dict[str, Row]:
    rows = {}
    for row in parse_table(adjustment):
        ident = identifier(row.name)
        rows.setdefault(ident, row)
    return rows


def decimal_prefix_matches(value: Fraction, printed: str) -> bool:
    """Check a computed exact value against a `...`-truncated printed decimal.

    NIST truncates the non-terminating expansion, so the printed digits must be the
    truncation (or, defensively, the rounding) of the computed value at that length.
    """
    digits, exp = split_number(printed)
    negative = digits.startswith("-")
    digits = digits.lstrip("-")
    point = digits.index(".") if "." in digits else len(digits)
    plain = digits.replace(".", "")
    scaled = abs(value) / Fraction(10) ** exp / Fraction(10) ** (point - len(plain))
    truncated = int(scaled)
    rounded = int(scaled + Fraction(1, 2))
    return int(plain) in (truncated, rounded) and (value < 0) == negative


def verify(files: dict[str, str]) -> list[str]:
    """Re-parse the generated headers and compare every constant against its table row."""
    errors = []

    # the adopted-values header first: exact literals validated against the 2022 rows
    adopted_values: dict[str, Fraction] = {}
    adopted_units: dict[str, str] = {}
    rows_2022 = rows_by_identifier("2022")
    for match in CONSTANT_RE.finditer(files["codata/adopted_values.h"]):
        ident, args = match.group(1), match.group(2)
        row = rows_2022.get(ident)
        if row is None:
            errors.append(f"adopted: no table row found for {ident}")
            continue
        value = evaluate_cpp_expression(
            split_named_constant_args(args)[1], {}
        ) / unit_si_factor(row.unit)
        if value != number_fraction(row.value):
            errors.append(f"adopted: {ident} value {float(value)} != {row.value!r}")
        adopted_values[ident] = value
        adopted_units[ident] = row.unit

    # the tiers in the order the full header includes them
    header = "".join(
        files[f"codata/codata{adjustment}_dalton.h"]
        + files[f"codata/codata{adjustment}_essential.h"]
        + files[f"codata/codata{adjustment}.h"]
        for adjustment in ADJUSTMENTS
    )
    chunks = re.split(r"(?:inline )?namespace (codata\d{4}) \{", header)[1:]
    state: dict[str, tuple[dict[str, Fraction], dict[str, str]]] = {}
    for namespace, body in zip(chunks[0::2], chunks[1::2]):
        adjustment = namespace.removeprefix("codata")
        rows = rows_by_identifier(adjustment)
        if adjustment not in state:
            state[adjustment] = (
                {
                    "wien_x_wavelength": WIEN_X_WAVELENGTH,
                    "wien_x_frequency": WIEN_X_FREQUENCY,
                }
                | adopted_values,
                dict(adopted_units),
            )
        values, units = state[adjustment]  # identifier -> value / row unit string

        for match in USING_RE.finditer(body):
            ident = match.group(1)
            values[ident] = SI_EXACT_VALUES[ident]
            row = rows.get(ident) or rows.get(
                {
                    "hyperfine_structure_transition_frequency_of_cs": (
                        "hyperfine_transition_frequency_of_cs_133"
                    ),
                    "standard_gravity": "standard_acceleration_of_gravity",
                }.get(ident, ident)
            )
            units[ident] = row.unit if row else ""

        for match in CONSTANT_RE.finditer(body):
            ident, args = match.group(1), match.group(2)
            parts = split_named_constant_args(args)
            definition = parts[1]
            unc_expr = None
            if len(parts) > 2:
                inner = parts[2]
                assert inner.startswith("uncertainty{") and inner.endswith("}")
                unc_expr = inner[len("uncertainty{") : -1]
            row = rows.get(ident)
            if row is None:
                errors.append(f"{adjustment}: no table row found for {ident}")
                continue
            row_factor = unit_si_factor(row.unit)
            si_value = evaluate_cpp_expression(definition, values)
            value = si_value / row_factor
            values[ident] = value
            units[ident] = row.unit
            if row.truncated:
                if not decimal_prefix_matches(value, row.value):
                    errors.append(
                        f"{adjustment}: {ident} = {float(value)} does not match"
                        f" truncated {row.value!r}"
                    )
            elif value != number_fraction(row.value):
                errors.append(
                    f"{adjustment}: {ident} value {float(value)} != {row.value!r}"
                )
            if unc_expr is not None:
                unc = evaluate_cpp_expression(unc_expr, values) / row_factor
                if unc != number_fraction(row.uncertainty):
                    errors.append(
                        f"{adjustment}: {ident} uncertainty {float(unc)} !="
                        f" {row.uncertainty!r}"
                    )
            elif not row.exact:
                errors.append(f"{adjustment}: measured row {ident} has no uncertainty")

        for match in ALIAS_RE.finditer(body):
            ident, target = match.group(1), match.group(2)
            if target not in values:
                errors.append(f"{adjustment}: alias {ident} -> unknown {target}")
                continue
            row = rows.get(ident)
            if row is None:
                errors.append(f"{adjustment}: no table row found for alias {ident}")
                continue
            # the duplicate-alias curation guarantees identical unit strings, so the
            # target's value is already in the alias row's own unit
            if row.truncated:
                if not decimal_prefix_matches(values[target], row.value):
                    errors.append(f"{adjustment}: alias {ident} value mismatch")
            elif number_fraction(row.value) != values[target]:
                errors.append(f"{adjustment}: alias {ident} value mismatch")
            values[ident] = values[target]
            units[ident] = units.get(target, "")
    return errors


# --------------------------------------------------------------------------------------
# Main
# --------------------------------------------------------------------------------------


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--report", action="store_true", help="print row dispositions")
    parser.add_argument(
        "--check", action="store_true", help="verify only; fail if the file differs"
    )
    args = parser.parse_args()

    files, dispositions = generate()

    if args.report:
        for adjustment, disposition in dispositions.items():
            print(f"== codata{adjustment} ==")
            print(f"  generated: {len(disposition.generated)}")
            print(f"  aliases:   {len(disposition.aliases)}")
            for alias in disposition.aliases:
                print(f"    {alias}")
            print(f"  variants:  {len(disposition.variants)}")
            print(f"  skipped:   {len(disposition.skips)}")
            for name, reason in disposition.skips:
                print(f"    {name}: {reason}")
        return 0

    errors = verify(files) + verify_correlations(files)
    if errors:
        for error in errors:
            print(f"VERIFY: {error}", file=sys.stderr)
        return 1

    if args.check:
        stale = [
            name
            for name, content in files.items()
            if not (SYSTEMS_DIR / name).exists()
            or (SYSTEMS_DIR / name).read_text() != content
        ]
        if stale:
            print(f"out of date: {stale}; rerun scripts/codata_constants.py")
            return 1
        print("codata headers are up to date and verified")
        return 0

    (SYSTEMS_DIR / "codata").mkdir(exist_ok=True)
    for name, content in files.items():
        (SYSTEMS_DIR / name).write_text(content)
    total = sum(len(d.generated) + len(d.aliases) for d in dispositions.values())
    print(
        f"wrote {len(files)} headers under {SYSTEMS_DIR}"
        f" ({total} constants across {len(ADJUSTMENTS)} adjustments)"
    )
    return 0


if __name__ == "__main__":
    sys.exit(main())
