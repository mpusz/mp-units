# Measured Constants

Use the CODATA and IAU constants with their uncertainty, and get the correlations between
them

**Goal**: Carry the uncertainty of a measured constant into results, ratios included  
**Time**: ~20 minutes

**Prerequisites**: Complete the [Uncertainty Propagation](uncertainty_propagation.md) tutorial
first

## The Problem: A Constant Known Only So Well

The Newtonian constant of gravitation `G` is known to about two parts in 100 000.
Astronomers know the product `(GM)☉` far better than that, so the _mass_ of the Sun in
kilograms, `(GM)☉ / G`, is only as good as `G`. Most constants in the CODATA tables are
measured too: the Bohr radius, the electron mass, the fine-structure constant.

In mp-units such a constant is a unit, and its uncertainty is part of its definition. A
program that never asks for the uncertainty doesn't pay for it. With `double`, a
conversion uses the published central value and adds no uncertainty.

## Try It: A Constant Becomes a Measurement

One of a constant in an `uncertain` representation is a quantity that brings the
constant's uncertainty into its conversions:

```cpp
// ce-embed height=500 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/systems/codata.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::uncertain;

  const quantity a_0 = uncertain{1.0} * codata::bohr_radius;
  std::println("{}", a_0);                                          // 1 ± 0 a_0
  std::println("{::N[.4e]}", a_0.in(m));                            // 5.2918e-11 ± 8.2000e-21 m
  std::println("{}", relative_standard_uncertainty(a_0));           // 0
  std::println("{:.3}", relative_standard_uncertainty(a_0.in(m)));  // 1.55e-10
}
```

In its own unit the constant is exactly one. The uncertainty is in how many meters one
Bohr radius is, so it belongs to the conversion factor and appears in the result of
`.in(m)`. `relative_standard_uncertainty` reads a quantity in its own unit, which is why
it gives `0` before the conversion and the CODATA value after it.

**Key insight**: The uncertainty of a measured constant belongs to the conversion between
its unit and other units, so it appears only when a conversion doesn't cancel the
constant.

## Try It: Constants That Cancel

The _mass_ of the Earth is defined the same way as the _mass_ of the Sun, as `(GM)⊕ / G`:

```cpp
// ce-embed height=450 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/systems/iau.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::uncertain;

  const quantity two_suns = uncertain{2.0} * iau::solar_mass;
  std::println("{::N[.4e]}", two_suns.in(kg));                     // 3.9768e+30 ± 8.9376e+25 kg
  std::println("{::N[.1f]}", two_suns.in(iau::terrestrial_mass));  // 665892.2 ± 0.0 M_⊕
}
```

Converting solar masses to Earth masses divides `(GM)☉ / G` by `(GM)⊕ / G`, and `G`
cancels. The two products are left, which IAU fixes exactly as nominal values, so the
ratio carries no uncertainty.

**Key insight**: The library cancels the constants that appear in both units before it
computes the uncertainty of a conversion, so a constant on both sides contributes nothing.

## The Problem: Constants That Share an Input

CODATA adjusts its constants together, so many of them share inputs. The classical electron
radius is `r_e = α² a₀`, and both radii take nearly all of their uncertainty from the
fine-structure constant `α`. NIST publishes the correlation coefficient of the two radii as
`0.99999`. Their ratio is `α²`, so its relative uncertainty is `2 u_r(α)`, about `3.0e-10`.
Take each radius in meters and divide:

```cpp
// ce-embed height=450 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/systems/codata.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::uncertain;

  const quantity r_e = (uncertain{1.0} * codata::classical_electron_radius).in(m);
  const quantity a_0 = (uncertain{1.0} * codata::bohr_radius).in(m);
  std::println("{:.3}", relative_standard_uncertainty(r_e / a_0));  // 4.87e-10
}
```

The result is about 60 % too large. The default `independent`
model sees two values in meters and nothing else, so it adds their uncertainties in
quadrature, as if the two radii had nothing in common.

**Key insight**: The `independent` model can't tell that two values came from correlated
constants.

## Try It: Correlated Constants

The `tracked` model from the previous tutorial solves this one too.
`utility::tracked_uncertain` is `uncertain` with that model:

```cpp
// ce-embed height=600 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/systems/codata.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::tracked_uncertain;

  const quantity r_e = (tracked_uncertain{1.0} * codata::classical_electron_radius).in(m);
  const quantity a_0 = (tracked_uncertain{1.0} * codata::bohr_radius).in(m);
  std::println("{:.5f}", correlation(r_e, a_0));                    // 0.99997
  std::println("{:.3}", relative_standard_uncertainty(r_e / a_0));  // 3.06e-10

  // the masses of the Sun and of the Earth, each converted to kilograms on its own
  const quantity sun = (tracked_uncertain{1.0} * iau::solar_mass).in(kg);
  const quantity earth = (tracked_uncertain{1.0} * iau::terrestrial_mass).in(kg);
  std::println("{:.3f}", correlation(sun, earth));                    // 1.000
  std::println("{:.3f}", relative_standard_uncertainty(sun / earth) / relative_standard_uncertainty(sun));  // 0.000
}
```

The library knows which sources of uncertainty the CODATA 2018 and 2022 constants share.
The sources were derived from the correlation coefficients NIST publishes for every pair
of constants, and a tracked value keeps them. The two radii come out correlated close to
the `0.99999` NIST publishes, as the library approximates each published coefficient to
within 0.001, and their ratio gets the uncertainty of `α²`. It prints `3.06e-10` rather
than `3.01e-10` because the published uncertainties are rounded to two digits.

`G` works the same way. Each mass was converted to kilograms on its own, yet both take all
of their uncertainty from `G`, so they are fully correlated and `G` cancels in their
ratio. The `independent` model would report `1.414` there, because it counts the
uncertainty of `G` twice, in quadrature.

**Key insight**: A tracked value keeps the sources of uncertainty that the CODATA
constants share.

## Challenges

1. **The fine-structure constant**: Print `2 * relative_standard_uncertainty(alpha)` for
   `alpha = utility::tracked_uncertain{1.0} * codata::fine_structure_constant` and compare
   it with the uncertainty of `r_e / a_0`.
2. **One conversion instead of two**: With the default model, convert
   `uncertain{1.0} * (codata::classical_electron_radius / codata::bohr_radius)` to `one`.
   Why is the uncertainty right here, when dividing the two radii in meters was not?
3. **An older adjustment**: Repeat the tracked ratio with the constants of
   `codata::codata2014`. Why doesn't `tracked` help this time?
4. **Your own constants**: Define two gains calibrated against one reference gain, and
   declare what they share by specializing `measured_constant_factors` (see
   [Conversions materialize the uncertainty](../../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md#conversions-materialize-the-uncertainty)).
   Convert a quantity from one gain to the other.

## What You Learned

✅ One of a constant in an `uncertain` representation brings it into a calculation  
✅ A constant's uncertainty appears only when a conversion doesn't cancel the constant  
✅ A constant on both sides of a conversion contributes no uncertainty  
✅ The `independent` model treats values derived from correlated constants as unrelated  
✅ The `tracked` model keeps the correlations between CODATA constants  
✅ `relative_standard_uncertainty` and `correlation` take quantities directly  

## Next Steps

- Read
  [Working with Measurement Uncertainty](../../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md)
  for correlated inputs, your own uncertainty types, and what the models do not do
- Follow the [Final Glide Uncertainty](../../examples/final_glide_uncertainty.md) example
  for a complete calculation with an uncertainty budget
