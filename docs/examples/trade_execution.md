---
tags:
- Level - Intermediate
- Feature - Affine Space
- Feature - Custom Dimensions
- Feature - Custom Quantities
- Feature - Custom Units
- Feature - Fixed-Point Arithmetic
- Domain - Finance
---

# Trade Execution: Derived Financial Quantities and Fixed-Point Arithmetic

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

This example models the execution of a buy order filled in multiple tranches and
computes the average fill _price_ (cost basis) at several settlement precisions. It
demonstrates two ideas that do not appear in the [currency](currency.md) example:

1. **Derived financial quantities** — _price_ is _currency_ per _market quantity_
   (`USD/sh`), and `trade_value` is the amount of _currency_ defined as _price_ ×
   _market quantity_.
2. **Integer fixed-point arithmetic** — _prices_ are scaled to `USD_8` (units of $10⁻⁸)
   and stored as `std::int64_t` to avoid floating-point rounding during accumulation.

## Key Concepts

### Derived Quantity Specifications: `market_quantity` and `trade_value`

In finance, a _price_ is an amount of _currency_ per share, and _trade value_ =
_price_ × _market quantity_. A _price_ is a different quantity than a _trade value_,
and dividing _trade value_ by _market quantity_ recovers a _price_. The example
encodes this with derived quantity specifications:

```cpp
--8<-- "example/trade_execution.cpp:44:51"
```

`market_quantity` carries `strict_kind`, so _market quantity_ is its own kind, distinct from
generic `dimensionless` quantities (ratios, percentages, etc.). Without it, a _market
quantity_ would convert implicitly to a plain `dimensionless` quantity.

`trade_value` is the _currency_ amount that changes hands, so it is defined under
`currency`, with `price * market_quantity` as its _defining equation_. A _trade value_
converts implicitly to a plain _currency_ amount, as a more specific quantity converts to
its parent; a plain _currency_ amount doesn't become a _trade value_ implicitly. The
`static_assert`s verify these semantics at compile time:

```cpp
--8<-- "example/trade_execution.cpp:53:56"
```

The _notional_ of a derivative, such as an interest rate swap, is a different quantity:
the payments are computed from it, but it usually isn't paid itself. It would be a kind
of its own, defined with `strict_kind`, so that it can't be added to a _currency_ amount.

### Integer Fixed-Point Units

Floating-point arithmetic accumulates rounding error across many fills. Instead, prices
are stored as integers in a fine-grained unit:

```cpp
--8<-- "example/trade_execution.cpp:58:65"
```

`USD_8` represents $10⁻⁸ (one hundred-millionth of a dollar), and `share` is the unit of
_market quantity_, printed as `sh`. A _price_ of $12.95 per share becomes
`1,295,000,000 USD_8/sh` — an exact integer. Multiplying by a _market quantity_ count
gives an exact integer _trade value_, and the trade values of all fills add up
exactly. The average _price_ is the first floating-point value computed from the totals.

### Type Aliases and the `Fill` Struct

```cpp
--8<-- "example/trade_execution.cpp:78:86"
```

- `Price` — a `quantity_point` of _price_ in `USD/sh` (_price_ has an absolute zero; $0
  is meaningful)
- `Shares` — a dimensionless _market quantity_ count in `sh`
- `TradeValue` — the derived _trade value_ in `USD_8`
- `Fill` — groups a _price_ and _market quantity_ count together; the natural unit of
  trade data

## Code Walkthrough

### Computing the Trade Value: Rounding to the Scaled Integer Grid

```cpp
--8<-- "example/trade_execution.cpp:88:91"
```

`in<std::int64_t>(us_dollar_8 / share, rounded)` converts the _price_ unit from `USD/sh`
to `USD_8/sh` and changes the representation from `double` to `std::int64_t` in one
step. The `rounded` policy is the important part: a decimal _price_ isn't exactly
representable in binary floating point, so scaling it by 10⁸ and truncating would report
one unit less than the quoted _price_ for roughly 7% of two-decimal prices below $100
(`0.29 USD/sh` becomes `28999999 USD_8/sh` rather than `29000000 USD_8/sh`). Rounding to
the nearest scaled integer lands on the quoted _price_. Multiplying by `f.qty` yields
_price_ × _market quantity_ in `USD_8/sh × sh`, which is the defining equation of
`trade_value`, so it converts to `TradeValue` implicitly.

### Accumulating Fills

```cpp
--8<-- "example/trade_execution.cpp:99:115"
```

Each fill is constructed with an explicit `Price{...}` (the constructor is explicit, so
direct initialization is required) and `137 * sh`. The accumulator variables
`total_value` and `total_qty` are value-initialized from `{}`.
Adding two _price_ quantities gives a _price_, which can't become a _trade value_ —
the `// does not compile` comment shows what the type system prevents.

### Recovering the Average Fill Price

```cpp
--8<-- "example/trade_execution.cpp:117:125"
```

`total_value / total_qty` is _trade value_ / _market quantity_, which converts to
`price` implicitly. Dividing the `std::int64_t` values would truncate the quotient, and
rounding a truncated quotient can land one unit too low, so `value_cast<double>` makes
this one division a floating-point one. While the total _trade value_ stays under 2⁵¹
`USD_8` (about $22 million), each rounding below gives the same result as rounding the
exact quotient.

Rounding is then applied at four different settlement precisions so the output shows
how much information is retained at each level. `round<USD_2 / sh>` rounds to the
nearest whole number of that unit, the even one in a tie.

## Example Usage

```cpp
--8<-- "example/trade_execution.cpp:95:136"
```

**Sample Output:**

```text
Fills:
  137 sh @ 12.95 USD/sh  (value: 177415000000 USD_8)
  126 sh @ 12.4 USD/sh  (value: 156240000000 USD_8)
  85 sh @ 12.7 USD/sh  (value: 107950000000 USD_8)
Total:              348 sh,  value: 441605000000 USD_8
Cost basis:         12.6897988506 USD/sh
Cost basis (USD_2): 12.69 USD/sh
Cost basis (USD_4): 12.6898 USD/sh
Cost basis (USD_6): 12.689799 USD/sh
Cost basis (USD_8): 12.68979885 USD/sh
```

The trade values are large integers in `USD_8`; the cost basis is recovered as a
human-readable `USD/sh` value at varying precisions.

## Why This Matters

- **Derived Quantities**: The `price` and `trade_value` specifications make the
  _price_ × _market quantity_ algebra compile-time-safe — you can't confuse a
  _trade value_ with a _price_, and a plain _currency_ amount doesn't become a
  _trade value_ implicitly
- **Kind Safety**: `strict_kind` on `market_quantity` ensures that a _market quantity_
  doesn't convert implicitly to a plain `dimensionless` quantity
- **Lossless Accumulation**: Integer arithmetic in `USD_8` avoids floating-point drift
  across many fills, and the average is computed once from the exact totals
- **Explicit Rounding**: Rounding to a specific settlement precision (`USD_2`, `USD_4`,
  `USD_6`, `USD_8`) is an explicit, visible operation — not hidden inside a helper
- **Domain Modeling**: The `Fill` struct groups related quantities, and `operator<<`
  provides domain-appropriate output (`shares @ price`)

## Related Example

The [currency](currency.md) example focuses on multi-currency type safety and FX
conversion. This example focuses on single-currency arithmetic precision. Together they
cover the two main concerns in financial quantity modelling.
