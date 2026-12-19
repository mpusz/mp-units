---
tags:
- Level - Intermediate
- System - SI
- Feature - Affine Space
- Feature - Text Formatting
- Domain - Embedded Systems
- Domain - Electronics
---

# Hardware Register Mapping with Quantity Points

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

An industrial sensor reports its measurement as an analog _voltage_ between −10 V and
+10 V. A microcontroller reads it through a 16-bit analog-to-digital converter (ADC), which
turns the _voltage_ into an integer and puts it in a hardware register. The firmware sees
only that integer, a count from 0 to 65534. This ADC reserves the value 65535 for
reporting an error.

The program works out which _voltage_ a count stands for. Count 0 is −10 V, 32767 is 0 V,
and 65534 is +10 V:

<!-- markdownlint-disable-next-line MD013 -->
![Register counts and the voltages they stand for](hw_voltage_mapping.svg){style="width:90%;display:block;margin:0 auto"}

One count is 20 V / 65534, about 305 µV. A count is a position on the ADC's scale, whose
origin is at −10 V, so the program models a reading as a `quantity_point`, as
[The Affine Space](../users_guide/framework_basics/the_affine_space.md) explains.

A _voltage_ as such can be added. It is a difference of two _electric potentials_, and the
_voltages_ of two batteries in series add. Two readings of this ADC can't be added.
0 counts plus 0 counts is 0 counts on the ADC's scale, but −10 V plus −10 V is −20 V. The
answer depends on where the scale puts its zero, so the library doesn't add two points. The
difference of two readings has a meaning on both scales. 65534 counts above count 0 is
20 V above −10 V. Such a difference is a delta. It converts to volts by the scaling alone.

## The scale

The program starts with the range of the sensor:

```cpp title="hw_voltage.cpp"
--8<-- "example/hw_voltage.cpp:45:48"
```

and with the encoding of the ADC. The error code is the largest value of the register, the
largest valid count is one below it, and the count of 0 V is in the middle of the range:

```cpp title="hw_voltage.cpp"
--8<-- "example/hw_voltage.cpp:50:56"
```

## The origin and the unit

The hardware scale has an origin and a unit of its own:

```cpp title="hw_voltage.cpp"
--8<-- "example/hw_voltage.cpp:60:66"
```

- `hw_voltage_origin` is the point at −10 V, defined relative to 0 V.
- `hw_voltage_unit`, printed as `hwV`, is one count: 20 V / 65534. Its definition names
  `hw_voltage_origin`, so a point in this unit is measured from −10 V by default, as a point
  in `si::degree_Celsius` is measured from the ice point.
- `hw_voltage_quantity_point` stores the count in a `std::uint16_t`, the type of the
  register.

## Reading the register

The register is a `volatile` variable. Here the program writes it to simulate the
hardware. On a device it is the memory-mapped register of the ADC, which changes on its
own:

```cpp title="hw_voltage.cpp"
--8<-- "example/hw_voltage.cpp:69:77"
```

Every read of a `volatile` object is a separate access that the compiler has to perform.
Reading the register twice, once for the error check and once for the conversion, could
check one sample and convert the next one. `read_hw_voltage` reads it once into a local
copy, checks the copy for the error code, and builds the point from the same copy. The
library doesn't require the copy. `point<hw_voltage_unit>(hw_voltage_value)` compiles as
well.

## The output

`print` shows a reading in both units:

```cpp title="hw_voltage.cpp"
--8<-- "example/hw_voltage.cpp:79:82"
```

A point in `hwV` is measured from the unit's own origin, so it prints as the count.
`in<double>(si::volt)` moves the point to the origin of volts, 0 V, the natural origin of
_voltage_, so it prints as a plain number of volts.

`main` simulates three readings: the bottom, the middle, and the top of the range. The last
line subtracts the bottom reading from the top one:

```cpp title="hw_voltage.cpp"
--8<-- "example/hw_voltage.cpp:84:"
```

```text
     0 hwV (-10 V)
 32767 hwV (  0 V)
 65534 hwV ( 10 V)
full-scale range: 65534 hwV (20 V)
```

The difference of two points is a `quantity`, not a `quantity_point`. Adding two readings
doesn't compile:

```cpp
// snippet-after: example/hw_voltage.cpp:decls
const quantity_point low = point<hw_voltage_unit>(voltage_hw_min);
const quantity_point mid = point<hw_voltage_unit>(voltage_hw_zero);
// auto sum = low + mid;  // ❌ two points don't add
```

## Related Concepts

- [The Affine Space](../users_guide/framework_basics/the_affine_space.md) - Detailed explanation
  of quantity points
- [GitHub Discussion #606](https://github.com/mpusz/mp-units/discussions/606) - Further discussion
  on hardware register mapping
