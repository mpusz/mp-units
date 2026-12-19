# Systems of Quantities

Most physical units libraries focus on modeling one or more
[systems of units](../../reference/glossary.md#system-of-units). However an equally (or more)
important abstraction is the
[system of quantities](../../reference/glossary.md#system-of-quantities).

!!! info

    **mp-units** is likely the first Open Source library (in any language) that models the
    [ISQ](../../reference/glossary.md#isq) with the full ISO 80000 definition set. Feedback
    is welcome.


## Dimension is not enough to describe a quantity

Most libraries understand dimensions, yet a dimension alone does not fully describe a
quantity. Consider:

```cpp
// snippet-template: none (not this library: a hypothetical dimension-only interface where `area` and `length` are types)
class Box {
  area base_;
  length height_;
public:
  Box(length l, length w, length h) : base_(l * w), height_(h) {}
  // ...
};

Box my_box(2 * m, 3 * m, 1 * m);
```

This interface is ambiguous. Many strongly typed libraries cannot do better :woozy_face:

Another common question: how to differentiate _work_ and _torque_? They share a dimension
yet differ semantically.

A similar issue is related to figuring out what should be the result of:

```cpp
auto res = 1 * Hz + 1 * Bq + 1 * Bd;  // ❌
```

where:

- `Hz` (hertz) - unit of _frequency_
- `Bq` (becquerel) - unit of _activity_
- `Bd` (baud) - unit of _modulation rate_

All have the same dimension $\mathsf{T}^{-1}$, but adding or comparing them is meaningless.

Consider _fuel consumption_ (fuel _volume_ divided by _distance_, e.g. `6.7 l/km`) vs an _area_.
Both have dimension $\mathsf{L}^{2}$ yet adding them is nonsensical and should fail.

!!! important

    More than one quantity may be defined for the same dimension:

    - quantities of **different kinds** (e.g. _frequency_, _modulation rate_, _activity_, ...)
    - quantities of **the same kind** (e.g. _length_, _width_, _altitude_, _distance_, _radius_,
      _wavelength_, _position vector_, ...)

These issues require proper modeling of a
[system of quantities](../../reference/glossary.md#system-of-quantities).


## Quantities of the same kind

!!! quote "ISO 80000-1"

    - Quantities may be grouped together into categories of quantities that are
      **mutually comparable**
    - Mutually comparable quantities are called **quantities of the same kind**
    - Two or more quantities **cannot be added or subtracted unless they belong to the same category
      of mutually comparable quantities**
    - Quantities of the **same kind** within a given system of quantities **have the same quantity
      dimension**
    - Quantities of the **same dimension are not necessarily of the same kind**

ISO 80000 answers the earlier questions: two quantities cannot be added, subtracted, or
compared unless they are of the same [kind](../../reference/glossary.md#kind). Thus
_frequency_, _activity_, and _modulation rate_ are incompatible.


## System of quantities is not only about kinds

ISO 80000 specifies hundreds of quantities in many kinds; kinds often contain multiple
quantities forming a hierarchy.

For example, here are all quantities of the kind _length_ provided in the ISO 80000:

```mermaid
flowchart TD
    length["<b>length</b><br>[m]"]
    length --- width["<b>width</b> | <b>breadth</b>"]
    length --- altitude["<b>altitude</b>†"]
    length --- depth["<b>depth</b>†"]
    altitude --- height["<b>height</b>"]
    altitude <-. opposite .-> depth
    width --- thickness["<b>thickness</b>"]
    width --- diameter["<b>diameter</b>"]
    width --- radius["<b>radius</b>"]
    length --- path_length["<b>path_length</b>"]
    path_length --- distance["<b>distance</b>"]
    distance --- radial_distance["<b>radial_distance</b>"]
    length --- wavelength["<b>wavelength</b>"]
    length --- displacement["<b>displacement</b><br>{vector}"]
    displacement --- position_vector["<b>position_vector</b>"]
    radius --- radius_of_curvature["<b>radius_of_curvature</b>"]
```

!!! note

    † ISO 80000-3 (item 3-1.3) defines _height_, _depth_, and _altitude_ as one quantity.
    The library tells them apart: _altitude_ and _depth_ are signed vertical coordinates,
    opposite to each other, and _height_ is a non-negative _altitude_.

Each quantity above expresses some kind of _length_ and can be measured with `si::metre`.
Each has different semantics and sometimes a distinct representation (e.g. `position_vector`
and `displacement` are vector quantities).

The hierarchy guides valid arithmetic and conversion rules for quantities of the same kind.


## Defining quantities

All quantity information resides in [`quantity_spec`][mp_units::quantity_spec]. To define
a quantity inherit a strong type from a suitable instantiation.

!!! tip

    Quantity specification definitions benefit from an
    [explicit object parameter](https://en.cppreference.com/w/cpp/language/member_functions#Explicit_object_parameter)
    added in C++23 to remove the need for CRTP idiom, which significantly simplifies the code.
    However, as C++23 is far from being mainstream today,
    a [portability macro `QUANTITY_SPEC()`](../../how_to_guides/integration/wide_compatibility.md#QUANTITY_SPEC)
    is provided and used consistently through the library to allow the code to compile with C++20
    compilers, thanks to the CRTP usage under the hood.

    See more in the
    [C++ compiler support](../../getting_started/cpp_compiler_support.md#explicit-this-parameter)
    chapter.

    *[CRTP]: Curiously Recurring Template Parameter

For example, here is how the above quantity kind tree can be modeled in the library:

=== "C++23"

    ```cpp
    // snippet-template: scoped
    inline constexpr struct length : quantity_spec<dim_length, non_negative> {} length;
    inline constexpr struct width : quantity_spec<length> {} width;
    inline constexpr auto breadth = width;
    inline constexpr struct altitude : quantity_spec<length, possibly_negative> {} altitude;
    inline constexpr struct depth : quantity_spec<length, possibly_negative, opposite_of<altitude>> {} depth;
    inline constexpr struct height : quantity_spec<altitude, non_negative> {} height;
    inline constexpr struct thickness : quantity_spec<width> {} thickness;
    inline constexpr struct diameter : quantity_spec<width> {} diameter;
    inline constexpr struct radius : quantity_spec<width> {} radius;
    inline constexpr struct radius_of_curvature : quantity_spec<radius> {} radius_of_curvature;
    inline constexpr struct path_length : quantity_spec<length> {} path_length;
    inline constexpr auto arc_length = path_length;
    inline constexpr struct distance : quantity_spec<path_length> {} distance;
    inline constexpr struct radial_distance : quantity_spec<distance> {} radial_distance;
    inline constexpr struct wavelength : quantity_spec<length> {} wavelength;
    inline constexpr struct displacement : quantity_spec<length, quantity_tensor_order::vector> {} displacement;
    inline constexpr struct position_vector : quantity_spec<displacement> {} position_vector;
    ```

=== "C++20"

    ```cpp
    // snippet-template: scoped
    // snippet-std: 20
    inline constexpr struct length : quantity_spec<length, dim_length, non_negative> {} length;
    inline constexpr struct width : quantity_spec<width, length> {} width;
    inline constexpr auto breadth = width;
    inline constexpr struct altitude : quantity_spec<altitude, length, possibly_negative> {} altitude;
    inline constexpr struct depth : quantity_spec<depth, length, possibly_negative, opposite_of<altitude>> {} depth;
    inline constexpr struct height : quantity_spec<height, altitude, non_negative> {} height;
    inline constexpr struct thickness : quantity_spec<thickness, width> {} thickness;
    inline constexpr struct diameter : quantity_spec<diameter, width> {} diameter;
    inline constexpr struct radius : quantity_spec<radius, width> {} radius;
    inline constexpr struct radius_of_curvature : quantity_spec<radius_of_curvature, radius> {} radius_of_curvature;
    inline constexpr struct path_length : quantity_spec<path_length, length> {} path_length;
    inline constexpr auto arc_length = path_length;
    inline constexpr struct distance : quantity_spec<distance, path_length> {} distance;
    inline constexpr struct radial_distance : quantity_spec<radial_distance, distance> {} radial_distance;
    inline constexpr struct wavelength : quantity_spec<wavelength, length> {} wavelength;
    inline constexpr struct displacement : quantity_spec<displacement, length, quantity_tensor_order::vector> {} displacement;
    inline constexpr struct position_vector : quantity_spec<position_vector, displacement> {} position_vector;
    ```

=== "Portable"

    ```cpp
    // snippet-template: scoped
    QUANTITY_SPEC(length, dim_length, non_negative);
    QUANTITY_SPEC(width, length);
    inline constexpr auto breadth = width;
    QUANTITY_SPEC(altitude, length, possibly_negative);
    QUANTITY_SPEC(depth, length, possibly_negative, opposite_of<altitude>);
    QUANTITY_SPEC(height, altitude, non_negative);
    QUANTITY_SPEC(thickness, width);
    QUANTITY_SPEC(diameter, width);
    QUANTITY_SPEC(radius, width);
    QUANTITY_SPEC(radius_of_curvature, radius);
    QUANTITY_SPEC(path_length, length);
    inline constexpr auto arc_length = path_length;
    QUANTITY_SPEC(distance, path_length);
    QUANTITY_SPEC(radial_distance, distance);
    QUANTITY_SPEC(wavelength, length);
    QUANTITY_SPEC(displacement, length, quantity_tensor_order::vector);
    QUANTITY_SPEC(position_vector, displacement);
    ```

!!! note

    More information on how to define a system of quantities can be found in the
    ["International System of Quantities (ISQ)"](../systems/isq.md) chapter.


## Comparing, adding, and subtracting quantities

ISO 80000 states that _width_ and _height_ are quantities of the same kind; therefore they:

- are mutually comparable,
- can be added and subtracted.

If we take the above for granted, the only reasonable result of `1 * width + 1 * height` is
`2 * length`, where the result of `length` is known as a **common quantity** type.
A result of such an equation is always the first common node in a hierarchy tree of the same
kind (the full rules, including derived quantities and kinds, are in
[Common Quantities and Units](../advanced_topics/common_quantities_and_units.md)). For example:

```cpp
static_assert((isq::width(1 * m) + isq::height(1 * m)).quantity_spec == isq::length);
static_assert((isq::thickness(1 * m) + isq::radius(1 * m)).quantity_spec == isq::width);
static_assert((isq::distance(1 * m) + isq::path_length(1 * m)).quantity_spec == isq::path_length);
```


## Converting between quantities

Based on the same hierarchy of quantities of kind _length_, we can define quantity
conversion rules.

!!! note

    This section shows the four outcomes on one hierarchy. The complete rules, including
    quantity equations and quantity kinds, are described in
    [Quantity Specification Conversions](../advanced_topics/quantity_spec_conversions.md).

1. **Implicit conversions**

    - every _width_ is a _length_
    - every _radius_ is a _width_

    ```cpp
    static_assert(utility::implicitly_convertible(isq::width, isq::length));
    static_assert(utility::implicitly_convertible(isq::radius, isq::width));
    static_assert(utility::implicitly_convertible(isq::radius, isq::length));
    ```

    Implicit conversions are allowed on copy-initialization:

    ```cpp
    void foo(quantity<isq::length[m]> q);
    ```

    ```cpp
    // snippet-continues
    quantity<isq::width[m]> q1 = 42 * m;
    quantity<isq::length[m]> q2 = q1;  // implicit quantity conversion
    foo(q1);                           // implicit quantity conversion
    ```

2. **Explicit conversions**

    - not every _length_ is a _width_
    - not every _width_ is a _radius_

    ```cpp
    static_assert(!utility::implicitly_convertible(isq::length, isq::width));
    static_assert(!utility::implicitly_convertible(isq::width, isq::radius));
    static_assert(!utility::implicitly_convertible(isq::length, isq::radius));
    static_assert(utility::explicitly_convertible(isq::length, isq::width));
    static_assert(utility::explicitly_convertible(isq::width, isq::radius));
    static_assert(utility::explicitly_convertible(isq::length, isq::radius));
    ```

    Explicit conversions are forced by passing the quantity to a call operator of a `quantity_spec`
    type or by calling `quantity`'s explicit constructor:

    ```cpp
    void foo(quantity<isq::height[m]> q);
    ```

    ```cpp
    // snippet-continues
    quantity<isq::length[m]> q1 = 42 * m;
    quantity<isq::height[m]> q2 = isq::height(q1);  // explicit quantity conversion
    quantity<isq::height[m]> q3(q1);                // direct initialization
    foo(isq::height(q1));                           // explicit quantity conversion
    ```

3. **Explicit casts**

    - _height_ is not a _width_
    - both _height_ and _width_ are quantities of kind _length_

    ```cpp
    static_assert(!utility::implicitly_convertible(isq::height, isq::width));
    static_assert(!utility::explicitly_convertible(isq::height, isq::width));
    static_assert(utility::castable(isq::height, isq::width));
    ```

    Explicit casts are forced with a dedicated
    [`quantity_cast`][mp_units::quantity_cast] function:

    ```cpp
    void foo(quantity<isq::height[m]> q);
    ```

    ```cpp
    // snippet-continues
    quantity<isq::width[m]> q1 = 42 * m;
    quantity<isq::height[m]> q2 = quantity_cast<isq::height>(q1);  // explicit quantity cast
    foo(quantity_cast<isq::height>(q1));                           // explicit quantity cast
    ```

4. **No conversion**

    - _time_ has nothing in common with _length_

    ```cpp
    static_assert(!utility::implicitly_convertible(isq::duration, isq::length));
    static_assert(!utility::explicitly_convertible(isq::duration, isq::length));
    static_assert(!utility::castable(isq::duration, isq::length));
    ```

    Even the explicit casts will not force such a conversion:

    ```cpp
    void foo(quantity<isq::length[m]>);
    ```

    ```cpp
    // snippet-continues
    quantity<isq::length[m]> q1 = 42 * s;    // ❌
    foo(quantity_cast<isq::length>(42 * s)); // ❌
    ```


## Hierarchies of derived quantities

Derived quantity equations often do not automatically form a hierarchy tree. This is why it
is sometimes not obvious what such a tree should look like. Also, ISO explicitly states:

!!! quote "ISO/IEC Guide 99"

    The division of ‘quantity’ according to ‘kind of quantity’ is, to some extent, arbitrary.

The below presents some arbitrary hierarchy of derived quantities of kind _energy_:

```mermaid
flowchart TD
    energy["<b>energy</b><br><i>(mass * length<sup>2</sup> / time<sup>2</sup>)</i><br>[J]"]
    energy --- signal_energy_per_binary_digit["<b>signal_energy_per_binary_digit</b><br><i>(carrier_power * period_of_binary_digits)</i>"]
    energy --- mechanical_work["<b>mechanical_work</b><br><i>(force * displacement)</i>"]
    mechanical_work --- mechanical_energy["<b>mechanical_energy</b><br><i>(mass * length<sup>2</sup> / time<sup>2</sup>)</i>"]
    mechanical_energy --- potential_energy["<b>potential_energy</b>"]
    potential_energy --- gravitational_potential_energy["<b>gravitational_potential_energy</b><br><i>(mass * acceleration_of_free_fall * height)</i>"]
    potential_energy --- elastic_potential_energy["<b>elastic_potential_energy</b><br><i>(spring_constant * amount_of_compression<sup>2</sup>)</i>"]
    mechanical_energy --- kinetic_energy["<b>kinetic_energy</b><br><i>(mass * speed<sup>2</sup>)</i>"]
    energy --- radiant_energy["<b>radiant_energy</b>"]
    energy --- internal_energy["<b>internal_energy</b> | <b>thermodynamic_energy</b>"]
    internal_energy --- Helmholtz_energy["<b>Helmholtz_energy</b> | <b>Helmholtz_function</b>"]
    internal_energy --- enthalpy["<b>enthalpy</b>"]
    enthalpy --- Gibbs_energy["<b>Gibbs_energy</b> | <b>Gibbs_function</b>"]
    internal_energy --- heat["<b>heat</b> | <b>amount_of_heat</b>"]
    heat --- latent_heat["<b>latent_heat</b>"]
    energy --- active_energy["<b>active_energy</b><br><i>(instantaneous_power * time)</i>"]
```

Notice, that even though all of those quantities have the same dimension and can be expressed
in the same units, they have different [quantity equations](../../reference/glossary.md#quantity-equation)
that can be used to create them implicitly:

- _energy_ is the most generic one and thus can be created from base quantities of _mass_,
  _length_, and _time_. As those are also the roots of quantities of their kinds and all other
  quantities from their trees are implicitly convertible to them (we agreed on that "every
  _width_ is a _length_" already), it means that an _energy_ can be implicitly constructed
  from any quantity of _mass_, _length_, and _time_:

    ```cpp
    static_assert(utility::implicitly_convertible(isq::mass * pow<2>(isq::length) / pow<2>(isq::duration), isq::energy));
    static_assert(utility::implicitly_convertible(isq::mass * pow<2>(isq::height) / pow<2>(isq::duration), isq::energy));
    ```

- _potential energy_ is a more "specialized" quantity than _energy_ (not every _energy_ is
  a _potential energy_). It is why an explicit conversion is needed to convert from either
  _energy_ or the results of its [quantity equation](../../reference/glossary.md#quantity-equation):

    ```cpp
    static_assert(!utility::implicitly_convertible(isq::energy, isq::potential_energy));
    static_assert(utility::explicitly_convertible(isq::energy, isq::potential_energy));
    static_assert(!utility::implicitly_convertible(isq::mass * pow<2>(isq::length) / pow<2>(isq::duration),
                                          isq::potential_energy));
    static_assert(utility::explicitly_convertible(isq::mass * pow<2>(isq::length) / pow<2>(isq::duration),
                                         isq::potential_energy));
    ```

- _gravitational potential energy_ is not only even more specialized one but additionally,
  it is special in a way that it provides its own "constrained"
  [quantity equation](../../reference/glossary.md#quantity-equation). Maybe not every
  `mass * pow<2>(length) / pow<2>(time)` is a _gravitational potential energy_, but every
  `mass * acceleration_of_free_fall * height` is.

    ```cpp
    // snippet-setup: inline constexpr struct gravitational_potential_energy :
        // snippet-setup: quantity_spec<isq::potential_energy, isq::mass * isq::acceleration_of_free_fall * isq::height> {} gravitational_potential_energy;
    static_assert(!utility::implicitly_convertible(isq::energy, gravitational_potential_energy));
    static_assert(utility::explicitly_convertible(isq::energy, gravitational_potential_energy));
    static_assert(!utility::implicitly_convertible(isq::mass * pow<2>(isq::length) / pow<2>(isq::duration),
                                          gravitational_potential_energy));
    static_assert(utility::explicitly_convertible(isq::mass * pow<2>(isq::length) / pow<2>(isq::duration),
                                         gravitational_potential_energy));
    static_assert(utility::implicitly_convertible(isq::mass * isq::acceleration_of_free_fall * isq::height,
                                         gravitational_potential_energy));
    ```


## Modeling a quantity kind

In the physical units library, we also need an abstraction describing an entire family of
quantities of the same kind. Such quantities have not only the same dimension but also
can be expressed in the same units.

To annotate a quantity to represent its kind (and not just a hierarchy tree's root quantity)
we introduced a [`kind_of<>`][mp_units::kind_of] specifier. For example, to express any
quantity of _length_, we need to type `kind_of<isq::length>`.

!!! important

    `isq::length` and `kind_of<isq::length>` are two different things.

Such an entity behaves as any quantity of its kind. This means that it is implicitly
convertible to any quantity of that kind in a tree.

```cpp
static_assert(!utility::implicitly_convertible(isq::length, isq::height));
static_assert(utility::implicitly_convertible(kind_of<isq::length>, isq::height));
```

Additionally, the result of operations on quantity kinds is also a quantity kind:

```cpp
static_assert(kind_of<isq::length> / kind_of<isq::duration> == kind_of<isq::length / isq::duration>);
```

When a kind meets a typed quantity in one equation, a kind factor stays a kind, a typed
factor stays typed, and each converts on its own. `42 * m / isq::duration(2 * s)` may
become a _rate of climb_ defined as `isq::altitude / isq::duration`, because its _length_
is a kind and an _altitude_ is a _length_. The details are in
[Kinds in equations](../advanced_topics/quantity_spec_conversions.md#kinds-in-equations).

!!! info

    Only a root quantity from the hierarchy tree or the one marked with `strict_kind` specifier
    in the `quantity_spec` definition can be put as a template parameter to the `kind_of`
    specifier. For example, `kind_of<isq::width>` will fail to compile. However, we can call
    [`get_kind(q)`][mp_units::get_kind] to obtain a kind of any quantity:

    ```cpp
    static_assert(get_kind(isq::width) == kind_of<isq::length>);
    ```


## Strict kinds { #strict-kinds }

Quantities of different dimensions can't be mixed. Some quantities share the dimension
and even the parent, and still must not be mixed: a _fluid head_ and a _water head_ are
both heights in meters, yet adding one to the other gives a wrong _pressure_. Adding
[`strict_kind`][mp_units::strict_kind] to the definition of a quantity makes it a
**strict kind**, a kind of its own that converts to and from its parent and its equation
only explicitly.


### When to use `strict_kind`

Declare a quantity a strict kind when:

1. It shares the dimension, the unit, or the parent of other quantities, but means
   something else.
2. Adding it to or comparing it with them would be a bug.
3. Converting between them needs a formula from the domain (_specific gravity_ for
   _fluid head_ and _water head_), or no conversion exists at all.

Don't use it when:

- The quantities are naturally part of one hierarchy: a plain child already keeps a
  _width_ from becoming a _height_ implicitly.
- Converting between them only changes the unit.
- Nothing in the physics tells them apart, and a comment is enough.

!!! tip

    For a complete practical example demonstrating how `strict_kind` prevents engineering
    errors in hydraulic systems, see
    [Workshop: Preventing Confusion with Distinct Kinds](../../workshops/extensions/distinct_quantity_kinds.md).


### Defining a strict kind

A strict kind is usually a child of a named quantity. It takes the dimension and the
units of its parent:

=== "C++23"

    ```cpp
    inline constexpr struct fluid_head : quantity_spec<isq::height, strict_kind> {} fluid_head;
    inline constexpr struct water_head : quantity_spec<isq::height, strict_kind> {} water_head;
    // Both inherit metre as unit and length as dimension from isq::height
    ```

=== "C++20"

    ```cpp
    // snippet-template: scoped
    // snippet-std: 20
    inline constexpr struct fluid_head : quantity_spec<fluid_head, isq::height, strict_kind> {} fluid_head;
    inline constexpr struct water_head : quantity_spec<water_head, isq::height, strict_kind> {} water_head;
    // Both inherit metre as unit and length as dimension from isq::height
    ```

=== "Portable"

    ```cpp
    QUANTITY_SPEC(fluid_head, isq::height, strict_kind);
    QUANTITY_SPEC(water_head, isq::height, strict_kind);
    // Both inherit metre as unit and length as dimension from isq::height
    ```

A quantity defined with a parent and an equation may be a strict kind too. An _interest
ratio_, the _interest_ earned per unit of _principal_, is a number, yet adding it to an
_efficiency_ would be a bug. An _interest rate_ is that ratio per unit of _time_. It needs
no flag of its own. As a root it is a kind already and doesn't convert to a _frequency_,
and the strict kind in its equation keeps it from becoming the plain inverse of a
_duration_ implicitly:

```cpp
// snippet-continues
inline constexpr struct dim_currency final : base_dimension<"$"> {} dim_currency;
inline constexpr struct currency : quantity_spec<dim_currency> {} currency;
inline constexpr struct principal : quantity_spec<currency> {} principal;
inline constexpr struct interest : quantity_spec<currency> {} interest;
inline constexpr struct interest_ratio : quantity_spec<dimensionless, interest / principal, strict_kind> {} interest_ratio;
inline constexpr struct interest_rate : quantity_spec<interest_ratio / isq::duration> {} interest_rate;
```

A quantity defined by an equation alone is the root of a tree, so it is a kind already,
and it converts implicitly to and from its equation. With the flag it is a strict kind as
well, and converts to and from its equation only explicitly.

For quantities that are unrelated, so that no quantity should be the parent of both,
define separate roots instead (_frequency_ and _activity_ are independent roots, not
strict kinds under a common parent).


### Effects of `strict_kind`

The flag has these effects:

1. **It is a kind of its own.** `get_kind` returns it, and it is a valid argument of
   `kind_of`. The quantities defined below it, unless they are strict kinds themselves or
   below another one, are of its kind and convert among themselves as in any other tree.
   It keeps the units of its parent or of its equation, and a unit defined with
   `kind_of<fluid_head>` measures only it and the quantities below it. The axes of a
   [vector decomposition](../../how_to_guides/advanced_usage/decompose_vector_quantity.md)
   must be distinct kinds, so they are declared with it, and it is not part of the
   [opposite pair](#opposite-quantities) of its parent.

    ```cpp
    // snippet-continues
    inline constexpr struct static_head : quantity_spec<fluid_head> {} static_head;

    static_assert(get_kind(fluid_head) == kind_of<fluid_head>);
    static_assert(get_kind(static_head) == kind_of<fluid_head>);
    static_assert(utility::implicitly_convertible(static_head, fluid_head));
    static_assert(get_kind(interest_ratio) == kind_of<interest_ratio>);
    static_assert(get_kind(isq::height) == kind_of<isq::length>);
    static_assert(get_kind(fluid_head) != get_kind(water_head));
    static_assert(UnitOf<decltype(si::metre), fluid_head>);
    ```

2. **It converts to and from its parent only explicitly.** The same holds for every
   ancestor and for the kind of the parent, which is what a bare unit carries. Two strict
   kinds under one parent don't convert at all, and a strict kind can't be added to or
   compared with a quantity of the parent's kind:

    ```cpp
    // snippet-continues
    quantity h_fluid = fluid_head(2 * m);
    quantity h_water = water_head(10 * m);
    quantity<isq::height[m]> as_height = isq::height(h_fluid);  // explicit conversion required
    quantity<fluid_head[m]> from_bare = fluid_head(2 * m);      // explicit conversion required
    static_assert(!utility::castable(fluid_head, water_head));

    // quantity<isq::height[m]> bad1 = h_fluid;                 // ❌
    // quantity<fluid_head[m]> bad2 = 2 * m;                    // ❌
    // auto sum = h_fluid + h_water;                            // ❌
    // bool cmp = h_fluid < isq::height(2 * m);                 // ❌
    ```

3. **It converts to and from its own equation only explicitly.** A quantity below a
   strict kind converts to and from its own equation only explicitly as well. A quantity
   without the flag and with no strict kind above it converts implicitly both ways:

    ```cpp
    // snippet-continues
    static_assert(utility::explicitly_convertible(interest / principal, interest_ratio));
    static_assert(!utility::implicitly_convertible(interest / principal, interest_ratio));
    static_assert(!utility::implicitly_convertible(interest_ratio, interest / principal));
    static_assert(utility::implicitly_convertible(inverse(isq::duration), isq::activity));

    quantity ratio = interest_ratio(5 * percent);
    // quantity<interest_ratio[percent]> bad = 5 * percent;  // ❌
    ```

    The same holds when the equation is used the other way round: a _principal_ times an
    _interest ratio_ is an _interest_ only explicitly, as a _radius_ times an _angular
    measure_ is an _arc length_:

    ```cpp
    // snippet-continues
    static_assert(utility::explicitly_convertible(principal * interest_ratio, interest));
    static_assert(!utility::implicitly_convertible(principal * interest_ratio, interest));
    static_assert(utility::explicitly_convertible(isq::radius * isq::angular_measure, isq::arc_length));
    static_assert(!utility::implicitly_convertible(isq::radius * isq::angular_measure, isq::arc_length));
    ```

4. **The kind is carried through quantity equations.** A product or a quotient that
   holds a strict kind doesn't become the plain quantity implicitly, unless the kind
   cancels. `rate * duration` converts to an _interest ratio_ implicitly, but to a plain
   number only when the code says so, and `h_fluid / duration` is not a _speed_:

    ```cpp
    // snippet-continues
    quantity rate = ratio / isq::duration(1 * si::day);
    quantity<interest_ratio[percent]> accrued = rate * isq::duration(2 * si::day);
    quantity<one> factor{accrued};                    // explicit conversion required
    // quantity<one> bad = accrued;                   // ❌
    static_assert(!utility::implicitly_convertible(fluid_head / isq::duration, isq::speed));
    ```

    A named quantity whose equation holds a strict kind carries it as well. Such a named
    quantity, under a parent, converts to and from that equation implicitly, but to and
    from its parent only explicitly. A root defined by such an equation starts a tree of
    its own, so it and the named quantity of the plain equation (`isq::speed` and
    `isq::frequency` below) don't convert at all:

    ```cpp
    // snippet-continues
    inline constexpr struct growth : quantity_spec<dimensionless, interest_rate * isq::duration> {} growth;
    inline constexpr struct head_change_rate : quantity_spec<fluid_head / isq::duration> {} head_change_rate;

    static_assert(utility::implicitly_convertible(interest_rate * isq::duration, growth));
    static_assert(!utility::implicitly_convertible(growth, dimensionless));
    static_assert(utility::explicitly_convertible(growth, dimensionless));
    static_assert(!utility::castable(head_change_rate, isq::speed));
    static_assert(!utility::castable(interest_rate, isq::frequency));
    ```

    Convert a strict kind explicitly before passing it to a formula written for its
    parent, as `isq::height(h_fluid)` does above.


### Implementing physics-based conversions

When quantities are strict kinds, domain-specific conversion functions should be provided
to perform the correct physics-based transformations (if applicable):

```cpp
// snippet-continues
// Define specific gravity as dimensionless
inline constexpr struct specific_gravity : quantity_spec<dimensionless> {} specific_gravity;

// Physics: H_water = H_fluid * SG
constexpr QuantityOf<water_head> auto to_water_head(QuantityOf<fluid_head> auto h_fluid,
                                                    QuantityOf<specific_gravity> auto sg)
{
  return water_head(isq::height(h_fluid) * sg);
}

// Physics: H_fluid = H_water / SG
constexpr QuantityOf<fluid_head> auto to_fluid_head(QuantityOf<water_head> auto h_water,
                                                    QuantityOf<specific_gravity> auto sg)
{
  return fluid_head(isq::height(h_water) / sg);
}
```

This pattern:

- **Makes conversions explicit and visible** in the code
- **Encodes the physics** (_specific gravity_ conversion formula)
- **Provides type-safe boundaries** via `QuantityOf` constraints
- **Documents the relationship** between different quantity kinds

!!! note

    Special dimensionless quantity kinds like _angular measure_, _solid angular measure_,
    and _storage capacity_ are discussed in detail in the
    [Dimensionless Quantities](dimensionless_quantities.md#nested-quantity-kinds) chapter.


## Non-negative quantities

Many physical quantities are inherently non-negative. For example, _length_, _mass_, and
_thermodynamic temperature_ cannot have negative values in their physical domains. The library
models this with the [`non_negative`][mp_units::non_negative] property tag:

=== "C++23"

    ```cpp
    // snippet-template: scoped
    inline constexpr struct length : quantity_spec<dim_length, non_negative> {} length;
    inline constexpr struct mass : quantity_spec<dim_mass, non_negative> {} mass;
    inline constexpr struct duration : quantity_spec<dim_time, non_negative> {} duration;
    // electric_current is NOT non_negative (current can flow in either direction)
    inline constexpr struct electric_current : quantity_spec<dim_electric_current> {} electric_current;
    ```

=== "C++20"

    ```cpp
    // snippet-template: scoped
    // snippet-std: 20
    inline constexpr struct length : quantity_spec<length, dim_length, non_negative> {} length;
    inline constexpr struct mass : quantity_spec<mass, dim_mass, non_negative> {} mass;
    inline constexpr struct duration : quantity_spec<duration, dim_time, non_negative> {} duration;
    // electric_current is NOT non_negative (current can flow in either direction)
    inline constexpr struct electric_current : quantity_spec<electric_current, dim_electric_current> {} electric_current;
    ```

=== "Portable"

    ```cpp
    // snippet-template: scoped
    QUANTITY_SPEC(length, dim_length, non_negative);
    QUANTITY_SPEC(mass, dim_mass, non_negative);
    QUANTITY_SPEC(duration, dim_time, non_negative);
    // electric_current is NOT non_negative (current can flow in either direction)
    QUANTITY_SPEC(electric_current, dim_electric_current);
    ```

### Signs of quantity equations

The sign of a derived quantity follows from the quantities it is made of, so _area_ or
_speed_ needs no tag of its own. A product or a quotient is non-negative when each of its
factors is:

```cpp
static_assert(is_non_negative(pow<2>(isq::length)));
static_assert(is_non_negative(isq::length / isq::duration));
static_assert(!is_non_negative(isq::energy / isq::amount_of_substance));  // energy may be negative
```

A named quantity of real scalar character is non-negative when all it is defined from is:
its parent, its defining equation, or both. A definition that states `non_negative` or
`possibly_negative` decides the sign itself.
_Kinetic energy_ can't be negative, but its parent, _mechanical energy_, can, so its
definition states `non_negative`. A _rate of climb_ is a _speed_, but its equation,
`altitude / duration`, is signed, as an aircraft also descends:

```cpp
// snippet-template: isq_excerpt
QUANTITY_SPEC(kinetic_energy, mechanical_energy, mass * pow<2>(speed), non_negative);
QUANTITY_SPEC(rate_of_climb, speed, altitude / duration);

static_assert(!is_non_negative(mechanical_energy));
static_assert(is_non_negative(kinetic_energy));
static_assert(!is_non_negative(rate_of_climb));
```

!!! info

    The API reference of [`non_negative`][mp_units::non_negative] covers the rest: powers,
    quantity kinds in an equation, and the signs of the results of the math functions.

### Named real-scalar children inherit from parents

A named child quantity automatically inherits `non_negative` from its parent, as long as the
child's character is a real scalar. This reflects the physical reality: every `height` IS
a `length`, so if `length` is non-negative then every specific type of _length_ must be too:

=== "C++23"

    ```cpp
    // snippet-template: scoped
    inline constexpr struct width : quantity_spec<length> {} width;
    inline constexpr struct height : quantity_spec<length> {} height;
    inline constexpr struct radius : quantity_spec<width> {} radius;
    static_assert(is_non_negative(width));
    static_assert(is_non_negative(height));
    static_assert(is_non_negative(radius));
    ```

=== "C++20"

    ```cpp
    // snippet-template: scoped
    // snippet-std: 20
    inline constexpr struct width : quantity_spec<width, length> {} width;
    inline constexpr struct height : quantity_spec<height, length> {} height;
    inline constexpr struct radius : quantity_spec<radius, width> {} radius;
    static_assert(is_non_negative(width));
    static_assert(is_non_negative(height));
    static_assert(is_non_negative(radius));
    ```

=== "Portable"

    ```cpp
    // snippet-template: scoped
    QUANTITY_SPEC(width,  length);  // inherits non_negative from length
    QUANTITY_SPEC(height, length);  // inherits non_negative from length
    QUANTITY_SPEC(radius, width);   // inherits non_negative from width → from length
    static_assert(is_non_negative(width));
    static_assert(is_non_negative(height));
    static_assert(is_non_negative(radius));
    ```

### Leaving the parent's domain

Some quantities share the kind of their parent, and with it the units, but not its domain.
ISO 80000-12 item 12-30 defines an _effective mass_ that is negative near a band maximum,
yet it is a _mass_ and is expressed in kilograms. A child defined with
[`possibly_negative`][mp_units::possibly_negative]
doesn't inherit `non_negative` from its parent:

=== "C++23"

    ```cpp
    // snippet-template: scoped
    inline constexpr struct effective_mass : quantity_spec<mass, possibly_negative> {} effective_mass;
    static_assert(is_non_negative(mass));
    static_assert(!is_non_negative(effective_mass));
    ```

=== "C++20"

    ```cpp
    // snippet-template: scoped
    // snippet-std: 20
    inline constexpr struct effective_mass : quantity_spec<effective_mass, mass, possibly_negative> {} effective_mass;
    static_assert(is_non_negative(mass));
    static_assert(!is_non_negative(effective_mass));
    ```

=== "Portable"

    ```cpp
    // snippet-template: scoped
    QUANTITY_SPEC(effective_mass, mass, possibly_negative);
    static_assert(is_non_negative(mass));
    static_assert(!is_non_negative(effective_mass));
    ```

The ISQ uses the same tag for `altitude`, a signed vertical coordinate measured in meters.
A child of such a quantity is signed as well, and it can state `non_negative` again, as
`height` does under `altitude`. A definition can't carry both tags.

Quantities of `vector`, `complex`, or `tensor` character can't be non-negative, as they
are direction-sensitive or have many components. `isq::displacement`, a vector child of
_length_, doesn't inherit the tag:

```cpp
static_assert(!is_non_negative(isq::displacement));
```

Stating `non_negative` in the definition of such a quantity doesn't compile.

!!! warning "A kind isn't non-negative"

    A `kind_of<QS>` stands for the whole tree rooted at `QS`, vector quantities and signed
    coordinates included, so it isn't non-negative, even when `QS` is:

    ```cpp
    static_assert(is_non_negative(isq::length));
    static_assert(!is_non_negative(kind_of<isq::length>));
    ```

    A point created from a bare unit, such as `quantity_point{5.0 * m}`, is measured from
    the origin of a kind, so its value isn't checked against zero. Use a
    [typed quantity](simple_and_typed_quantities.md) where you need that check.


## Opposite quantities { #opposite-quantities }

Some quantities measure the same thing in opposite directions. A glider pilot reads a
_climb rate_ on the variometer, positive upwards, while the manufacturer publishes the
polar of the glider as sink rates, positive downwards. A climb of 2 m/s is a sink of
−2 m/s, so a cast from one to the other would keep the sign while the meaning flips.

[`opposite_of`][mp_units::opposite_of] declares such a pair. Neither quantity of a
pair may be non-negative, so a child of a non-negative quantity such as _speed_ states
`possibly_negative`:

=== "C++23"

    ```cpp
    // snippet-template: scoped
    inline constexpr struct sink_rate : quantity_spec<speed, possibly_negative> {} sink_rate;
    inline constexpr struct climb_rate : quantity_spec<speed, possibly_negative, opposite_of<sink_rate>> {} climb_rate;
    ```

=== "C++20"

    ```cpp
    // snippet-template: scoped
    // snippet-std: 20
    inline constexpr struct sink_rate : quantity_spec<sink_rate, speed, possibly_negative> {} sink_rate;
    inline constexpr struct climb_rate : quantity_spec<climb_rate, speed, possibly_negative, opposite_of<sink_rate>> {} climb_rate;
    ```

=== "Portable"

    ```cpp
    // snippet-template: scoped
    QUANTITY_SPEC(sink_rate, speed, possibly_negative);
    QUANTITY_SPEC(climb_rate, speed, possibly_negative, opposite_of<sink_rate>);
    ```

One declaration is enough. The pair holds both ways, and for the descendants of both
quantities that stay real scalars of the same kind. [`to_opposite`][mp_units::to_opposite]
converts between them and negates the value. A cast or an addition doesn't compile:

```cpp
// snippet-template: scoped
// snippet-setup: QUANTITY_SPEC(sink_rate, speed, possibly_negative);
// snippet-setup: QUANTITY_SPEC(climb_rate, speed, possibly_negative, opposite_of<sink_rate>);
// snippet-setup: QUANTITY_SPEC(polar_sink_rate, sink_rate);
quantity climb = climb_rate(2.5 * m / s);
quantity sink = to_opposite<sink_rate>(climb);         // -2.5 m/s
quantity polar = to_opposite<polar_sink_rate>(climb);  // -2.5 m/s, a descendant of `sink_rate`
// quantity_cast<sink_rate>(climb);                    // ❌ would keep 2.5 m/s
// climb + sink;                                       // ❌ opposite directions
```

The library's ISQ defines `isq::depth` as the opposite of `isq::altitude`. The ocean
surface in [Frame projections between independent origins](the_affine_space.md#frame-proj)
is an origin of depths, which count downwards from it.

Only one quantity of a pair names the other, so a definition can't see every mistake: two
children of `sink_rate` declared opposite to each other compile, and `to_opposite` then
negates the value although both are sink rates. With C++26 reflection, `utility::opposites_consistent`
checks the declarations in the namespaces of a system of quantities, those of the systems
it builds on included:

```cpp
// snippet-template: utility
// snippet-std: 26
// snippet-setup: namespace glider {}
static_assert(mp_units::utility::opposites_consistent(^^glider, ^^mp_units::isq));
```

!!! info

    Quantities built from a pair, such as `climb_rate * isq::duration` and
    `sink_rate * isq::duration`, can't be added, compared, or cast to each other either.
    The API reference of [`opposite_of`][mp_units::opposite_of] lists these rules,
    the descendants that leave a pair, and how to declare a more specific pair lower in
    the tree.
