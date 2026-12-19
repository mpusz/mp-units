---
tags:
- Level - Intermediate
- System - SI
- System - ISQ
- Feature - Mathematical Operations
- Feature - Exponential Functions
- Feature - Auto Prefix Selection
- Feature - Quantity Concepts
- Domain - Electronics
- Domain - Engineering
---

# Capacitor Discharge with Exponential Functions

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

A 0.47 µF capacitor is charged to 5 V. At $t = 0$ a switch connects it to a 4.7 kΩ
resistor, and the capacitor discharges through it. How long until its _voltage_ falls
below 1 % of the initial 5 V, 50 mV? The program prints the _voltage_ across the capacitor
every millisecond for 50 ms.

<!-- markdownlint-disable-next-line MD013 -->
![A charged capacitor discharging through a resistor](capacitor_time_curve_circuit.svg){style="width:50%;display:block;margin:0 auto"}

The _voltage_ across the resistor is the _voltage_ of the capacitor, so the _current_
through it is $V/R$. The _current_ takes _charge_ off the plates, and the _voltage_ falls
with it. A lower _voltage_ drives a lower _current_. The _voltage_ falls fastest at the
start and ever more slowly afterward, following an exponential decay:

$$V(t) = V_0 \cdot e^{-\frac{t}{RC}}$$

The product $\tau = RC$ is the _time constant_ of the circuit, here 4.7 kΩ · 0.47 µF =
2.209 ms. After one _time constant_ the _voltage_ is $1/e$ of the start, about 37 %
(1.84 V). It drops to 1 % after $\ln 100 \approx 4.6$ _time constants_, about 10.2 ms, and
after five it is 34 mV:

<!-- markdownlint-disable-next-line MD013 -->
![The voltage across the capacitor over five time constants](capacitor_time_curve_discharge.svg){style="width:80%;display:block;margin:0 auto"}

## The code

```cpp title="capacitor_time_curve.cpp" hl_lines="10 21"
--8<-- "example/capacitor_time_curve.cpp:37:62"
```

1. `RR * CC` has the dimension of _time_ (Ω·F = s). `tau` stores it as an
   `isq::time_constant`.
2. `tt / tau` divides a _time_ by a _time_, so the ratio is _dimensionless_.
3. The exponential function takes a number. `numerical_value_in(one)` gives the number of
   the _dimensionless_ ratio, and `exp` takes that number. The call is unqualified after
   `using std::exp`, so it also works for a representation type with its own `exp`.
4. Multiplying by `V0` makes the result a _voltage_, which `QuantityOf<isq::voltage>`
   checks.

`numerical_value_in(one)` doesn't compile for a quantity that has a dimension, so
forgetting to divide by the _time constant_ is an error:

```cpp
// snippet-after: example/capacitor_time_curve.cpp
// snippet-setup: quantity tt = 0 * ms;
// ✓ Correct: time/time is dimensionless
QuantityOf<dimensionless> auto dimensionless_arg = -tt / (RR * CC);

// ✗ Won't compile: a time has no number in the unit `one`
// auto wrong = std::exp((-tt).numerical_value_in(one));  // ❌ a duration has no value in one
```

## Automatic prefix selection

The _voltage_ falls from volts to picovolts over the 50 ms. With the three decimals the
program prints, the last value in volts would read `0.000 V`, and the first one in
picovolts `5000000000000.000 pV`. The example lets `invoke_with_prefixed` pick the prefix
instead:

```cpp title="capacitor_time_curve.cpp"
--8<-- "example/capacitor_time_curve.cpp:57:59"
```

It picks the SI prefix from the order of magnitude of the value, converts the quantity to
the prefixed unit, and passes it to the lambda. By default it uses only the prefixes of
powers of 1000, so the number stays in $[1, 1000)$.

## The output

```text
Capacitor time curve example for the following parameters:
Capacitance: 0.470 µF
Initial Voltage: 5.000 V
Resistance: 4.700 kΩ
Time curve:
- at 0 ms voltage is 5.000 V
- at 1 ms voltage is 3.180 V
- at 2 ms voltage is 2.022 V
- at 3 ms voltage is 1.286 V
- at 4 ms voltage is 817.638 mV
- at 5 ms voltage is 519.946 mV
...
- at 10 ms voltage is 54.069 mV
- at 11 ms voltage is 34.383 mV
...
- at 18 ms voltage is 1.446 mV
- at 19 ms voltage is 919.446 µV
- at 20 ms voltage is 584.688 µV
...
- at 34 ms voltage is 1.034 µV
- at 35 ms voltage is 657.491 nV
...
- at 49 ms voltage is 1.163 nV
- at 50 ms voltage is 739.358 pV
```

The _voltage_ falls below 50 mV between 10 and 11 ms. The prefix changes from V to mV, µV,
nV, and pV at 4, 19, 35, and 50 ms.

## Related Concepts

- [Dimensionless Quantities](../users_guide/framework_basics/dimensionless_quantities.md)
- [Text Output](../users_guide/framework_basics/text_output.md)
