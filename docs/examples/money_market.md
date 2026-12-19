---
tags:
- Level - Intermediate
- Feature - Custom Dimensions
- Feature - Custom Quantities
- Feature - Custom Units
- Feature - std::chrono Interop
- Domain - Finance
---

# Money Market: Day-Count Conventions and Interest Rate Risk

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

The _interest_ on a money-market deposit is _principal_ × rate × _time_, and the rate
comes with a day-count convention that says how to turn days into years. EUR deposits use
ACT/360, the actual number of days divided by 360. Many zero curves are quoted ACT/365F,
which divides by 365. Code that keeps the rate in a `double` and divides by 360 or 365 by
hand has to know at every use which convention the number came from. A rate quoted ACT/360
and divided by 365 understates the _interest_ by 1.4%.

This example makes the year of a convention a unit of _time_. It covers:

1. the _interest_ of a deposit without a division written by hand, and the conversion of a
   rate between conventions with `.in()`,
2. counting the days, which is the calendar's job, before mp-units takes over,
3. basis points, DV01 in EUR per basis point, and the P&L of a parallel shift of the curve.

## Key Concepts

### The Years of ACT/360 and ACT/365F Are Units of Time

Under ACT/360, a rate of 3.25% pays 3.25% of the _principal_ for every 360 days of actual
time. That makes it a rate per 360 days, so the example defines a unit of _time_ of 360
days and quotes the rate in `percent / year_360`:

```cpp
--8<-- "example/money_market.cpp:62:66"
```

The symbol a₃₆₀ follows the symbol a of the year, which mp-units uses for
`astronomy::Julian_year`. The ASCII form is `a360`. `basis_point` is one ten-thousandth,
defined the same way as `percent`.

Converting a simple rate between conventions is then a unit conversion, and the factor
365/360 comes from the units:

```cpp
// snippet-after: example/money_market.cpp:decls
const quantity rate = interest_rate(3.25 * percent / year_360);
const quantity act_365f = rate.in(percent / year_365);  // 3.2951 %/a₃₆₅
```

### An Interest Rate Is a Quantity per Time

ISO 80000 doesn't define an _interest rate_, so the quantities take the names the domain
uses:

```cpp
--8<-- "example/money_market.cpp:49:59"
```

`interest_rate` is the inverse of a _duration_. `interest` is an amount of _currency_
defined by the equation _principal_ × _interest rate_ × _duration_. The `static_assert`s
show what converts and what doesn't:

- the product of a _principal_, an _interest rate_, and a _duration_ converts to
  `interest` implicitly,
- _interest_ computed on a plain _currency_ amount doesn't,
- a _principal_ times a rate without a period doesn't,
- a _principal_ isn't _interest_,
- an _interest_ amount isn't a _principal_.

The product `amount * rate * period` converts to a _principal_ too. An _interest rate_ times
a _duration_ is dimensionless, and a _principal_ times a number stays a _principal_. The
protection starts at the line that first types the product as `interest`, as the example
does.

`isq::frequency` is also the inverse of a _duration_, but it is another named quantity, so
an _interest rate_ doesn't convert to it, implicitly or explicitly.

### Where the Calendar Stops

The number of days between two dates is a question for the calendar:

```cpp
--8<-- "example/money_market.cpp:69:75"
```

`std::chrono` counts the actual days that ACT needs. The 30/360 convention counts every
month as 30 days, ACT/ACT splits the period at year boundaries, and real deposits move
their dates to business days, which needs holiday calendars. A date library does that
work. mp-units starts from its result, a _duration_.

The function returns the count as an `int`. `std::chrono::days` uses `int` in libc++ and
the Microsoft library, but `std::int64_t` in libstdc++, and a `double` times an
`std::int64_t` quantity warns under `-Wconversion`. `value_cast<int>` gives every
standard library the same day count.

## Code Walkthrough

### Interest Without the 360

```cpp
--8<-- "example/money_market.cpp:91:103"
```

`amount * rate * period` multiplies EUR, %/a₃₆₀, and d. Converting the product to
`interest[euro]` applies the factors 1/100 and 1/360 that the units imply:
10 000 000 EUR × 0.0325 × 91/360 = 82 152.78 EUR. The commented lines are the mistakes the
quantities reject: the period left out, a bare number of days that has no unit to convert,
and an _interest_ amount stored as a _principal_. A rate written without "per time" isn't
an _interest rate_, and a rate can't be shown in hertz.

### Marking the Deposit to the Curve

The value of the deposit today is the repayment discounted at the zero rate of the curve
for the same period:

```cpp
--8<-- "example/money_market.cpp:77:84"
```

`zero_rate * period` is %/a₃₆₅ times d, a dimensionless product, and adding it to
`1. * one` applies the factors 1/100 and 1/365. The deposit pays 3.2951 %/a₃₆₅ against a
curve at 3.40 %/a₃₆₅, so on the day it starts it is worth 2 592.37 EUR less than its
_principal_ (10 000 000.00 − 9 997 407.63).

DV01 is the change in value for a move of the curve by one basis point, computed here as a
central difference:

```cpp
--8<-- "example/money_market.cpp:110:118"
```

A difference of values divided by a difference of rates is _currency_ per _interest
rate_, a quantity of the dimension _currency_ × _time_. The example prints it in EUR per
basis point of an ACT/365F rate, which mp-units writes as `EUR a₃₆₅/bp`, and in EUR per
basis point of an ACT/360 rate. The two numbers differ by 365/360, because one basis point
per 360 days is a larger rate than one basis point per 365 days. A risk report that adds
DV01s computed against curves of different conventions as plain numbers adds two
different units. mp-units converts both to a common unit before it adds them.

### P&L of a Parallel Shift

```cpp
--8<-- "example/money_market.cpp:126:132"
```

DV01 times the shift is _currency_ again, so the estimate needs no conversion. The full
revaluation loses 3.81 EUR less than the estimate. The value of the deposit is a convex
function of the rate, and DV01 is only its slope.

## Example Usage

```cpp
--8<-- "example/money_market.cpp:86:133"
```

**Sample Output:**

```text
Deposit:   10000000.00 EUR for 91 d
Rate:      3.25 %/a₃₆₀ = 3.2951 %/a₃₆₅
Interest:  82152.78 EUR
Repayment: 10082152.78 EUR

Zero rate: 3.40 %/a₃₆₅
Value:     9997407.63 EUR
DV01:      247.16 EUR a₃₆₅/bp = 250.59 EUR a₃₆₀/bp

Curve +25 bp/a₃₆₅:
  P&L from DV01:        -6178.88 EUR
  P&L from revaluation: -6175.07 EUR
```

## Simplifications

- The valuation date is the start date of the deposit. A spot EUR interbank deposit
  settles two business days after the trade.
- The curve is a single zero rate for the period of the deposit, and the repayment is
  discounted with simple interest. A real curve is interpolated between its pillars and
  has a compounding convention of its own.
- The dates aren't moved to business days, and there is no credit or funding spread.

## Related Examples

The [trade_execution](trade_execution.md) example derives a _price_ and a _trade value_
from _currency_ and _market quantity_. The [currency](currency.md) example converts
between currencies.
