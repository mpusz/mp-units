---
tags:
- Level - Intermediate
- Feature - Affine Space
- Feature - std::chrono Interop
- Feature - Custom Dimensions
- Feature - Custom Quantities
- Feature - Custom Units
- Feature - Text Formatting
- Feature - Unit Conversions
- Domain - Finance
---

# Energy Trading: Power, Gas, and the Spark Spread

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

A gas-fired power plant sells 25 MW of base-load electricity for October 2027 and buys
the gas it burns to produce it. The example prices both legs and computes the margin
between them. It also computes the _spark spread_: the _power price_ minus the _gas price_
divided by the _plant efficiency_. It shows four things:

1. _Power_ in MW times hours gives _energy_ in MWh, and a _price_ in EUR/MWh times _energy_
   gives _money_. A _power_ where an _energy_ belongs doesn't compile.
2. A MWh of gas and a MWh of electricity have the same unit and the same dimension, and
   they still don't mix.
3. Gas traded in therm or MMBtu converts to MWh. The computation contains no conversion
   factor: the units carry them.
4. The hours of a delivery month come from `std::chrono` time zones, or from the EU
   clock-change rule where the standard library doesn't report them complete. They enter
   the computation as a quantity.

## The Model

### Money

_Money_ gets a base dimension of its own, as in the [currency](currency.md) and
[trade_execution](trade_execution.md) examples:

```cpp
--8<-- "example/energy_trading.cpp:46:59"
```

The physical quantities are ISO 80000 items or specializations of them:

| Value                | Quantity               | ISO 80000 item                    |
|----------------------|------------------------|-----------------------------------|
| contract capacity    | `isq::active_power`    | 6-56 _active power_               |
| electricity volume   | `isq::active_energy`   | 6-62 _active energy_              |
| energy of the gas    | `fuel_energy`          | 5-6.1 _heat_, specialized         |
| plant efficiency     | `plant_efficiency`     | 5-25.1 _efficiency_, specialized  |
| delivery period      | `kind_of<isq::time>`   | 3-9 _duration_                    |

### Two Kinds of MWh

The trade writes MWh for both legs, and TTF gas and German power both trade in EUR/MWh.
Electricity is _active energy_, while gas is measured by the _heat_ its combustion
releases. Each of them is _energy_, and without help the library would add one to the
other. That allows a common bug in a _spark spread_: subtracting the _gas price_ from the
_power price_ and forgetting the _plant efficiency_. The subtraction looks right because
both _prices_ are in EUR/MWh.

`fuel_energy` is a strict kind under `isq::heat`, a kind of its own. _Gas energy_ can't be
added to _active energy_, compared with it, or stored in it without a conversion, and
neither can a _price_ per MWh of gas. `plant_efficiency` is a _thermodynamic efficiency_
(ISO 80000-5 item 5-25.1, _work_ per _heat_), defined by its equation: _active energy_ out
per _fuel energy_ in. The 52 % _efficiency_ is on the gross calorific value basis, like
the _gas price_.

Here a _price_ is multiplied by a _volume_, divided by the _efficiency_, or subtracted
from another _price_, so it is a delta. The [trade_execution](trade_execution.md) example
stores its fill _prices_ as points.

```cpp
--8<-- "example/energy_trading.cpp:83:84"
```

### Units

```cpp
--8<-- "example/energy_trading.cpp:61:77"
```

- `MWh` is a named unit, so it prints as `MWh`. The unnamed product prints `h MW`.
- `MMBtu` is 10⁶ Btu. A prefix would print `MBtu`, which the gas trade reads as
  thousand Btu.
- `thm` is 100 000 Btu of the International Table, as in UK gas contracts. The US therm is
  a slightly different unit.

## Hours in a Delivery Month

A base-load contract delivers its _capacity_ in every hour of the period. Every day has
24 hours except the two days with a clock change, so in the German market March 2027 has
743 hours and October 2027 has 745. The hours come from the market's time zone:

```cpp
--8<-- "example/energy_trading.cpp:86:110"
```

The `std::chrono::sys_time` points convert to `quantity_point`s. Their difference carries
only a unit and the kind of _time_, and `in<int>(h, truncated)` expresses it in whole
hours.

The time-zone branch is used where `__cpp_lib_chrono` is at least 201907L. libc++ and GCC
before 14 don't report that, even where they ship part or all of the time-zone database.
The fallback then applies the EU rule for the clock changes. A trading system would take
the hours from the exchange's product calendar instead.

## Pricing the Two Legs

```cpp
--8<-- "example/energy_trading.cpp:112:153"
```

- The _capacity_ times the hours is a quantity of _active power_ × _time_.
  `isq::active_energy` names it as _active energy_, and `in(MWh)` expresses it in MWh.
- The _power price_ converts from `92.40 * EUR / MWh` implicitly. The _gas price_ is
  initialized directly, because a plain `34.20 * EUR / MWh` is only a kind, and it becomes
  a _price_ per `fuel_energy` (a strict kind) only explicitly.
- The fuel is the electricity divided by the _efficiency_, which gives `fuel_energy`.
  Divided by a plain `0.52`, it would stay a MWh of electricity.
- The _spark spread_ divides the _gas price_ by the _efficiency_, which turns EUR per MWh
  of gas into EUR per MWh of electricity, and only then subtracts.

The lines marked `❌` don't compile. The line marked "1 h short" does: 31 days are 744
hours, a correct product of _power_ and _time_ that the library can't tell is the wrong
period.

**Sample Output:**

```text
Power: 25 MW × 745 h = 18625 MWh @ 92.40 EUR/MWh = 1720950.00 EUR
Gas:   35817 MWh = 1222137 thm = 122214 MMBtu @ 34.20 EUR/MWh = 1224951.92 EUR
Spark spread at 52 %: 26.63 EUR/MWh, margin 495998.08 EUR
```

The two _prices_ print as EUR/MWh, as the trade writes them.

## What the Example Leaves Out

- **Carbon.** The _clean spark spread_ also subtracts the cost of the emission
  allowances, which adds a _price_ per tonne of CO₂ and an _emission factor_ per MWh of
  gas.
- **Calorific basis.** All _gas energy_ is on the gross calorific value basis, as TTF
  trades it. Plant _efficiencies_ are often quoted on the net basis, about 10 % higher for
  natural gas. Mixing the two is another bug of the same kind.
- **Currencies.** Everything is in EUR. The [currency](currency.md) example shows FX.
- **Representation.** _Money_ is a `double`. The [trade_execution](trade_execution.md)
  example shows fixed-point amounts.
