---
tags:
- Level - Intermediate
- System - SI
- System - ISQ
- Feature - Custom Quantities
- Feature - Faster-Than-Lightspeed Constants
- Feature - Physical Constants
- Feature - Quantity Concepts
- Feature - std::chrono Interop
- Feature - Unit Conversions
- Feature - Text Formatting
- Domain - Engineering
---

# Storage Tank Calculations with Custom Quantity Types

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

This example demonstrates how to create domain-specific quantity types with constrained
quantity equations, modeling a practical engineering problem: calculating _fill levels_,
_capacities_, and _flow rates_ for storage tanks.

## Key Concepts

### Custom Quantity Specifications

The library allows defining specialized quantity types that are more specific than
the base ISQ quantities:

```cpp
--8<-- "example/storage_tank.cpp:53:58"
```

**Why constrain quantity equations?**

- `horizontal_length` is explicitly a kind of `isq::length`, but it represents specifically
  horizontal measurements
- `horizontal_area` must be calculated as `horizontal_length * isq::width`, not just any
  two _lengths_
- This prevents mixing incompatible physical interpretations (e.g., vertical × vertical areas)

### Engineering Calculations with Quantities

The `StorageTank` class demonstrates practical engineering calculations with full dimensional
analysis:

```cpp
--8<-- "example/storage_tank.cpp:60:95"
```

Notice how:

- `filled_weight()` properly multiplies volume by density and gravitational acceleration
- `fill_level()` computes the height of the contents as `measured_mass / (density × base)`.
  The quotient is a _length_. mp-units defines `isq::volume` as a cube of _length_, not as
  an _area_ times a _height_, so the library can't derive the _height_ on its own, and
  `isq::height(...)` states it
- `spare_capacity()` computes remaining volume from geometric constraints

### Polymorphic Tank Shapes

The example shows how object-oriented design works naturally with quantities:

```cpp
--8<-- "example/storage_tank.cpp:98:113"
```

Different tank shapes can be modeled through inheritance while maintaining type safety and
dimensional correctness.

## Example Application

Monitoring a rectangular tank being filled with water:

```cpp
--8<-- "example/storage_tank.cpp:118"
```

**Sample Output:**

```text
fill height at 200 s = 0.04 m (20 % full)
full tank weight = 100 g₀ kg (980.665 N)
spare capacity at 200 s = 0.08 m³
input flow rate = 0.1 kg/s
float rise rate = 2e-04 m/s
tank full E.T.A. at current flow rate = 800 s
```

## Why This Matters

- **Domain Modeling**: Custom quantity types encode domain knowledge (horizontal vs
  vertical measurements)
- **Compile-Time Safety**: Invalid quantity equations are caught at compile time
- **Engineering Accuracy**: Complex formulas are automatically verified for dimensional correctness
- **Practical Applications**: Tank monitoring, fluid management, industrial process control

This pattern is valuable for any domain where specialized quantity types improve clarity
and safety.
