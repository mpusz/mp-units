# Systems of Units

Modeling a [system of units](../../reference/glossary.md#system-of-units) is probably
the most important feature and a selling point of every physical units library.
Thanks to that, the library can protect users from performing invalid operations on
quantities and provide automated conversion factors between various compatible units.

Probably all the libraries in the wild model the [SI](../../reference/glossary.md#si)
and many of them provide support for additional units belonging to various other systems
(e.g., imperial, cgs, etc).


## Systems of Units are based on Systems of Quantities

[Systems of quantities](../../reference/glossary.md#system-of-quantities) specify a set
of quantities and equations relating to those quantities. Those equations do not take any
unit or a numerical representation into account at all. To create a quantity,
we need to add those missing pieces of information. This is where
a [system of units](../../reference/glossary.md#system-of-units) kicks in.

The [SI](../../reference/glossary.md#si) is explicitly stated to be based on
the [ISQ](../../reference/glossary.md#isq). Among others, it defines
`7` [base units](../../reference/glossary.md#base-unit), one for each
[base quantity](../../reference/glossary.md#base-quantity). In the **mp-units**
this is expressed by associating a quantity kind (that we discussed in detail in the
previous chapter) with a unit that is used to express it:

```cpp
inline constexpr struct metre : named_unit<"m", kind_of<isq::length>> {} metre;
```

!!! important

    The [`kind_of<isq::length>`][mp_units::kind_of] above states explicitly that this
    unit has an associated quantity kind. In other words,
    [`si::metre`][mp_units::si::metre] (and scaled units based on it) can be used to
    express the amount of any quantity of kind _length_.


## Units compose

One of the most vital points of the [SI](../../reference/glossary.md#si) system
is that its units compose. This allows providing thousands of different units for
hundreds of various quantities with a tiny set of predefined units
and prefixes.

The same is modeled in the **mp-units** library, which also allows composing
predefined units to create a nearly infinite number of different
[derived units](../../reference/glossary.md#derived-unit). For example, one can write:

```cpp
quantity<si::metre / si::second> q;
```

to express a quantity of _speed_. The resulting quantity type is implicitly inferred
from the [unit equation](../../reference/glossary.md#unit-equation) by repeating
the same operations on the associated quantity kinds.


## Many shades of the same unit

The [SI](../../reference/glossary.md#si) provides the names for 22 common
[coherent units](../../reference/glossary.md#coherent-derived-unit) of 22
[derived quantities](../../reference/glossary.md#derived-quantity).

Each such named [derived unit](../../reference/glossary.md#derived-unit) is a result
of a specific predefined [unit equation](../../reference/glossary.md#unit-equation).
For example, a unit of _power_ quantity is defined in the library as:

```cpp
// snippet-template: si_excerpt
inline constexpr struct watt : named_unit<"W", joule / second> {} watt;
```

However, a _power_ quantity can be expressed in other units as well. For example,
the following:

```cpp
auto q1 = 42 * W;
std::cout << q1 << "\n";
std::cout << q1.in(J / s) << "\n";
std::cout << q1.in(N * m / s) << "\n";
std::cout << q1.in(kg * m2 / s3) << "\n";
```

prints:

```text
42 W
42 J/s
42 N m/s
42 kg m²/s³
```

All of the above quantities are equivalent and mean exactly the same.

!!! note

    The above code example may give the impression that the order of components in a derived
    unit is determined by the multiplication order. This is not the case. As stated in
    [Simplifying the resulting symbolic expressions](interface_introduction.md#simplifying-the-resulting-symbolic-expressions),
    to be able to reason about and simplify units, the library needs to order them in an
    appropriate order. This will affect the order of components in a resulting type and
    text output.

    Please refer to [our FAQ](../../getting_started/faq.md#why-derived-units-order-is-not-preserved-from-the-multiplication)
    for more information.


## Constraining a derived unit to work only with a specific derived quantity

Some derived units are valid only for specific derived quantities. For example,
[SI](../../reference/glossary.md#si) specifies both [`hertz`][mp_units::si::hertz] and
[`becquerel`][mp_units::si::becquerel] derived units with the same unit equation `1 / s`.
However, it also explicitly states:

!!! quote "SI Brochure"

    The hertz shall only be used for periodic phenomena and the becquerel shall only be used for
    stochastic processes in activity referred to a radionuclide.

The above means that the usage of `becquerel` as a unit of a _frequency_ quantity is an error.

The library allows constraining such units to work only with quantities of a specific kind
in the following way:

```cpp
// snippet-template: si_excerpt
inline constexpr struct hertz : named_unit<"Hz", one / second, kind_of<isq::frequency>> {} hertz;
inline constexpr struct becquerel : named_unit<"Bq", one / second, kind_of<isq::activity>> {} becquerel;
```

With the above, `hertz` can only be used with _frequencies_, while `becquerel` should only
be used with quantities of _activity_. This means that the following equation will not compile:

```cpp
auto q = 1 * Hz + 1 * Bq;   // ❌
```

This is exactly what we wanted to achieve to improve the type-safety of the library.

The same technique is also useful for user-defined units. Consider a quantity of
_fuel consumption_ expressed in litres per 100 kilometres:

```cpp
// snippet-id: fuel-consumption
inline constexpr struct fuel_consumption : quantity_spec<isq::volume / isq::length> {} fuel_consumption;
inline constexpr auto l_per_100km = si::litre / (mag<100> * si::kilo<si::metre>);
```

_Volume_ divided by _length_ has the same dimension as _area_, and a unit composed
dynamically in a unit equation has no associated quantity kind. This is why nothing
prevents the following from compiling:

```cpp
// snippet-continues
quantity fuel = 5.8 * l_per_100km;
quantity<isq::area[m2]> area = fuel;   // Compiles, but it should not!
```

Giving this unit a name allows us to bind it to a quantity kind:

```cpp
// snippet-after: fuel-consumption
// snippet-id: l-per-100km
inline constexpr struct litre_per_100_kilometre :
    named_unit<"l/100km", si::litre / (mag<100> * si::kilo<si::metre>),
               kind_of<fuel_consumption>> {} litre_per_100_kilometre;
```

With the above, every quantity created with this unit is a _fuel consumption_, and
the compiler will reject any attempt to use it as an _area_:

```cpp
// snippet-after: l-per-100km
quantity fuel = 5.8 * litre_per_100_kilometre;
quantity<isq::area[m2]> area = fuel;   // ❌
```

!!! note "Named units do not simplify in unit equations"

    A named unit is an opaque symbolic entity. The library simplifies only identical
    type identifiers in unit equations, so `litre_per_100_kilometre` will not cancel
    with `km`:

    ```cpp
    // snippet-after: l-per-100km
    quantity fuel = 5.8 * litre_per_100_kilometre;
    quantity dist = 250. * km;
    quantity vol = fuel * dist;       // 1450 l/100km km
    ```

    This small drawback affects only the symbolic form of the result. The quantity
    itself remains convertible to any unit of _volume_ the user wants:

    ```cpp
    // snippet-continues
    std::cout << vol.in(l) << "\n";   // 14.5 L
    ```

!!! note "Units intentionally without `kind_of<>`"

    Not every SI named unit can be constrained. Some are legitimately shared across multiple
    unrelated ISQ quantity hierarchies — adding `kind_of<>` would incorrectly reject valid uses:

    | Unit          | Serves multiple ISQ hierarchies                              |
    |---------------|--------------------------------------------------------------|
    | `watt (W)`    | _power_, _heat flow rate_, _active power_, _radiant flux_, … |
    | `coulomb (C)` | _electric charge_ and _electric flux_                        |
    | `weber (Wb)`  | _magnetic flux_, _protoflux_, _linked magnetic flux_, …      |
    | `henry (H)`   | _inductance_ and _permeance_                                 |


## Prefixed units

Besides named units, the [SI](../../reference/glossary.md#si) specifies also 24 prefixes
(all being a power of `10`) that can be prepended to all named units to obtain various scaled
versions of them.

Implementation of `std::ratio` provided by all major compilers is able to express only
16 of them. This is why, in the **mp-units**, we had to find an alternative way to represent
unit magnitude in a more flexible way.

Each prefix is implemented with [`prefixed_unit`][mp_units::prefixed_unit], similarly to
the following:

```cpp
// snippet-template: si_excerpt
template<PrefixableUnit U>
    requires(!std::is_const_v<U>)
struct quecto_ : prefixed_unit<"q", mag_power<10, -30>, U{}> {};
template<PrefixableUnit auto U> constexpr quecto_<decltype(U)> quecto;
```

Then a [PrefixableUnit](../advanced_topics/concepts.md#PrefixableUnit) can be prefixed in
the following way:

```cpp
// snippet-continues
inline constexpr auto qm = quecto<metre>;
```

The usage of [`mag_power`][mp_units::mag_power] not only enables providing support for SI
prefixes, but it can also efficiently represent any rational magnitude. For example,
IEC 80000 prefixes used in the IT industry can be implemented as:

```cpp
template<PrefixableUnit U>
    requires(!std::is_const_v<U>)
struct yobi_ : prefixed_unit<"Yi", mag_power<2, 80>, U{}> {};
template<PrefixableUnit auto U> constexpr yobi_<decltype(U)> yobi;
```

### Auto-scaling of a quantity

When displaying quantities with values that span many orders of magnitude, manually selecting
the appropriate prefix can be tedious and error-prone. The **mp-units** library provides the
[`invoke_with_prefixed()`][mp_units::si::invoke_with_prefixed] utility function that
automatically scales a quantity to use the most appropriate SI prefix based on the
magnitude of its value.

#### Basic Usage

The function takes a callable (like a lambda), a quantity to scale, and a prefixable unit,
then invokes the callable with the quantity converted to the most appropriate prefixed version
of that unit:

```cpp
// snippet-id: voltage
quantity voltage = 0.001'234 * V;
si::invoke_with_prefixed([](auto q) { std::cout << q << '\n'; }, voltage, V);
// Prints: 1.234 mV
```

The prefix is selected automatically to ensure the value has at least one digit in the
integral part, making it easier to read.

#### Prefix Selection Modes

The function supports two prefix selection modes via the
[`prefix_range`][mp_units::si::prefix_range] parameter:

- **`prefix_range::engineering`** (default): Selects only engineering prefixes (powers of
  1000: kilo, mega, milli, micro, etc.), resulting in values in the range [1.0, 1000)
- **`prefix_range::full`**: Selects from all SI prefixes including intermediate ones
  (deca, hecto, deci, centi), often resulting in values in the range [1.0, 10.0)

```cpp
quantity length = 456. * m;
si::invoke_with_prefixed([](auto q) { std::cout << q << '\n'; }, length, m, si::prefix_range::engineering);
// Prints: 456 m

si::invoke_with_prefixed([](auto q) { std::cout << q << '\n'; }, length, m, si::prefix_range::full);
// Prints: 4.56 hm
```

#### Practical Example: Capacitor Discharge

A real-world example from [capacitor_time_curve.cpp](../../examples/capacitor_time_curve.md)
demonstrates automatic prefix selection for displaying _voltage_ values that decay
exponentially:

```cpp
// snippet-after: example/capacitor_time_curve.cpp
for (auto tt = 0 * ms; tt <= 50 * ms; ++tt) {
  const QuantityOf<isq::voltage> auto Vt = V0 * std::exp((-tt / (RR * CC)).numerical_value_in(one));
  std::cout << "- at " << tt << " voltage is ";
  si::invoke_with_prefixed([](auto q) { std::cout << q; }, Vt, V);
  std::cout << "\n";
}
```

This automatically transitions between appropriate prefixes as the _voltage_ decays:

```text
- at 0 ms voltage is 5.000 V
- at 4 ms voltage is 817.638 mV
- at 19 ms voltage is 919.446 µV
- at 35 ms voltage is 657.491 nV
- at 50 ms voltage is 739.358 pV
```

Without automatic prefix selection, the output would require manual unit conversions or display
values like `0.000000000739358 V`, which are harder to read and interpret.

#### Return Value

The function returns whatever the callable returns, allowing flexible usage:

```cpp
// snippet-after: voltage
// Use it just for output
si::invoke_with_prefixed([](auto q) { std::cout << q << '\n'; }, voltage, V);

// Use it to get a formatted string
auto str = si::invoke_with_prefixed([](auto q) { return std::format("{}", q); }, voltage, V);
```


## Scaled units

In the [SI](../../reference/glossary.md#si), all units are either base or derived units or
prefixed versions of those. However, those are only some of the options possible.

For example, the SI Brochure lists
[off-system units](../../reference/glossary.md#off-system-unit) that remain in wide use
with the SI. Many of those are scaled versions of the SI units with ratios that can't be
expressed with predefined SI prefixes. Those include units like minute, hour, or
electronvolt:

```cpp
inline constexpr struct minute : named_unit<"min", mag<60> * si::second> {} minute;
inline constexpr struct hour : named_unit<"h", mag<60> * minute> {} hour;
inline constexpr struct electronvolt : named_unit<"eV", mag_ratio<1'602'176'634, 1'000'000'000> * mag_power<10, -19> * si::joule> {} electronvolt;
```

Also, units of other [systems of units](../../reference/glossary.md#system-of-units) are
often defined in terms of scaled versions of the SI units. For example, the international
yard is defined as:

```cpp
inline constexpr struct yard : named_unit<"yd", mag_ratio<9'144, 10'000> * si::metre> {} yard;
```

For some units, a magnitude might also be irrational. The best example here is
a [`degree`][mp_units::non_si::degree] which is defined using a floating-point magnitude
having a factor of the number π (Pi):

```cpp
// snippet-template: scoped
namespace detail {
inline constexpr struct pi_c : mag_constant<{u8"π", "pi"}, std::numbers::pi_v<long double>> {} pi_c;
}
inline constexpr struct pi : named_constant<{u8"π", "pi"}, mag<detail::pi_c> * one> {} pi;
inline constexpr auto π = pi;
```

```cpp
inline constexpr struct degree : named_unit<{u8"°", "deg"}, mag_ratio<1, 180> * π * si::radian> {} degree;
```


## Unit symbols

Units are available via their full names or through their short symbols.
To use a long version, it is enough to type:

```cpp
quantity q1 = 42 * si::metre / si::second;
quantity q2 = 42 * si::kilo<si::metre> / si::hour;
```

To simplify how we spell it a short, user-friendly symbols are provided in a dedicated
subnamespace in systems definitions:

```cpp
// snippet-template: excerpt
namespace si::unit_symbols {

constexpr auto m = si::metre;
constexpr auto km = si::kilo<si::metre>;
constexpr auto s = si::second;
constexpr auto h = si::hour;

}
```

Unit symbols introduce a lot of short identifiers into the current namespace. This is why
they are opt-in. A user has to explicitly "import" them from a dedicated `unit_symbols`
namespace:

=== "using-directive"

    ```cpp
    using namespace si::unit_symbols;

    quantity q1 = 42 * m / s;
    quantity q2 = 42 * km / h;
    ```

=== "using-declaration"

    ```cpp
    using si::unit_symbols::m;
    using si::unit_symbols::km;
    using si::unit_symbols::s;
    using si::unit_symbols::h;

    quantity q1 = 42 * m / s;
    quantity q2 = 42 * km / h;
    ```

!!! tip

    Many unit symbols are a single letter, such as `d` (day), `t` (tonne), or `m`
    (metre). After a using-directive, a local `const quantity d = 220 * km;` shadows the
    symbol `d`, and Clang `-Wshadow` warns about it, also when the directive is in the
    same function. A variable `d` in the global namespace makes its uses ambiguous, and
    one in a named namespace silently hides the symbol. Using-declarations of only the
    symbols you need avoid all three.

We also provide alternative object identifiers using UTF-8 characters in their names for most
unit symbols. The code using UTF-8 looks nicer, but it is harder to type on the keyboard.
This is why we provide both versions of identifiers for such units.

=== "Portable"

    ```cpp
    quantity resistance = 60 * kohm;
    quantity capacitance = 100 * uF;
    ```

=== "With UTF-8 glyphs"

    ```cpp
    quantity resistance = 60 * kΩ;
    quantity capacitance = 100 * µF;
    ```


## Common units

Adding, subtracting, or comparing two quantities of different units will force the library
to find a common unit for those. This is to prevent data truncation. For the cases when
one of the units is an integral multiple of the another, the resulting quantity will use
a "smaller" one in its result. For example:

```cpp
// snippet-template: systems
using namespace mp_units::yard_pound::unit_symbols;
static_assert((1 * kg + 1 * g).unit == g);
static_assert((1 * km + 1 * mm).unit == mm);
static_assert((1 * yd + 1 * mi).unit == yd);
```

However, in many cases an arithmetic operation on quantities of different units will
result in a yet another unit. This happens when none of the source units is an integral
multiple of another. In such cases, the library returns a special type that denotes that
we are dealing with a common unit of such an equation:

```cpp
// snippet-template: systems
using namespace mp_units::yard_pound::unit_symbols;
quantity q1 = 1 * km + 1 * mi;     // quantity<common_unit<si::kilo_<si::metre>, yard_pound::mile>{}, int>
quantity q2 = 1. * rad + 1. * deg; // quantity<common_unit<si::degree, si::radian>{}, double>
```

The units of a common unit may measure quantities of different kinds, as long as one of
them measures the other's quantity too. [`one`][mp_units::one] measures an _angle_, so the
common unit of `deg` and [`percent`][mp_units::percent] measures an _angular measure_, and
two _angles_ in those units add. A plain number and a plain _angle_ are still of different
kinds and don't:

```cpp
quantity angle = isq::angular_measure(1. * deg) + isq::angular_measure(1. * percent);  // OK
// auto sum = 1. * deg + 1. * percent;  // ❌ a number and an angle are of different kinds
```

!!! note

    A user should never explicitly instantiate a [`common_unit`][mp_units::common_unit]
    class template. The library's framework will do it based on the provided quantity
    equation.

The rules that pick the members of a common unit and their order are in
[Common Quantities and Units](../advanced_topics/common_quantities_and_units.md).
