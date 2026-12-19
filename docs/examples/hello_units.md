---
tags:
- Level - Beginner
- System - Yard-Pound
- Feature - Text Formatting
- Feature - Quantity Concepts
- Feature - Unit Conversions
- Feature - Value Truncation
---

# Introduction to Quantities and Units

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

This is a really simple example showcasing the basic features of the **mp-units** library.
It demonstrates how to create quantities, perform calculations with them, convert between
units, and format output in various ways.

## Key Features Demonstrated

- Creating quantities with units
- Generic function templates with quantity concepts
- Quantity kinds vs. typed quantities
- Unit conversions (value-preserving and value-truncating)
- Text formatting and stream output

## Code Walkthrough

### Including Headers and Namespaces

First, we include the headers for:

- an International System of Quantities (ISQ),
- an International System of Units (SI),
- units derived from the Yard and Pound (1959 international agreement).

```cpp title="hello_units.cpp" linenums="12"
--8<-- "example/hello_units.cpp:39:41"
```

With C++ modules, `import mp_units;` replaces these three headers. The output code below
also needs `<mp-units/ext/format.h>`, `<iomanip>`, and `<iostream>`.

Also, to shorten the definitions, we "import" all the symbols from the `mp_units` namespace.

```cpp title="hello_units.cpp" linenums="17"
--8<-- "example/hello_units.cpp:44:44"
```

### Defining a Generic Speed Function

Next, we define a simple function that calculates the average _speed_ based on the
provided arguments of _path length_ and _duration_:

```cpp title="hello_units.cpp" linenums="19"
--8<-- "example/hello_units.cpp:46:49"
```

The above function template takes any quantities implicitly convertible to
`isq::path_length` and `isq::duration`, respectively. Those quantities can use any
compatible unit and a representation type. The function returns a result of a
straightforward equation and ensures that its quantity type is implicitly convertible to
`isq::speed`.

!!! tip

    Besides verifying the type returned from the function, constraining a generic return type
    is beneficial for users of such a function as it provides more information about what to
    expect from a function than just using `auto`.

### Using Unit Symbols

```cpp title="hello_units.cpp" linenums="24"
--8<-- "example/hello_units.cpp:51:54"
```

The above lines explicitly opt into using unit symbols from two systems of units.
As this introduces a lot of short identifiers into the current scope, it is not done
implicitly while including a header file.

### Creating and Converting Quantities

```cpp title="hello_units.cpp" linenums="29"
--8<-- "example/hello_units.cpp:56:63"
```

- Lines `29` & `30` create a quantity of kind `isq::length / isq::duration` with the numbers
  and units provided. Such quantities can be converted or assigned to any other quantity
  with a matching kind.
- Line `31` calls our function template with quantities of kind `isq::length` and
  `isq::duration` and number and units provided.
- Line `32` explicitly provides quantity types of the quantities passed to a function template.
  This time, those will not be quantity kinds anymore and will have
  [more restrictive conversion rules](../users_guide/framework_basics/simple_and_typed_quantities.md#quantity_cast-to-force-unsafe-conversions).
- Lines `33` & `34` change the units of `v3` and `v4` to `m / s` in a
  [value-preserving way](../users_guide/framework_basics/value_conversions.md#value-preserving-conversions)
  (floating-point representations are considered to be value-preserving).
- Line `35` does a [value-truncating conversion](../users_guide/framework_basics/value_conversions.md#value-truncating-conversions)
  of changing the underlying representation type from `double` to `int`. The `truncated`
  rounding policy states that dropping the fractional part is intended.
- Line `36` changes the unit of the integral `v1` to `m / s`. The factor from `km / h` to
  `m / s` is $5/18$, which isn't an integer, so `v1.in(m / s)` doesn't compile for an
  `int` representation, and the conversion needs a rounding policy too.

### Formatting Output

```cpp title="hello_units.cpp" linenums="38"
--8<-- "example/hello_units.cpp:65"
```

The above presents [various ways to print a quantity](../users_guide/framework_basics/text_output.md).
Both stream insertion operations and `std::format` facilities are supported.

!!! tip

    The example uses `MP_UNITS_STD_FMT` so that it also builds with compilers that don't
    support `std::format`, and when mp-units is configured to use the `{fmt}` library. The
    macro resolves to the `fmt` namespace in that case, and to `std` otherwise. Code that
    uses only `std::format` can call it directly.

    More about it can be found in the [Wide Compatibility](../how_to_guides/integration/wide_compatibility.md#mp_units_std_fmt)
    chapter.

## Related Concepts

<!-- markdownlint-disable MD013 -->
- [Quantity Concepts](../users_guide/advanced_topics/concepts.md#QuantityOf) - Understanding `QuantityOf`
- [Simple and Typed Quantities](../users_guide/framework_basics/simple_and_typed_quantities.md) - Quantity kinds vs. typed quantities
- [Value Conversions](../users_guide/framework_basics/value_conversions.md) - Different conversion types
- [Text Output](../users_guide/framework_basics/text_output.md) - Formatting quantities
