# The International System of Units (SI)

The **International System of Units** (SI) is the modern form of the metric system and
the most widely used system of measurement worldwide. As defined by the SI Brochure:

!!! quote "SI Brochure (9th edition)"

    The SI is a consistent system of units for use in all aspects of life, including
    international trade, manufacturing, security, health and safety, protection of the
    environment, and in the basic science that underpins all of these. The system of
    quantities underlying the SI and the equations relating them are based on the present
    description of nature and are familiar to all scientists, technologists and engineers.

!!! info

    For a general introduction to systems of units and how they relate to systems of
    quantities, see [Systems of Units](../framework_basics/systems_of_units.md) in the
    Framework Basics section.


## Relationship with ISQ

The SI is explicitly based on the [International System of Quantities (ISQ)](isq.md).
In **mp-units**, this relationship is expressed through the namespace structure - all SI
definitions are found within [`mp_units::si`][mp_units::si], which builds upon the ISQ
foundation.


## Base Units

The SI defines seven base units, one for each ISQ base quantity. The SI Brochure states:

!!! quote "SI Brochure (9th edition)"

    Prior to the definitions adopted in 2018, the SI was defined through seven base units
    from which the derived units were constructed as products of powers of the base units.
    Defining the SI by fixing the numerical values of seven defining constants has the
    effect that this distinction is, in principle, not needed, since all units, base as
    well as derived units, may be constructed directly from the defining constants.
    Nevertheless, the concept of base and derived units is maintained because it is useful
    and historically well established.

The seven base units are defined in **mp-units** as:

```cpp
// snippet-template: scoped
namespace mp_units::si {

inline constexpr struct second : named_unit<"s", kind_of<isq::duration>> {} second;
inline constexpr struct metre : named_unit<"m", kind_of<isq::length>> {} metre;
inline constexpr struct gram : named_unit<"g", kind_of<isq::mass>> {} gram;
// snippet-setup: using ::mp_units::si::kilo;  // the prefix is defined further down the page
inline constexpr auto kilogram = kilo<gram>;
inline constexpr struct ampere : named_unit<"A", kind_of<isq::electric_current>> {} ampere;
inline constexpr struct absolute_zero : absolute_point_origin<isq::thermodynamic_temperature> {} absolute_zero;
inline constexpr struct kelvin : named_unit<"K", kind_of<isq::thermodynamic_temperature>, absolute_zero> {} kelvin;
inline constexpr struct mole : named_unit<"mol", kind_of<isq::amount_of_substance>> {} mole;
inline constexpr struct candela : named_unit<"cd", kind_of<isq::luminous_intensity>> {} candela;

}
```

| Base Quantity               | SI Unit  | Symbol | **mp-units** Identifier |
|-----------------------------|----------|--------|-------------------------|
| _time_                      | second   | s      | `si::second`            |
| _length_                    | metre    | m      | `si::metre`             |
| _mass_                      | kilogram | kg     | `si::kilogram`          |
| _electric current_          | ampere   | A      | `si::ampere`            |
| _thermodynamic temperature_ | kelvin   | K      | `si::kelvin`            |
| _amount of substance_       | mole     | mol    | `si::mole`              |
| _luminous intensity_        | candela  | cd     | `si::candela`           |

### Special Case: kilogram vs gram

!!! note

    Although `kilogram` is the SI base unit of _mass_, the library defines both `gram` and
    `kilogram`, with `kilogram` being a [`prefixed_unit`][mp_units::prefixed_unit] based
    on `gram`. This is necessary for proper handling of SI prefixes, as prefixes are
    applied to gram, not kilogram (e.g., milligram, not microkilogram).


## Derived Units

The SI Brochure defines:

!!! quote "SI Brochure (9th edition)"

    Derived units are defined as products of powers of the base units. When the numerical
    factor of this product is one, the derived units are called coherent derived units.

The SI provides special names for 22 coherent derived units. Here are some examples:

```cpp
// snippet-continues
namespace mp_units::si {

// Geometry
inline constexpr struct radian : named_unit<"rad", metre / metre, kind_of<isq::angular_measure>> {} radian;
inline constexpr struct steradian : named_unit<"sr", square(metre) / square(metre), kind_of<isq::solid_angular_measure>> {} steradian;

// Mechanics
inline constexpr struct newton : named_unit<"N", kilogram * metre / square(second)> {} newton;
inline constexpr struct pascal : named_unit<"Pa", newton / square(metre)> {} pascal;
inline constexpr struct joule : named_unit<"J", newton * metre> {} joule;
inline constexpr struct watt : named_unit<"W", joule / second> {} watt;

// Electricity and magnetism
inline constexpr struct coulomb : named_unit<"C", ampere * second> {} coulomb;
inline constexpr struct volt : named_unit<"V", watt / ampere> {} volt;
inline constexpr struct farad : named_unit<"F", coulomb / volt> {} farad;
inline constexpr struct ohm : named_unit<{u8"Ω", "ohm"}, volt / ampere> {} ohm;
inline constexpr struct siemens : named_unit<"S", one / ohm> {} siemens;
inline constexpr struct weber : named_unit<"Wb", volt * second> {} weber;
inline constexpr struct tesla : named_unit<"T", weber / square(metre)> {} tesla;
inline constexpr struct henry : named_unit<"H", weber / ampere> {} henry;

// Photometry
inline constexpr struct lumen : named_unit<"lm", candela * steradian, kind_of<isq::luminous_flux>> {} lumen;
inline constexpr struct lux : named_unit<"lx", lumen / square(metre), kind_of<isq::illuminance>> {} lux;

// Radioactivity
inline constexpr struct becquerel : named_unit<"Bq", one / second, kind_of<isq::activity>> {} becquerel;
inline constexpr struct gray : named_unit<"Gy", joule / kilogram, kind_of<isq::absorbed_dose>> {} gray;
inline constexpr struct sievert : named_unit<"Sv", joule / kilogram, kind_of<isq::dose_equivalent>> {} sievert;
inline constexpr struct katal : named_unit<"kat", mole / second, kind_of<isq::catalytic_activity>> {} katal;

// And more...
}
```

!!! note "Units not restricted to a single quantity kind"

    Some SI named units are deliberately defined **without** a
    [`kind_of<>`][mp_units::kind_of] constraint because they are legitimately used by
    multiple unrelated ISQ quantity hierarchies:

    | Unit          | ISQ quantity hierarchies that use it                                                                                                       |
    |---------------|--------------------------------------------------------------------------------------------------------------------------------------------|
    | `watt (W)`    | _power_, _heat flow rate_, _active power_, _radiant flux_, and more — spanning mechanics, thermodynamics, electromagnetism, and radiometry |
    | `coulomb (C)` | _electric charge_ and _electric flux_ — distinct ISQ hierarchies sharing the same dimension                                                |
    | `weber (Wb)`  | _magnetic flux_, _protoflux_, _linked magnetic flux_, _total magnetic flux_ — distinct electromagnetic ISQ quantities                      |
    | `henry (H)`   | _inductance_ and _permeance_ — unrelated ISQ quantities with the same dimension                                                            |

    Adding `kind_of<>` to any of these units would incorrectly reject legitimate usages
    with one of the quantity hierarchies it is designed to serve.

### Expressing the Same Quantity in Different Units

As discussed in [Systems of Units](../framework_basics/systems_of_units.md#many-shades-of-the-same-unit),
the same physical quantity can be expressed using different but equivalent unit combinations:

```cpp
using namespace mp_units::si::unit_symbols;

quantity power = 42 * W;
std::cout << power << "\n";                   // 42 W
std::cout << power.in(J / s) << "\n";         // 42 J/s
std::cout << power.in(N * m / s) << "\n";     // 42 m N/s
std::cout << power.in(kg * m2 / s3) << "\n";  // 42 kg m²/s³
```

All four expressions represent exactly the same quantity of _power_.


## SI Prefixes

The SI defines prefixes that can be applied to any unit (except kilogram, where they apply
to gram) to create scaled versions:

```cpp
// snippet-template: scoped
namespace mp_units::si {

template<PrefixableUnit U> requires(!std::is_const_v<U>) struct quecto_ : prefixed_unit<"q", mag_power<10, -30>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct ronto_  : prefixed_unit<"r", mag_power<10, -27>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct yocto_  : prefixed_unit<"y", mag_power<10, -24>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct zepto_  : prefixed_unit<"z", mag_power<10, -21>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct atto_   : prefixed_unit<"a", mag_power<10, -18>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct femto_  : prefixed_unit<"f", mag_power<10, -15>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct pico_   : prefixed_unit<"p", mag_power<10, -12>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct nano_   : prefixed_unit<"n", mag_power<10, -9>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct micro_  : prefixed_unit<{u8"µ", "u"}, mag_power<10, -6>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct milli_  : prefixed_unit<"m", mag_power<10, -3>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct centi_  : prefixed_unit<"c", mag_power<10, -2>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct deci_   : prefixed_unit<"d", mag_power<10, -1>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct deca_   : prefixed_unit<"da", mag_power<10, 1>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct hecto_  : prefixed_unit<"h", mag_power<10, 2>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct kilo_   : prefixed_unit<"k", mag_power<10, 3>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct mega_   : prefixed_unit<"M", mag_power<10, 6>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct giga_   : prefixed_unit<"G", mag_power<10, 9>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct tera_   : prefixed_unit<"T", mag_power<10, 12>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct peta_   : prefixed_unit<"P", mag_power<10, 15>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct exa_    : prefixed_unit<"E", mag_power<10, 18>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct zetta_  : prefixed_unit<"Z", mag_power<10, 21>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct yotta_  : prefixed_unit<"Y", mag_power<10, 24>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct ronna_  : prefixed_unit<"R", mag_power<10, 27>, U{}> {};
template<PrefixableUnit U> requires(!std::is_const_v<U>) struct quetta_ : prefixed_unit<"Q", mag_power<10, 30>, U{}> {};

}
```

!!! note

    `std::ratio` can't represent eight edge cases from the above prefixes because of the
    `std::intmax_t` limitations.

### Using Prefixes

Prefixes can be applied using template syntax:

```cpp
quantity length = 5 * si::kilo<si::metre>;  // 5 km
quantity mass = 500 * si::milli<si::gram>;  // 500 mg
quantity time = 3 * si::micro<si::second>;  // 3 μs
```

Additionally, **mp-units** provide symbols not only for the coherent units, but also
for all the prefixed versions of them. This is an opt-in feature:

```cpp
using namespace mp_units::si::unit_symbols;

quantity length = 5 * km;  // 5 km
quantity mass = 500 * mg;  // 500 mg
quantity time = 3 * µs;    // 3 μs
```


## Non-SI Units

Table 8 of the SI Brochure lists units outside the SI that remain in wide use and gives
their values in SI units. **mp-units** provides all of them except the logarithmic neper,
bel, and decibel in the [`non_si`][mp_units::non_si] namespace, grouped as the Brochure
groups them:

```cpp
// snippet-template: si_excerpt
namespace mp_units::non_si {

// long-standing units of time and angle
inline constexpr struct minute : named_unit<"min", mag<60> * si::second> {} minute;
inline constexpr struct hour : named_unit<"h", mag<60> * minute> {} hour;
inline constexpr struct degree : named_unit<{u8"°", "deg"}, mag_ratio<1, 180> * π * si::radian> {} degree;
// ...

// historical names for decimal multiples and submultiples of SI units
inline constexpr struct barn : named_unit<"b", mag_power<10, -28> * square(si::metre)> {} barn;
inline constexpr struct litre : named_unit<"L", cubic(si::deci<si::metre>)> {} litre;
// ...

// internationally recognised units that are not decimal multiples or submultiples of SI units
using codata::dalton;
inline constexpr struct nautical_mile : named_unit<"nmi", mag<1852> * si::metre> {} nautical_mile;
inline constexpr struct electronvolt : named_unit<"eV", mag_ratio<1'602'176'634, 1'000'000'000> * mag_power<10, -19> * si::joule> {} electronvolt;
// ...

// units used in specialized technical disciplines
inline constexpr struct var : named_unit<"var", si::volt * si::ampere, kind_of<isq::reactive_power>> {} var;

}
```

The units in general use with the SI are also available in `si`, and their symbols in
`si::unit_symbols`: `min`, `h`, `d`, `deg`, `arcmin`, `arcsec`, `a`, `ha`, `l`, `L`, `t`,
`bar`, `au`, and `eV`. These are the same entities as in `non_si`, so both spellings can
be mixed. `si` doesn't provide the others: the barn, the angstrom, the gal, the nautical
mile, the knot, and the var serve particular fields, and the dalton has a measured value
(`si::dalton` and `si::unit_symbols::Da` are deprecated).

The dalton is the only one with a measured value. The Brochure takes it from the current
CODATA adjustment, so `non_si::dalton` is the `dalton` of the current adjustment of the
[CODATA](codata.md) system, and `codata::codata2018::dalton` names an earlier one.


## SI Defining Constants

Since the 2019 redefinition, the SI is defined in terms of exact values for seven defining
constants. These are provided in **mp-units**:

```cpp
// snippet-template: si_excerpt
namespace mp_units::si::inline si2019 {

inline constexpr struct hyperfine_structure_transition_frequency_of_cs :
  named_constant<{u8"Δν_Cs", "dv_Cs"}, mag<9'192'631'770> * hertz> {}
  hyperfine_structure_transition_frequency_of_cs;

inline constexpr struct speed_of_light_in_vacuum :
  named_constant<"c", mag<299'792'458> * metre / second> {}
  speed_of_light_in_vacuum;

inline constexpr struct planck_constant :
  named_constant<"h", mag_ratio<662'607'015, 1'000'000'000> * mag_power<10, -34> * joule * second> {}
  planck_constant;

inline constexpr struct elementary_charge :
  named_constant<"e", mag_ratio<1'602'176'634, 1'000'000'000> * mag_power<10, -19> * coulomb> {}
  elementary_charge;

inline constexpr struct boltzmann_constant :
  named_constant<"k", mag_ratio<1'380'649, 1'000'000> * mag_power<10, -23> * joule / kelvin> {}
  boltzmann_constant;

inline constexpr struct avogadro_constant :
  named_constant<{u8"N_A", "N_A"}, mag_ratio<602'214'076, 100'000'000> * mag_power<10, 23> / mole> {}
  avogadro_constant;

inline constexpr struct luminous_efficacy :
  named_constant<{u8"K_cd", "K_cd"}, mag<683> * lumen / watt> {}
  luminous_efficacy;

}
```

!!! note

    The `si2019` nested namespace indicates these values are from the 2019 SI definition.
    This allows for future updates if the constants are ever redefined.

## Measured Constants (CODATA)

Those seven are the only constants the SI fixes exactly. Everything else is *measured*, so
its value carries a relative standard uncertainty and shifts with each CODATA adjustment.
Those constants are not part of this system. They live in [CODATA](codata.md), a separate
one you include when you want them, so that `<mp-units/systems/si.h>` stays as cheap as it
is for the many translation units that never name one.

## Header Files

When not using C++ modules, the SI system is exposed through a set of headers under
`<mp-units/systems/si/...>`. Choose the headers that match your use case to keep
compile times as low as possible.

### Umbrella header — `<mp-units/systems/si.h>`

```cpp
#include <mp-units/systems/si.h>
```

The all-in-one header. It pulls in everything the SI system offers:

- all SI units, prefixes and SI-defining constants
- all short-name unit symbols (e.g. `m`, `km`, `Hz`) via `si::unit_symbols`
- `<chrono>` interoperability (hosted only)
- SI `math.h` overloads of `<cmath>` functions for quantities (hosted only)
- [`invoke_with_prefixed`][mp_units::si::invoke_with_prefixed] and
  [`prefix_range`][mp_units::si::prefix_range] utilities (hosted only)

**When to use:** when SI breadth matters more than compile time: a prototype, a short
example, or a translation unit that really uses most of what is listed above. It is the
convenient choice, not the cheapest one; every translation unit that includes it pays for
all of it.

### Lean umbrella — `<mp-units/systems/si/core.h>`

```cpp
#include <mp-units/systems/si/core.h>
```

A lighter umbrella that includes units, prefixes, and the essential unit symbols, but
deliberately omits the full `unit_symbols.h`, `constants.h`, `chrono.h`, `math.h`, and
`prefix_utils.h`.

**When to use:** by default, in any code that cares about compile time, and add the
specific headers below (`si/constants.h`, `si/math.h`, ...) only when you use what they
provide. It matters most in headers, because everyone who includes your header pays for
what you include, but a `.cpp` file gains from it just as much. Also the recommended
include for other system headers that build on top of SI (e.g. CGS, imperial).

### Individual headers

Use these when you need only a specific slice of the SI system.

- `<mp-units/systems/si/prefixes.h>`

    Provides only the 24 SI prefix class templates (`quecto_` … `quetta_`) and their
    corresponding variable templates (`quecto` … `quetta`).
    Does **not** bring in any units, constants, or runtime utilities.

    ```cpp
    #include <mp-units/systems/si/prefixes.h>
    ```

    **When to use:** when defining a new unit system that needs SI prefixes but none
    of the SI units themselves (e.g., HEP).

- `<mp-units/systems/si/units.h>`

    Provides all SI named units (base and derived).
    Depends on `prefixes.h` and the ISQ quantity definitions.

    ```cpp
    #include <mp-units/systems/si/units.h>
    ```

- `<mp-units/systems/si/non_si.h>`

    Provides the non-SI units of the SI Brochure (`non_si::minute`, `non_si::litre`,
    `non_si::dalton`, …) with their unit symbols, and the ones of them that `si`
    provides as well (see [Non-SI Units](#non-si-units)).
    Depends on `units.h` and on the dalton of the current CODATA adjustment.

    ```cpp
    #include <mp-units/systems/si/non_si.h>
    ```

- `<mp-units/systems/si/constants.h>`

    Provides the seven SI-defining constants from the 2019 redefinition
    (`si::speed_of_light_in_vacuum`, `si::planck_constant`, etc.) in the inline
    namespace `si::si2019` and a few more directly in the `si` namespace.
    Depends on `units.h`. The *measured* constants are in the [CODATA](codata.md)
    system.

    ```cpp
    #include <mp-units/systems/si/constants.h>
    ```

- `<mp-units/systems/si/unit_symbols_essential.h>`

    Opens `namespace mp_units::si::unit_symbols` and defines short-name `inline
    constexpr` variables for every unprefixed SI unit (`m`, `s`, `kg`, `Hz`, `Pa`,
    `deg_C`, …), and includes `non_si.h` for the symbols of the non-SI units that `si`
    provides (`h`, `min`, …). It also defines the prefixed spellings that are standard
    practice in some domain — `fm` and `nm` in physics, `ns` in
    electronics, `hPa` in meteorology, `MPa` in materials, `kHz`…`THz` in signals,
    the `pF`…`mF` capacitor and `mΩ`…`GΩ` resistor decades, `µSv` in radiation
    protection, and so on.

    ```cpp
    #include <mp-units/systems/si/unit_symbols_essential.h>

    using namespace mp_units::si::unit_symbols;
    quantity length = 5 * km;
    ```

    **When to use:** by default, including in library headers. It is already included
    by `si/core.h`.

- `<mp-units/systems/si/unit_symbols.h>`

    Includes the header above and extends it to the complete matrix of all 24 SI
    prefixes over every prefixable unit (`qm`…`Qm`, `qkat`…`Qkat`, …).

    !!! warning

        Every prefixed symbol is a distinct type instantiated at parse time, and the
        full matrix has 671 of them — more than all the SI unit definitions put
        together, and about four times what the essential header costs.

    ```cpp
    #include <mp-units/systems/si/unit_symbols.h>

    using namespace mp_units::si::unit_symbols;
    quantity capacitance = 5 * daF;
    ```

    **When to use:** when you need a prefix the essential header does not carry. Both
    headers spell the same types, so mixing them is fine and moving from one to the
    other changes nothing but compile time.

- `<mp-units/systems/si/chrono.h>` *(hosted only)*

    Provides interoperability between `std::chrono::duration` / `std::chrono::time_point`
    and **mp-units** quantities. Includes `<chrono>`.

    ```cpp
    #include <mp-units/systems/si/chrono.h>

    auto d = std::chrono::seconds{5};
    quantity t = d;  // quantity<si::second, std::int64_t>
    ```

- `<mp-units/systems/si/math.h>` *(hosted only)*

    Provides quantity-aware overloads of the `<cmath>` transcendental and rounding
    functions (`sin`, `cos`, `pow`, `sqrt`, `floor`, `ceil`, …) that are aware of
    angular-measure semantics.

    ```cpp
    #include <mp-units/systems/si/math.h>

    quantity angle = 30 * deg;
    auto sine = si::sin(angle);  // converts to radians internally
    ```

- `<mp-units/systems/si/prefix_utils.h>` *(hosted only)*

    Provides the `prefix_range` enum and the `invoke_with_prefixed` function template,
    which automatically selects the most readable SI prefix for a quantity and calls
    a user-supplied functor with the rescaled value.

    ```cpp
    #include <mp-units/systems/si/prefix_utils.h>

    invoke_with_prefixed([](auto q) { std::cout << q << "\n"; }, 0.005 * m, m);
    // prints: 5 mm
    ```

### At a glance

| Header                        | Units | Prefixes | Constants |  Symbols  | chrono | math | prefix_utils |
|-------------------------------|:-----:|:--------:|:---------:|:---------:|:------:|:----:|:------------:|
| `si.h`                        |   ✓   |    ✓     |     ✓     |    all    |   ✓    |  ✓   |      ✓       |
| `si/core.h`                   |   ✓   |    ✓     |     —     | essential |   —    |  —   |      —       |
| `si/prefixes.h`               |   —   |    ✓     |     —     |     —     |   —    |  —   |      —       |
| `si/units.h`                  |   ✓   |    ✓     |     —     |     —     |   —    |  —   |      —       |
| `si/constants.h`              |   ✓   |    ✓     |     ✓     |     —     |   —    |  —   |      —       |
| `si/unit_symbols_essential.h` |   ✓   |    ✓     |     —     | essential |   —    |  —   |      —       |
| `si/unit_symbols.h`           |   ✓   |    ✓     |     —     |    all    |   —    |  —   |      —       |
| `si/chrono.h`                 |   ✓   |    ✓     |     —     |     —     |   ✓    |  —   |      —       |
| `si/math.h`                   |   ✓   |    ✓     |     —     |     —     |   —    |  ✓   |      —       |
| `si/prefix_utils.h`           |   —   |    ✓     |     —     |     —     |   —    |  ✓   |      ✓       |

!!! note "Freestanding environments"

    Headers marked *hosted only* (`chrono.h`, `math.h`, `prefix_utils.h`) require a
    hosted C++ standard library and are silently excluded when `MP_UNITS_HOSTED` is
    not set. The remaining headers are safe to use in freestanding environments.


## Usage Examples

### Basic Calculations

```cpp
using namespace mp_units;
using namespace mp_units::si::unit_symbols;

// Simple calculations
quantity distance = 100 * m;
quantity time = 5 * s;
quantity speed = distance / time;                 // 20 m/s

// Using derived units
quantity force = 10 * N;
quantity displacement = 2 * m;
quantity work = force * displacement;             // 20 J

// Unit conversions
quantity speed_kmph = speed.in<double>(km / h);   // 72 km/h
```

### Strong Typing with ISQ

```cpp
using namespace mp_units;
using namespace mp_units::si::unit_symbols;

// Strong quantity types from ISQ
quantity height = isq::height(1.8 * m);
quantity mass = isq::mass(75 * kg);
quantity walking_speed = isq::speed(1.4 * m / s);

// Dimensional analysis ensures correctness
quantity kinetic_energy = 0.5 * mass * pow<2>(walking_speed);
// Energy in joules
std::cout << kinetic_energy.in(J) << "\n";        // 73.5 J
```


## References

- [SI Systems Reference](../../reference/systems_reference/systems/si.md) - Complete
  list of units, prefixes, and point origins
- [Systems of Units](../framework_basics/systems_of_units.md) - Framework basics
- [SI Brochure (9th edition)](https://www.bipm.org/en/publications/si-brochure)
- [International System of Quantities (ISQ)](isq.md)
