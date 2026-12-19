# Quantity Specification Conversions

Every time a quantity is copied into a differently typed one, passed through the call
operator of a quantity specification, or put through
[`quantity_cast`][mp_units::quantity_cast], the library has to answer one question: how
are these two quantity specifications related? The answer decides whether the code
compiles as written, needs an explicit conversion, needs a cast, or is rejected
altogether.

[Systems of Quantities](../framework_basics/systems_of_quantities.md#converting-between-quantities)
shows the four outcomes on the _length_ hierarchy, which is all that everyday code needs.
This chapter gives the complete rules, including what happens when quantity equations and
quantity kinds are involved.


## Vocabulary

A quantity specification comes in one of three shapes:

- A **named quantity** is defined with [`quantity_spec`][mp_units::quantity_spec]. It has
    a dimension, an optional **parent**, an optional **equation**, and may be marked with
    [`strict_kind`][mp_units::strict_kind].
- A **derived quantity** is a product of powers of named quantities, such as
    `isq::mass * pow<2>(isq::length) / pow<2>(isq::time)`. The library keeps it
    normalized, so equal names are merged, zero exponents disappear, and
    [`dimensionless`][mp_units::dimensionless] is the identity
    (`isq::length / isq::length` _is_ `dimensionless`, while `isq::width / isq::length`
    stays a derived quantity). A factor may itself be a kind, spelled `kind_of_<K>`, when
    a kind and a typed quantity met in one equation (see [Kinds](#kinds)).
- A **kind**, spelled [`kind_of<K>`][mp_units::kind_of], where `K` is a named quantity
    that is its own kind root, or a product of such quantities, stands for any quantity of
    the kind `K`, which is the hierarchy below `K` without the quantities declared with
    `strict_kind` there and their subtrees. This is what a bare unit carries: `42 * m` has
    the quantity specification `kind_of<isq::length>`.

The rules refer to a few facts about a named quantity:

- Its **tree** is the chain of parents. The **root** is the top of that chain. Two named
    quantities are in the same tree when they share a root.
- Its **kind root** is the nearest quantity on the way up, itself included, that was
    declared with `strict_kind`. If there is none, the kind root is the root. A quantity
    declared with `strict_kind` is a **strict kind**. _Angular measure_ and _storage
    capacity_ are the usual examples, see
    [Nested quantity kinds](../framework_basics/dimensionless_quantities.md#nested-quantity-kinds).
- Its **equation** is the one given in its definition or, if none was given, its parent's,
    recursively. A base quantity has none. A quantity **defines** its equation when it has
    one that it didn't take over from its parent: it is a root, its parent has no
    equation, or its equation differs from its parent's. A child that restates its
    parent's equation doesn't define it. The **defining ancestor** of a quantity is the
    nearest quantity on the way up, itself included, that defines the equation the
    quantity has. `dimensionless` is a root whose equation is the empty product, so
    _rotation_, a child of `dimensionless` without an equation of its own, has
    `dimensionless` as its defining ancestor.
- Its **depth** says how many levels of equations lie below it. A quantity with no
    equation at all, such as a base quantity, has depth `0`. A quantity with an equation
    has depth one more than the deepest factor of that equation, so _speed_
    (`length / duration`) has depth `1` and _acceleration_ (`velocity / duration`) has
    depth `2`. The empty product is an equation too, one without factors, so
    `dimensionless` and _rotation_, which takes it over, have depth `1`. A derived
    quantity has the depth of its deepest factor.
- Its **carried kinds** are the strict kinds it carries, each with a count that may be
    negative or fractional. The count comes from two places. First, the quantity itself
    and every quantity on its way up count once each if they are strict kinds, so _loss
    angle_ carries _loss angle_ once and _angular measure_ once. Second, every factor of
    its equation adds its own carried kinds multiplied by the factor's exponent, so a
    factor in a denominator subtracts. _Angular velocity_, defined over an _angular
    displacement_, carries _angular measure_ once this way. The first place adds only the
    kinds that the equation doesn't carry already, so a child of _angular measure_ defined
    as `angular_measure * length / width` carries one _angle_, not two. Counts of one kind
    from the factors of the equation add up and a count of zero is dropped, so _speed_
    carries nothing. A derived quantity carries the sum over its factors:
    `isq::angular_velocity * isq::radius / isq::angular_measure / isq::speed` carries
    nothing: its numerator _angle_ and its denominator _angle_ cancel.

For the definitions below, where `dimensionless` is the library's own:

```cpp
// snippet-template: scoped
// snippet-id: hierarchy
inline constexpr struct length : quantity_spec<dim_length> {} length;
inline constexpr struct width : quantity_spec<length> {} width;
inline constexpr struct radius : quantity_spec<width> {} radius;
inline constexpr struct path_length : quantity_spec<length> {} path_length;
inline constexpr auto arc_length = path_length;
inline constexpr struct duration : quantity_spec<dim_time> {} duration;
inline constexpr struct mass : quantity_spec<dim_mass> {} mass;
inline constexpr struct speed : quantity_spec<length / duration> {} speed;
inline constexpr struct special_speed : quantity_spec<speed> {} special_speed;
inline constexpr struct displacement : quantity_spec<length, quantity_tensor_order::vector> {} displacement;
inline constexpr struct velocity : quantity_spec<speed, displacement / duration> {} velocity;
inline constexpr struct acceleration : quantity_spec<velocity / duration> {} acceleration;
inline constexpr struct force : quantity_spec<mass * acceleration> {} force;
inline constexpr struct angular_measure : quantity_spec<dimensionless, arc_length / radius, strict_kind> {} angular_measure;
inline constexpr struct loss_angle : quantity_spec<angular_measure, strict_kind> {} loss_angle;
inline constexpr struct rotational_displacement : quantity_spec<angular_measure, path_length / radius> {} rotational_displacement;
inline constexpr struct rotation : quantity_spec<dimensionless> {} rotation;
```

the facts are:

| Quantity                  | Root            | Kind root         | Equation                  | Defining ancestor | Depth | Carried kinds                    |
|---------------------------|-----------------|-------------------|---------------------------|-------------------|-------|----------------------------------|
| `width`                   | `length`        | `length`          | none                      | none              | 0     | none                             |
| `speed`                   | `speed`         | `speed`           | `length / duration`       | `speed`           | 1     | none                             |
| `special_speed`           | `speed`         | `speed`           | `length / duration`       | `speed`           | 1     | none                             |
| `velocity`                | `speed`         | `speed`           | `displacement / duration` | `velocity`        | 1     | none                             |
| `acceleration`            | `acceleration`  | `acceleration`    | `velocity / duration`     | `acceleration`    | 2     | none                             |
| `force`                   | `force`         | `force`           | `mass * acceleration`     | `force`           | 3     | none                             |
| `angular_measure`         | `dimensionless` | `angular_measure` | `arc_length / radius`     | `angular_measure` | 1     | `angular_measure`                |
| `loss_angle`              | `dimensionless` | `loss_angle`      | `arc_length / radius`     | `angular_measure` | 1     | `loss_angle`, `angular_measure`  |
| `rotational_displacement` | `dimensionless` | `angular_measure` | `path_length / radius`    | `angular_measure` | 1     | `angular_measure`                |
| `rotation`                | `dimensionless` | `dimensionless`   | (empty)                   | `dimensionless`   | 1     | none                             |

_Special speed_ and _loss angle_ take their equation over from the parent, and
_rotational displacement_ restates its parent's (`path_length` is `arc_length`), so none of
the three defines one. _Force_ has depth 3 because its equation reaches _acceleration_,
whose equation reaches _velocity_.

The character of a quantity plays no part in these rules.


## Outcomes

A conversion gets one of four ranks, ordered from worst to best:

| Rank       | Meaning                                                                                                      |
|------------|--------------------------------------------------------------------------------------------------------------|
| `none`     | the quantities have nothing in common                                                                        |
| `cast`     | same kind, different branches (`quantity_cast` is required)                                                  |
| `explicit` | the target is more specific than the source, or a strict kind is lost or gained                            |
| `implicit` | every source quantity is a target quantity, or the source is an uncommitted kind that the target specializes |

[`utility::implicitly_convertible()`][mp_units::utility::implicitly_convertible] is `true`
for `implicit`,
[`utility::explicitly_convertible()`][mp_units::utility::explicitly_convertible] for
`implicit` and `explicit`, and [`utility::castable()`][mp_units::utility::castable] for
all but `none`.

A conversion is `explicit` for one of two reasons: the target is more specific than
the source (a downcast), or the conversion drops or gains a strict kind. The two
reasons lead to the same rank with one exception, a source that is a kind, such as the
`kind_of<isq::length>` that `42 * m` carries (see [Kinds](#kinds)). A kind hasn't
committed to any quantity of its kind yet, so a downcast from it within that kind takes
nothing away and is `implicit`: `kind_of<inverse(isq::time)>` converts to `isq::frequency`
implicitly. Dropping a strict kind loses the kind whatever the source is, so
`kind_of<isq::angular_measure / isq::time>` to `dimensionless / isq::time` stays
`explicit`.

A conversion is decided by a sequence of operations, described below. Each operation has a
rank, and the conversion gets the lowest of them: `inverse(isq::time)` to `isq::frequency`
expands _frequency_ with `implicit` and pairs `time` with `period_duration`, which ranks
`explicit`, so the conversion is `explicit`. When the operations can be applied in more
than one way, the conversion gets the best rank over all of them.


## Overview of the process

The process runs in up to three steps. Step 1 picks the rule that applies. Between two
single named quantities, or a named quantity and a kind, the tree rule or the kind rules
decide the rank on their own. When a derived quantity is involved, the factors common to
both sides cancel first. If a single named quantity is left on each side, the same rules
decide. Otherwise the equation rule continues with steps 2 and 3, with `K` in place of a
kind `kind_of<K>`:

```mermaid
flowchart TD
    start([step 1: source → target]) --> same{same type?}
    same -- yes --> r_yes([implicit])
    same -- no --> dim{same dimension?}
    dim -- no --> r_no([none])
    dim -- yes --> named{both sides a single named<br>quantity, or a kind of one?}
    named -- yes --> kind{a kind on<br>either side?}
    kind -- yes --> kinds([kind rules])
    kind -- no --> tree([tree rule])
    named -- no --> common[cancel the factors<br>common to both sides]
    common --> left{a single named quantity<br>left on both sides?}
    left -- yes --> kind
    left -- no --> eq([equation rule:<br>go to step 2])
```

Step 2 rewrites the two sides one operation at a time, as
[Which operation applies](#which-operation-applies) describes. Step 3 takes the lowest
rank of those operations and lowers it where a strict kind is lost or gained, as
[The kind boundary](#the-kind-boundary) describes.

## Checks that come first

Identical quantity specifications convert with `implicit`. Quantity specifications of different
dimensions never convert, and `quantity_cast` won't force them either:

```cpp
// snippet-continues
static_assert(!utility::castable(isq::time, isq::length));
```

Everything below assumes equal dimensions.


## Kinds

A kind `kind_of<K>` names a quantity somewhere in the tree below the kind root `K` without
saying where. A conversion between a kind of a named quantity and a named quantity never
ranks `cast`.

### A kind as the source

When the source is a kind, the target is `implicit` if it is a quantity of the kind `K`,
which means that it lies in the tree below `K` and that neither it nor any quantity
between them is declared with `strict_kind`.
A quantity below such a strict kind is of another kind, so the source reaches it only
explicitly, just as that strict kind reaches `K` only explicitly. A target whose equation
lacks a strict kind that `K` carries is `explicit` too. A child of _angular velocity_
defined as `inverse(duration)` is reached only explicitly. If the target is above `K`, the
kind has to leave its strict kind and the rank is `explicit`. Anything else is `none`:

```cpp
// snippet-continues
static_assert(utility::implicitly_convertible(kind_of<isq::length>, isq::width));
static_assert(!utility::implicitly_convertible(kind_of<dimensionless>, isq::angular_measure));
static_assert(utility::explicitly_convertible(kind_of<dimensionless>, isq::angular_measure));
static_assert(!utility::implicitly_convertible(kind_of<isq::angular_measure>, dimensionless));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure>, dimensionless));
static_assert(!utility::castable(kind_of<isq::frequency>, isq::activity));
```

This is why `quantity<isq::height[m]> tower_height = 42 * m;` compiles: the right-hand
side is a quantity of kind _length_ and _height_ is a _length_. The same rule rejects
`quantity<isq::angular_measure[rad]> angle = 0.5 * one;`. `0.5 * one` is a quantity of the
kind of `dimensionless`, and an _angle_ is a kind of its own. The unit doesn't stop it: a
strict kind is no boundary for a unit of any kind above it, and `one` measures an
_angular measure_, so `isq::angular_measure[one]` is a valid reference and
`isq::angular_measure(0.5 * one)` is how the number becomes an _angle_ ([the
FAQ](../../getting_started/faq.md#why-doesnt-1-rad-1-one-compile) says why both directions
are explicit):

```cpp
quantity<isq::angular_measure[rad]> angle = isq::angular_measure(0.5 * one);  // OK
// quantity<isq::angular_measure[rad]> bad = 0.5 * one;                       // Compile-time error
// auto sum = 1 * rad + 1 * one;                                              // Compile-time error
quantity sum = isq::angular_measure(1 * rad) + isq::angular_measure(1 * one); // OK
```

### A kind as the target

When the target is a kind, asking for "any quantity of kind `K`" is the same as asking for
`K` itself. A source below `K` is `implicit`, or `explicit` if one of them carries a
strict kind the other doesn't, lying on the way up, the source included and `K`
excluded, or carried by an equation. A source above `K` is `explicit`, like any other
downcast. Any other source, from another branch of the same tree or from a different
tree, is `none`:

```cpp
// snippet-continues
static_assert(utility::implicitly_convertible(isq::width, kind_of<isq::length>));
static_assert(utility::explicitly_convertible(isq::angular_measure, kind_of<dimensionless>));
static_assert(!utility::implicitly_convertible(isq::angular_measure, kind_of<dimensionless>));
static_assert(utility::explicitly_convertible(dimensionless, kind_of<isq::angular_measure>));
static_assert(!utility::implicitly_convertible(dimensionless, kind_of<isq::angular_measure>));
```

### Kinds in equations

When a derived quantity is involved, the equation rules below run with `K` in place of the
kind. Every downcast step from a source kind within its kind ranks `implicit`, while
dropping a strict kind stays `explicit`:

```cpp
// snippet-continues
static_assert(utility::implicitly_convertible(kind_of<inverse(isq::time)>, isq::frequency));
static_assert(utility::explicitly_convertible(inverse(isq::time), kind_of<isq::frequency>));
static_assert(!utility::implicitly_convertible(inverse(isq::time), kind_of<isq::frequency>));
```

The first line against the last two shows the asymmetry. `1 / (2 * s)` is a kind and
becomes a _frequency_ implicitly. `1 / isq::time(2 * s)` is a typed `inverse(time)`, and
_frequency_ is defined over _period duration_, so this one needs `isq::frequency(...)`.

When `K` or the target is derived, the factors of the target's kind tree root decide, and
a named target is its own single factor. If one of those factors is a strict kind that
`K` doesn't carry, or lies below one, the target is of another kind and the conversion
ranks at most `explicit`. Only the factors written in the kind tree root count. Their
equations are not consulted, so a strict kind that only an ISQ definition brings in
doesn't count:

```cpp
static_assert(!utility::implicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_measure / isq::time));
static_assert(!utility::implicitly_convertible(kind_of<isq::mass / pow<3>(isq::length)>, isq::mass_concentration_of_water));
static_assert(utility::implicitly_convertible(kind_of<isq::mass / pow<3>(isq::length)>, isq::mass_density));
static_assert(utility::implicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_velocity));
static_assert(utility::implicitly_convertible(kind_of<isq::mass * pow<2>(isq::length)>, isq::moment_of_inertia));
```

- `isq::angular_measure / isq::time` has the _angle_ written as a factor, and `1 / s` has
    no _angle_, so it becomes this quantity only explicitly.
- _Mass concentration of water_ is itself a strict kind below _mass density_, so
    `kind_of<isq::mass / pow<3>(isq::length)>` becomes it only explicitly, and becomes
    `isq::mass_density` implicitly.
- _Angular velocity_ carries an _angle_ too, but only through its definition over _angular
    displacement_. Its kind tree root is `isq::angular_velocity` itself, which isn't a
    strict kind, so `1 / s` becomes an _angular velocity_ implicitly.
- _Moment of inertia_ carries an inverse _angle_, again only through its definition over
    _angular velocity_, so `2 * kg * m2` becomes a _moment of inertia_ implicitly.

A kind that meets a typed quantity in one equation stays a kind factor of the result,
spelled `kind_of_<K>` inside the derived quantity, and the typed factor stays typed. The
rules above then apply to each factor on its own: a kind factor on the source side
converts as a kind does, a kind factor on the target side pairs as `K` does, and a kind
factor and a typed factor of one tree are different factors, like `isq::width` and
`isq::length`:

```cpp
// snippet-continues
inline constexpr struct rate_of_climb : quantity_spec<isq::speed, isq::altitude / isq::duration> {} rate_of_climb;

static_assert(utility::implicitly_convertible(kind_of<isq::length> / isq::duration, rate_of_climb));
static_assert(!utility::implicitly_convertible(isq::length / isq::duration, rate_of_climb));
static_assert(utility::implicitly_convertible(isq::height / kind_of<isq::duration>, isq::height / isq::period_duration));
static_assert(!utility::implicitly_convertible(isq::height / isq::duration, isq::height / isq::period_duration));
static_assert(utility::implicitly_convertible(kind_of<isq::length> / isq::length, dimensionless));
static_assert(utility::implicitly_convertible(kind_of<isq::length> * isq::length, isq::height * isq::length));
static_assert(!utility::implicitly_convertible(pow<2>(isq::length), isq::height * isq::length));
```

The first two lines are `42 * m / isq::duration(2 * s)` against
`isq::length(42 * m) / isq::duration(2 * s)`: only the first may be a _rate of climb_
because only the first has a kind for its _length_. The fifth line is the ratio of two
lengths, and the last two keep the product apart against the merged `pow<2>(isq::length)`.
Only a result whose factors are all kinds is a kind itself,
`kind_of<isq::length / isq::duration>` for `42 * m / (2 * s)`.

### The unit of a product

The unit of `q1 * q2` is `U1 * U2`, and the product converts to it as to every unit that
measures its specification. A unit's kind is the product of its factors' kinds, and only
some named units carry a kind of their own, mainly the base units, the _angle_ units, and
the ones the SI brochure keeps for one quantity, `Hz`, `Bq`, `Gy`, `Sv` and `kat`. Every
other named unit has the kind of its definition:
`N` is `kg * m / s²`, `J` is `N * m` and `W` is `J / s`, so the kind of `N * m * W` is a
product of base kinds, and it converts to `torque * power` the way `kg * m² / s²` converts
to an _energy_. That the joule is not written for a _moment of force_ is a convention ISO
80000-1:2009 states and the library leaves to the author. What the brochure keeps for one
quantity stays so alone and inside a product:

```cpp
// snippet-continues
static_assert(UnitOf<decltype(J), isq::torque>);
static_assert(!UnitOf<decltype(Hz), isq::activity>);
static_assert(!UnitOf<decltype(Bq / m), isq::frequency / isq::length>);
```

A unit measures a quantity specification when its kind converts to it implicitly, with one
difference from a quantity: the kind of a unit also enters a strict kind that the target
names. `one` measures an _angular measure_ (see
[A kind as the target](#a-kind-as-the-target)), and in the same way `one / s` measures
`isq::angular_measure / isq::time`, which the quantity `1 / s` becomes only explicitly. A
unit that brings in a strict kind the target lacks doesn't measure it: `rad` isn't a
unit of `dimensionless`, `N * m / rad` isn't one of `isq::torque`, and `rad / s` isn't one
of `isq::frequency`:

```cpp
static_assert(UnitOf<decltype(one / s), isq::angular_measure / isq::time>);
static_assert(!UnitOf<decltype(rad), dimensionless>);
static_assert(!UnitOf<decltype(N * m / rad), isq::torque>);
static_assert(!UnitOf<decltype(rad / s), isq::frequency>);
```

## Two named quantities

Between two named quantities their positions in the hierarchy decide. Equations are
consulted only for the strict kinds they carry.
[The kind boundary](#the-kind-boundary) lowers the rank of every rule below where a
strict kind is lost or gained.

1. Different trees: `none`. _Frequency_ and _activity_ both have the dimension of inverse
   time and have nothing in common.
2. [Opposite quantities](../framework_basics/systems_of_quantities.md#opposite-quantities):
   `none`. _Depth_ and _altitude_ measure one thing in opposite directions, and every rule
   below would keep the value. The rule holds for every descendant of either quantity.
3. The source is a descendant of the target: `implicit`, unless one carries a declared
   kind the other doesn't, which makes it `explicit`. A kind the source carries may lie on
   the way up, the source included and the target excluded, or come from the source's
   equation: _phase coefficient_ is defined as `phase_angle / path_length`, so it carries
   an _angle_ that its parent _propagation coefficient_ doesn't. The reverse happens
   too. A child defined as `inverse(duration)` under _angular velocity_ lacks the _angle_
   its parent's equation carries, so its upcast is `explicit` as well.
4. The target is a descendant of the source: `explicit`.
5. Neither: `cast` if both have the same kind root, otherwise `none`. Two such quantities
   that each carry a strict kind the other lacks are `none` as well.

```cpp
// snippet-continues
static_assert(!utility::castable(isq::frequency, isq::activity));                     // 1
static_assert(!utility::castable(isq::depth, isq::altitude));                         // 2
static_assert(!utility::castable(isq::height, isq::depth));                           // 2, a descendant
static_assert(utility::implicitly_convertible(isq::width, isq::length));              // 3
static_assert(utility::explicitly_convertible(isq::angular_measure, dimensionless));  // 3, kind loss
static_assert(!utility::implicitly_convertible(isq::angular_measure, dimensionless));
static_assert(utility::explicitly_convertible(isq::phase_coefficient, isq::propagation_coefficient));  // 3
static_assert(!utility::implicitly_convertible(isq::phase_coefficient, isq::propagation_coefficient));
static_assert(utility::explicitly_convertible(isq::length, isq::width));              // 4
static_assert(!utility::implicitly_convertible(isq::length, isq::width));
static_assert(utility::castable(isq::height, isq::width));                            // 5
static_assert(!utility::explicitly_convertible(isq::height, isq::width));
static_assert(!utility::castable(isq::angular_measure, isq::solid_angular_measure));  // 5, different kinds
```


## Derived quantities

As soon as one side is a derived quantity, the question becomes whether the source can be
rewritten into the target. Both sides are treated as lists of factors with exponents, and
the library remembers which side each factor came from. A named quantity is a one-factor
list, `dimensionless` is the empty list.

Three operations are available. Each one removes or rewrites factors, and each has a rank.

**Pair** a source factor with a target factor from the same tree, numerator with numerator
or denominator with denominator. The common exponent is consumed and the pair ranks like
the two named quantities would. An upcast ranks `implicit`, or `explicit` when a
strict kind is left on the way. A downcast ranks `explicit`, or `implicit` when the
source is a kind and no strict kind is entered on the way, and siblings are `cast`.
The direction is always source to target, so `1 / isq::width` to `1 / isq::length` is
`implicit`. A pair ranking `none` ends the
conversion with `none`.

**Self-cancel** a numerator and a denominator factor of the same dimension on the same
side. A source-side self-cancel ranks `implicit`, because a ratio of two quantities of one
dimension is a number: `height / width` or `distance / wavelength`. A target-side
self-cancel ranks `explicit`, or `implicit` when the source is a kind, because it
asserts that a number is one particular ratio, which is a downcast. A strict kind lost
on the way is handled by the kind boundary below.

**Expand** a factor into the equation of its defining ancestor. Expanding a source factor
ranks `implicit`, because every quantity satisfies its own equation, inherited or not.
Expanding a target factor ranks as the downcast from that ancestor to the factor, which is
`implicit` when they are the same quantity or the source is a kind, and `explicit`
otherwise.

_Speed_ is defined as `length / time`, and _speed of light in a medium_ inherits that
equation. Expanding the source `isq::speed_of_light_in_a_medium` is `implicit`. Expanding
the target `isq::speed` is `implicit` too, because _speed_ defines the equation itself.
Expanding the target `isq::speed_of_light_in_a_medium` ranks as the downcast from
_speed_, which is `explicit`, unless the source is a kind:

```cpp
// snippet-continues
static_assert(utility::implicitly_convertible(isq::speed_of_light_in_a_medium, isq::length / isq::duration));
static_assert(utility::implicitly_convertible(isq::length / isq::duration, isq::speed));
static_assert(!utility::implicitly_convertible(isq::length / isq::duration, isq::speed_of_light_in_a_medium));
static_assert(utility::explicitly_convertible(isq::length / isq::duration, isq::speed_of_light_in_a_medium));
static_assert(utility::implicitly_convertible(kind_of<isq::length / isq::time>, isq::speed_of_light_in_a_medium));
```

### Which operation applies

Step 2 makes one operation at a time. After each operation it starts again from the top,
until both sides are the same: both empty, or the same product:

```mermaid
flowchart TD
    left{step 2:<br>both sides the same?} -- yes --> done([go to step 3])
    left -- no --> twin{a twin whose kind<br>the other side lacks?}
    twin -- yes --> r_no
    twin -- no --> pair[pair the factors of every<br>tree found on both sides,<br>except siblings still waiting<br>and quantities whose kind<br>roots define their equations<br>and would pair as none;<br>if that loses rank, also try<br>expanding a factor whose<br>equation has a factor<br>of its own tree, or one reaching a<br>tree on the other side if<br>some of it paired with nothing]
    pair --> apart{a pair ranking none, or<br>different roots of one<br>dimension left unpaired,<br>neither equation mentioning<br>the other's tree, and no<br>defining kind of dimension<br>one beside them?}
    apart -- yes --> r_no([none])
    apart -- no --> paired{anything paired?}
    paired -- no --> cancel{the other side empty,<br>and self-cancel possible?}
    cancel -- yes --> cancelled[self-cancel]
    cancel -- no --> deep{a factor with<br>an equation?}
    deep -- no --> r_no
    deep -- yes --> reduce[expand the deepest,<br>or the shallowest target<br>factor while siblings wait]
    paired -- yes --> left
    cancelled --> left
    reduce --> left
```

The rules say which operation applies when more than one could:

- **Common factors cancel first.** A factor present on both sides, in the same part, is
    canceled before any operation. The rest is then decided as if it were converted on its
    own: `isq::phase_coefficient * isq::mass` to
    `isq::propagation_coefficient * isq::mass` is `explicit`, like the bare pair.

    A kind whose tree is rooted at a quantity with an equation is the exception.
    `kind_of<isq::frequency>`, the quantity specification of `Hz`, is one. We want `Hz`
    never to measure an _angular frequency_, also when the target spells it out as
    `isq::phase_angle * isq::frequency`. The problem is that canceling the _frequency_
    would leave `one` to `isq::phase_angle`, which converts. `phase_angle * frequency`
    converts implicitly to `isq::angular_frequency`, so `Hz` would reach it in two steps.
    Question 2 of [the kind boundary](#the-kind-boundary) doesn't stop this, because the
    target has a factor of the _frequency_ tree. So when the other side has a factor of
    the same tree, and a factor of another tree with a strict kind of its own that the
    conversion gains, the conversion is `none`. A strict kind that only comes from the
    equation of a factor doesn't count, so `Hz / s` converts implicitly to
    `isq::frequency * isq::angular_frequency`. This is checked before the common factors
    cancel and again after each expansion of a target factor. For a kind target it is also
    checked in the other direction, but only before the common factors cancel. A tree
    rooted at a base quantity, such as _time_, or the _dimensionless_ tree isn't held to
    it, so `1 / s` converts to `isq::phase_angle * isq::frequency` explicitly.

    ```cpp
    static_assert(!utility::castable(kind_of<isq::frequency>, isq::phase_angle * isq::frequency));
    static_assert(!utility::castable(isq::phase_angle * isq::frequency, kind_of<isq::frequency>));
    static_assert(utility::implicitly_convertible(isq::phase_angle * isq::frequency, isq::angular_frequency));
    static_assert(utility::explicitly_convertible(kind_of<inverse(isq::time)>, isq::phase_angle * isq::frequency));
    ```

- **Pairing.** Otherwise, whenever a source factor and a target factor share a tree, they
    are paired. Two factors of one tree relate by their positions in the hierarchy, not by
    their equations. The exception is a pair of quantities whose kind roots are declared
    kinds that define their own equations, such as _phase angle_ and _solid angular
    measure_ (the kind root of _phase angle_ is _angular measure_): where their positions
    would pair them as `none`, they are left unpaired, and their equations decide (see
    [the kind boundary](#the-kind-boundary)). A pair of siblings waits while some other
    factor still has an equation that mentions their tree, so that siblings are paired only
    once every factor of their tree is present. When a tree offers several ways to pair,
    the rank of the pairing is the best over all pairings of that tree's factors.

- **Expanding instead of pairing.** We want a quantity and its own equation to convert to
    each other implicitly. `isq::modulus_of_elasticity` is a _normal stress_ defined as
    `normal_stress / relative_linear_strain`. The problem is that pairing matches by
    position: it would pair the modulus with its parent `isq::normal_stress` and leave the
    strain without a partner, which ranks `explicit`. So whenever the paired path ranks
    below the rank reached so far, `none` included, the library also tries expanding each
    factor whose equation has a factor of its own tree, and keeps the best rank. That
    factor can be an ancestor, as for the modulus, a sibling branch, or every factor of the
    equation, as for `isq::intrinsic_carrier_density`, defined as
    `sqrt(electron_density * hole_density)`. The paired result is kept as one of the
    alternatives.

    ```cpp
    static_assert(utility::implicitly_convertible(isq::normal_stress / isq::relative_linear_strain, isq::modulus_of_elasticity));
    static_assert(utility::implicitly_convertible(isq::modulus_of_elasticity, isq::normal_stress / isq::relative_linear_strain));
    ```

    `isq::instantaneous_power * isq::time_constant / isq::period` to `isq::active_power`
    is not the equation of _active power_, which is
    `inverse(period) * (instantaneous_power * time)`. Pairing matches the two powers as
    siblings below _power_, which is a `cast`, and expanding _active power_ gives
    `implicit`.

    ```cpp
    static_assert(utility::implicitly_convertible(isq::instantaneous_power * isq::duration / isq::period, isq::active_power));
    static_assert(utility::implicitly_convertible(isq::instantaneous_power * isq::time_constant / isq::period, isq::active_power));
    static_assert(utility::castable(isq::instantaneous_power, isq::active_power));
    static_assert(!utility::explicitly_convertible(isq::instantaneous_power, isq::active_power));
    ```

    With `pixel_pitch` a _length_ defined as `length / pixel_count` and `image_width` a
    _length_ defined as `pixel_pitch * pixel_count`, `image_width / pixel_count` to
    `pixel_pitch` is `implicit`, like `image_width` to `pixel_pitch * pixel_count`. The
    library can't tell that `image_width / pixel_count` is meant as a pixel pitch, so it
    ranks the quotient through the equations of its factors. That gives
    `length / pixel_count`, and its conversion to `height` is a downcast, `explicit`. The
    named `pixel_pitch` to `height` is a `cast` between siblings.

    When the paired path ranks below the rank reached so far, the library also tries
    expanding a factor that pairs with nothing, in whole or in part, when its equation,
    directly or through the equations of the factors it names, has a factor of a tree
    found on the other side. With `descent` a child of `isq::depth` and `sink_rate` a
    _speed_ defined as `descent / isq::duration`,
    `sink_rate * (isq::length / isq::speed)` to `descent` pairs the _length_ with the
    _descent_, a downcast, and `sink_rate` has no partner. Its equation brings a
    _descent_, which pairs with the target, and the _length_ over the _speed_ is a
    _duration_ that cancels the _duration_ of the equation. So the conversion is
    `implicit`, as it is for the spelled-out
    `descent / isq::duration * (isq::length / isq::speed)`.
    A factor that paired in full is still expanded only when its equation has a factor of
    its own tree, so `isq::energy * isq::time / isq::period_duration` to
    `isq::kinetic_energy` stays `explicit`, as `isq::energy` to `isq::kinetic_energy` is.

    ```cpp
    inline constexpr struct descent final : quantity_spec<isq::depth> {} descent;
    inline constexpr struct sink_rate final : quantity_spec<isq::speed, descent / isq::duration> {} sink_rate;

    static_assert(utility::implicitly_convertible(sink_rate * (isq::length / isq::speed), descent));
    ```

- **Different roots stay apart.** Two named quantities of the same dimension from
    different trees, left over after pairing, end the conversion with `none`, unless the
    equation of either mentions the other's tree, in which case the equations decide. This
    keeps roots of one dimension apart inside products: `isq::frequency * isq::width` to
    `isq::activity * isq::length` is `none`, because neither equation mentions the other's
    tree. An equation that does mention the other tree still resolves:
    `isq::radiant_intensity * isq::solid_angular_measure` to `isq::radiant_flux` is
    `implicit`.

    A quantity left over beside the two may be what relates them. The _work_ of a _torque_
    is W = τ·θ, and no equation in the ISQ says so. So when a strict kind of dimension one
    that defines its own equation, such as _angular measure_, is left over as well, the
    equations decide, and the conversion is at most `explicit`:
    `isq::torque * isq::angular_measure` to `isq::energy` is `explicit`, as
    `isq::torque * isq::angular_velocity` to `isq::power` is. `isq::torque` to
    `isq::energy` stays `none`, and so does `isq::torque * isq::storage_capacity`, as
    _storage capacity_ has no equation.

    ```cpp
    static_assert(utility::explicitly_convertible(isq::torque * isq::angular_measure, isq::energy));
    static_assert(!utility::castable(isq::torque, isq::energy));
    static_assert(!utility::castable(isq::torque * isq::storage_capacity, isq::energy));
    ```

    Twins are an exception to this: their equation mentions the other tree, and still the
    equations don't always decide. A twin is a quantity defined as a quantity of another
    tree, of the same dimension, times or over a dimensionless remainder:
    `isq::angular_frequency` is `phase_angle * frequency`, and `isq::luminous_flux` is
    `luminous_intensity * solid_angular_measure`. We want a _frequency_ never to become an
    _angular frequency_ in one conversion with its number kept, because ω = 2π f, so
    `isq::frequency / isq::length` doesn't convert to
    `isq::angular_frequency / isq::width`. The problem is that the equation of _angular
    frequency_ reaches the tree of _frequency_.
    The conversion would expand the target, pair the two frequencies and gain the _angle_,
    and the number of a _frequency_ would become the number of an _angular frequency_. So
    a twin is checked against a remaining quantity of the tree it is defined over. If the
    twin's side still carries a strict kind of the remainder and the other side doesn't,
    the conversion is `none`. The check doesn't apply when the other side brings the
    _angle_, as `isq::angular_measure * isq::frequency` does, or when the twin's own side
    cancels it, as in `isq::phase_speed`, defined as
    `angular_frequency / angular_repetency`. It is checked once the common factors cancel
    and repeated after each expansion, so it
    also catches a named target defined over a twin, such as `isq::illuminance`, defined
    over `luminous_flux`. It works in both directions.

    ```cpp
    static_assert(!UnitOf<decltype(cd / m2), isq::illuminance>);
    static_assert(!utility::castable(isq::frequency / isq::length, isq::angular_frequency / isq::width));
    static_assert(!utility::castable(pow<2>(isq::frequency), pow<2>(isq::angular_frequency)));
    static_assert(utility::explicitly_convertible(isq::angular_measure * isq::frequency, isq::angular_frequency));
    static_assert(utility::implicitly_convertible(isq::frequency * isq::wavelength, isq::phase_speed));
    static_assert(!utility::castable(isq::illuminance, kind_of<isq::luminous_intensity / pow<2>(isq::length)>));
    ```

- **Self-cancel only against an empty side.** A side may self-cancel only once the other
    side is empty. Otherwise `isq::arc_length / isq::radius` to `isq::angular_measure`
    would cancel the source into a number before the equation is used.

- **Reduce the deepest factor.** When nothing else applies, the factor with the greatest
    depth is expanded. Ties go, in this order, to the source numerator, the source
    denominator, the target numerator, the target denominator. Within that list every
    factor of that depth is tried and the best rank is kept, so the names of the
    quantities never decide the result. The factor with the greatest depth is reduced
    first, so both sides meet at the most specific common equation.

    While siblings wait, the factor of the target with the least depth that has an
    equation is expanded instead, numerator first. We want the _angle_ of
    `kg * m² * rad / s` to reach the _angular velocity_ in
    `angular_velocity * moment_of_inertia * rotation`. The problem is that the deeper
    _moment of inertia_, defined over _angular velocity_, would expand first and cancel
    it, so the _angle_ would pair with the _rotation_ and the conversion would end in
    `none`. Expanding the shallowest factor first lets the factor that brings the tree in
    meet the waiting siblings before anything cancels it.

The process stops when both lists are the same: both empty, or the same product. Its rank
is the lowest rank of the operations taken, or `implicit` if no operation was needed,
lowered further by the kind boundary where it applies. It stops with `none` when a pair
ranks `none`, or when factors remain and no operation applies.


### The kind boundary

Step 3 takes the lowest rank of the operations made in step 2, and the kind boundary may
lower it. The boundary compares the strict kinds that the source and the target carry,
once their common factors have canceled and independently of the operations. Each side is
netted first, as the carried kinds in [Vocabulary](#vocabulary) are, so an _angle_ in the
numerator and one in the denominator of the same side cancel. The positive part and the
negative part of each kind's netted count on the two sides are then compared separately,
an absent kind counting as zero. If either part is larger on the source side, a kind is
lost. If either part is larger on the target side, one is gained. Four questions follow,
in this order, and the first one answered with yes decides.

```mermaid
flowchart TD
    rank([lowest operation rank]) --> both{1: a kind lost and an<br>unrelated one gained?}
    both -- yes --> r_no([none])
    both -- no --> next([question 2])
```

**A kind lost and an unrelated one gained** is `none`: one kind swapped for another is not
a conversion. A kind is not related to itself, so the same kind lost in one part and
gained in the other is `none` as well. The operations alone rank `isq::angular_measure` to
`inverse(isq::angular_measure)` as a cast between two numbers, and the boundary makes it
`none`:

```cpp
static_assert(!utility::castable(isq::angular_measure, inverse(isq::angular_measure)));
```

Two kinds are related when the quantity of one lies below a quantity that carries the
other: a strict-kind child of _angular velocity_ defined as `inverse(isq::duration)`
gains its own kind and lacks the _angle_ that its parent carries. The parent carries the
_angle_ in its numerator, so the child is related only to an _angle_ on the same side of
the fraction as its own kind, and `inverse(isq::duration * isq::angular_measure)` stays
`none`. A trade of related kinds goes on to the next questions, which rank it `explicit`
unless question 2 or 3 applies, for the two quantities, their squares and their products
alike (see [Special cases](#special-cases), case 8).

We want `rad * rad` and `deg * deg` to measure a _solid angle_, and a single _angle_ not
to be one. Both are strict kinds of the `dimensionless` tree, so by their positions they
pair as `none`. The library defines a _solid angle_ as `area / pow<2>(radius)`, and
`pow<2>(arc_length / radius)`, the square of an _angle_, reaches that equation
implicitly. So two declared kinds that define their own equations are compared through
those equations instead of by position, and they are related when one equation, raised
to its power, converts implicitly to the other and both have the same dimensions in
their numerators and in their denominators. `arc_length / radius` alone is a ratio of
lengths, not of areas, so a single _angle_ is not related to a _solid angle_, and neither
is the cube of an _angle_. A trade of kinds related this way goes on to the next
questions as well. It ends `explicit`, except for the kind of a unit whose kind's
equation reaches the other one implicitly, which measures it.

```cpp
static_assert(utility::explicitly_convertible(pow<2>(isq::angular_measure), isq::solid_angular_measure));
static_assert(!utility::implicitly_convertible(pow<2>(isq::angular_measure), isq::solid_angular_measure));
static_assert(UnitOf<decltype(rad * rad), isq::solid_angular_measure>);
static_assert(!utility::castable(isq::angular_measure, isq::solid_angular_measure));
static_assert(!UnitOf<decltype(rad), isq::solid_angular_measure>);
```

```mermaid
flowchart TD
    prev([question 1: no]) --> gain{2: from a kind,<br>a kind gained, and<br>the target doesn't reach<br>a source factor's tree?}
    gain -- yes --> r_no([none])
    gain -- no --> next([question 3])
```

**A kind gained by a kind source** is `none` when the target doesn't reach the tree of a
named factor of the source, either with a factor of that tree or through its equations.
The quantity specification of `1 * Hz` is `kind_of<isq::frequency>`, and `quantity<rad / s>`
gains an _angle_ and has no _frequency_ in it, so the conversion would reuse the numerical
value of a _frequency_ as that of an _angular frequency_, whose value is 2π times larger.
Multiplying the _frequency_ by `2 * π * rad` gives the _angular frequency_. The same rule
decides which units a quantity specification accepts, so `Hz` isn't a unit of
`isq::angular_measure / isq::time`. The quantity specification of `1 / s`,
`kind_of<inverse(isq::time)>`, reaches the tree of _time_ in
`isq::angular_measure / isq::time` and goes on to question 4. The kind factors of a source
that mixes kinds and typed quantities are held to this question as well, so
`kind_of<isq::frequency> * isq::mass` doesn't convert to
`isq::angular_measure / isq::time * isq::mass`. A source with no kind factor
isn't held to this question, as an equation in a definition may leave the tree of a factor
and gain a strict kind: `isq::photon_number`, a strict kind, is defined as
`isq::radiant_energy / isq::photon_energy`.

```cpp
static_assert(!utility::castable(kind_of<isq::frequency>, kind_of<isq::angular_measure / isq::time>));
static_assert(!utility::castable(kind_of<isq::frequency>, isq::angular_measure / isq::time));
static_assert(utility::explicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_measure / isq::time));
static_assert(!utility::castable(kind_of<isq::frequency> * isq::mass, isq::angular_measure / isq::time * isq::mass));
static_assert(utility::explicitly_convertible(isq::radiant_energy / isq::photon_energy, isq::photon_number));
```

```mermaid
flowchart TD
    prev([question 2: no]) --> loss{3: from a kind<br>into a kind, a kind<br>lost, and the source<br>doesn't reach a target<br>factor's tree?}
    loss -- yes --> r_no([none])
    loss -- no --> next([question 4])
```

**A kind lost between two kinds** is `none` when the source doesn't reach the tree of a
named factor of the target, so `rad / s` doesn't convert to `Hz`, and with `omega` in
`rad / s`, `omega / (2 * π * rad)` gives the _frequency_. A typed target names the
quantity that is meant, so a conversion to it goes on to question 4 and is `explicit`:
`quantity<isq::angular_momentum[kg * m2 / s]>(q)` with `q` in `kg m² rad / s`, or
`quantity<isq::torque[N * m]>(q)` with `q` in `N m / rad`. The quantity specifications of
`omega` and `isq::frequency` convert in the same way, but the units `rad / s` and `Hz`
measure no common quantity, so `quantity<isq::frequency[Hz]>(omega)` stays ill-formed. In
`one / s` the conversion compiles and keeps the number, as dropping the _angle_ does for
any _angle_, so `quantity<isq::frequency[one / s]>(omega)` and
`quantity<Hz>(quantity<one / s>(omega))` give a wrong _frequency_.

The library can't tell an _angle_ that counts cycles from one that doesn't, so a named
kind target is out of reach also where no 2π is involved:
`kind_of<isq::angular_measure * isq::length / isq::time>`, the quantity specification of
`rad * m / s`, doesn't convert to `kind_of<isq::speed>`. The unit `m / s`, whose quantity
specification is `kind_of<isq::length / isq::time>`, and the typed `isq::speed` take it
explicitly:

```cpp
static_assert(!utility::castable(kind_of<isq::angular_measure / isq::time>, kind_of<isq::frequency>));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure / isq::time>, isq::frequency));
static_assert(!utility::castable(kind_of<isq::angular_measure * isq::length / isq::time>, kind_of<isq::speed>));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure * isq::length / isq::time>, kind_of<isq::length / isq::time>));
static_assert(utility::explicitly_convertible(kind_of<isq::angular_measure * isq::length / isq::time>, isq::speed));
```

```mermaid
flowchart TD
    prev([question 3: no]) --> change{4: a kind lost,<br>or one gained by<br>a source that isn't<br>a kind, or a gained<br>kind the target names?}
    change -- yes --> expl([at most<br>explicit])
    change -- no --> keep([unchanged])
```

**Any other kind lost, or gained by a source that isn't a kind,** ranks the conversion at
best `explicit`: `1 / isq::angular_measure` to `dimensionless` loses a denominator
_angle_, and `isq::arc_length / isq::radius` to `isq::angular_measure` gains a numerator
one. `pow<3>(isq::angular_measure)` to `isq::angular_measure` loses two angles, and it
is `explicit` as well. A kind source (`kind_of<K>`, which has no position below `K` yet)
gains a kind without this cap. When a quantity converts and the target's kind tree root
names the strict kind (see [Kinds in equations](#kinds-in-equations)), the cap applies
again. This doesn't hold when the library checks which units a quantity specification
accepts.
`isq::angular_measure / isq::time` names the _angle_, so `1 / s` becomes it only
explicitly, while _angular frequency_ gets its _angle_ from its ISQ definition, and
`1 / s` becomes one implicitly:

```cpp
static_assert(!utility::implicitly_convertible(inverse(isq::angular_measure), dimensionless));
static_assert(!utility::implicitly_convertible(isq::arc_length / isq::radius, isq::angular_measure));
static_assert(utility::explicitly_convertible(isq::arc_length / isq::radius, isq::angular_measure));
static_assert(!utility::implicitly_convertible(pow<3>(isq::angular_measure), isq::angular_measure));
static_assert(utility::explicitly_convertible(pow<3>(isq::angular_measure), isq::angular_measure));
static_assert(!utility::implicitly_convertible(isq::angular_measure * isq::radius, isq::arc_length));
static_assert(utility::explicitly_convertible(isq::angular_measure * isq::radius, isq::arc_length));
static_assert(!utility::implicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_measure / isq::time));
static_assert(utility::implicitly_convertible(kind_of<inverse(isq::time)>, isq::angular_frequency));
static_assert(!utility::implicitly_convertible(isq::angular_displacement / isq::duration / isq::frequency, dimensionless));
static_assert(utility::implicitly_convertible(isq::angular_displacement / isq::duration / isq::frequency, isq::angular_measure));
```

An _angular displacement_ per _duration_ divided by a _frequency_ is 2π rad, an _angle_.
To `dimensionless` the _angle_ is lost, so the conversion is `explicit`. To
`isq::angular_measure` both sides carry the _angle_ once, so nothing is lost and the
rank of the operations stands.


### Worked examples

Each diagram below follows one conversion through the procedure. A box shows what is left
to convert, an arrow is one operation with its rank, and the conversion gets the lowest
rank of its arrows. When the kind boundary applies, it is the last arrow, and it can only
lower the result.

??? example "`isq::width * isq::height` → `isq::area`: `implicit`"

    ```mermaid
    flowchart TD
        A["width · height → area"]
        B["width · height → length²"]
        C["height → length"]
        D["<b>implicit</b>"]
        A -->|"expand area (target, defines its equation): <b>implicit</b>"| B
        B -->|"pair width with length (upcast): <b>implicit</b>"| C
        C -->|"pair height with length (upcast): <b>implicit</b>"| D
    ```

    ```cpp
    // snippet-continues
    static_assert(utility::implicitly_convertible(isq::width * isq::height, isq::area));
    ```

??? example "`isq::area` → `isq::width * isq::height`: `explicit`"

    ```mermaid
    flowchart TD
        A["area → width · height"]
        B["length² → width · height"]
        C["length → height"]
        D["<b>explicit</b>"]
        A -->|"expand area (source): <b>implicit</b>"| B
        B -->|"pair length with width (downcast): <b>explicit</b>"| C
        C -->|"pair length with height (downcast): <b>explicit</b>"| D
    ```

    ```cpp
    // snippet-continues
    static_assert(!utility::implicitly_convertible(isq::area, isq::width * isq::height));
    static_assert(utility::explicitly_convertible(isq::area, isq::width * isq::height));
    ```

??? example "`inverse(isq::time)` → `isq::frequency`: `explicit`"

    `isq::time` is an alias of `isq::duration`.

    ```mermaid
    flowchart TD
        A["1 / time → frequency"]
        B["1 / time → 1 / period_duration"]
        C["<b>explicit</b>"]
        A -->|"expand frequency (target, defines its equation): <b>implicit</b>"| B
        B -->|"pair time with period_duration (downcast): <b>explicit</b>"| C
    ```

    ```cpp
    // snippet-continues
    static_assert(!utility::implicitly_convertible(inverse(isq::time), isq::frequency));
    static_assert(utility::explicitly_convertible(inverse(isq::time), isq::frequency));
    ```

??? example "`isq::frequency` → `inverse(isq::time)`: `implicit`"

    ```mermaid
    flowchart TD
        A["frequency → 1 / time"]
        B["1 / period_duration → 1 / time"]
        C["<b>implicit</b>"]
        A -->|"expand frequency (source): <b>implicit</b>"| B
        B -->|"pair period_duration with time (upcast): <b>implicit</b>"| C
    ```

    ```cpp
    // snippet-continues
    static_assert(utility::implicitly_convertible(isq::frequency, inverse(isq::time)));
    ```

??? example "`width / duration` → `special_speed`: `explicit`"

    An expansion on the target side isn't always `implicit`. With the names from the
    vocabulary section, _speed_ defines `length / duration`, so every _length_ per
    _duration_ is a _speed_ and converts to it implicitly. `special_speed` only inherits
    that equation, and not every _speed_ is a _special speed_. The equation alone can't
    make a _special speed_ implicitly, so expanding `special_speed` on the target side
    ranks `explicit`, like the downcast from _speed_.

    ```mermaid
    flowchart TD
        A["width / duration → special_speed"]
        B["width / duration → length / duration"]
        C["width → length"]
        D["<b>explicit</b>"]
        A -->|"expand special_speed (target, inherits the equation of speed): <b>explicit</b>"| B
        B -->|"pair duration with duration (same quantity): <b>implicit</b>"| C
        C -->|"pair width with length (upcast): <b>implicit</b>"| D
    ```

    The same conversion to `speed` is `implicit`, because _speed_ defines its equation:

    ```cpp
    // snippet-after: hierarchy
    static_assert(!utility::implicitly_convertible(width / duration, special_speed));
    static_assert(utility::explicitly_convertible(width / duration, special_speed));
    static_assert(utility::implicitly_convertible(width / duration, speed));
    ```

??? example "`inverse(isq::repetency)` → `isq::height`: `cast`"

    _Repetency_ is defined as `inverse(wavelength)`, and _wavelength_ and _height_ are
    different branches of the tree of _length_:

    ```mermaid
    flowchart TD
        A["1 / repetency → height"]
        B["wavelength → height"]
        C["<b>cast</b>"]
        A -->|"expand repetency (source): <b>implicit</b>"| B
        B -->|"pair wavelength with height (different branches): <b>cast</b>"| C
    ```

    ```cpp
    static_assert(utility::castable(inverse(isq::repetency), isq::height));
    static_assert(!utility::explicitly_convertible(inverse(isq::repetency), isq::height));
    ```

    Flattening both sides to `length` would have ranked this `explicit` and treated a
    _wavelength_ as a _height_.

??? example "`isq::angular_velocity * isq::radius / isq::speed` → `dimensionless`: `explicit`"

    In ISQ `angular_velocity` is `angular_displacement / duration`, and
    `angular_displacement` is an alias of `rotational_displacement`, which restates the
    equation `path_length / radius` of _angular measure_. Every operation is `implicit`,
    but the source carries _angular measure_ and the target carries nothing, so the kind
    boundary makes the conversion `explicit`:

    ```mermaid
    flowchart TD
        A["angular_velocity · radius / speed → dimensionless"]
        B["rotational_displacement · radius / (duration · speed) → dimensionless"]
        C["path_length / (duration · speed) → dimensionless"]
        D["path_length / length → dimensionless"]
        E["nothing left"]
        F["<b>explicit</b>"]
        A -->|"expand angular_velocity (source): <b>implicit</b>"| B
        B -->|"expand rotational_displacement (source): <b>implicit</b>, the two radius factors cancel, the source leaves the kind angular_measure, noted for the kind boundary"| C
        C -->|"expand speed (source): <b>implicit</b>, the two duration factors cancel"| D
        D -->|"self-cancel path_length against length (source): <b>implicit</b>"| E
        E -->|"kind boundary: the source left the kind angular_measure: <b>explicit</b>"| F
    ```

    ```cpp
    static_assert(!utility::implicitly_convertible(isq::angular_velocity * isq::radius / isq::speed, dimensionless));
    static_assert(utility::explicitly_convertible(isq::angular_velocity * isq::radius / isq::speed, dimensionless));
    ```

??? example "The same divided by `isq::angular_measure`: `implicit`"

    The source carries the _angle_ once in the numerator and once in the denominator, so
    the carried kinds balance:

    ```mermaid
    flowchart TD
        A["angular_velocity · radius / (angular_measure · speed) → dimensionless"]
        B["rotational_displacement · radius / (duration · angular_measure · speed) → dimensionless"]
        C["radius / (duration · speed) → dimensionless"]
        D["radius / length → dimensionless"]
        E["nothing left"]
        F["<b>implicit</b>"]
        A -->|"expand angular_velocity (source): <b>implicit</b>"| B
        B -->|"self-cancel rotational_displacement against angular_measure (source): <b>implicit</b>, the numerator and the denominator both leave the kind angular_measure, both noted for the kind boundary"| C
        C -->|"expand speed (source): <b>implicit</b>, the two duration factors cancel"| D
        D -->|"self-cancel radius against length (source): <b>implicit</b>"| E
        E -->|"kind boundary: the source carries angular_measure in its numerator and its denominator, which cancel, so no kind is lost: <b>implicit</b>"| F
    ```

    ```cpp
    static_assert(utility::implicitly_convertible(isq::angular_velocity * isq::radius / isq::angular_measure / isq::speed,
                                         dimensionless));
    ```


## Consequences

- A factor common to both sides doesn't change how they relate: `A * X` to `B * X` is
    decided exactly as `A` to `B`, as long as no factor of `X` cancels against `A` or `B`
    (`isq::height / isq::width * isq::width` is just `isq::height`). Pairing comes before
    the equations, so if `isq::energy` converts to `isq::kinetic_energy` only explicitly,
    so does `isq::energy * isq::time / isq::period_duration` to `isq::kinetic_energy`.
- Pairing first makes reciprocal ratios of plain quantities castable:
    `isq::height / isq::width` to `isq::width / isq::height` is `cast`. A strict kind is
    different: it behaves much like a dimension, and like a dimension it doesn't convert
    to its inverse, so `isq::angular_measure` to `inverse(isq::angular_measure)` is
    `none`.
- A strict kind is a boundary in both directions. `isq::angular_measure` to
    `isq::arc_length / isq::radius` is explicit, and so is the reverse, however the
    equation is rearranged: `quantity<isq::arc_length[m]>(angle * r)`,
    `isq::angular_measure(s / r)`. The same holds for strict kinds with a dimension,
    such as a user's _fluid head_ under _height_: convert it with `isq::height(h)` before
    using it in a formula.
- Under plain `isq`, ISQ defines _torque_ and _angular momentum_ without an _angle_ but
    _angular velocity_ with one, so `isq::torque * isq::angular_velocity` to `isq::power`
    and `isq::moment_of_inertia * pow<2>(isq::angular_velocity)` to `isq::kinetic_energy`
    are explicit. The explicit conversion also has to name a unit without the _angle_,
    because the call operator and `quantity_cast` accept only a unit of the target's kind,
    and `rad / s` carries the _angle_:

    ```cpp
    // snippet-setup: quantity torque = isq::torque(10.0 * N * m);
    // snippet-setup: quantity omega = isq::angular_velocity(2.0 * rad / s);
    // snippet-setup: quantity inertia = isq::moment_of_inertia(3.0 * kg * m2);
    quantity power = quantity<isq::power[W]>(torque * omega);
    quantity energy = quantity<isq::kinetic_energy[J]>(inertia * pow<2>(omega));
    ```

    !!! tip

        The `isq_angle` system defines _torque_ with the _angle_, so there the _angle_
        cancels and both conversions stay implicit, provided the quantities use the
        `angular` units. See [Strong Angular System](../systems/strong_angular_system.md).

- A kind converts into a strict kind of its tree only explicitly.
    `quantity<isq::angular_measure[rad]> angle = 3 * m / (2 * m);` doesn't compile, since
    `3 * m / (2 * m)` is a kind of _dimensionless_ and _angular measure_ is a kind of its
    own. `isq::angular_measure(3 * m / (2 * m))` says that the ratio is an _angle_.
- A named quantity is implicitly convertible from its own equation, but not from a more
    generic one. `isq::length / isq::time` converts implicitly to _speed_, and
    `inverse(isq::period_duration)` to _frequency_, while `inverse(isq::time)` converts to
    _frequency_ only explicitly. Two exceptions. A strict kind is gained implicitly only
    from a source kind and only when the target's kind tree root doesn't name it. A source
    kind `kind_of<K>` converts implicitly to anything of the kind `K` that keeps the kinds
    `K` carries, so `1 / (2 * s)`, a kind of `inverse(isq::time)`, converts to _frequency_
    implicitly.


## Special cases

The cases below are not obvious from the rules above.

1. **An upcast between two named quantities consults the kind boundary.**
    `isq::phase_coefficient` is a child of `isq::propagation_coefficient`, and its equation
    `phase_angle / path_length` carries an _angle_ that the parent doesn't. The upcast is
    `explicit`. With the tree rule alone it would be `implicit`, and
    `isq::propagation_coefficient * isq::path_length` to `dimensionless` is `implicit` too,
    so two implicit steps would shed a strict kind that the single step
    `isq::phase_coefficient * isq::path_length` to `dimensionless` may shed only explicitly.
    The same rule makes the ISQ information quantities that carry _storage capacity_
    through _transfer rate_, such as `isq::period_of_binary_digits`, upcast to _duration_
    only explicitly, as an _angle_ does:

    ```cpp
    static_assert(!utility::implicitly_convertible(isq::phase_coefficient, isq::propagation_coefficient));
    static_assert(utility::explicitly_convertible(isq::phase_coefficient, isq::propagation_coefficient));
    static_assert(!utility::implicitly_convertible(isq::phase_coefficient * isq::path_length, dimensionless));
    static_assert(!utility::implicitly_convertible(isq::phase_coefficient * isq::mass,
                                                   isq::propagation_coefficient * isq::mass));
    ```

2. **`dimensionless` is a named quantity.** Its equation is the empty product, so its depth
    is 1, not 0. Between a named quantity and `dimensionless` the tree rule decides before
    any factor cancels. Only when the equation rule runs is it the empty list of factors,
    because it is the identity of a product:

    ```cpp
    static_assert(utility::implicitly_convertible(isq::rotation, dimensionless));
    static_assert(!utility::implicitly_convertible(isq::angular_measure, dimensionless));
    static_assert(utility::explicitly_convertible(isq::angular_measure, dimensionless));
    ```

3. **`pow<N>(Q)` is not a single named quantity.** Only a named quantity with exponent 1 goes
    to the tree rule or the kind rules. `pow<2>(A)` to `pow<2>(B)` goes through the equation
    rule, so its verdict comes from the operations and the kind boundary, not from the tree
    rule. The squared pair of _phase coefficient_ and _propagation coefficient_ stays
    `explicit` like the bare one:

    ```cpp
    static_assert(!utility::implicitly_convertible(pow<2>(isq::phase_coefficient),
                                                   pow<2>(isq::propagation_coefficient)));
    ```

4. **A kind of a derived quantity runs the equation rule.** `kind_of<K>` with a derived `K`
    runs the equation rule on `K`, with the source known to be a kind. The factors that the
    equations bring in are kinds too, of their kind roots, except a plain number of the
    `dimensionless` tree, which stays what it is, so a downcast from any of them
    within its kind ranks `implicit` and dropping a strict kind stays `explicit`. The
    _wavelength_ inside `isq::repetency` meets `isq::height` as a _length_, while the typed
    quotient meets it as a sibling:

    ```cpp
    static_assert(utility::implicitly_convertible(kind_of<inverse(isq::repetency)>, isq::height));
    static_assert(utility::castable(inverse(isq::repetency), isq::height));
    static_assert(!utility::explicitly_convertible(inverse(isq::repetency), isq::height));
    ```

5. **`none` without "nothing in common".** `isq::angular_measure` to
    `inverse(isq::angular_measure)` and `isq::angular_measure` to
    `isq::solid_angular_measure` are `none` by design. A strict kind doesn't convert to
    its inverse, and an _angle_ reaches a _solid angle_ only when squared:

    ```cpp
    static_assert(!utility::castable(isq::angular_measure, inverse(isq::angular_measure)));
    static_assert(!utility::castable(isq::angular_measure, isq::solid_angular_measure));
    ```

6. **A kind passes the character check.** A kind admits every character, so
    `kind_of<isq::length / isq::time>` converts implicitly to the vector `isq::velocity`,
    and `kind_of<isq::acceleration * isq::time>`, whose _acceleration_ is defined over the
    vector _velocity_, implicitly to a scalar child of _speed_:

    ```cpp
    inline constexpr struct special_speed : quantity_spec<isq::speed> {} special_speed;

    static_assert(utility::implicitly_convertible(kind_of<isq::length / isq::time>, isq::velocity));
    static_assert(utility::implicitly_convertible(kind_of<isq::acceleration * isq::time>, special_speed));
    ```

7. **The kind boundary nets within a side first.** Each kind's numerator count is netted
    against its denominator count on the same side before the two sides are compared, so
    `isq::angular_displacement / isq::duration * isq::radius / isq::angular_measure / isq::speed`
    to `dimensionless` loses nothing and is `implicit`:

    ```cpp
    static_assert(utility::implicitly_convertible(isq::angular_displacement / isq::duration * isq::radius /
                                                    isq::angular_measure / isq::speed,
                                                  dimensionless));
    ```

8. **The kind boundary caps every verdict of the tree rule and of the kind rules.** The
    tree rule doesn't look at equations. Without the boundary, a kind of _angular
    velocity_ would reach a child defined without the _angle_ implicitly, and two siblings
    that each carry a strict kind the other lacks would be `cast` while their squares,
    decided by the equation rule, are `none`. A strict-kind child defined as
    `inverse(isq::duration)` under _angular velocity_ gains its own kind and lacks the
    _angle_. The two kinds are related, as the child lies below the quantity that carries
    the _angle_, so the child converts to its parent and from it only explicitly, squared
    or in a product as well, and `quantity_cast` between them, in a unit both accept,
    keeps compiling. An ancestor and its descendant convert at least explicitly also
    when the kinds they trade are unrelated, which only a quantity further down a branch
    can bring in through its own equation, and then only the bare pair does. Both
    children are declared vectors, as the scalar equation `inverse(isq::duration)` would
    make them scalars, which don't convert to the vector _angular velocity_ at all:

    ```cpp
    inline constexpr struct turn_rate :
      quantity_spec<isq::angular_velocity, inverse(isq::duration), quantity_tensor_order::vector> {} turn_rate;
    inline constexpr struct turn_rate_kind :
      quantity_spec<isq::angular_velocity, inverse(isq::duration), strict_kind, quantity_tensor_order::vector> {} turn_rate_kind;
    inline constexpr struct angled_ratio :
      quantity_spec<dimensionless, isq::angular_measure * isq::length / isq::width> {} angled_ratio;
    inline constexpr struct solid_angled_ratio :
      quantity_spec<dimensionless, isq::solid_angular_measure * isq::length / isq::width> {} solid_angled_ratio;

    static_assert(!utility::implicitly_convertible(kind_of<isq::angular_velocity>, turn_rate));
    static_assert(utility::explicitly_convertible(kind_of<isq::angular_velocity>, turn_rate));
    static_assert(!utility::castable(angled_ratio, solid_angled_ratio));
    static_assert(!utility::castable(pow<2>(angled_ratio), pow<2>(solid_angled_ratio)));
    static_assert(utility::explicitly_convertible(turn_rate_kind, isq::angular_velocity));
    static_assert(!utility::implicitly_convertible(turn_rate_kind, isq::angular_velocity));
    static_assert(utility::explicitly_convertible(isq::angular_velocity, turn_rate_kind));
    static_assert(utility::explicitly_convertible(pow<2>(turn_rate_kind), pow<2>(isq::angular_velocity)));
    static_assert(utility::explicitly_convertible(turn_rate_kind / isq::length, isq::angular_velocity / isq::width));
    ```
