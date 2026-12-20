---
tags:
- Level - Intermediate
- System - SI
- System - ISQ
- Feature - Physical Constants
- Feature - Custom Quantities
- Feature - Faster-Than-Lightspeed Constants
- Feature - Unit Conversions
- Feature - Text Formatting
- Domain - Physics
---

# Spectroscopy Unit Conversions with Physical Constants

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

A chemist measures an infrared spectrum and finds the strong absorption of a C=O bond,
typical of ketones such as acetone, near 1715 cm⁻¹. The same light is a _wavelength_ of
5.83 µm, an _energy_ of 0.213 eV, or a _frequency_ of 51.4 THz, depending on who quotes it.

This example prints the translation table. It takes one value in each of five units, eV,
cm⁻¹, THz, K, and µm, and converts it to the other four, using the constants that define
the SI.

## One photon, five numbers

Light comes in photons, and each photon carries an _energy_ $E$. The Planck constant $h$
links the _energy_ to the _frequency_ of the light wave, the speed of light $c$ links the
_frequency_ to the _wavelength_, and the Boltzmann constant $k$ links an _energy_ to a
_temperature_:

| Quantity                  | From the _energy_         | Who uses it                                         |
|---------------------------|---------------------------|-----------------------------------------------------|
| _energy_, $E$             | $E$                       | solid-state and plasma physics, in eV               |
| _frequency_, $\nu$        | $\nu = E/h$               | radio and THz engineering, in GHz or THz            |
| _wavenumber_, $\tilde\nu$ | $\tilde\nu = E/(hc)$      | IR and Raman spectroscopy, in cm⁻¹                  |
| _wavelength_, $\lambda$   | $\lambda = hc/E$          | optics and astronomy, in µm or nm                   |
| _temperature_, $T$        | $T = E/k$                 | plasma physics and astrophysics, in K               |

The _wavenumber_ is $1/\lambda$, the number of waves per unit _length_, or per
centimeter in cm⁻¹. Unlike the _wavelength_, it grows in proportion to the _energy_, one
reason spectroscopists prefer it. The _temperature_ $T = E/k$ is the one at which the
thermal _energy_ scale $kT$ of a gas equals $E$, a rough measure of whether a gas or a
plasma is hot enough to excite a transition of that _energy_.

The figure puts the five scales under each other. The values on any vertical line belong
to the same photon, and the dashed line shows the photon of 1 eV:

<!-- markdownlint-disable-next-line MD013 -->
![One photon, five names](spectroscopy_units_spectrum.svg){style="width:95%;display:block;margin:0 auto"}

Since the 2019 revision of the SI, $h$, $k$, and the elementary charge $e$, which defines
the electronvolt, have exact values, and $c$ has had one since 1983. Every conversion
factor between the five units is therefore exact.

## The constants

The library defines the SI defining constants as units. The example makes a quantity of
the three it needs, each with the value 1:

```cpp
--8<-- "example/spectroscopy_units.cpp:62:64"
```

## A wavelength in vacuum

The formula $\lambda = c/\nu$ holds in vacuum. In a medium with the _refractive index_ $n$,
light of the same _frequency_ has the _wavelength_ $\lambda_0/n$, where $\lambda_0$ is the
one in vacuum, and in air $n$ is about 1.0003. ISO 80000-7 gives both in its introduction:
the _wavelength in vacuum_ $\lambda_0 = c_0/\nu$ and the _wavelength in a medium_
$\lambda = c_0/(n\nu)$. The ISQ has one _wavelength_ for both, and adding or comparing the
two values of the same light would be a bug. So the example defines them as
[strict kinds](../users_guide/framework_basics/systems_of_quantities.md#strict-kinds),
together with the _wavenumber in vacuum_, the inverse of the _wavelength in vacuum_:

```cpp
--8<-- "example/spectroscopy_units.cpp:55:59"
```

None of them converts implicitly to another or to the plain _wavelength_, and the table
prints only the vacuum ones.

## Five rows, one per starting unit

Each row of the table starts from 1 of one unit and computes the other four with the
formulas above:

```cpp
--8<-- "example/spectroscopy_units.cpp:89:108"
```

Most formulas give a plain quantity, and the code says what it is:

- `vacuum_wavenumber(q1 / (h * c))` says that the inverse _length_ is a _wavenumber in
  vacuum_. A strict kind converts from other quantities only explicitly, its own equation
  included, so `1 / q5` needs `vacuum_wavenumber(...)` as well.
- A formula that holds a strict kind doesn't give a plain quantity implicitly either.
  `isq::energy(h * c * q2)` converts the product back to an _energy_.
- `q1 / h` divides an `isq::energy` by `h`, which gives an inverse _duration_. ISO 80000-3
  defines _frequency_ as the inverse of a _period duration_, so the example converts the
  result to `isq::frequency` explicitly. `kb * q4 / h` in the fourth row needs no
  conversion: the _temperature_ in `q4` cancels against the one in `kb`, and what is left,
  from the units of the constants, says no more than "an inverse _duration_ of some
  kind", so it converts to a _frequency_ implicitly.
- The library models a _thermodynamic temperature_ such as $T = E/k$ as a
  [point](../users_guide/framework_basics/the_affine_space.md) measured from absolute zero.
  It can't multiply a point by `kb`, so the fourth row stores its input
  _temperature_ as a delta, a difference from absolute zero. Its value is the same as the
  point's.
  <!-- markdownlint-disable-next-line MD013 -->
  <!-- TODO V3: a temperature measured from absolute zero is an absolute quantity (P4185), which can be multiplied by `kb`; store the fourth row's input as `isq::thermodynamic_temperature` absolute in `K` instead of a delta (example/spectroscopy_units.cpp, `q4`) and rewrite this paragraph. -->

## Two tables

`print_line()` prints each row as computed:

```cpp
--8<-- "example/spectroscopy_units.cpp:66:74"
```

`print_line_si()` first converts each value to the unit of its column with `.in()`:

```cpp
--8<-- "example/spectroscopy_units.cpp:76:85"
```

The program prints both tables:

```text
| Energy          | Wavenumber      | Frequency       | Temperature     | Wavelength      |
| --------------- | --------------- | --------------- | --------------- | --------------- |
| 1 eV            | 1 eV h⁻¹ c⁻¹    | 1 eV h⁻¹        | 1 eV k⁻¹        | 1 h c eV⁻¹      |
| 1 h c cm⁻¹      | 1 cm⁻¹          | 1 c cm⁻¹        | 1 h c cm⁻¹ k⁻¹  | 1 cm            |
| 1 h THz         | 1 THz c⁻¹       | 1 THz           | 1 h THz k⁻¹     | 1 c THz⁻¹       |
| 1 K k           | 1 K k h⁻¹ c⁻¹   | 1 K k h⁻¹       | 1 K             | 1 h c K⁻¹ k⁻¹   |
| 1 h c µm⁻¹      | 1 µm⁻¹          | 1 c µm⁻¹        | 1 h c µm⁻¹ k⁻¹  | 1 µm            |
| --------------- | --------------- | --------------- | --------------- | --------------- |
| 1 eV            | 8065.54 cm⁻¹    | 241.799 THz     | 11604.5 K       | 1.23984 µm      |
| 0.000123984 eV  | 1 cm⁻¹          | 0.0299792 THz   | 1.43878 K       | 10000 µm        |
| 0.00413567 eV   | 33.3564 cm⁻¹    | 1 THz           | 47.9924 K       | 299.792 µm      |
| 8.61733e-05 eV  | 0.695035 cm⁻¹   | 0.0208366 THz   | 1 K             | 14387.8 µm      |
| 1.23984 eV      | 10000 cm⁻¹      | 299.792 THz     | 14387.8 K       | 1 µm            |

The light of 1 µm in vacuum has 0.999726 µm in air.
```

In the first table, every value is 1. Take the first row. `h` and `c` hold 1 of the units
h and c, so `q1 / (h * c)` divides 1 by 1 and combines the units into eV h⁻¹ c⁻¹. That is
_energy_ over the product of _action_ and _speed_, an inverse _length_, which
`vacuum_wavenumber(...)` makes a _wavenumber in vacuum_. The unit reads as the formula
$\tilde\nu = E/(hc)$.

Only `.in(one / cm)` changes the number. The library then combines the exact definitions
of eV, $h$, and $c$ into one conversion factor and applies it, which gives 8065.54 cm⁻¹
in the second table.

## Light in air

The program ends with the same light in standard air, with the _refractive index_ that
Edlén's formula gives at 1 µm:

```cpp
--8<-- "example/spectroscopy_units.cpp:126:130"
```

`q5 / n_air` is the equation of `air_wavelength`, so one explicit conversion makes it an
_air wavelength_. The commented-out line doesn't compile. A _wavelength in vacuum_ and
an _air wavelength_ are different kinds and can't be subtracted.

## Related

<!-- markdownlint-disable MD013 -->
The table follows the conversion table in the back matter of B. Pajot, B. Clerjaud,
["Optical Absorption of Impurities and Defects in Semiconducting Crystals"](https://cds.cern.ch/record/1481609/files/978-3-642-18018-7_BookBackMatter.pdf),
Springer, 2013.
<!-- markdownlint-enable MD013 -->

- [Faster-Than-Lightspeed Constants](../users_guide/framework_basics/faster_than_lightspeed_constants.md)
