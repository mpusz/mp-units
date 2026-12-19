---
date: 2026-08-06
authors:
 - mpusz
categories:
 - Metrology
comments: true
---

# Measurement uncertainty and measured constants

When you write `constexpr double G = 6.674e-11;` in your code, the type says the value is
exact, and it is not. The Newtonian constant of gravitation is one of the least precisely
known constants in physics. CODATA 2018 lists it as `6.674 30(15) × 10⁻¹¹ m³ kg⁻¹ s⁻²`, and
the `(15)` means the fifth significant digit is already uncertain. Only four digits of `G`
are actually known. Every result derived from that `double` inherits an uncertainty that the
program neither tracks nor reports, and nothing stops it from printing ten significant
digits of a solar mass computed from a constant that guarantees four.

**mp-units** now has a way to model this. This post introduces the `uncertain<T>` representation
type, the `uncertainty` and `relative_uncertainty` metadata for measured
constants, and how the two meet in a calculation.

<!-- more -->

## Constants are units

Since the beginning of the V2 design, physical constants in **mp-units** are units. This is
the [Faster-than-lightspeed constants](../../users_guide/framework_basics/faster_than_lightspeed_constants.md)
feature. The central value of a constant lives in the unit's exact symbolic magnitude, so:

- constants cancel symbolically with zero runtime cost and zero precision loss,
- no representation type is forced on the user (`1 * G` works with `int`, `double`, or
  anything else),
- the conversion cost is paid only when (and if) the user asks for a specific unit.

It turns out this design also matches metrological practice. The IAU 2015 Resolution B3
nominal solar and planetary constants are *exact by definition* precisely so that they can
serve as conversion units. The seven defining constants of the 2019 SI are exact as well.
For all of those, an exact unit stores the defined value rather than an approximation of it.

The gap was elsewhere. Some constants are *measured* rather than defined, such as `G`, the
particle masses in the HEP system, and the fine-structure constant. For those, the CODATA
table publishes two numbers: the central value and the relative standard uncertainty. The
unit magnitude stores the central value, and until now there was no place to keep the
uncertainty. This gap was first reported in
[#464](https://github.com/mpusz/mp-units/issues/464), and
[Ralph Steinhagen](https://github.com/RalphSteinhagen) explored a full uncertainty-propagation
type in that discussion back in 2023.

## Where the uncertainty is stored

We considered three options.

**Inside unit magnitudes.** This does not work. Unit equality compares canonical
magnitudes, and a conversion factor is a ratio of them, so both are arithmetic on
magnitudes and both depend on the operands being exact numbers. A "unit of G ± σ" could
not produce a well-defined conversion factor or a decidable equality. Exactness is what
makes constants-as-units work at all, so this is not a limitation that can be lifted
later.

**Constants as quantities.** This does not work either. A quantity constant like
`inline constexpr quantity G = 6.674e-11 * si::metre * ...;` forces a representation type
on every user. A `float` codebase would silently promote to `double`. It also gives up exact
cancellation.

**Declared in the constant, tracked by the representation.** This is what we did, and it
puts the two numbers in two different places. A measured constant's definition carries both
numbers CODATA publishes: the
central value becomes a symbolic factor of the unit's magnitude, exact as π is, and the
relative standard uncertainty sits right next to it as metadata. The *magnitude* stays
exact, which is what keeps conversion-factor arithmetic working and lets a constant cancel
between two units defined with it. The *constant* doesn't claim
to be exact anymore: its definition now states that the value is measured, and states its
uncertainty. Tracking that uncertainty through arithmetic is a separate job. A dedicated
representation type does it, and it gets the declared uncertainty whenever a conversion
factor depends on the constant.

## `uncertain<T>`

The `mp_units::utility` component now provides `uncertain<T>`, a representation type that
pairs a central value with its standard uncertainty and propagates uncertainty through
arithmetic using the standard first-order formulas:

```cpp
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using mp_units::utility::uncertain;

quantity length = utility::uncertain{10.0, 0.1} * m;  // 10.0 ± 0.1 m
quantity width = utility::uncertain{5.0, 0.05} * m;   // 5.0 ± 0.05 m
quantity area = length * width;                       // 50.0 ± 0.71 m²
```

No customization is needed. `uncertain<T>` simply satisfies the `RepresentationOf` concept,
so it works with every quantity, every unit conversion, and every math function that its
underlying type supports. An exact quantity joins the propagation implicitly as `value ± 0`,
so mixing `uncertain` and plain representations in one expression works as expected.

The name follows the VIM (International Vocabulary of Metrology) terminology on purpose.
A *measurement* is the process, and a measurement result is a value with an uncertainty
*and a unit*. A bare `{value, σ}` pair with no unit attached is neither of those, just an
uncertain number, so the type is called `uncertain`, and it follows the same
adjective-wrapper naming pattern as `std::optional<T>` and `std::expected<T>`.

!!! important "Scope"

    `uncertain<T>` implements first-order propagation for statistically independent values.
    It does not track correlations, so `x - x` reports a non-zero uncertainty. Full rigor
    for correlated values requires covariance matrices, and Ralph's prototype in
    [#464](https://github.com/mpusz/mp-units/issues/464) shows how quickly that grows.
    We chose the 80/20 boundary and documented it. If your problem needs correlation
    tracking, a dedicated uncertainty library is the right tool.

## Measured constants carry their uncertainty

A measured constant now declares its standard uncertainty right in its definition, as an
exact symbolic expression, using the exact term the CODATA table uses. This is how NIST
publishes `G` in the machine-readable
[CODATA 2018 table](https://physics.nist.gov/cuu/Constants/ArchiveASCII/allascii_2018.txt),
with a quantity name, a value, a standard uncertainty, and a unit:

```text
Quantity                            Value           Uncertainty     Unit
-----------------------------------------------------------------------------
Newtonian constant of gravitation   6.674 30 e-11   0.000 15 e-11   m^3 kg^-1 s^-2
```

and this is how that row splits into code:

```cpp
inline constexpr struct newtonian_constant_of_gravitation final :
    named_constant<"G", mag_ratio<667'430, 100'000> * mag_power<10, -11> * cubic(si::metre) / si::kilogram / square(si::second),
                   uncertainty{mag_ratio<15, 10> * mag_power<10, -15> * cubic(si::metre) / si::kilogram / square(si::second)}> {}
newtonian_constant_of_gravitation;
```

Every column of the row lands in the definition: the value `6.674 30 × 10⁻¹¹` and the
standard uncertainty `0.000 15 × 10⁻¹¹` digit for digit, both in the constant's own unit
`m³ kg⁻¹ s⁻²`. Transcribing the pair verbatim matters more than it may look. NIST
publishes the value and the uncertainty mutually rounded, each to two significant digits
of the uncertainty, so no derived form reproduces them exactly. Storing the relative
uncertainty instead (an earlier iteration of this design) reconstructed a σ that was off by
6.1% for the fine-structure constant. σ is the number `uncertain<T>` carries and
propagates, so an error there shows up in every result that depends on it.

A second wrapper, `relative_uncertainty`, remains for constants whose source
publishes only the relative form. A measured constant declares exactly one of the two, and
the accessors derive the missing form on demand as an exact ratio of canonical magnitudes.
No representation type appears anywhere. The metadata is an annotation only. It never
participates in unit equality, conversion factors, or symbolic simplification, so nothing
about the existing constant behavior changes.

Exact constants simply do not have this parameter. This makes exact-vs-measured a
distinction the type system can see, expressed by the new `MeasuredConstant` concept.
Previously that distinction lived only in comments.

## Conversions materialize the uncertainty

The uncertainty of a measured constant is *relational*, and that shaped the rest of the
design. In its own unit the constant is exactly `1`. "Two
solar masses" is an exact statement even though `iau::solar_mass` is defined through `G`,
and it stays exact in an uncertainty-capable representation too: `uncertain<double>{2.0} *
iau::unit_symbols::M_SUN` prints `2 ± 0 M_☉`. What is uncertain is the *conversion factor*
between such a unit and others: how many kilograms a solar mass really is depends on how
well `G` is known.

This is why a conversion is the place where a constant's declared uncertainty becomes part
of a value. When a conversion's factor is built from measured constants and the
representation type stores an uncertainty, its `operator*(T, UnitMagnitude)` adds the
uncertainty of the factor (its relative standard uncertainty times the scaled value) as it
scales the value. For every other representation type nothing changes:

```cpp
// snippet-template: codata
const quantity two_suns = 2.0 * iau::unit_symbols::M_SUN;

std::cout << two_suns << "\n";                                              // 2 M_☉
std::cout << two_suns.in(kg) << "\n";                                       // 3.97682e+30 kg
std::cout << two_suns.in<utility::uncertain<double>>(kg) << "\n";           // 3.97682e+30 ± 8.93761e+25 kg
std::cout << value_cast<kg, utility::uncertain<double>>(two_suns) << "\n";  // 3.97682e+30 ± 8.93761e+25 kg
```

The first two lines are exact: `two_suns` in its own unit, and the sanctioned central
value in kilograms. The third opts into the uncertainty at the conversion, and the
fourth spells the same opt-in as a cast.

The derivation walks both units' definitions and accumulates the net exponent of every
measured constant, so a constant contributing to both sides cancels symbolically, exactly
as its central value cancels in the magnitude ratio. Here are the same two suns again,
with the uncertainty-capable representation as the only difference:

```cpp
// snippet-template: codata
const quantity two_suns = utility::uncertain<double>{2.0} * iau::unit_symbols::M_SUN;

std::cout << two_suns << "\n";                                 // 2 ± 0 M_☉
std::cout << two_suns.in(iau::unit_symbols::M_EARTH) << "\n";  // 665892 ± 0 M_⊕
std::cout << two_suns.in(kg) << "\n";                          // 3.97682e+30 ± 8.93761e+25 kg
```

`two_suns` is exactly two suns even in an uncertainty-capable representation. Both masses
are defined as `(GM)ᴺ/G`, so `G` cancels in the conversion to Earth masses and the reported
uncertainty stays exactly zero there too. Only in kilograms does it survive, and since the
representation type can hold it, no explicit opt-in is needed anymore.

A value-level scheme cannot get that cancellation right. Once an uncertainty is baked into
a number, propagating it through a solar-to-Earth-mass conversion double-counts what the
symbolic form cancels.

## One of a constant

The same rule decides how a measured constant enters a calculation, as one of it in an
uncertainty-capable representation (`utility::uncertain{1.0} * constant`). The uncertainty
appears in a conversion to a unit in which the constant doesn't cancel. The element type
can be chosen, so the result can be a `float` quantity. `float` suits only a constant whose
relative uncertainty is well above 1e-7:

```cpp
// snippet-template: codata
const quantity G_measured = utility::uncertain{1.0} * iau::newtonian_constant_of_gravitation;
const quantity G_single = utility::uncertain{1.0f} * iau::newtonian_constant_of_gravitation;
static_assert(std::is_same_v<decltype(G_measured)::rep, utility::uncertain<double>>);
static_assert(std::is_same_v<decltype(G_single)::rep, utility::uncertain<float>>);

std::cout << "G = " << G_measured.in(m3 / kg / s2) << "\n";

const quantity solar_mass = (1. * iau::nominal_solar_mass_parameter) / G_measured;
std::cout << "M_sun = " << solar_mass.in(kg) << "\n";
```

```text
G = 6.6743e-11 ± 1.5e-15 m³ kg⁻¹ s⁻²
M_sun = 1.98841e+30 ± 4.46881e+25 kg
```

The IAU defines the nominal solar mass parameter
`(GM)☉ᴺ` as exact, so the entire uncertainty of the derived solar mass comes from `G`, and
the result correctly reports it: `1.98841 × 10³⁰ kg`, known precisely as well as `G` itself
and no better, which is what the IAU intended when it switched to nominal values in 2015.

The `MeasuredConstant` constraint keeps the two apart. Asking for the uncertainty of a
constant that is exact by definition doesn't compile:

```cpp
// snippet-template: codata
// auto u = get_standard_uncertainty(si::si2019::speed_of_light_in_vacuum);  // ❌ constraint not satisfied
```

The rationale behind this is that:

- "exact by definition" and "measured infinitely precisely" are different metrological
  statements, and returning `±0` would conflate them,
- asking for the *uncertainty* of a defined constant is a category error, and we prefer to
  break at compile time rather than at runtime.

## Limits

**Correlated constants are approximated.** CODATA derives most of its values in one
adjustment and publishes the correlation coefficient of every pair of them. The library
splits the CODATA 2018 and 2022 constants of `codata` and `hep` into sources they share, so
a conversion factor built from several of them combines their uncertainties as correlated,
`u_r = √(Σₛ (Σᵢ nᵢ · u_r,ᵢ · wᵢ,ₛ)²)`. The split reproduces each published coefficient to
within 0.001. The `tracked` model of `uncertain<T>` keeps the sources across separate
conversions too, as
[Working with Measurement Uncertainty](../../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md#conversions-materialize-the-uncertainty)
describes. The library has no correlation data for the 2014 adjustment, so its constants
are independent of each other, and a factor built from several correlated ones can err in
either direction.

The case where correlation matters most is not approximated at all. A constant appearing in
both units is fully correlated with itself, and it cancels symbolically before the formula
is ever applied, which is exactly why the solar-to-Earth-mass conversion reports zero rather
than a small non-zero number.

**Coverage.** Every measured constant in the three HEP CODATA namespaces carries the
uncertainty published by its own release. The new
[`codata`](../../users_guide/systems/codata.md) system goes further: its headers are
generated from the NIST tables and cover every constant of the 2014, 2018, and 2022
adjustments (roughly 230 per adjustment), each transcribing the published value and
standard uncertainty digit for digit, with an independent verification step recomputing
every emitted value against its source row. `iau::G` now imports the CODATA constant
rather than duplicating it. Constants that are exact by definition carry nothing at all,
which is what makes the distinction visible to the type system in the first place.

## Printing what the standard prints

The default text output is the `value ± σ` form, the notation engineers read every day:

```cpp
// snippet-template: codata
// snippet-setup: quantity G = utility::uncertain{1.0} * iau::newtonian_constant_of_gravitation;
std::cout << G.in(m3 / kg / s2) << "\n";  // 6.6743e-11 ± 1.5e-15 m³ kg⁻¹ s⁻²
```

ISO 80000-1:2022, 7.2.4 specifies a different one. The value is quoted to the last
significant digit of the uncertainty, and the uncertainty follows in parentheses, counted
in units of that digit. Appending `~` to the format spec selects it. The default form prints
what the object holds. This one quotes the value to the precision the uncertainty justifies,
which is how measurement results are reported:

```cpp
// snippet-template: codata
// snippet-setup: quantity G = utility::uncertain{1.0} * iau::newtonian_constant_of_gravitation;
std::println("{::N[~]}", G.in(m3 / kg / s2));  // 6.67430(15)e-11 m³ kg⁻¹ s⁻²
```

That is character for character how CODATA publishes the value, so a constant transcribed
from a published table prints back in the notation of the table it came from.

The standard is also not neutral between the two forms:

!!! quote "ISO 80000-1:2022, 7.2.4"

    Uncertainties are often expressed in the following manner: $(23{,}478\,2 \pm
    0{,}003\,2)\ \mathrm{m}$. This is, however, wrong from a mathematical point of view.
    [...] "The ± format should be avoided whenever possible because it has traditionally
    been used to indicate an interval corresponding to a high level of confidence and thus
    may be confused with expanded uncertainty".

The `±` form nevertheless remains the default, because the concise form has to round the
value to the precision of the uncertainty, and a default should not silently discard
digits. The recommendation applies to published results, and there reaching for `~` costs
one character.

## Further reading

This post covers the design and the reasoning behind it. The working details live in the
documentation:

- [Working with Measurement Uncertainty](../../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md)
  is the how-to guide: the observers `uncertain<T>` exposes, the full table of propagation
  formulas including the trigonometric ones, what its ordering does and does not mean,
  which element types it accepts, and the measured-constant workflow step by step
- [Weighing the Earth](../../examples/weighing_the_earth.md) is a complete program using
  it: the _mass_ of the planet from a pendulum, a _radius_, and `G`
- [Faster-than-lightspeed constants](../../users_guide/framework_basics/faster_than_lightspeed_constants.md)
  explains why constants are units in the first place
- [The CODATA system](../../users_guide/systems/codata.md) documents the generated
  constants: one namespace and one header per adjustment, and the essential and complete
  tiers
- [CODATA fundamental physical constants](https://physics.nist.gov/cuu/Constants/) are the
  source of the values and uncertainties transcribed into the systems
- [JCGM 100 (GUM)](https://www.bipm.org/en/committees/jc/jcgm/publications) is the
  authority on how uncertainty is expressed and propagated

## Acknowledgments

Credits go to [Ralph Steinhagen](https://github.com/RalphSteinhagen) for the prototype and
the discussion that shaped the scope, and to the ISO/IEC 80000 and CODATA tables for having
the answer ready every time we wondered what the right behavior should be.

Please share your feedback in the comments below.
