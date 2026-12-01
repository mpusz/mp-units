# Uncertainty Propagation

Learn how an uncertainty travels through a calculation, and how to keep it right when one
measurement is used more than once

**Goal**: Compute results with their uncertainties, and know which model to trust  
**Time**: ~25 minutes

**Prerequisites**: Complete the [Simple Math](../quick_start/simple_math.md) tutorial first

## The Problem: A Number Without Its Uncertainty

You weigh a cart at 2 kg and measure its speed at 3 m/s. Neither number is exact: the
scale is good to 20 g and the speed to 0.1 m/s. A `double` stores only the number, so the
uncertainty is lost in every result computed from it.

`utility::uncertain` pairs each value with its standard uncertainty, the one-sigma spread
a metrologist writes as `3.0 ± 0.1`. It is a representation type, so it goes inside a
`quantity` like a `double` does, and every operation computes the uncertainty of its result.

## Try It: How Uncertainty Propagates

```cpp
// ce-embed height=600 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <cmath>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::uncertain;

  // a 2 kg cart, weighed to 20 g, and its speed, measured to 0.1 m/s
  const quantity mass = uncertain{2.0, 0.02} * kg;
  const quantity speed = uncertain{3.0, 0.1} * (m / s);

  const quantity momentum = mass * speed;
  std::println("momentum = {::N[.3f]}", momentum);  // momentum = 6.000 ± 0.209 kg m/s

  // the uncertainty of each input, scaled by how strongly the result depends on it
  const double from_mass = 3.0 * 0.02;  // ∂p/∂m · u(m) = v · u(m)
  const double from_speed = 2.0 * 0.1;  // ∂p/∂v · u(v) = m · u(v)
  std::println("by hand  = {:.3f}", std::hypot(from_mass, from_speed));  // by hand  = 0.209
}
```

Every operation knows its partial derivatives. For `p = m·v`, a change of the mass moves
the momentum by `v` times as much, and a change of the speed by `m` times as much. Each
input therefore contributes its uncertainty scaled by that derivative, and two independent
contributions combine like the sides of a right triangle.

**Key insight**: Uncertainty propagation is the chain rule. Each input contributes
`∂f/∂x · u(x)`, and independent contributions add in quadrature. This is the first-order
propagation of GUM.

## The Problem: The Same Measurement Twice

The kinetic energy of the cart is `½·m·v²`. You can write the square with `pow<2>`, or as
`v * v`. Mathematically it is the same function:

```cpp
// ce-embed height=550 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/math.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::uncertain;

  const quantity mass = uncertain{2.0, 0.02} * kg;
  const quantity speed = uncertain{3.0, 0.1} * (m / s);

  // the same kinetic energy, written two ways
  const quantity energy_squared = 0.5 * mass * pow<2>(speed);
  const quantity energy_product = 0.5 * mass * speed * speed;
  std::println("with pow<2>(v) = {::N[.3f]}", energy_squared.in(J));  // with pow<2>(v) = 9.000 ± 0.607 J
  std::println("with v * v     = {::N[.3f]}", energy_product.in(J));  // with v * v     = 9.000 ± 0.434 J

  // one speed, subtracted from itself
  std::println("v - v          = {::N[.3f]}", speed - speed);  // v - v          = 0.000 ± 0.141 m/s
}
```

The two ways of writing the formula give different uncertainties, and the uncertainty of
`v - v` isn't zero. The default model
treats every operand as a separate measurement. In `speed * speed` it sees two speeds that
could err in opposite directions and partly cancel, when in fact they always err together.

**Key insight**: The default `independent` model is right only when the inputs are
uncorrelated and no measurement appears twice in a calculation. When one does, the result
depends on how you wrote the formula.

## Try It: Tracking Measurements

The `tracked` model remembers which measurements each value came from. Its values are
created by `measure()`, which gives every measurement an identity:

```cpp
// ce-embed height=500 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/math.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::measure;

  const quantity mass = measure(2.0, 0.02) * kg;
  const quantity speed = measure(3.0, 0.1) * (m / s);

  const quantity energy_squared = 0.5 * mass * pow<2>(speed);
  const quantity energy_product = 0.5 * mass * speed * speed;
  std::println("with pow<2>(v) = {::N[.3f]}", energy_squared.in(J));  // with pow<2>(v) = 9.000 ± 0.607 J
  std::println("with v * v     = {::N[.3f]}", energy_product.in(J));  // with v * v     = 9.000 ± 0.607 J
  std::println("v - v          = {::N[.3f]}", speed - speed);         // v - v          = 0.000 ± 0.000 m/s
}
```

A tracked value keeps one contribution per measurement, `∂f/∂x · u(x)` with its sign,
instead of a single number. When two operands share a measurement, their contributions for
it add *before* they are squared: in `speed * speed` the speed contributes `3 · 0.1`
twice, which makes `0.6`, and in `speed - speed` it contributes `+0.1` and `-0.1`, which
makes `0`.

**Key insight**: `tracked` computes what differentiating the whole formula by hand would
give, however the formula is written, wherever the derivatives exist. A copy of a value is
the same measurement.

!!! tip "Which model to choose"

    `independent` costs two numbers per value and is right when the inputs are
    uncorrelated and every measurement is used once. `tracked<N>` costs about `2·N`
    numbers per value for `double` and is right whenever no intermediate value depends on
    more than `N` measurements, eight by default.

## Try It: Where the Uncertainty Comes From

Because a tracked value keeps the contribution of each measurement, it can tell you which
one to improve:

```cpp
// ce-embed height=550 compiler=clang2310 flags="-std=c++23 -stdlib=libc++ -O0" mp-units=trunk
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#include <print>

int main()
{
  using namespace mp_units;
  using namespace mp_units::si::unit_symbols;
  using mp_units::utility::measure;

  const quantity mass = measure(2.0, 0.02) * kg;
  const quantity speed = measure(3.0, 0.1) * (m / s);
  const quantity energy = (0.5 * mass * speed * speed).in(J);
  const quantity momentum = (mass * speed).in(kg * m / s);

  // one component per measurement: ∂E/∂xᵢ · u(xᵢ)
  std::println("from the mass  : {::N[.3f]}", uncertainty_component(energy, mass));   // from the mass  : 0.090 J
  std::println("from the speed : {::N[.3f]}", uncertainty_component(energy, speed));  // from the speed : 0.600 J

  // energy and momentum come from the same two measurements, so they vary together
  std::println("correlation    : {:.3f}",
               correlation(energy.numerical_value_in(J), momentum.numerical_value_in(kg * m / s)));  // correlation    : 0.990
}
```

The component of the speed is almost seven times that of the mass. Improving the scale
would hardly change the uncertainty of the result, so the speed measurement is the one to
improve. And because energy and momentum are
computed from the same measurements, they are almost perfectly correlated: a later
calculation that uses both of them must not treat them as independent, and with `tracked`
it doesn't.

**Key insight**: The uncertainty budget is the per-measurement breakdown that GUM
recommends for a detailed report, and `correlation` tells how two results of one
calculation move together.

## Challenges

1. **Three writings**: Write the energy as `0.5 * mass * speed * speed`, as
   `mass * speed * speed / 2.`, and as `0.5 * (mass * speed) * speed`. Compare all three
   with both models.
2. **Too many sources**: Add a third measurement, such as the length of the track, and
   create all three inputs with `measure<tracked<2>>(...)`. What happens? Then create them
   with `measure<tracked<2, source_overflow::fold>>(...)` and compare the budget and the
   uncertainty.
3. **A shared calibration**: Two thermometers were calibrated against the same reference,
   so their errors are correlated with `ρ = 0.8`. Create them with `measure_correlated`,
   which takes their values, their standard uncertainties and the matrix of correlation
   coefficients (see
   [Correlated inputs](../../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md#correlated-inputs)).
   Compare the uncertainty of their difference with that of two independent thermometers.
4. **Leaving the model**: Convert a tracked energy to `uncertain<double>` explicitly, and
   subtract it from itself. Why is the uncertainty of the result no longer zero?

## What You Learned

✅ An uncertain value propagates `∂f/∂x · u(x)` for each input, in quadrature  
✅ The default `independent` model is right only for uncorrelated inputs, each used once  
✅ `measure()` gives measurements an identity that copies keep  
✅ With `tracked`, equivalent writings of a formula give the same uncertainty  
✅ `uncertainty_component()` shows which measurement dominates the uncertainty  
✅ `correlation` tells how two results of one calculation vary together  

## Next Steps

- Read
  [Working with Measurement Uncertainty](../../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md)
  for correlated inputs, measured constants, and what the models do not do
- Follow the [Final Glide Uncertainty](../../examples/final_glide_uncertainty.md) example
  for a complete calculation with an uncertainty budget
