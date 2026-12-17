# Text Output

Besides dimensional analysis and unit conversions, the library strives to print quantities
in the most user-friendly way. You can print the entire quantity or selected parts
(numerical value, unit, or dimension).

## Predefined symbols

Dimensions, units, prefixes, and constants require text symbols that the framework
composes to express dimensions and units of derived quantities.

=== "Dimensions"

    ```cpp
    inline constexpr struct dim_length : base_dimension<"L"> {} dim_length;
    inline constexpr struct dim_mass : base_dimension<"M"> {} dim_mass;
    inline constexpr struct dim_time : base_dimension<"T"> {} dim_time;
    inline constexpr struct dim_electric_current : base_dimension<"I"> {} dim_electric_current;
    inline constexpr struct dim_thermodynamic_temperature : base_dimension<{u8"Θ", "O"}> {} dim_thermodynamic_temperature;
    inline constexpr struct dim_amount_of_substance : base_dimension<"N"> {} dim_amount_of_substance;
    inline constexpr struct dim_luminous_intensity : base_dimension<"J"> {} dim_luminous_intensity;
    ```

=== "Units"

    ```cpp
    // snippet-template: si_excerpt
    inline constexpr struct second : named_unit<"s", kind_of<isq::duration>> {} second;
    inline constexpr struct metre : named_unit<"m", kind_of<isq::length>> {} metre;
    inline constexpr struct gram : named_unit<"g", kind_of<isq::mass>> {} gram;
    inline constexpr auto kilogram = kilo<gram>;

    inline constexpr struct newton : named_unit<"N", kilogram * metre / square(second)> {} newton;
    inline constexpr struct joule : named_unit<"J", newton * metre> {} joule;
    inline constexpr struct watt : named_unit<"W", joule / second> {} watt;
    inline constexpr struct coulomb : named_unit<"C", ampere * second> {} coulomb;
    inline constexpr struct volt : named_unit<"V", watt / ampere> {} volt;
    inline constexpr struct farad : named_unit<"F", coulomb / volt> {} farad;
    inline constexpr struct ohm : named_unit<{u8"Ω", "ohm"}, volt / ampere> {} ohm;
    ```

=== "Prefixes"

    ```cpp
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct micro_ : prefixed_unit<{u8"µ", "u"}, mag_power<10, -6>, U{}> {};
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct milli_ : prefixed_unit<"m", mag_power<10, -3>, U{}> {};
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct centi_ : prefixed_unit<"c", mag_power<10, -2>, U{}> {};
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct deci_  : prefixed_unit<"d", mag_power<10, -1>, U{}> {};
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct deca_  : prefixed_unit<"da", mag_power<10, 1>, U{}> {};
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct hecto_ : prefixed_unit<"h", mag_power<10, 2>, U{}> {};
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct kilo_  : prefixed_unit<"k", mag_power<10, 3>, U{}> {};
    template<PrefixableUnit U> requires(!std::is_const_v<U>) struct mega_  : prefixed_unit<"M", mag_power<10, 6>, U{}> {};
    ```

=== "Constants"

    ```cpp
    // snippet-template: si_excerpt
    inline constexpr struct hyperfine_structure_transition_frequency_of_cs : named_constant<{u8"Δν_Cs", "dv_Cs"}, mag<9'192'631'770> * hertz> {} hyperfine_structure_transition_frequency_of_cs;
    inline constexpr struct speed_of_light_in_vacuum : named_constant<"c", mag<299'792'458> * metre / second> {} speed_of_light_in_vacuum;
    inline constexpr struct planck_constant : named_constant<"h", mag_ratio<662'607'015, 100'000'000> * mag_power<10, -34> * joule * second> {} planck_constant;
    inline constexpr struct elementary_charge : named_constant<"e", mag_ratio<1'602'176'634, 1'000'000'000> * mag_power<10, -19> * coulomb> {} elementary_charge;
    inline constexpr struct boltzmann_constant : named_constant<"k", mag_ratio<1'380'649, 1'000'000> * mag_power<10, -23> * joule / kelvin> {} boltzmann_constant;
    inline constexpr struct avogadro_constant : named_constant<"N_A", mag_ratio<602'214'076, 100'000'000> * mag_power<10, 23> / mole> {} avogadro_constant;
    inline constexpr struct luminous_efficacy : named_constant<"K_cd", mag<683> * lumen / watt> {} luminous_efficacy;
    ```

!!! important

    Two symbols always have to be provided if the primary symbol contains characters
    outside of the [basic literal character set](https://en.cppreference.com/w/cpp/language/charset).
    The first must be provided as a UTF-8 literal and may contain any Unicode characters.
    The second one must provide an alternative spelling and only use characters from
    within of [basic literal character set](https://en.cppreference.com/w/cpp/language/charset).

!!! note

    Unicode provides only a minimal set of characters available as subscripts, which are
    often used to differentiate various constants and quantities of the same kind. To
    workaround this issue, **mp-units** uses the '_' character to specify that the
    following characters should be considered a subscript of the symbol.

!!! tip

    For older compilers, it might be required to specify a
    [`symbol_text`][mp_units::symbol_text] class explicitly
    template name to initialize it with two symbols:

    ```cpp
    // snippet-template: si_excerpt
    inline constexpr struct ohm : named_unit<symbol_text{u8"Ω", "ohm"}, volt / ampere> {} ohm;
    ```


## Symbols for derived entities

### `character_set`

[ISQ](../../reference/glossary.md#isq) and [SI](../../reference/glossary.md#si) standards
always specify symbols using Unicode characters. This is why it is the default and primary
target for text output. However, in some applications or environments, output limited to
the [basic literal character set](https://en.cppreference.com/w/cpp/language/charset) can
be preferred by users.

This is why the library lets you select, with the
[`character_set`][mp_units::character_set] enumeration, the character set a symbol is
rendered in:

```cpp
enum class character_set {
  unicode,  // µs; m³;  L²MT⁻³
  basic     // us; m^3; L^2MT^-3
};
```

!!! note

    This names a *character set*, not an encoding. It says which characters a symbol may use,
    and leaves how they are encoded to the output type.

### Symbols of derived dimensions

#### `dimension_symbol_formatting`

[`dimension_symbol_formatting`][mp_units::dimension_symbol_formatting] is a data type
describing the configuration of the symbol generation algorithm.

```cpp
struct dimension_symbol_formatting {
  character_set char_set = character_set::unicode;
};
```

#### `dimension_symbol()`

[`dimension_symbol`][mp_units::dimension_symbol] returns a
`std::basic_string_view<CharT>` with the symbol of a dimension for the provided
configuration:

```cpp
template<dimension_symbol_formatting fmt = dimension_symbol_formatting{}, typename CharT = char, Dimension D>
[[nodiscard]] consteval std::basic_string_view<CharT> dimension_symbol(D);
```

For example:

```cpp
static_assert(dimension_symbol<{.char_set = character_set::basic}>(get_dimension(isq::power)) == "L^2MT^-3");
```

#### `dimension_symbol_to()`

[`dimension_symbol_to`][mp_units::dimension_symbol_to] inserts the generated dimension
symbol into the output text iterator at runtime.

```cpp
template<typename CharT = char, std::output_iterator<CharT> Out, Dimension D>
constexpr Out dimension_symbol_to(Out out, D d,
                                  const dimension_symbol_formatting& fmt = dimension_symbol_formatting{});
```

For example:

```cpp
std::string txt;
dimension_symbol_to(std::back_inserter(txt), get_dimension(isq::power), {.char_set = character_set::basic});
std::cout << txt << "\n";
```

The above prints:

```text
L^2MT^-3
```


### Symbols of derived units

#### `unit_symbol_formatting`

[`unit_symbol_formatting`][mp_units::unit_symbol_formatting] is a data type describing the
configuration of the symbol generation algorithm. It contains three orthogonal fields,
each with a default value.

```cpp
enum class unit_symbol_solidus {
  one_denominator,  // m/s;   kg m⁻¹ s⁻¹
  always,           // m/s;   kg/(m s)
  never             // m s⁻¹; kg m⁻¹ s⁻¹
};

enum class unit_symbol_separator {
  space,          // kg m²/s²
  half_high_dot   // kg⋅m²/s²  (valid only for the `unicode` character set)
};

struct unit_symbol_formatting {
  character_set char_set = character_set::unicode;
  unit_symbol_solidus solidus = unit_symbol_solidus::one_denominator;
  unit_symbol_separator separator = unit_symbol_separator::space;
};
```

[`unit_symbol_solidus`][mp_units::unit_symbol_solidus] impacts how the division of unit
symbols is being presented in the text output. By default, the '/' will be printed if only
one unit component is in the denominator. Otherwise, the exponent syntax will be used.

[`unit_symbol_separator`][mp_units::unit_symbol_separator] specifies how multiple
multiplied units should be separated from each other. By default, the space (' ') will be
used as a separator.

#### `unit_symbol()`

[`unit_symbol`][mp_units::unit_symbol] returns a `std::basic_string_view<CharT>` with the
symbol of a unit for the provided configuration:

```cpp
template<unit_symbol_formatting fmt = unit_symbol_formatting{}, typename CharT = char, Unit U>
[[nodiscard]] consteval std::basic_string_view<CharT> unit_symbol(U);
```

For example:

```cpp
static_assert(unit_symbol<{.solidus = unit_symbol_solidus::never,
                           .separator = unit_symbol_separator::half_high_dot}>(kg * m / s2) == "kg⋅m⋅s⁻²");
```

#### `unit_symbol_to()`

[`unit_symbol_to`][mp_units::unit_symbol_to] inserts the generated unit symbol into the
output text iterator at runtime.

```cpp
template<typename CharT = char, std::output_iterator<CharT> Out, Unit U>
constexpr Out unit_symbol_to(Out out, U u, const unit_symbol_formatting& fmt = unit_symbol_formatting{});
```

For example:

```cpp
std::string txt;
unit_symbol_to(std::back_inserter(txt), kg * m / s2,
               {.solidus = unit_symbol_solidus::never, .separator = unit_symbol_separator::half_high_dot});
std::cout << txt << "\n";
```

The above prints:

```text
kg⋅m⋅s⁻²
```


## Symbols of scaled units

In most cases [scaled units are hidden behind named units](systems_of_units.md#scaled-units).
However, there are a few real-life where a user directly faces a scaled unit. For example:

```cpp
constexpr Unit auto L_per_100km = L / (mag<100> * km);
```

The above is a derived unit of litre divided by a scaled unit of 100 kilometers. As we can
see a scaled unit has a magnitude and a reference unit. To denote the scope of such
a unit, we enclose it in `[...]`. For example, the following:

```cpp
// snippet-continues
std::cout << 6.7 * L_per_100km << "\n";
```

prints:

```text
6.7 L/[100 km]
```


## Symbols of common units

Some [common units](systems_of_units.md#common-units) expressed with a specialization of the
[`common_unit`][mp_units::common_unit] class template need special printing rules for
their symbols. As they represent a minimum set of equivalent common units resulting from
the addition or subtraction of multiple quantities, we print all of them as a scaled
version of the source unit. For example, the following:

```cpp
// snippet-template: systems
using namespace mp_units::yard_pound::unit_symbols;
std::cout << 1 * km + 1 * mi << "\n";
std::cout << 1 * nmi + 1 * mi << "\n";
std::cout << 1 * km / h + 1 * m / s << "\n";
std::cout << 1. * rad + 1. * deg << "\n";
```

prints:

```text
40771 [(1/15625 km), (1/25146 mi)]
108167 [(1/50292 mi), (1/57875 nmi)]
23 [(1/5 km/h), (1/18 m/s)]
183.142 [(1/π°), (1/180 rad)]
```

Thanks to the above, it might be easier for the user to reason about the magnitude of the
resulting unit and its impact on the value stored in the quantity.

!!! note

    It is important to note that this output is provided only for intermediate results of the
    equations, as shown above. A user usually knows which unit should be used, and explicit
    conversion can be made to achieve that. For example:

    ```cpp
    // snippet-template: systems
    using namespace mp_units::yard_pound::unit_symbols;
    std::cout << (1 * km + 1 * mi).in<double>(km) << "\n";
    ```

    prints:

    ```text
    2.60934 km
    ```

## No space before the unit symbol

The [SI Brochure](../../reference/bibliography.md#SIBrochure) says:

!!! quote "SI Brochure"

    The numerical value always precedes the unit and a space is always used to separate the unit from
    the number. ... The only exceptions to this rule are for the unit symbols for degree, minute and
    second for plane angle, `°`, `′` and `″`, respectively, for which no space is left between the
    numerical value and the unit symbol.

The library prints [`non_si::degree`][mp_units::non_si::degree],
[`non_si::arcminute`][mp_units::non_si::arcminute],
[`non_si::arcsecond`][mp_units::non_si::arcsecond] and
[`angular::degree`][mp_units::angular::degree] with no space, and
[`angular::gradian`][mp_units::angular::gradian] too, as its superscript symbol `ᵍ` is
written the same way. Each of them, and any other unit to be printed with no space, passes
[`no_space_before_unit_symbol`][mp_units::no_space_before_unit_symbol] to
[`named_unit`][mp_units::named_unit]:

```cpp
// right ascension in astronomy is written as 5ʰ 35ᵐ, with no space
inline constexpr struct hour_angle final :
  named_unit<symbol_text{u8"ʰ", "h"}, mag<15> * non_si::degree,
             no_space_before_unit_symbol> {} hour_angle;

std::cout << 5 * hour_angle << '\n';  // 5ʰ
```

!!! info

    The API reference of
    [`no_space_before_unit_symbol`][mp_units::no_space_before_unit_symbol] says where the
    tag goes among the arguments of `named_unit` and how a unit defined in terms of such
    a unit is printed.

!!! note

    The above works only for [the default formatting](#default-formatting) or for the format
    strings that use `%?` placement field (`std::format("{}", q)` is equivalent to
    `std::format("{:%N%?%U}", q)`).

    A custom format specification without `%?`, such as `std::format("{:%N %U}", q)`, prints
    exactly what it says for every unit, so `{:%N %U}` puts a space before `°` too.


## Output streams

!!! tip

    The output streaming support is opt-in and can be enabled by including the `<mp-units/ostream.h>`
    header file.

The easiest way to print a dimension, unit, or quantity is to provide its object to the
output stream:

```cpp
// snippet-after: docs/users_guide/framework_basics/generic_interfaces.md#avg-speed
using namespace mp_units::yard_pound::unit_symbols;
const QuantityOf<isq::speed> auto v1 = avg_speed(220. * km, 2 * h);
const QuantityOf<isq::speed> auto v2 = avg_speed(140. * mi, 2 * h);
std::cout << v1 << '\n';            // 110 km/h
std::cout << v2 << '\n';            // 70 mi/h
std::cout << v2.unit << '\n';       // mi/h
std::cout << v2.dimension << '\n';  // LT⁻¹
```

The text output will always print the value using the default formatting for this entity.

!!! important "Important: Don't assume a unit"

    Remember that when we deal with a quantity of an "unknown" (e.g., `auto`) type, it is a good
    practice to always [convert the unit to the expected one](value_conversions.md#value-conversions)
    before passing it to the text output:

    ```cpp
    // snippet-continues
    std::cout << v1.in(km / h) << '\n';       // 110 km/h
    std::cout << v1.in(m / s) << '\n';        // 30.5556 m/s
    ```


### Output stream formatting

Only basic formatting can be applied to output streams. It includes control over width, fill,
and alignment.

The numerical value of the quantity will be printed according to the current stream state
and standard manipulators may be used to customize that (assuming that the underlying
representation type respects them).

```cpp
std::cout << "|" << std::setw(10) << 123 * m << "|\n";                       // |     123 m|
std::cout << "|" << std::setw(10) << std::left << 123 * m << "|\n";          // |123 m     |
std::cout << "|" << std::setw(10) << std::setfill('*') << 123 * m << "|\n";  // |123 m*****|
```

!!! note

    To have more control over the formatting of the quantity that is printed with the output
    stream just use `std::cout << std::format(...)`.


## Text formatting

The library provides custom formatters for `std::format` facility, which allows
fine-grained control over what and how it is being printed in the text output.

!!! tip

    The text formatting facility support is opt-in and can be enabled by including the
    `<mp-units/format.h>` header file.

Dimensions, units, and quantities can also be formatted with a `wchar_t` format string,
such as `std::format(L"{}", q)`, and printed to a `std::wostream`. With {fmt}, a `wchar_t`
format string needs `<fmt/xchar.h>`, and a nested replacement field in a `default-spec`
can't be combined with a quantity width, as in `fmt::format(L"{1:>14:N[.{0}f]}", 2, q)`.

### Controlling width, fill, and alignment

Formatting grammar for all the entities provides control over width, fill, and alignment.
The C++ standard grammar tokens `fill-and-align` and `width` are being used. They treat the
entity as a contiguous text to be aligned. For example, here are a few examples of the
quantity numerical value and symbol formatting:

```cpp
std::println("|{:0}|", 123 * m);     // |123 m|
std::println("|{:10}|", 123 * m);    // |     123 m|
std::println("|{:<10}|", 123 * m);   // |123 m     |
std::println("|{:>10}|", 123 * m);   // |     123 m|
std::println("|{:^10}|", 123 * m);   // |  123 m   |
std::println("|{:*<10}|", 123 * m);  // |123 m*****|
std::println("|{:*>10}|", 123 * m);  // |*****123 m|
std::println("|{:*^10}|", 123 * m);  // |**123 m***|
```

It is important to note that in the second line above, the quantity text is aligned to
the right by default, which is consistent with the formatting of numeric types. Units and
dimensions behave as text and, thus, are aligned to the left by default.

!!! note

    [`std::println` is a C++23 facility](https://en.cppreference.com/w/cpp/io/print). In case we
    do not have access to C++23, we can obtain the same output with:

    ```cpp
    // snippet-template: none (pseudo-code: `<format-string>` and `<format-args>` are placeholders)
    std::cout << std::format("<format-string>\n", <format-args>);
    ```

### Dimension formatting

```ebnf
dimension-format-spec = [fill-and-align], [width], [dimension-spec];
dimension-spec        = [character-set];
character-set         = 'U' | 'P';
```

In the above grammar:

- `fill-and-align` and `width` tokens are defined in the [format.string.std](https://wg21.link/format.string.std)
  chapter of the C++ standard specification,
- `character-set` token selects the character set the symbol is rendered in:
    - `U` (default) uses the **Unicode** symbols defined by [@ISO80000] (e.g., `LT⁻²`),
    - `P` restricts output to the **basic** character set (e.g., `LT^-2`).

Dimension symbols of some quantities are specified to use Unicode signs by the
[ISQ](../../reference/glossary.md#isq) (e.g., `Θ` symbol for the _thermodynamic temperature_
dimension). The library follows this by default. From the engineering point of view, sometimes
Unicode text might not be the best solution, as terminals of many (especially embedded) devices
can output only letters from the basic literal character set. In such a case, the dimension
symbol can be forced to be printed using such characters thanks to `character-set` token:

```cpp
std::println("{}", isq::dim_thermodynamic_temperature);   // Θ
std::println("{:P}", isq::dim_thermodynamic_temperature); // O
std::println("{}", get_dimension(isq::power));                 // L²MT⁻³
std::println("{:P}", get_dimension(isq::power));               // L^2MT^-3
```

### Unit formatting

```ebnf
unit-format-spec      = [fill-and-align], [width], [unit-spec];
unit-spec             = [character-set], [unit-symbol-solidus], [unit-symbol-separator]
                      | [character-set], [unit-symbol-separator], [unit-symbol-solidus]
                      | [unit-symbol-solidus], [character-set], [unit-symbol-separator]
                      | [unit-symbol-solidus], [unit-symbol-separator], [character-set]
                      | [unit-symbol-separator], [character-set], [unit-symbol-solidus]
                      | [unit-symbol-separator], [unit-symbol-solidus], [character-set];
unit-symbol-solidus   = '1' | 'a' | 'n';
unit-symbol-separator = 's' | 'd';
```

In the above grammar:

- `fill-and-align` and `width` tokens are defined in the [format.string.std](https://wg21.link/format.string.std)
  chapter of the C++ standard specification,
- `unit-symbol-solidus` token specifies how the division of units should look like:
    - '1' (default) outputs `/` only when there is only **one** unit in the denominator, otherwise
      negative exponents are printed (e.g., `m/s`, `kg m⁻¹ s⁻¹`)
    - 'a' **always** uses solidus (e.g., `m/s`, `kg/(m s)`)
    - 'n' **never** prints solidus, which means that negative exponents are always used
      (e.g., `m s⁻¹`, `kg m⁻¹ s⁻¹`)
- `unit-symbol-separator` token specifies how multiplied unit symbols should be separated:
    - 's' (default) uses **space** as a separator (e.g., `kg m²/s²`)
    - 'd' uses half-high **dot** (`⋅`) as a separator (e.g., `kg⋅m²/s²`) (an error with
      the basic character set, 'P')
- 'L' isn't accepted. It is reserved for possible future localization use in case the
  C++ standard library gets access to the ICU-like database.

!!! note

    The above grammar intended that the elements of `unit-spec` can appear in
    any order as they have unique characters. Users shouldn't have to remember the order of those tokens
    to control the formatting of a unit symbol.

Unit symbols of some quantities are specified to use Unicode signs by the [SI](../../reference/glossary.md#si)
 (e.g., `Ω` symbol for the _resistance_ quantity). The library follows this by default.
From the engineering point of view, Unicode text might not be the best solution sometimes,
as terminals of many (especially embedded) devices can output only letters from the basic
literal character set. In such a case, the unit symbol can be forced to be printed using
such characters thanks to
`character-set` token:

```cpp
std::println("{}", si::ohm);      // Ω
std::println("{:P}", si::ohm);    // ohm
std::println("{}", us);           // µs
std::println("{:P}", us);         // us
std::println("{}", m / s2);       // m/s²
std::println("{:P}", m / s2);     // m/s^2
```

Additionally, both ISO 80000 and [SI](../../reference/glossary.md#si) leave some freedom on
how to print unit symbols. This is why two additional tokens were introduced.

`unit-symbol-solidus` specifies how the division of units should look like. By default,
`/` will be used only when the denominator contains only one unit. However, with the 'a'
or 'n' options, we can force the facility to print the `/` character always (even when
there are more units in the denominator), or never, in which case a parenthesis will be
added to enclose all denominator
units.

```cpp
std::println("{}", m / s);          // m/s
std::println("{}", kg / m / s2);    // kg m⁻¹ s⁻²
std::println("{:a}", m / s);        // m/s
std::println("{:a}", kg / m / s2);  // kg/(m s²)
std::println("{:n}", m / s);        // m s⁻¹
std::println("{:n}", kg / m / s2);  // kg m⁻¹ s⁻²
```

The `unit-symbol-separator` token allows us to obtain the following outputs:

```cpp
std::println("{}", kg * m2 / s2);    // kg m²/s²
std::println("{:d}", kg * m2 / s2);  // kg⋅m²/s²
```

!!! note

    'd' can't be combined with 'P': the half-high dot isn't in the basic character set.


### Quantity formatting

```ebnf
quantity-format-spec        = [fill-and-align], [width], [quantity-specs], [defaults-specs];
quantity-specs              = conversion-spec;
                            | quantity-specs, conversion-spec;
                            | quantity-specs, literal-char;
literal-char                = ? any character other than '{', '}', or '%' ?;
conversion-spec             = '%', placement-type;
placement-type              = subentity-id | '?' | '%';
defaults-specs              = ':', default-spec-list;
default-spec-list           = default-spec;
                            | default-spec-list, default-spec;
default-spec                = subentity-id, '[' format-spec ']';
subentity-id                = 'N' | 'U' | 'D';
format-spec                 = ? as specified by the formatter for the argument type ?;
```

In the above grammar:

- `fill-and-align` and `width` tokens are defined in the [format.string.std](https://wg21.link/format.string.std)
  chapter of the C++ standard specification,
- `placement-type` token specifies which entity should be put and where:
    - 'N' inserts a default-formatted numerical value of the quantity,
    - 'U' inserts a default-formatted unit of the quantity,
    - 'D' inserts a default-formatted dimension of the quantity,
    - '?' inserts a space between the number and a unit, unless the unit is
      [`one`][mp_units::one] or was
      defined with [`no_space_before_unit_symbol`](#no-space-before-the-unit-symbol),
    - '%' just inserts '%' character.
- `defaults-specs` token allows overwriting defaults for the underlying formatters with the
  custom format string. Each override starts with a subentity identifier ('N', 'U', or 'D')
  followed by the format string enclosed in square brackets. Each identifier may appear
  only once. A nested replacement field inside the brackets, such as `N[.{}f]`, is not
  supported.

#### Two levels of format specification

The grammar above introduces a two-level design that may initially look unfamiliar, so it
is worth describing in detail. A [`quantity`][mp_units::quantity] is a wrapper over
a numerical value tagged with a unit (and, indirectly, a dimension). When formatting it,
there are two independent concerns, and each `:` delimiter opens the section that
addresses one of them:

- The first `:` (as in any `std::format` replacement field) starts the **quantity-level**
  format specification. Here we provide `fill-and-align` and `width` that treat the entire
  quantity output as one contiguous piece of text, and `quantity-specs` — a small layout
  language built from the `%N`, `%U`, `%D`, `%?`, and `%%` placeholders — that decides
  _which_ components (numerical value, unit, dimension) are printed and _how_ they are
  arranged.
- The second `:` starts the **component-level** format specifications (`defaults-specs`).
  A `quantity` is only a numerical wrapper. It does not — and should not — assume any
  knowledge about the format-spec grammar of the representation type it stores. This is why
  the specs provided in `N[...]`, `U[...]`, and `D[...]` are not interpreted by the quantity
  formatter at all. They are forwarded verbatim to the formatters of the respective
  components and processed there.

!!! question "Why `%N`, `%U`, and `%D`?"

    Unlike `std::chrono::duration`, which uses quite confusing `%Q`/`%q` for its value and unit,
    the library uses the self-explanatory `%N` (numerical value), `%U` (unit), and `%D` (dimension),
    where each letter directly evokes the component it inserts.

Separating the two concerns means that overriding how a single component is formatted does
not force us to respell the default quantity layout. For example, to round the number to
two decimal places while keeping the default arrangement of the components intact, it is
enough to leave the quantity-level spec empty and provide only the component-level override:

```cpp
std::println("{::N[.2f]}", 100. * km / (3 * h));  // 33.33 km/h
```

We did not have to write out the default `%N%?%U` layout just to attach a precision to the
number. Had numerical-value modifiers been embedded directly in the quantity format-spec
(as is the case for `std::chrono::duration`), every such customization would have required
repeating the entire default format string verbatim.

??? info "This two-level shape is not novel"

    The C++ standard library already uses it to format the elements of a range. For a range,
    the first `:` opens the range's own format spec, and the optional second `:` introduces a
    format spec that is forwarded to the formatter of each element:

    ```cpp
    std::vector v{1.2345, 2.3456, 3.4567};
    std::println("{}", v);        // [1.2345, 2.3456, 3.4567]
    std::println("{::.2f}", v);   // [1.23, 2.35, 3.46]
    std::println("{:n:.2f}", v);  // 1.23, 2.35, 3.46
    ```

    Here `.2f` after the second `:` is not interpreted by the range formatter — it is handed
    unchanged to the `double` formatter used for every element. The `quantity` formatter
    follows exactly the same principle, so users already familiar with formatting the contents
    of a container should find the `quantity` grammar consistent with their expectations.


#### Default formatting

To format `quantity` values, the formatting facility uses `quantity-format-spec`. If left
empty, the default formatting is applied. The same default formatting is also applied to
the output streams. This is why the following code lines produce the same output:

```cpp
std::cout << "Distance: " << 123 * km << "\n";
std::cout << std::format("Distance: {}\n", 123 * km);
std::cout << std::format("Distance: {:%N%?%U}\n", 123 * km);
```

!!! note

    For some quantities, the `{:%N %U}` format may provide a different output than the default one,
    as some units are defined with `no_space_before_unit_symbol` (e.g., `non_si::degree`).


#### Quantity numerical value, unit symbol, or both?

Thanks to the grammar provided above, the user can easily decide to either:

- print a whole quantity:

    ```cpp
    std::println("Speed: {}", 120 * km / h);
    ```

    ```text
    Speed: 120 km/h
    ```

- provide custom quantity formatting:

    ```cpp
    std::println("Speed: {:%N in %U}", 120 * km / h);
    ```

    ```text
    Speed: 120 in km/h
    ```

- provide custom formatting for components:

    ```cpp
    std::println("Speed: {::N[.2f]U[n]}", 100. * km / (3 * h));
    ```

    ```text
    Speed: 33.33 km h⁻¹
    ```

- print only specific components (numerical value, unit, or dimension):

    ```cpp
    std::println("Speed:\n- number: {0:%N}\n- unit: {0:%U}\n- dimension: {0:%D}", 120 * km / h);
    ```

    ```text
    Speed:
    - number: 120
    - unit: km/h
    - dimension: LT⁻¹
    ```

#### Formatting of the quantity numerical value

The representation type used as a numerical value of a quantity must provide its own formatter
specialization. It will be called by the quantity formatter with the format-spec provided
by the user in the `N` defaults specification.

In case we use C++ fundamental arithmetic types with our quantities the standard formatter
specified in [format.string.std](https://wg21.link/format.string.std) will be used. The rest
of this chapter assumes that it is the case and provides some usage examples.

`sign` token allows us to specify how the value's sign is being printed:

```cpp
std::println("{0},{0::N[+]},{0::N[-]},{0::N[ ]}", 1 * m);   // 1 m,+1 m,1 m, 1 m
std::println("{0},{0::N[+]},{0::N[-]},{0::N[ ]}", -1 * m);  // -1 m,-1 m,-1 m,-1 m
```

where:

- `+` indicates that a sign should be used for both non-negative and negative numbers,
- `-` indicates that a sign should be used for negative numbers and negative zero only
  (this is the default behavior),
- `<space>` indicates that a leading space should be used for non-negative numbers other
  than negative zero, and a minus sign for negative numbers and negative zero.

`precision` token is allowed only for floating-point representation types:

```cpp
std::println("{::N[.0]}", 1.2345 * m);   // 1 m
std::println("{::N[.1]}", 1.2345 * m);   // 1 m
std::println("{::N[.2]}", 1.2345 * m);   // 1.2 m
std::println("{::N[.3]}", 1.2345 * m);   // 1.23 m
std::println("{::N[.0f]}", 1.2345 * m);  // 1 m
std::println("{::N[.1f]}", 1.2345 * m);  // 1.2 m
std::println("{::N[.2f]}", 1.2345 * m);  // 1.23 m
```

`type` specifies how a value of the representation type is being printed.
For integral types:

```cpp
std::println("{::N[b]}", 42 * m);    // 101010 m
std::println("{::N[B]}", 42 * m);    // 101010 m
std::println("{::N[d]}", 42 * m);    // 42 m
std::println("{::N[o]}", 42 * m);    // 52 m
std::println("{::N[x]}", 42 * m);    // 2a m
std::println("{::N[X]}", 42 * m);    // 2A m
```

The above can be printed in an alternate version thanks to the `#` token:

```cpp
std::println("{::N[#b]}", 42 * m);   // 0b101010 m
std::println("{::N[#B]}", 42 * m);   // 0B101010 m
std::println("{::N[#o]}", 42 * m);   // 052 m
std::println("{::N[#x]}", 42 * m);   // 0x2a m
std::println("{::N[#X]}", 42 * m);   // 0X2A m
```

For floating-point values, the `type` token works as follows:

```cpp
std::println("{::N[a]}",   1.2345678 * m);      // 1.3c0ca2a5b1d5dp+0 m
std::println("{::N[.3a]}", 1.2345678 * m);      // 1.3c1p+0 m
std::println("{::N[A]}",   1.2345678 * m);      // 1.3C0CA2A5B1D5DP+0 m
std::println("{::N[.3A]}", 1.2345678 * m);      // 1.3C1P+0 m
std::println("{::N[e]}",   1.2345678 * m);      // 1.234568e+00 m
std::println("{::N[.3e]}", 1.2345678 * m);      // 1.235e+00 m
std::println("{::N[E]}",   1.2345678 * m);      // 1.234568E+00 m
std::println("{::N[.3E]}", 1.2345678 * m);      // 1.235E+00 m
std::println("{::N[g]}",   1.2345678 * m);      // 1.23457 m
std::println("{::N[g]}",   1.2345678e8 * m);    // 1.23457e+08 m
std::println("{::N[.3g]}", 1.2345678 * m);      // 1.23 m
std::println("{::N[.3g]}", 1.2345678e8 * m);    // 1.23e+08 m
std::println("{::N[G]}",   1.2345678 * m);      // 1.23457 m
std::println("{::N[G]}",   1.2345678e8 * m);    // 1.23457E+08 m
std::println("{::N[.3G]}", 1.2345678 * m);      // 1.23 m
std::println("{::N[.3G]}", 1.2345678e8 * m);    // 1.23E+08 m
std::println("{::N[f]}",   1.2345678 * m);      // 1.234568 m
std::println("{::N[f]}",   1.2345678e8 * m);    // 123456780.000000 m
std::println("{::N[.3f]}", 1.2345678 * m);      // 1.235 m
std::println("{::N[.3f]}", 1.2345678e8 * m);    // 123456780.000 m
std::println("{::N[F]}",   1.2345678 * m);      // 1.234568 m
std::println("{::N[F]}",   1.2345678e8 * m);    // 123456780.000000 m
std::println("{::N[.3F]}", 1.2345678 * m);      // 1.235 m
std::println("{::N[.3F]}", 1.2345678e8 * m);    // 123456780.000 m
```


## Text output for `quantity_point`

Text output is supported for [`quantity_point`][mp_units::quantity_point] only when its
point origin equals [`default_point_origin(R)`][mp_units::default_point_origin] — the
library-chosen default for the given reference.

- For references without an offset unit (e.g., `quantity_point<isq::length[m]>`),
  `default_point_origin` is
  [`natural_point_origin<QuantitySpec>`][mp_units::natural_point_origin], which represents
  the mathematical zero. The stored quantity is unambiguous and can be printed directly:

    ```cpp
    quantity_point qp{42 * m};
    std::cout << qp;                   // 42 m
    std::println("{}", qp);            // 42 m
    std::println("{:%N %U}", qp);      // 42 m
    ```

- For references whose unit carries a built-in origin (e.g., `quantity_point<deg_C>`),
  `default_point_origin` is the unit's canonical reference point
  ([`si::ice_point`][mp_units::si::ice_point]). The output matches the conventional
  notation — "20 °C" means 20 degrees above ice point, exactly as expected:

    ```cpp
    quantity_point temp = point<deg_C>(20.);
    std::cout << temp;                 // 20 °C
    std::println("{}", temp);          // 20 °C
    ```

In both cases the formatter accepts the same format specification as `quantity`.

Text output is **not** provided when a non-default origin is used
(e.g., `quantity_point<m, sea_level>`). The stored value is a displacement from a
domain-specific reference whose name the library cannot know. The same numeric value can
describe entirely different physical locations depending on the origin — "42 m" above sea
level, a mountain top, or the centre of Mars are all distinct points. Providing a
meaningful text representation would require origin-aware formatting that is beyond what
the library can infer from the type alone.

To print such a point, extract the displacement from a known origin explicitly and add
the appropriate label so the value is unambiguous:

```cpp
// snippet-after: docs/users_guide/framework_basics/the_affine_space.md#altitude-amsl
std::cout << altitude.quantity_ref_from(sea_level) << " AMSL";  // 42 m AMSL
```
