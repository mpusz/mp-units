---
tags:
- Level - Intermediate
- System - SI
- System - ISQ
- System - Natural Units
- Feature - Physical Constants
- Feature - Faster-Than-Lightspeed Constants
- Feature - Quantity Concepts
- Feature - Unit Conversions
- Domain - Physics
---

# Relativistic Energy Calculations: SI vs Natural Units

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

A particle flies through the tracker of a collider experiment. The tracker sits in a
magnetic field, and the _curvature_ of the track, with its _angle_ to the field, gives the
particle's _momentum_, 4 GeV/c. Other detectors identify the particle, so its _mass_ is
known too, 3 GeV/c². What is its total _energy_?

The answer is the _energy_-_momentum_ relation of special relativity:

$$E^2 = (pc)^2 + (mc^2)^2$$

This example computes it in the SI, where the speed of light $c$ appears in the formula,
and in the natural units of particle physics, where $c = 1$.

## The relation is Pythagoras

Particle physicists give _momentum_ in GeV/c and _mass_ in GeV/c² because $pc$ and $mc^2$
are both _energies_. In these units, the numbers go straight into the formula. $pc$ is
4 GeV, and $mc^2$, the rest _energy_ of the particle, is 3 GeV. The relation has the shape
of Pythagoras' theorem, so the two are the legs of a right triangle and the total _energy_
is its hypotenuse. The example picks the numbers of the 3-4-5 triangle, and $E$ = 5 GeV:

<!-- markdownlint-disable-next-line MD013 -->
![The energy-momentum triangle](total_energy_triangle.svg){style="width:60%;display:block;margin:0 auto"}

The triangle also gives the _speed_ of the particle. Its _speed_ divided by $c$ is $pc/E$,
0.8, and its _Lorentz factor_ $\gamma$ is $E/(mc^2)$, 5/3. A particle at rest has no
_momentum_. Its triangle collapses to the horizontal leg, and $E = mc^2$.

## In the SI

The SI function writes the formula as it stands, with $c$ in it:

```cpp
--8<-- "example/total_energy.cpp:48:52"
```

`si::si2019::speed_of_light_in_vacuum` is a unit, one of the library's
[faster-than-lightspeed constants](../users_guide/framework_basics/faster_than_lightspeed_constants.md).
Multiplying by it leaves the number as it is and changes only the unit and the quantity
of the result. `hypot()` computes $\sqrt{a^2 + b^2}$, and it requires both arguments to be
quantities of the same kind. If the code forgot a factor of `c`, `hypot()` or the
`QuantityOf<isq::energy>` return type would reject it.

Because $c$ is a unit, GeV/c is a unit of _momentum_ in the library's SI system, and the
example can state the inputs in GeV/c and GeV/c²:

```cpp
--8<-- "example/total_energy.cpp:70:79"
```

The same values in GeV, with $c$ replaced by 299792458 m/s, give tiny numbers and the
same result:

```cpp
--8<-- "example/total_energy.cpp:81:88"
```

And in kilograms, meters, seconds, and joules:

```cpp
--8<-- "example/total_energy.cpp:90:100"
```

The program prints the four views:

```text
*** SI units (c = 1 c = 299792458 m/s) ***

[in `GeV` and `c`]
p = 4 GeV/c
m = 3 GeV/c²
E = 5 GeV

[in `GeV`]
p = 1.33426e-08 GeV s/m
m = 3.33795e-17 GeV s²/m²
E = 5 GeV

[in SI base units]
p = 2.13771e-18 kg m/s
m = 5.34799e-27 kg
E = 8.01088e-10 J

[converted from SI units back to GeV]
E = 5 GeV
```

In the first view, `c` cancels out of the unit of $E$, and the calculation never uses its
value. The next two show what the same values look like once $c$ becomes 299792458 m/s.

## In natural units

The natural system of the library sets $c = \hbar = 1$. _Energy_ is its only base
dimension, and _mass_ and _momentum_ are both measured in GeV. The formula loses its
constants:

$$E^2 = p^2 + m^2$$

and so does the code:

```cpp
--8<-- "example/total_energy.cpp:54:58"
```

```cpp
--8<-- "example/total_energy.cpp:108:115"
```

```text
*** Natural units (c = 1) ***
p = 4 GeV
m = 3 GeV
E = 5 GeV
```

_Mass_ and _momentum_ share a dimension here but are different quantities: `natural::mass`
and `natural::momentum` both derive from `natural::energy`, and a function that takes a
_mass_ rejects a `natural::energy` unless the caller converts it explicitly. The
[Natural Units](../users_guide/systems/natural_units.md#quantity-hierarchy) chapter shows
the hierarchy.

The natural system and the ISQ are separate systems of quantities. A `natural::energy`
doesn't convert to an `isq::energy`. To move a value between them, a program takes the
number out and applies the constant itself, as
[Converting from Natural to SI](../users_guide/systems/natural_units.md#converting-from-natural-to-si)
shows.

## Related

- [Natural Units](../users_guide/systems/natural_units.md)
- [SI](../users_guide/systems/si.md)
- [Faster-Than-Lightspeed Constants](../users_guide/framework_basics/faster_than_lightspeed_constants.md)
