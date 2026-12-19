# Common Quantities and Units

When two quantities meet in one expression, the library has to decide what the result is.
`1 * km + 1 * mi` needs a unit that holds both operands exactly. `width + height` needs
a quantity specification that both a _width_ and a _height_ are. The comparison `a < b`,
`std::common_type`, [`fma`][mp_units::fma], [`hypot`][mp_units::hypot],
[`lerp`][mp_units::lerp], [`midpoint`][mp_units::midpoint], and the difference of two
quantity points all ask the same two questions. This page states the answers as rules, so
that the reference of `a + b` can be predicted from the types of `a` and `b` without
running the compiler, and so that `b + a` has the same reference.

Two properties hold everywhere below. The result depends on how a quantity or a unit is
defined, and on its name in C++ only to order two units with the same symbol and the same
definition. Otherwise the one text that takes part is a unit's own symbol, and it only
orders two members of one magnitude, or of magnitudes too close to compare exactly,
inside a [`common_unit`][mp_units::common_unit]. And the result is the same for both
operand orders, which was checked over every pair of ISQ quantities and over the unit
pairs of eleven shipped systems.

## The common quantity specification

For two quantity types `Q1` and `Q2`, the quantity specification of
`std::common_type_t<Q1, Q2>` is the most specific of the candidates listed below that both
operands [convert to implicitly](quantity_spec_conversions.md). When no candidate qualifies,
the common type doesn't exist, and every binary operation that would need it is ill-formed.
This holds for two quantities whose references are units alone too.

The operands in the examples are quantity types, written with the unit symbols of
`si::unit_symbols`. A quantity whose reference is only a unit has the kind of that unit:
[`quantity<m>`][mp_units::quantity] is a quantity of
[`kind_of<isq::length>`][mp_units::kind_of].

### Vocabulary

- A quantity specification `Q` **reaches** `C` when
    [`utility::implicitly_convertible(Q, C)`][mp_units::utility::implicitly_convertible]
    holds.
- A **candidate** is a specification that may be returned. The candidates are listed in the
    next section.
- Two candidates are **interconvertible** when each reaches the other. `speed` and
    `length / time` are interconvertible: a _speed_ is a _length_ per _time_ by its own
    equation, and the equation folds back into a _speed_.
- Among candidates both operands reach, `C1` is **more specific** than `C2` when `C1`
    reaches `C2` and `C2` doesn't reach `C1`. `length / period_duration` is more specific
    than `length / time`.

### Candidates

For operands `Q1` and `Q2`, the candidates are:

1. The operands themselves.
2. Every ancestor of a named operand, or of the quantity a `kind_of<>` operand wraps.
3. The kind root of each operand, as a committed specification: `speed` for
    `special_speed`, `length / time` for `height / duration`.
4. The join: when the operands share a factor (the same named quantity, in the numerator
    of both or in the denominator of both, to an integer power), cancel it, find the common
    specification of what is left, and multiply the shared factor back in. A fractional
    shared power is left alone: `sqrt(n * p)` against `n` meets at their kind root,
    `number_density`, not at `n^½ * number_density^½`. `special_speed * width` and
    `special_speed * height` share `special_speed`, `width` and `height` have `length` in
    common, and the join is `special_speed * length`.
5. The committed form: when an operand keeps a kind for some of its factors, each such
    factor is replaced by the one factor in the same part (numerator or denominator) of the
    other operand that is a quantity of that kind, and the common specification of the two
    results is a candidate. See [Factors kept as kinds](#factors-kept-as-kinds).

The result is the most specific candidate that both operands reach. The engine's implicit
convertibility isn't transitive, so two candidates both operands reach can be incomparable.
Then a committed specification is preferred to a kind, a named quantity to a power of one,
and that to any other derived form. No two incomparable candidates of one category occur in
the ISQ, which was checked pair by pair. A candidate one operand converts to only explicitly
is never returned, from whichever list it came. This is the rule that makes the result
usable: both operands convert to it implicitly.

### The cases

```mermaid
flowchart TD
    start([q1, q2]) --> same{same type?}
    same -- yes --> r_same([<b>q1</b>])
    same -- no --> dim{same dimension?}
    dim -- no --> r_none([<b>ill-formed</b>])
    dim -- yes --> opp{opposite<br>quantities or factors?}
    opp -- yes --> r_none
    opp -- no --> reach{does one operand<br>reach the other?}
    reach -- both --> pref([representative<br>preference])
    reach -- one --> inter{a candidate interconvertible<br>with the one reached?}
    inter -- yes --> pref
    inter -- no --> r_one([<b>the one reached</b>])
    reach -- neither --> cand[most specific candidate<br>among ancestors, kind roots, the join<br>and the committed form that both reach]
    cand -- several, interconvertible --> pref
    cand -- one --> r_cand([<b>that candidate</b>])
    cand -- none --> r_none
```

The same type is its own common specification:

```cpp
static_assert(std::common_type_t<quantity<isq::length[m]>, quantity<isq::length[m]>>::quantity_spec == isq::length);
```

One operand reaches the other: the one reached is the result, unless a candidate is
interconvertible with it. The preference below then applies, and `special_speed` with
`length / time` gives `speed`. A `kind_of<>` reaches every specification below its root,
a child reaches its parent, an equation reaches the quantity it defines:

```cpp
static_assert(std::common_type_t<quantity<m>, quantity<isq::width[m]>>::quantity_spec == isq::width);
static_assert(std::common_type_t<quantity<isq::distance[m]>, quantity<isq::path_length[m]>>::quantity_spec ==
              isq::path_length);
static_assert(std::common_type_t<quantity<isq::frequency[Hz]>, quantity<inverse(isq::time[s])>>::quantity_spec ==
              inverse(isq::time));
```

`isq::frequency` is defined as `inverse(isq::period_duration)`, and `isq::period_duration`
is a child of `isq::time`, so a _frequency_ reaches `1 / time` but `1 / time` doesn't reach
a _frequency_. The result is the less specific `inverse(isq::time)`.

Neither reaches the other: the ancestors, the kind roots, the join, and the committed form
are tried, and the most specific candidate both operands reach wins:

```cpp
static_assert(std::common_type_t<quantity<isq::width[m]>, quantity<isq::height[m]>>::quantity_spec == isq::length);
static_assert(std::common_type_t<quantity<isq::potential_energy[J]>, quantity<isq::kinetic_energy[J]>>::quantity_spec ==
              isq::mechanical_energy);
static_assert(std::common_type_t<quantity<pow<2>(isq::width[m])>, quantity<pow<2>(isq::height[m])>>::quantity_spec ==
              pow<2>(isq::length));
static_assert(std::common_type_t<quantity<isq::width[m] / isq::period_duration[s]>,
                                 quantity<isq::height[m] / isq::period_duration[s]>>::quantity_spec ==
              isq::length / isq::period_duration);
```

Two quantities of different kinds have nothing in common:

```cpp
// snippet-id: no-common-type
template<typename Q1, typename Q2>
concept no_common_type = requires {
  requires !requires { typename std::common_type_t<Q1, Q2>; };
  requires !requires { typename std::common_type_t<Q2, Q1>; };
};
static_assert(no_common_type<quantity<isq::angular_measure[rad]>, quantity<isq::solid_angular_measure[sr]>>);
static_assert(no_common_type<quantity<isq::energy[J]>, quantity<isq::torque[N * m]>>);
```

Two [opposite quantities](../framework_basics/systems_of_quantities.md#opposite-quantities)
have no common quantity either, and neither do two quantities with opposite factors,
because their common ancestor would hold values measured in opposite directions as one
quantity:

```cpp
// snippet-continues
static_assert(no_common_type<quantity<isq::altitude[m]>, quantity<isq::depth[m]>>);
static_assert(no_common_type<quantity<isq::altitude[m] / isq::duration[s]>, quantity<isq::depth[m] / isq::duration[s]>>);
```

Even powers, whose signs agree, are rejected conservatively as well.

### Interconvertible candidates

When the most specific candidates reach each other, one of them has to be chosen. The first
rule that separates them decides:

```mermaid
flowchart TD
    start([interconvertible candidates]) --> kind{a committed specification<br>against a kind?}
    kind -- yes --> r_kind([<b>the committed one</b>])
    kind -- no --> named{a named quantity, or a power<br>of one, against another derived form?}
    named -- yes --> r_named([<b>that one</b>])
    named -- no --> fold{do the two derived forms<br>fold toward each other?}
    fold -- yes --> r_fold([<b>the folded form</b>])
    fold -- no --> depth{greater sum of<br>factor depths?}
    depth -- yes --> r_depth([<b>the more composed operand</b>])
    depth -- tie --> count{fewer factors?}
    count -- yes --> r_count([<b>the operand with fewer factors</b>])
    count -- tie --> r_exp([<b>the expansion</b>])
```

A committed specification wins over a kind because a kind is a quantity that has not been
assigned a position below its root, and the sum of such a quantity and a committed one is
committed:

```cpp
static_assert(std::common_type_t<quantity<m>, quantity<isq::length[m]>>::quantity_spec == isq::length);
```

A named quantity wins over a derived one, also when the named one isn't an operand but a
candidate, and a power of one named quantity comes next, before any other derived form.
Between two kinds the same rules apply to the quantities they wrap, and the result stays a
kind:

```cpp
static_assert(std::common_type_t<quantity<isq::speed[m / s]>, quantity<isq::length[m] / isq::time[s]>>::quantity_spec ==
              isq::speed);
static_assert(std::common_type_t<quantity<m / s>, quantity<kind_of<isq::speed>[m / s]>>::quantity_spec ==
              kind_of<isq::speed>);
static_assert(std::common_type_t<quantity<isq::kinetic_energy[J]>,
                                 quantity<isq::mass[kg] * pow<2>(isq::speed[m / s])>>::quantity_spec ==
              isq::kinetic_energy);
static_assert(std::common_type_t<quantity<pow<2>(isq::speed[m / s])>,
                                 quantity<pow<2>(isq::length[m]) / pow<2>(isq::time[s])>>::quantity_spec ==
              pow<2>(isq::speed));
static_assert(std::common_type_t<quantity<isq::area[m2] * isq::volume[m3]>,
                                 quantity<pow<5>(isq::length[m])>>::quantity_spec ==
              pow<5>(isq::length));
```

Two derived forms fold toward each other. Whenever one side contains the equation of a named
factor present on the other side, that part is replaced by the factor. The process repeats
until nothing folds. When both sides end up identical, that form is the result. It can be
more composed than either operand, and it keeps every named quantity either side mentioned:

```cpp
static_assert(std::common_type_t<quantity<isq::area[m2] * pow<3>(isq::length[m])>,
                                 quantity<pow<2>(isq::length[m]) * isq::volume[m3]>>::quantity_spec ==
              isq::area * isq::volume);
```

When the packagings are incompatible, folding can't make the sides equal. `area * speed`
packs one _length_ with the _time_ and the other two into an _area_, `volume / time` packs
all three _lengths_ together. Then the more composed operand is taken: the greater sum of
factor depths (`area` and `speed` have one each, `volume` one and `time` none), then the
fewer factors. Only if both tie, the expansion of either side is the result:

```cpp
static_assert(std::common_type_t<quantity<isq::area[m2] * isq::speed[m / s]>,
                                 quantity<isq::volume[m3] / isq::time[s]>>::quantity_spec ==
              isq::area * isq::speed);
```

The rationale behind this order is that:

- a named quantity, or a power of one, names what the result is, so it is preferred to any
    other derived form,
- when two derived forms fold into each other, the folded form keeps every named quantity
    either side mentioned,
- the expansion is the one form two interconvertible specifications always share, so it is
    the last resort, and it needs no name.

### Factors kept as kinds

A derived specification can keep a kind for some of its factors. Multiplying a quantity of
`isq::mass` by a quantity of unit `m` gives a `kind_of<isq::length> * isq::mass`. Such a
factor has not committed to a quantity of its kind, so it is interconvertible with every one
of them. Next to an operand with a factor of that kind, it takes that factor. A kind factor
that both operands have stays a kind:

```cpp
static_assert(std::common_type_t<quantity<m * isq::mass[kg]>, quantity<isq::width[m] * isq::mass[kg]>>::quantity_spec ==
              isq::width * isq::mass);
static_assert(std::common_type_t<quantity<m * isq::mass[kg]>, quantity<isq::width[m] * kg>>::quantity_spec ==
              isq::width * isq::mass);
static_assert(std::common_type_t<quantity<m * isq::mass[kg] / s>,
                                 quantity<isq::width[m] * isq::mass[kg] / s>>::quantity_spec ==
              isq::width * isq::mass / kind_of<isq::time>);
```

When the other operand has two factors of that kind in the same part, the kind factor
commits to neither of them. A `kind_of<>` operand has committed nothing, so next to it the
factors stay as they are, unless a named quantity is interconvertible with the operand:

```cpp
static_assert(std::common_type_t<quantity<m * isq::width[m]>, quantity<isq::height[m] * isq::radius[m]>>::quantity_spec ==
              kind_of<isq::length> * isq::width);
static_assert(std::common_type_t<quantity<m * isq::mass[kg]>, quantity<m * kg>>::quantity_spec ==
              kind_of<isq::length> * isq::mass);
```

### Worked examples

??? example "`special_speed + length / time`: `speed`"

    `special_speed` is a child of `speed` with no equation of its own. It reaches
    `length / time` (expanding is free), but `length / time` doesn't reach it (folding into a
    child that inherits its equation is a downcast). Neither operand is the result. The
    candidates are the ancestors of `special_speed` and the kind roots, `speed` and
    `length / time`. Both operands reach both. The two are interconvertible, and the named
    one wins.

    ```cpp
    QUANTITY_SPEC(special_speed, isq::speed);
    using special_speed_q = quantity<special_speed[m / s]>;
    using length_per_time_q = quantity<isq::length[m] / isq::time[s]>;
    static_assert(std::common_type_t<special_speed_q, length_per_time_q>::quantity_spec == isq::speed);
    static_assert(std::common_type_t<length_per_time_q, special_speed_q>::quantity_spec == isq::speed);
    ```

??? example "`special_speed * width + special_speed * height`: `special_speed * length`"

    Neither operand reaches the other (`width` and `height` are siblings). The kind roots give
    `speed * length`. The join cancels the shared `special_speed`, finds `length` for the
    remainders, and gives `special_speed * length`, which both operands reach and which reaches
    `speed * length`. The join is more specific and wins.

    ```cpp
    inline constexpr struct special_speed : quantity_spec<isq::speed> {} special_speed;

    static_assert(std::common_type_t<quantity<special_speed[m / s] * isq::width[m]>,
                                     quantity<special_speed[m / s] * isq::height[m]>>::quantity_spec ==
                  special_speed * isq::length);
    ```

??? example "`area * length³ + length² * volume`: `area * volume`"

    The operands are interconvertible: after the shared `length²` cancels, `area * length`
    and `volume` are two forms of one quantity. Folding `length²` into `area` on the right
    and `length³` into `volume` on the left makes both sides `area * volume`. The join
    candidate `length² * volume` (the shared `length²` cancels, `area * length` and `volume`
    meet at `volume`) is also reached by both and interconvertible with `area * volume`, and
    the fold is the representative of that class.

    ```cpp
    static_assert(std::common_type_t<quantity<isq::area[m2] * pow<3>(isq::length[m])>,
                                     quantity<pow<2>(isq::length[m]) * isq::volume[m3]>>::quantity_spec ==
                  isq::area * isq::volume);
    ```

??? example "`phase_coefficient * path_length + propagation_coefficient * length`: ill-formed"

    `isq::phase_coefficient` is a child of `isq::propagation_coefficient` whose equation,
    `phase_angle / path_length`, carries an _angle_. The kind roots of both operands are
    `propagation_coefficient * length`, and the second operand is that candidate, but the first
    one converts to it only explicitly: converting it drops the _angle_. A candidate one operand
    converts to only explicitly is never returned, so the two have no common specification,
    and a sum of the two needs an explicit conversion first. A _propagation coefficient_ is
    a complex quantity, which is why the second operand has a complex representation.

    ```cpp
    // snippet-after: no-common-type:decls
    static_assert(no_common_type<quantity<isq::phase_coefficient[rad / m] * isq::path_length[m]>,
                                 quantity<isq::propagation_coefficient[one / m] * isq::length[m], std::complex<double>>>);
    ```

### Three or more operands

The three-argument `hypot(x, y, z)` needs the common specification of three operands at
once. It is evaluated from the left, and every operand has to reach the result. `frequency`
and `inverse(time)` meet at `inverse(time)`, whose common specification with `activity` is
`activity`, which `frequency` never reaches, so the three have no common specification in
any order. We don't promise that a different grouping of operands that do have a common
specification gives the same result, although no triple of ISQ quantities is known where
it doesn't. All three operands below are in `1 / s` because `Hz` and `Bq` have no common
unit.

```cpp
template<typename Q1, typename Q2, typename Q3>
concept no_hypot = requires { requires !requires(Q1 q1, Q2 q2, Q3 q3) { hypot(q1, q2, q3); }; };

using frequency_q = quantity<isq::frequency[one / s]>;
using inverse_time_q = quantity<inverse(isq::time[s])>;
using activity_q = quantity<isq::activity[one / s]>;
static_assert(no_hypot<frequency_q, inverse_time_q, activity_q>);
```

`std::common_type_t<Q1, Q2, Q3>` doesn't make that check. It is the common type of
`std::common_type_t<Q1, Q2>` and `Q3`, so only the result of the first step has to reach
the result of the second:

```cpp
// snippet-continues
static_assert(std::common_type_t<frequency_q, inverse_time_q, activity_q>::quantity_spec == isq::activity);
```

## The common unit

The unit of `std::common_type_t<Q1, Q2>` is the common unit of the operands' units, the
coarsest unit that divides both (_divides_ is defined below): with rational magnitudes both
units are integer multiples of it, and an irrational factor such as π or a fractional
power can only be approximated whichever unit is chosen, so such operands need a
floating-point representation. It is one of the two units when one of them strictly
divides the other or is the preferred of two equivalent units, and a `common_unit<...>`
specialization otherwise. Only anonymous scaled units are replaced, by their common scaled
unit. Otherwise the library introduces no unit the user didn't write: `1 * mi + 1 * nmi`
isn't expressed in meters, although the meter is the SI base unit.

### Vocabulary

- The **canonical form** of a unit is a magnitude times a reference unit, the product of
    powers of base units with every named unit expanded. Two units are **convertible** when
    their canonical reference units are the same. Convertible units are **equivalent** when
    their canonical magnitudes are equal: `hertz` and `one / second`, `kelvin` and
    `degree_Celsius`, `kilogram` and `mag<1000> * gram`.
- The **common magnitude** of two magnitudes takes, for each prime or irrational factor, the
    smaller of the two exponents. For rational magnitudes it is the greatest common divisor
    familiar from `std::chrono`: the largest magnitude of which both are integer multiples.
    `km` and `mi` have the common magnitude `8/125` (in meters), so both are integer multiples
    of `[8/125] m`.
- `V` **divides** `U` when the common magnitude of the two equals `V`'s, ignoring the sign.
    For rational magnitudes this says that `U` is an integer multiple of `V`. The exponent
    of an irrational factor such as `π` is compared like any other, so a revolution, `2π`
    radians, is a multiple of a radian. `V` **strictly divides** `U` when it divides `U` and
    the two aren't equivalent.

### The member set

```mermaid
flowchart TD
    start([u1, u2, ...]) --> flat[flatten every common_unit<br>into its members]
    flat --> gate{all convertible, and all<br>quantities compatible?}
    gate -- no --> r_none([<b>ill-formed</b>])
    gate -- yes --> drop[drop every member another<br>member strictly divides]
    drop --> eq[drop the less preferred of two<br>equivalent members, when one is]
    eq --> scaled[replace two anonymous scaled units<br>by their common scaled unit]
    scaled -- replaced --> drop
    scaled -- none to replace --> n{members left}
    n -- one --> r_one([<b>that unit</b>])
    n -- several --> r_cu([<b>common_unit&lt;members...&gt;</b>])
```

One member left is the result. The finer unit absorbs the coarser one:

```cpp
// snippet-template: systems
static_assert(std::common_type_t<quantity<si::kilo<si::metre>>, quantity<si::milli<si::metre>>>::unit ==
              si::milli<si::metre>);
static_assert(std::common_type_t<quantity<yard_pound::yard>, quantity<yard_pound::mile>>::unit == yard_pound::yard);
static_assert(std::common_type_t<quantity<si::radian>, quantity<mag<2> * π * si::radian>>::unit == si::radian);
static_assert(std::common_type_t<quantity<si::kilo<si::metre>>, quantity<yard_pound::mile>, quantity<si::milli<si::metre>>>::unit ==
              si::milli<si::metre>);
```

Several members left form a `common_unit`, ordered by ascending magnitude, the finer unit
first. Its canonical form is the common magnitude of all members times the reference unit:

```cpp
// snippet-template: systems
static_assert(std::same_as<std::common_type_t<quantity<si::kilo<si::metre>>, quantity<yard_pound::mile>>,
                           quantity<common_unit<si::kilo_<struct si::metre>, struct yard_pound::mile>{}>>);
static_assert(std::same_as<std::common_type_t<quantity<yard_pound::mile>, quantity<si::kilo<si::metre>>>,
                           quantity<common_unit<si::kilo_<struct si::metre>, struct yard_pound::mile>{}>>);
static_assert(std::same_as<std::common_type_t<quantity<si::degree_Celsius>, quantity<usc::degree_Fahrenheit>>,
                           quantity<common_unit<struct usc::degree_Fahrenheit, struct si::degree_Celsius>{}>>);
```

The common unit of several units doesn't depend on their order, unless three or more of
them have magnitudes too close to compare exactly. Where the units grouped
and ungrouped both have a common unit, only anonymous scaled units, described below, make
the two results differ. A member another member strictly divides is dropped for any
grouping, and a `common_unit` among the units is flattened into its members (a
`common_unit` inside a derived unit, `(km + mi) / s`, is an ordinary factor there):

```cpp
// snippet-template: systems
using miles_q = std::common_type_t<quantity<yard_pound::mile>, quantity<non_si::nautical_mile>>;
static_assert(std::same_as<std::common_type_t<quantity<si::kilo<si::metre>>, miles_q>,
                           quantity<common_unit<si::kilo_<struct si::metre>, struct yard_pound::mile, struct non_si::nautical_mile>{}>>);
static_assert(std::same_as<std::common_type_t<quantity<si::kilo<si::metre>>, quantity<yard_pound::mile>, quantity<si::metre>>,
                           quantity<common_unit<struct si::metre, struct yard_pound::mile>{}>>);
```

Two anonymous scaled units, neither of which strictly divides the other, aren't kept side
by side. They are replaced by their common scaled unit, which is expressed in the base
units, also next to a named member. Quantity points rely on this for origin displacements:

```cpp
// snippet-template: systems
static_assert(std::common_type_t<quantity<mag_ratio<1, 20> * si::kelvin>,
                                 quantity<mag_ratio<1, 9> * si::kelvin>>::unit ==
              mag_ratio<1, 180> * si::kelvin);
static_assert(std::same_as<std::common_type_t<quantity<mag<2> * si::metre>, quantity<yard_pound::mile>,
                                            quantity<mag<3> * si::metre>>,
                           quantity<common_unit<struct si::metre, struct yard_pound::mile>{}>>);
```

They are replaced only after every unit another unit strictly divides is dropped, so that
an anonymous scaled unit another unit strictly divides is dropped rather than replaced.
The order of units given at once doesn't matter, so the unit of `hypot(x, y, z)` is the
same for every order of its arguments. An expression on quantities groups its operands in
pairs, `a + b + c` is `(a + b) + c`, and so does `std::common_type_t` of three quantities,
the common type of the first two and the third. With anonymous scaled units, the result of
either can then depend on the order of the operands, because a nested pair may already have
replaced two of them by their common scaled unit:

```cpp
using km_q = quantity<si::kilo<si::metre>>;
using two_km_q = quantity<mag<2> * si::kilo<si::metre>>;
using three_m_q = quantity<mag<3> * si::metre>;
static_assert(std::same_as<std::common_type_t<km_q, two_km_q, three_m_q>,
                           quantity<common_unit<decltype(mag<3> * si::metre), si::kilo_<struct si::metre>>{}>>);
static_assert(std::common_type_t<two_km_q, three_m_q, km_q>::unit == si::metre);
static_assert(decltype(hypot(km_q{}, two_km_q{}, three_m_q{}))::unit ==
              common_unit<decltype(mag<3> * si::metre), si::kilo_<struct si::metre>>{});
static_assert(decltype(hypot(two_km_q{}, three_m_q{}, km_q{}))::unit ==
              common_unit<decltype(mag<3> * si::metre), si::kilo_<struct si::metre>>{});
```

### Equivalent units

Of two equivalent units, the one the rules below prefer is kept and the other dropped. A
unit defined in terms of the other wins because it is the other unit given a name or a
scale:

```cpp
static_assert(std::common_type_t<quantity<one / si::second>, quantity<si::hertz>>::unit == si::hertz);
static_assert(std::common_type_t<quantity<mag<1000> * si::gram>, quantity<si::kilogram>>::unit == si::kilogram);
static_assert(std::common_type_t<quantity<si::kelvin>, quantity<si::degree_Celsius>>::unit == si::degree_Celsius);
```

Two independent definitions of one unit are both kept, in the order of their symbols, and
in the order of their definitions when the symbols are the same. Neither is privileged, as
neither `km` nor `mi` is:

```cpp
// snippet-template: systems
static_assert(std::same_as<std::common_type_t<quantity<iec::byte>, quantity<iec::octet>>,
                           quantity<common_unit<struct iec::byte, struct iec::octet>{}>>);
```

Of two anonymous expressions of one magnitude, the one spelled with fewer unit factors wins,
and two spelled with the same number of factors are both kept:

```cpp
static_assert(std::common_type_t<quantity<si::newton * si::metre>,
                                 quantity<si::kilogram * square(si::metre) / square(si::second)>>::unit ==
              si::newton * si::metre);
static_assert(std::same_as<std::common_type_t<quantity<si::newton * si::metre>, quantity<si::watt * si::second>>,
                           quantity<common_unit<decltype(si::newton * si::metre), decltype(si::watt * si::second)>{}>>);
```

A unit and its negation differ only in sign. The sign isn't part of "divides", and the
positive unit is the result:

```cpp
static_assert(std::common_type_t<quantity<mag<-1> * si::metre>, quantity<si::metre>>::unit == si::metre);
```

### When a common unit exists

The units have to be convertible, and their quantities compatible: explicitly convertible
in at least one direction. With three or more units, every two of them have to be
compatible, and every unit with their common unit. `hertz` and `becquerel` are both
`1 / s`, but a _frequency_ and an _activity_ are different kinds, so adding them is a
mistake the library reports:

```cpp
// snippet-after: no-common-type:decls
static_assert(no_common_type<quantity<si::hertz>, quantity<si::becquerel>>);
static_assert(no_common_type<quantity<si::radian>, quantity<si::steradian>>);
```

A third unit compatible with both doesn't make them compatible.
`mag_ratio<1, 2> / si::second` and `si::hertz` have the common unit
`mag_ratio<1, 2> / si::second`, whose own quantity is a kind of `1 / time`, but their
common type keeps the _frequency_, so it has no common type with `si::becquerel` either:

```cpp
// snippet-after: no-common-type:decls
using half_per_second_q = quantity<mag_ratio<1, 2> / si::second>;
using sum_q = std::common_type_t<half_per_second_q, quantity<si::hertz>>;
static_assert(sum_q::quantity_spec == kind_of<isq::frequency>);
static_assert(sum_q::unit == mag_ratio<1, 2> / si::second);
static_assert(no_common_type<sum_q, quantity<si::becquerel>>);
```

### Symbols

A `common_unit` prints every member as the scaled unit equal to the common unit, in member
order, so that the reader can see how the stored number relates to each operand's unit:

```cpp
// snippet-template: systems
static_assert(unit_symbol(std::common_type_t<quantity<si::kilo<si::metre>>, quantity<yard_pound::mile>>::unit) ==
              "[(1/15625 km), (1/25146 mi)]");
static_assert(unit_symbol(std::common_type_t<quantity<si::degree_Celsius>, quantity<usc::degree_Fahrenheit>>::unit) ==
              "[(1/5 °F), (1/9 °C)]");
```

The [text output](../framework_basics/text_output.md#symbols-of-common-units) chapter shows
how this looks in a formatted quantity.

## The common type

`std::common_type_t<quantity<R1, Rep1>, quantity<R2, Rep2>>` needs both the common quantity
specification and the common unit of the two quantities. Its reference is built from the
two (it is the common unit alone when the common quantity specification is the kind of that
unit), and its representation
is `std::common_type_t<Rep1, Rep2>`. Addition, subtraction, and comparison of two
quantities use the same reference, so the two rule sets above decide together what the
reference of `a + b` is. The representation of `a + b` is the one that adding the two
representations gives.
