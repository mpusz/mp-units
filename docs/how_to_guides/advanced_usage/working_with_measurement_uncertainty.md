# Working with Measurement Uncertainty

Every measured value carries an uncertainty, and every result derived from it inherits one.
A program that stores measurements in a plain `double` silently claims they are exact, and
happily prints ten significant digits of a result that the input data justifies to three.

`mp_units::utility::uncertain<T>` fixes that at the representation level. It pairs a central
value with its standard uncertainty and propagates the uncertainty automatically through
arithmetic. Because it satisfies the `RepresentationOf` concept, it works with every quantity,
unit conversion, and math function that its underlying type supports:

```cpp
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using mp_units::utility::uncertain;

quantity length = utility::uncertain{10.0, 0.1} * m;  // 10.0 ± 0.1 m
quantity width = utility::uncertain{5.0, 0.05} * m;   // 5.0 ± 0.05 m
quantity area = length * width;                       // 50.0 ± 0.71 m²
quantity in_mm = length.in(mm);                       // 10 000 ± 100 mm
```

## The `uncertain<T>` class

The class stores the central value and the absolute standard uncertainty (σ) and exposes
them through observers. Its second template parameter, the correlation model, defaults to
`independent`. The other model, `tracked`, is described in
[Tracking correlations](#tracking-correlations).

| Observer                          | Meaning                                               |
|-----------------------------------|-------------------------------------------------------|
| `central_value()`                 | the central value                                     |
| `standard_uncertainty()`          | the absolute standard uncertainty                     |
| `relative_standard_uncertainty()` | `standard_uncertainty() / abs(central_value())`       |
| `lower_bound()`                   | `central_value() - standard_uncertainty()`            |
| `upper_bound()`                   | `central_value() + standard_uncertainty()`            |
| `expanded_uncertainty(k)`         | `k * standard_uncertainty()`, with `k = 2` by default |

`central_value`, `standard_uncertainty`, `relative_standard_uncertainty`, and
`expanded_uncertainty` are also non-member functions, found by argument-dependent
lookup. `central_value(q)`, `standard_uncertainty(q)`, and `expanded_uncertainty(q, k)` also
take a measured quantity or point, and return an exact quantity in its unit, or a point for
the central value of a point:

```cpp
// snippet-template: utility
const quantity length = utility::measure(2.0, 0.02) * m;
std::println("{}", central_value(length));         // 2 m
std::println("{}", standard_uncertainty(length));  // 0.02 m
```

The relative standard uncertainty divides by the *absolute* value, following GUM and the VIM:
it is a magnitude and is never negative, while the central value may well be (CODATA publishes
negative magnetic moments and g-factors).

An exact value converts to `uncertain` implicitly as `value ± 0`. This is intentional: the
conversion is lossless, and it lets exact quantities join the propagation in
mixed-representation arithmetic (e.g., `uncertain_length + 5.0 * m`). Providing a non-zero
uncertainty requires explicit construction.

The element type `T` must be a **real scalar** (`mp_units::utility::RealScalar`) that the
library also allows as a quantity representation. That is deliberately narrower than what
a `quantity` accepts in general: a quantity representation may be complex, a vector, or a
tensor, while `uncertain<T>` needs a real field, because every propagation formula here is
real-valued, and a total order, because the constructor checks that the uncertainty is not
negative.

In practice `double`, `float`, and the integral types qualify. Two kinds of types do not:

- **complex types**, because the propagation formulas are real-valued and the uncertainty
  of a complex value is naturally per-component rather than a single number,
- **`bool`**, which the library refuses to store in a `quantity` at all, so wrapping it could
  not produce a usable representation either.

Constraining the element type means an unsupported one is rejected where `uncertain<T>` is
named, rather than deep inside a propagation formula.

Comparison is total, NaN aside. Both the order and equality compare the central values
only, so `uncertain{10., 0.1} == uncertain{10., 0.5}` holds. A real scalar representation
is required to be `std::totally_ordered`, so a type without `<` could not be used for a
real scalar quantity at all, and features such as the bounds policies of a point origin
apply `<` directly to the representation. Comparing the central values alone makes those
policies decide on the estimate at either end of a range: at an origin that checks
`[0 kg, 1000 kg]`, `1000 ± 0.5 kg` is accepted, as `0 ± 0.5 kg` is. To tell two values
with the same central value apart, compare their `standard_uncertainty()`.

The order is not a statistical statement. Two values with different central values compare
as unequal even when their uncertainty intervals overlap. The functions in the next section
answer that question instead.

## Checking agreement and limits

We often want to know whether two measurements agree, or whether a measurement meets
a specification. Neither `==` nor `<` answers that, because both compare the central
values only. A standard uncertainty is not a hard interval either, since
`value ± uncertainty` covers only about 68 % of a normal distribution. Each check below
therefore takes a coverage factor `k`, the multiple of the standard uncertainty it allows.
The default `k = 2` covers about 95 %, which is the usual choice when reporting an
expanded uncertainty.

`metrologically_compatible(x, y, k)` tells whether two values agree. They do when the
difference of the central values is at most `k` times the standard uncertainty of that
difference, `√(σ_x² + σ_y²)` (VIM 2.47). An exact value has a zero uncertainty, so the
same function checks a measurement against a reference value:

```cpp
// snippet-template: utility
metrologically_compatible(utility::uncertain{10.0, 0.3}, utility::uncertain{10.9, 0.4});  // true: 0.9 ≤ 2 × 0.5
metrologically_compatible(utility::uncertain{10.0, 0.1}, 10.3);                           // false: 0.3 > 2 × 0.1
```

Unlike equality, the relation is not transitive. `a` may agree with `b`, and `b` with `c`,
while `a` and `c` don't.

`certainly_within(x, lower_limit, upper_limit, k)` and `possibly_within(...)` compare a
value with the limits of a specification (JCGM 106). The first accepts the value only when
the whole interval `value ± k·uncertainty` lies within the limits. The second accepts it when
the interval overlaps them, so the measurement can't rule out that the true value conforms:

```cpp
// snippet-template: utility
const utility::uncertain reading{10.0, 0.5};
certainly_within(reading, 9.0, 11.0);  // true: [9, 11] fits
certainly_within(reading, 9.0, 10.5);  // false: 11 > 10.5
possibly_within(reading, 10.5, 12.0);  // true: [9, 11] overlaps
```

Each of them also takes quantities or quantity points whose representation is
`uncertain<T>`. The operands and the limits are then compared in their common unit, and
points across their origins. One operand of `metrologically_compatible` may be exact:

```cpp
// snippet-template: utility
const quantity length = utility::uncertain{10.0, 0.3} * m;
metrologically_compatible(length, utility::uncertain{1090.0, 40.0} * cm);  // true: 90 cm ≤ 2 × 50 cm
certainly_within(length, 900.0 * cm, 11.0 * m);                            // true

const quantity_point temp = point<deg_C>(utility::uncertain{20.0, 0.1});
metrologically_compatible(temp, point<K>(293.3));                 // true: 0.15 K ≤ 2 × 0.1 K
```

A NaN central value, limit, or coverage factor makes each of them return `false`.

## Uncertainty propagation

`uncertain<T>` implements standard first-order uncertainty propagation. With the default
`independent` correlation model, every operand is taken as a statistically independent
measurement, which gives the familiar formulas:

<!-- markdownlint-disable MD056 -->
| Operation                    | Formula                                     |
|------------------------------|---------------------------------------------|
| Addition: `z = x + y`        | `σ_z² = σ_x² + σ_y²`                        |
| Subtraction: `z = x - y`     | `σ_z² = σ_x² + σ_y²`                        |
| Multiplication: `z = x × y`  | `σ_z² = (y·σ_x)² + (x·σ_y)²`                |
| Division: `z = x / y`        | `σ_z² = (σ_x/y)² + (x·σ_y/y²)²`             |
| Scalar multiply: `z = k × x` | `σ_z = |k| × σ_x`                           |
| Power: `z = x^n`             | `σ_z = |n × z/x × σ_x|`                     |
| Square root: `z = √x`        | `σ_z = σ_x / (2√x)`                         |
| Cube root: `z = ∛x`          | `σ_z = σ_x / (3·z²)`                        |
| Exponential: `z = exp(x)`    | `σ_z = |z × σ_x|`                           |
| Logarithm: `z = ln(x)`       | `σ_z = |σ_x / x|`                           |
| Base-10 log: `z = log10(x)`  | `σ_z = |σ_x / (x·ln 10)|`                   |
| Base-2 log: `z = log2(x)`    | `σ_z = |σ_x / (x·ln 2)|`                    |
| Sine: `z = sin(x)`           | `σ_z = |cos(x)| × σ_x`                      |
| Cosine: `z = cos(x)`         | `σ_z = |sin(x)| × σ_x`                      |
| Tangent: `z = tan(x)`        | `σ_z = σ_x / cos²(x)`                       |
| Arc sine: `z = asin(x)`      | `σ_z = σ_x / √(1 - x²)`                     |
| Arc cosine: `z = acos(x)`    | `σ_z = σ_x / √(1 - x²)`                     |
| Arc tangent: `z = atan(x)`   | `σ_z = σ_x / (1 + x²)`                      |
| `z = atan2(y, x)`            | `σ_z² = ((x·σ_y)² + (y·σ_x)²) / (x² + y²)²` |
<!-- markdownlint-enable MD056 -->

The trigonometric functions take and return radians, matching the standard library. A useful
property falls out of the derivative form: at an extremum the sensitivity vanishes, so
`sin(π/2 ± 0.01)` reports an uncertainty of zero to first order. That is a real property of
the linear approximation rather than a claim of infinite precision, and it is one of the
places where the second-order term is the one that matters.

Most unit conversions multiply the representation by an exact factor, so they scale the
central value and the uncertainty together and the relative uncertainty stays intact.
Symbolic constants like `π` are exact and contribute zero uncertainty, so `sqrt(area / π)`
recovers `5 ± 0.1 m` from `25 ± 1 π m²` without any accumulated error. See the
[Weighing the Earth](../../examples/weighing_the_earth.md) example for a complete
walk-through.

A conversion factor built from *measured* constants is the exception: it is itself a
measured value, so it contributes uncertainty of its own. That case is covered in
[Conversions materialize the uncertainty](#conversions-materialize-the-uncertainty) below.

!!! warning "Independent operands"

    The default model doesn't know when two operands come from the same measurement, so
    `x - x` reports a non-zero uncertainty instead of zero. When a measurement enters a
    calculation more than once, use the `tracked` model described in
    [Tracking correlations](#tracking-correlations). The limits both models share are
    listed in [What the models do not do](#what-the-models-do-not-do) at the end of this page.

## Tracking correlations

The `independent` model is correct as long as the inputs are uncorrelated and no
measurement enters a calculation twice. When a measurement does enter twice, each
occurrence is counted as a separate measurement. The uncertainty of `x - x` then isn't
zero, that of `x * x` is underestimated, and the result depends on how the formula is
written. Depending on the signs of the contributions, the error can go either way:

```cpp
// snippet-template: utility
const utility::uncertain reading{10.0, 1.0};
std::println("{}", reading - reading);  // 0 ± 1.4142135623730951
std::println("{}", reading * reading);  // 100 ± 14.142135623730951
```

The `tracked` model fixes that. Its values are created by `measure()`, which gives each
measurement an identity, and every result remembers which measurements it depends on:

```cpp
// snippet-template: utility
const auto reading = utility::measure(10.0, 1.0);  // uncertain<double, tracked<8>>
std::println("{}", reading - reading);             // 0 ± 0
std::println("{}", reading * reading);             // 100 ± 20
```

A tracked value stores one *uncertainty component* per measurement it depends on,
`∂f/∂xᵢ · u(xᵢ)`, with its sign. Components of the same measurement add before they are
squared, and the standard uncertainty is the root sum of the squares. This is the law of
propagation of uncertainty of GUM 5.1.2, evaluated as the calculation runs, so the result
equals what a full Jacobian of the formula gives, however the formula is written, wherever
the derivatives exist. The
[Final Glide Uncertainty](../../examples/final_glide_uncertainty.md) example shows the
difference on a real calculation: the independent model reports ±147.7 m or ±111.3 m for
two writings of the same function, and `tracked` ±90.8 m for both.

### Creating measurements

`measure()` takes each identity from a global counter, so measurements created through one
copy of that counter never share one. A shared library built with hidden visibility, or a
Windows DLL, has its own copy of that counter, so measurements created in two such
libraries can share an identity and be wrongly correlated. Copies of a value keep its
identity, so a copy is the same measurement. In a single-threaded program the same
sequence of calls gives the same identities on every run.

Constant evaluation has no such counter, so there each measurement is given its identity
explicitly, as a `source_id` below 2³²:

```cpp
// snippet-template: utility
constexpr double difference = [] {
  const auto reading = utility::measure(10.0, 1.0, utility::source_id{1});
  return (reading - reading).standard_uncertainty();
}();
static_assert(difference == 0.0);
```

`measure(value, u)` never issues an id below 2³², so the two kinds never coincide. Two
measurements given the same explicit id are treated as fully correlated, as if they were
one measurement. Avoiding that is up to the program. The same form serves a measurement
whose identity comes from outside the program, such as a value read back together with its
id.

`as_measurement(x)` takes an `independent` value as a new measurement. This is the only
conversion from `independent` to `tracked`, and taking the same value twice creates two
measurements.

### Choosing the model and the capacity

`tracked<N>` holds up to `N` sources per value, eight by default, in a fixed-size array
with no allocation. `measure<tracked<16>>(value, u)` creates a measurement with another
capacity. What each model costs for an 8-byte `double`:

| Model         | `sizeof` | What it gets right                                                    |
|---------------|---------:|-----------------------------------------------------------------------|
| `independent` |       16 | uncorrelated inputs, none appearing twice in a calculation            |
| `tracked<4>`  |       80 | any calculation in which no value depends on more than 4 measurements |
| `tracked<8>`  |      144 | the same, with at most 8                                              |
| `tracked<16>` |      272 | the same, with at most 16                                             |

The capacity limits the measurements a single value depends on. A program may create any
number of them: one counter never issues an identity twice, and a value of a later
calculation holds only the measurements that calculation used.

Each operation on a tracked value initializes and merges fixed-size arrays of components,
so its cost grows with the capacity `N`, and folding costs more. `independent` does a
constant amount of work.

When a value would depend on more than `N` sources, components no larger than the machine
epsilon times the largest one are dropped first, with their correlations. They are usually
left by a partial cancellation, but a real source that small is dropped too. If the value
still has too many sources, the second template parameter decides:

- `source_overflow::contract` (the default) makes that a contract violation. With
  contracts disabled, the value is folded as with `fold`.
- `source_overflow::fold` keeps the `N - 1` largest components and folds the others into
  one synthetic source with the same root sum of squares. The uncertainty of the value is
  kept, and subtracting the value from itself still gives zero, because both copies carry
  the same synthetic source. The folded measurements lose their
  correlation with their other occurrences, so the result is exact as long as they don't
  appear again later in the calculation.

The two models never convert implicitly into each other, so an expression can't mix them
by accident. A tracked value converts explicitly to `independent`, which keeps the
uncertainty and forgets the sources. It converts implicitly to a capacity at least as
large with the same element type and overflow policy, and explicitly to a smaller capacity
or to another policy, so the sum of a `tracked<3>` value and a `tracked<6>` value with
the same policy is a `tracked<6>` value. Tracked values with different element types don't
convert.

### The uncertainty budget

The components say where the uncertainty comes from.
`uncertainty_component(result, input)` returns the one that comes from a given
measurement, and its square divided by the variance is that measurement's share:

```cpp
// snippet-template: utility
const auto base = utility::measure(10.0, 0.1);
const auto height = utility::measure(5.0, 0.2);
const auto area = base * height / 2.;
std::println("{}", uncertainty_component(area, base));    // 0.25
std::println("{}", uncertainty_component(area, height));  // 1
```

For quantities, `uncertainty_component` returns a quantity in the unit of the result. The
input has to depend on at most one source, such as a measurement created by `measure()` or
a copy of one. `components()` returns all the components of a value, ordered by source id.

`covariance(x, y)` and `correlation(x, y)` tell how two results of one calculation vary
together. They matter when both results are passed on, for example to a Kalman filter.

### Correlated inputs

Inputs that are correlated from the start, such as the coefficients of a fit, are created
together from their covariance matrix, or from their standard uncertainties and
correlation matrix:

```cpp
// snippet-template: utility
const auto [slope, offset] = utility::measure_correlated(std::array{2.0, 1.0}, std::array{0.1, 0.2},
                                                         std::array{std::array{1.0, -0.9}, std::array{-0.9, 1.0}});
std::println("{:.3f}", correlation(slope, offset));  // -0.900
```

The matrix is factored, and the inputs depend on new independent sources built from the
factor. Their budgets are expressed in those sources. For the first input,
`uncertainty_component` returns the contribution of its factor source. When that source
also drives later inputs, the result isn't that input's share. A later input usually
depends on several sources, and calling it then is a precondition violation. In constant
evaluation the identities of those sources are passed as a last argument, an array of
distinct `source_id`s below 2³².

## Measured constants

Physical constants in **mp-units** are units with exact symbolic magnitudes (see
[Faster-than-lightspeed constants](../../users_guide/framework_basics/faster_than_lightspeed_constants.md)).
For constants that are exact by definition (the SI defining constants, the IAU nominal
values), that is the whole story. Constants that are *measured* additionally declare their
uncertainty in one of two forms, whichever their source publishes: the absolute
`uncertainty` or the unit-invariant `relative_uncertainty`. The absolute
form is the common one, transcribed from the source metrology table:

```cpp
// CODATA 2018: G = 6.674 30(15) × 10⁻¹¹ m³ kg⁻¹ s⁻²
//   value:                 6.674 30 × 10⁻¹¹   -> the unit magnitude
//   standard uncertainty:  0.000 15 × 10⁻¹¹   -> the metadata below
inline constexpr struct newtonian_constant_of_gravitation final :
    named_constant<"G", mag_ratio<667'430, 100'000> * mag_power<10, -11> * cubic(si::metre) / si::kilogram / square(si::second),
                   uncertainty{mag_ratio<15, 10> * mag_power<10, -15> * cubic(si::metre) / si::kilogram / square(si::second)}> {}
newtonian_constant_of_gravitation;
```

The `(15)` in the concise ISO 80000-6 notation is the *absolute* standard uncertainty
(`0.000 15 × 10⁻¹¹ m³ kg⁻¹ s⁻²`), and `uncertainty` stores exactly that, spelled
as a magnitude times a unit of the constant's own dimension. Transcribing the published
pair verbatim matters: NIST rounds the value and its uncertainty consistently, both to two
significant digits of the uncertainty, so a definition that stored only the *relative*
form could not reproduce the published absolute one (deriving it can be off by several
percent in the last digit, 6.1% for the fine-structure constant). The absolute form is
what `uncertain<T>` carries, prints, and propagates, so it is the number to get right.

A second wrapper, `relative_uncertainty{mag_ratio<22, 10> * mag_power<10, -5>}`,
remains available for the cases where the source publishes only the relative form, or
where the constant's defining unit has no tabulated absolute uncertainty. A measured
constant declares exactly one of the two. Declaring both is not allowed, because the
published pair is mutually rounded and carrying both would embed a contradiction.

The uncertainty is stored as an exact symbolic expression, so no representation type is
imposed at the definition point. It is metadata only and never participates in unit
equality, conversion factors, or symbolic simplification. Constants defined this way satisfy
the [`MeasuredConstant`](../../users_guide/advanced_topics/concepts.md#MeasuredConstant)
concept. `get_standard_uncertainty(constant)` and
`get_relative_standard_uncertainty(constant)` each return the declared form or derive the
other one on demand. The derivation is an exact ratio of canonical magnitudes
(`u_r = u(x)/|x|`), so it involves no floating-point rounding, and it never carries a sign
even for a negative-valued constant.

## Conversions materialize the uncertainty

The uncertainty of a measured constant is *relational*. In its own unit the constant is
exactly `1`, and "two solar masses" is an exact statement even though `iau::solar_mass` is
defined through `G`. What is uncertain is the *conversion factor* between such a unit and
others: how many kilograms a solar mass really is depends on how well `G` is known.

This is why the conversion engine, not the value, owns the uncertainty. Whenever a
conversion's factor is built from measured constants and the representation type can store
an uncertainty, the factor's relative standard uncertainty is folded into the result in
quadrature. For every other representation type the conversion stays exact, so nothing
changes for regular code:

```cpp
// snippet-template: codata
const quantity two_suns = 2.0 * iau::unit_symbols::M_SUN;

std::cout << two_suns << "\n";                                              // 2 M_☉
std::cout << two_suns.in(kg) << "\n";                                       // 3.97682e+30 kg
std::cout << two_suns.in<utility::uncertain<double>>(kg) << "\n";           // 3.97682e+30 ± 8.93761e+25 kg
std::cout << value_cast<kg, utility::uncertain<double>>(two_suns) << "\n";  // 3.97682e+30 ± 8.93761e+25 kg
```

The first two lines are exact: `two_suns` in its own unit, and the sanctioned central
value in kilograms. The third opts into the uncertainty of `G` at the conversion,
and the fourth spells the same opt-in as a cast.

The derivation walks both units' definitions and accumulates the net exponent of every
measured constant, so a constant contributing to both sides cancels symbolically, exactly
as its central value cancels in the magnitude ratio. Converting a solar _mass_ to Earth
_masses_ reports zero uncertainty, because both units are defined as `(GM)ᴺ/G` and their
ratio is exact by definition. Here are the same two suns again, with the
uncertainty-capable representation as the only difference:

```cpp
// snippet-template: codata
const quantity two_suns = utility::uncertain<double>{2.0} * iau::unit_symbols::M_SUN;

std::cout << two_suns << "\n";                                 // 2 ± 0 M_☉
std::cout << two_suns.in(iau::unit_symbols::M_EARTH) << "\n";  // 665892 ± 0 M_⊕
std::cout << two_suns.in(kg) << "\n";                          // 3.97682e+30 ± 8.93761e+25 kg
```

`two_suns` is exactly two suns even in an uncertainty-capable representation. `G` cancels
in the conversion to Earth masses, so the reported uncertainty stays exactly zero there
too. Only in kilograms does it survive, and since the representation type can hold it, no
explicit opt-in is needed anymore.

The surviving contributions combine in quadrature under first-order propagation:
`u_r = √(Σ (nᵢ · u_r,ᵢ)²)`. Cross-constant independence is assumed. The covariances CODATA
publishes between its values are not modeled, so when several correlated constants survive
into one factor the result can err in either direction, depending on the signs of their
exponents and of the correlation. The fully correlated case that matters most, the same
constant appearing on both sides, is not approximated at all: it cancels before the formula
is applied.

## `measurement_of`

`measurement_of` is a factory function that turns a measured constant into a quantity with
an uncertainty-capable representation. Its argument is constrained to the `MeasuredConstant`
concept, so it accepts exactly the constants that declare a standard uncertainty.
The representation's underlying numeric type defaults to `double`, consistent with the rest
of the library, and can be chosen explicitly.

It returns the quantity `1` of the constant, and, following the rule above, the uncertainty
appears the moment the quantity leaves units in which the constant cancels:

```cpp
#include <mp-units/systems/iau.h>
#include <mp-units/utility/uncertain.h>

using mp_units::utility::measurement_of;

quantity G1 = utility::measurement_of(iau::newtonian_constant_of_gravitation);         // exactly 1 G
quantity G2 = G1.in(m3 / kg / s2);                                                     // 6.6743e-11 ± 1.5e-15 m³ kg⁻¹ s⁻²
quantity G3 = utility::measurement_of<float>(iau::newtonian_constant_of_gravitation);  // uncertain<float>
```

Seeding the value with `1 ± u_r` up front would be wrong: a later conversion would fold the
factor's `u_r` on top of the value's identical, fully correlated one and double-count it.
The relational model avoids this by construction, and derived values compose correctly at
the quantity level:

```cpp
// snippet-template: codata
const quantity G_measured = utility::measurement_of(iau::newtonian_constant_of_gravitation);
const quantity solar_mass = (1. * iau::nominal_solar_mass_parameter) / G_measured;
std::cout << solar_mass.in(kg) << "\n";  // 1.98841e+30 ± 4.46881e+25 kg
```

The nominal mass parameter is exact by definition, so the result carries exactly `G`'s
relative uncertainty (`1.5 × 10⁻¹⁵ / 6.6743 × 10⁻¹¹ ≈ 2.25 × 10⁻⁵`).

This is where the `MeasuredConstant` constraint earns its keep. Calling `measurement_of` (or
either uncertainty accessor) on a constant that is exact by definition does not
compile. "Exact by definition" and "measured infinitely precisely" are different
metrological statements, so the library refuses to return `±0` for the former.

### Measured constants and the `tracked` model

A measured constant is a source too, with an identity taken from the constant itself. Two
quantities converted through the same constant are correlated through it, so `G` cancels
in the ratio of two masses that were both converted to kilograms through it:

```cpp
// snippet-template: codata
using measured = utility::uncertain<double, utility::tracked<>>;
const quantity sun = (measured{1.0} * iau::solar_mass).in(kg);
const quantity earth = (measured{1.0} * iau::terrestrial_mass).in(kg);
std::println("{:.3}", sun.numerical_value_in(kg).relative_standard_uncertainty());          // 2.25e-05
std::println("{:.3}", (sun / earth).numerical_value_in(one).relative_standard_uncertainty());  // 0
```

With the `independent` model the second line would print `3.18e-05`, the uncertainty of
`G` counted twice.

## Text output

Both stream insertion and `std::format` print the `value ± σ` form, and a quantity appends
its unit symbol:

```cpp
// snippet-template: utility
std::cout << std::format("{}", utility::uncertain{2.5, 0.25} * m) << "\n";  // 2.5 ± 0.25 m
```

### The concise ISO 80000 notation

ISO 80000-1:2022, 7.2.4 specifies a second notation, in which the value is quoted to the
last significant digit of the uncertainty and the uncertainty follows in parentheses,
counted in units of that digit. The standard's own example reads:

!!! quote "ISO 80000-1:2022, 7.2.4"

    In the expression $l = 23{,}478\,2(32)\ \mathrm{m}$, $23{,}478\,2$ is the numerical
    value and $32$ represents a standard uncertainty equal to $0{,}003\,2$.

Appending `~` to the `format-spec` selects it. Where the default form prints both
components losslessly (the view of what the object holds), this one quotes the value to
the precision the uncertainty justifies (the reporting view of GUM 7.2.6). For a constant
transcribed from a metrology table the output reproduces the published notation verbatim.

```cpp
// snippet-template: utility
std::cout << std::format("{:~}", utility::uncertain{23.4782, 0.0032}) << "\n";  // 23.4782(32)
```

This is the notation CODATA and the SI Brochure use to publish measured constants, so the
output reproduces the source that the definitions were transcribed from:

```cpp
// snippet-template: codata
quantity G = utility::measurement_of(iau::newtonian_constant_of_gravitation).in(m3 / kg / s2);
std::cout << std::format("{::N[~]}", G) << "\n";  // 6.67430(15)e-11 m³ kg⁻¹ s⁻²
```

In the concise form `precision` states the number of significant digits of the uncertainty
rather than a digit count for the value. It defaults to two, which is what CODATA publishes
and what GUM 7.2.6 recommends:

```cpp
// snippet-template: utility
std::cout << std::format("{:.1~}", utility::uncertain{6.67430e-11, 1.8e-15}) << "\n";  // 6.6743(2)e-11
```

`type` selects between the scientific (`e`) and the fixed (`f`) form. Left out, the library
picks the one that leaves no shown digit of the value ambiguous:

```cpp
// snippet-template: utility
std::cout << std::format("{:~}", utility::uncertain{1234., 15.}) << "\n";   // 1234(15)
std::cout << std::format("{:~}", utility::uncertain{1234., 150.}) << "\n";  // 1.23(15)e+03
```

The second case shows why. The uncertainty reaches the tens digit, so a fixed `1230(15)`
would wrongly read as 15 units of the last digit shown. Quoting the value as a significand
keeps the count honest. Two cases fall outside the notation and print the `±` form instead:
a non-finite value or uncertainty. A zero uncertainty prints as `(0)`, because there is no
rounding rule to apply and every digit of the value is kept.

### Which form to use

The library keeps `value ± σ` as the default, because the concise form necessarily rounds
the value to the precision of the uncertainty, and a default that silently discards digits
is the wrong default. Where the output is meant for publication rather than for debugging,
prefer the concise form, and note that the standard is not neutral between the two:

!!! quote "ISO 80000-1:2022, 7.2.4"

    Uncertainties are often expressed in the following manner: $(23{,}478\,2 \pm
    0{,}003\,2)\ \mathrm{m}$. This is, however, wrong from a mathematical point of view.
    [...] According to ISO/IEC Guide 98-3:2008, 7.2.2, "The ± format should be avoided
    whenever possible because it has traditionally been used to indicate an interval
    corresponding to a high level of confidence and thus may be confused with expanded
    uncertainty".

Both forms in this library print one standard uncertainty, never an expanded one.

## What the models do not do

- **First order only.** The uncertainty comes from the first derivatives. It is accurate
  when the uncertainties are small compared to how fast the formula bends. In the
  final-glide example a Monte Carlo simulation agrees with it to within 2 %, and at an
  extremum, such as `sin` at `π/2`, the first-order uncertainty is zero.
- **No distribution.** A value is a central value and a standard uncertainty. Expanded
  uncertainties and probabilities computed from it assume a normal distribution, and the
  degrees of freedom of the inputs aren't kept, so a coverage factor from
  Welch-Satterthwaite has to be computed by hand. For a non-normal result, use Monte Carlo
  (JCGM 101).
- **Systematic effects aren't special.** A systematic effect has to be modeled as an input
  of its own, like the polar factor of the final-glide example.
- **No names.** The budget identifies a source by its `source_id`. `uncertainty_component`
  finds the part that comes from a given measurement, but a report that lists the sources
  by name has to keep the names itself.
- **Measured constants are mutually independent.** The covariances CODATA publishes
  between its values aren't modeled. The identity of a constant is its qualified name when
  reflection is enabled and `import std` isn't used, and otherwise a name that differs
  between compilers. Constants in unnamed namespaces may share an identity.
- **Identities don't persist.** The identities `measure()` issues depend on how many
  measurements the program created before, so tracked values can't be saved and read back
  with their correlations unless they carry explicit `source_id`s.
- **Real values only.** Complex values aren't supported by either model, and `tracked`
  needs a floating-point element type.
