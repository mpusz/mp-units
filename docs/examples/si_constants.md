---
tags:
- Level - Beginner
- Feature - Faster-Than-Lightspeed Constants
- Feature - Physical Constants
- Feature - Text Formatting
- System - SI
---

# SI Defining Constants and Symbolic Values

[Try it live on Compiler Explorer](godbolt){ .md-button }

Until 20 May 2019, the kilogram was a cylinder of platinum-iridium kept at the BIPM in
Sèvres, the International Prototype of the Kilogram. Its _mass_ was 1 kg by definition.
The national prototypes handed out in 1889, made at about the same time and calibrated
against it, drifted apart from it. By the third periodic verification, in 1989–1991,
their _masses_ differed from it by a median of about 25 micrograms
([BIPM](https://www.bipm.org/en/history-si/kilogram)), and nobody could tell which of
them had changed.

Since 20 May 2019, the seven base units of the SI are defined by fixing the numerical
values of seven defining constants
([SI Brochure, 9th edition](../reference/bibliography.md#SIBrochure)). The kilogram
follows from the Planck constant, fixed at exactly 6.626 070 15 × 10⁻³⁴ J s. The unit
J s is kg m² s⁻¹, so this value fixes the kilogram once the meter and the second are
defined. Three units were already defined this way: the second through the cesium
frequency since 1967, the candela through the luminous efficacy since 1979, and the meter
through the speed of light since 1983. The 2019 revision fixed the other four constants
and redefined the kilogram, the ampere, the kelvin, and the mole.

This example prints the seven constants and their values in SI units.

## The program

In **mp-units**, each defining constant is a unit. The program makes a quantity of each,
such as `1. * planck_constant`, and prints it as it is and converted to SI units:

```cpp title="si_constants.cpp" linenums="41"
--8<-- "example/si_constants.cpp:41:"
```

The `1.` makes each value a `double`. `1 * planck_constant` would hold an `int`, its
conversion to `J s` would truncate the value, and the library rejects it.

The library defines each constant from SI units and a magnitude, such as
`mag_ratio<662'607'015, 100'000'000> * mag_power<10, -34> * joule * second` for the
Planck constant.

## Output

```text
The seven defining constants of the SI and their values in SI units:
- hyperfine transition frequency of Cs: 1 Δν_Cs = 9192631770 Hz
- speed of light in vacuum:             1 c = 299792458 m/s
- Planck constant:                      1 h = 6.62607015e-34 J s
- elementary charge:                    1 e = 1.602176634e-19 C
- Boltzmann constant:                   1 k = 1.380649e-23 J/K
- Avogadro constant:                    1 N_A = 6.02214076e+23 1/mol
- luminous efficacy:                    1 K_cd = 683 lm/W
```

Each line shows the quantity the program made, the number 1 in the unit of the constant,
and then the same quantity in SI units.

## Constants as units

A quantity of `1 c` stores the number 1 and keeps the constant in its type. Nothing is
multiplied until the value is needed in another unit, as in a conversion, or an addition
or comparison with a quantity in other units. Then the factor comes from the exact
magnitude stored in the type. When a constant appears in both the numerator and the
denominator of an expression, it cancels like any other repeated unit, and the
multiplication never happens.
[Faster-than-lightspeed Constants](../users_guide/framework_basics/faster_than_lightspeed_constants.md)
shows the deferred multiplication with the _permittivity of vacuum_ and the cancellation
with the _total energy_ of a particle.

## Related Concepts

<!-- markdownlint-disable MD013 -->
- [Faster-than-lightspeed Constants](../users_guide/framework_basics/faster_than_lightspeed_constants.md) -
  Detailed explanation of the feature
- [Systems of Units](../users_guide/framework_basics/systems_of_units.md) - How SI units are defined
<!-- markdownlint-enable MD013 -->
