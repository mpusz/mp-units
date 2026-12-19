# Quantity Arithmetics

## `quantity` is a numeric wrapper

The [`quantity`][mp_units::quantity] class template is a "smart" numeric wrapper that
exposes a properly constrained
set of arithmetic operations on one or two operands.

!!! important "Important: `quantity` propagates the underlying interface"

    `quantity` exposes arithmetic operators only if the underlying representation type provides
    them with proper semantics (e.g., returns a reasonable type).

For example, in the following code, `-a` will compile only if `MyInt` exposes such an operation
as well:

```cpp
// snippet-template: none (pseudo-code: `MyInt` stands for a user-provided representation type)
quantity a = MyInt{42} * m;
quantity b = -a;
```

Assuming that:

- `q` is our quantity,
- `qi` is a quantity implicitly convertible to `q`,
- `qk` is a [quantity of the same kind](systems_of_quantities.md#quantities-of-the-same-kind)
  as `q`,
- `q1` is a [quantity of `dimension_one` with the unit `one`](dimensionless_quantities.md),
- `qq` is any other quantity,
- `number` is a value of a type "compatible" with `q`'s representation type,

here is the list of all the supported operators:

- unary:
    - `+q`
    - `-q`
    - `++q`
    - `q++`
    - `--q`
    - `q--`
- compound assignment:
    - `q += qi`
    - `q -= qi`
    - `q %= qi`
    - `q *= number`
    - `q *= q1`
    - `q /= number`
    - `q /= q1`
- binary:
    - `q + qk`
    - `q - qk`
    - `q % qk`
    - `q * qq`
    - `q * number`
    - `number * q`
    - `q / qq`
    - `q / number`
    - `number / q`
- ordering and comparison:
    - `q == qk`
    - `q <=> qk`

Many operations are possible on `quantity` values. The following sections focus on the most
important or non-trivial aspects of quantity arithmetics.


## Addition and subtraction

Quantities can easily be added or subtracted from each other:

```cpp
static_assert(1 * m + 1 * m == 2 * m);
static_assert(2 * m - 1 * m == 1 * m);
static_assert(isq::height(1 * m) + isq::height(1 * m) == isq::height(2 * m));
static_assert(isq::height(2 * m) - isq::height(1 * m) == isq::height(1 * m));
```

The above uses the same types for LHS, RHS, and the result, but in general, we can add, subtract,
or compare the values of any quantity type as long as both
[quantities are of the same kind](systems_of_quantities.md#quantities-of-the-same-kind):

```cpp
static_assert(1 * km + 1.5 * m == 1001.5 * m);
static_assert(isq::height(1 * m) + isq::width(1 * m) == isq::length(2 * m));
static_assert(isq::height(2 * m) - isq::distance(0.5 * m) == 1.5 * m);
static_assert(isq::radius(1 * m) - 0.5 * m == isq::radius(0.5 * m));
```

!!! note

    Please note that for the compound assignment operators, we always need to end up with the
    left-hand-side argument type:

    ```cpp
    quantity q1 = 1 * m;
    q1 += 1 * km;                     // 1001 m, still in metres

    quantity q2 = isq::length(1 * m);
    q2 += isq::height(1 * m);         // 2 m, still an isq::length

    quantity q3 = isq::height(1.5 * m);
    q3 -= 1 * m;                      // 0.5 m, still an isq::height
    ```

    If we will break typical library's convertibility rules, the following code will not compile:

    ```cpp
    quantity q4 = 1 * m;
    q4 -= 0.5 * m;                    // ❌ (1)

    quantity q5 = 1 * km;
    q5 += 1 * m;                      // ❌ (2)

    quantity q6 = isq::height(1 * m);
    q6 += isq::length(1 * m);         // ❌ (3)
    ```

    1. Conversion of the floating-point to integral representation type is
       [considered narrowing](value_conversions.md).
    2. Conversion of quantity with integral representation type from a unit of a higher resolution
       to the one with a lower resolution is [considered narrowing](value_conversions.md).
    3. Conversion from a more generic quantity type to a more specific one is
       [considered unsafe](simple_and_typed_quantities.md#quantity_cast-to-force-unsafe-conversions).


## Multiplication and division

Multiplying or dividing a quantity by a number does not change its quantity type or unit.
However, its representation type may change. For example:

```cpp
static_assert(isq::height(3 * m) * 0.5 == isq::height(1.5 * m));
```

!!! note

    Unless we use a compound assignment operator, in which case we always have to result with
    the type of the left-hand-side argument. This, together with the fact that this library
    tries to prevent truncation of a quantity value means, that the following does not compile:

    ```cpp
    quantity q = isq::height(3 * m) *= 0.5; // ❌
    ```

However, suppose we multiply or divide quantities of the same or different types or we
divide a raw number by a quantity. In that case, we most probably will end up in a quantity
of yet another type:

```cpp
static_assert(120 * km / (2 * h) == 60 * km / h);
static_assert(isq::width(2 * m) * isq::length(2 * m) == isq::area(4 * m2));
static_assert(50 / isq::duration(1 * s) == isq::frequency(50 * Hz));
```

!!! note

    An exception from the above rule happens when one of the arguments is
    a [dimensionless quantity](dimensionless_quantities.md). If we multiply or divide by such
    a quantity, the quantity type will not change. If such a quantity has a unit `one`,
    also the unit of a quantity will not change:

    ```cpp
    static_assert(120 * m / (2 * one) == 60 * m);
    ```

An interesting special case happens when we divide the same quantity kinds or multiply a quantity
by its inverted type. In such a case, we end up with a [dimensionless quantity](dimensionless_quantities.md).

```cpp
static_assert(isq::height(4 * m) / isq::width(2 * m) == 2 * one); // (1)!
static_assert(5 * h / (120 * min) == 0 * one);  // (2)!
static_assert(5. * h / (120 * min) == 2.5 * one);
```

1. The resulting quantity type of the LHS is `isq::height / isq::width`, which is a quantity
   of the dimensionless kind.
2. The resulting quantity of the LHS is `0 * dimensionless[h / min]`. To be consistent with
   the division of different quantity types, we do not convert quantity values to a common\
   unit before the division.

!!! important "Important: Beware of integral division"

    The physical units library can't do any runtime branching logic for the division operator.
    All logic must be done at compile-time when the actual values are unknown, and the quantity types
    can't change at runtime.

    If we expect `120 * km / (2 * h)` to return `60 km / h`, we have to agree with the fact that
    `5 * km / (24 * h)` returns `0 km/h`. We can't do a range check at runtime to dynamically adjust scales
    and types based on the values of provided function arguments.

    **This is why we often prefer floating-point representation types when dealing with units.**
    Some popular physical units libraries even
    [refuse to divide two integer quantities unless their units are equivalent](https://aurora-opensource.github.io/au/main/troubleshooting/#integer-division-forbidden).


## Modulo

Now that we know how addition, subtraction, multiplication, and division work, it is time
to discuss modulo. What would we expect to be returned from the following quantity equation?

```cpp
auto q = 5 * h % (120 * min);
```

Most of us would probably expect to see `1 h` or `60 min` as a result. And this is where
the problems start.

C++ language defines its `/` and `%` operators with the [quotient-remainder theorem](https://eel.is/c++draft/expr.mul#4):

```text
q = a / b;
r = a % b;
q * b + r == a;
```

The important property of the modulo operation is that it only works for integral
representation types (it is undefined what modulo for floating-point types means).
However, as we saw in the previous chapter, integral types are tricky because they
often truncate the value.

From the quotient-remainder theorem, the result of modulo operation is `r = a - q * b`.
Let's see what we get from such a quantity equation on integral representation types:

```cpp
const quantity a = 5 * h;
const quantity b = 120 * min;
const quantity q = a / b;
const quantity r = a - q * b;

std::cout << "remainder: " << r << "\n";
```

The above code outputs:

```text
remainder: 5 h
```

And now, a tough question needs an answer. Do we really want modulo operation on physical
units to be consistent with the quotient-remainder theorem and return `5 h` for
`5 * h % (120 * min)`?

This is exactly why we decided not to follow this hugely surprising path in the **mp-units**
library. The selected approach was also consistent with the feedback from the C++ experts.
For example, this is what Richard Smith said about this issue:

!!! quote "Richard Smith"

    I think the quotient-remainder property is a less important motivation here than other factors
    -- the constraints on `%` and `/` are quite different, so they lack the inherent connection they
    have for integers. In particular, I would expect that `A / B` works for all quantities `A` and `B`,
    whereas `A % B` is only meaningful when `A` and `B` have the same dimension. It seems like
    a nice-to-have for the property to apply in the case where both `/` and `%` are defined,
    but internal consistency of `/` across all cases seems much more important to me.

    I would expect `61 min % 1 h` to be `1 min`, and `1 h % 59 min` to also be `1 min`, so my
    intuition tells me that the result type of `A % B`, where `A` and `B` have the same dimension,
    should have the smaller unit of `A` and `B` (and if the smaller one doesn't divide
    the larger one, we should either use the `gcd / std::common_type` of the units of
    `A` and `B` or perhaps just produce an error). I think any other behavior for `%` is hard to
    defend.

    On the other hand, for division it seems to me that the choice of unit should probably not affect
    the result, and so if we want that `5 mm / 120 min = 0 mm/min`, then `5 h / 120 min == 0 hc`
    (where `hc` is a dimensionless "hexaconta", or `60x`, unit). I don't like the idea of taking
    SI base units into account; that seems arbitrary and like it would do the wrong thing as often
    as it does the right thing, especially when the units have a multiplier that is very large or
    small. We could special-case the situation of a dimensionless quantity, but that could lead to
    problematic overflow pretty easily: a calculation such as `10 s * 5 GHz * 2 uW` would overflow
    an `int` if it produces a dimensionless quantity for `10 s * 5 GHz`, but it could equally
    produce `50 G * 2 uW = 100 kW` without any overflow, and presumably would if the terms were merely
    reordered.

    If people want to use integer-valued quantities, I think it's fundamental that you need
    to know what the units of the result of an operation will be, and take that into account in how you
    express computations; the simplest rule for heterogeneous operators like `*` or `/` seems to be that
    the units of the result are determined by applying the operator to the units of the operands
    -- and for homogeneous operators like `+` or `%`, it seems like the only reasonable option is
    that you get the `std::common_type` of the units of the operands.

To summarize, the modulo operation on physical units has more in common with addition and
division operators than with the quotient-remainder theorem. To avoid surprising results,
the operation uses a common unit to do the calculation and provide its result:

```cpp
static_assert(5 * h / (120 * min) == 0 * one);
static_assert(5 * h % (120 * min) == 60 * min);
static_assert(61 * min % (1 * h) == 1 * min);
static_assert(1 * h % (59 * min) == 1 * min);
```


## Comparison against zero

In our code, we often want to compare the value of a quantity against zero. For example,
we do it every time we want to ensure that we deal with a non-zero or positive value.

We could implement such checks in the following way:

```cpp
// snippet-template: none (pseudo-code: `q1`, `q2` are placeholders and the `if` has no body)
if (q1 / q2 != 0 * m / s)
  // ...
```

The above would work (assuming we are dealing with the quantity of _speed_) but could be
suboptimal if the result of `q1 / q2` is not expressed in `m / s`. The library would
need to rescale the arguments to the common unit before comparing if the value is zero.

To eliminate the need for conversion, we need to write:

```cpp
// snippet-template: none (pseudo-code: `q1`, `q2` are placeholders and the `if` has no body)
if (auto q = q1 / q2; q != q.zero())
  // ...
```

but that is a bit inconvenient, and inexperienced users could be unaware of this technique
and its reasons.

For the above reasons, the library provides [`zero`][mp_units::zero], a constant that
compares against a
quantity of any unit without converting it. For a quantity that isn't a point, zero is the
only value whose meaning doesn't depend on the unit, so it is the only value a quantity may
be compared against without stating a unit (the exception is a dimensionless quantity in
`one`, which compares against any number):

```cpp
// snippet-template: none (pseudo-code: `q1`, `q2` are placeholders and the `if` has no body)
if (q1 / q2 != zero)
  // ...
```

This works for all six comparison operators (`==`, `!=`, `<`, `>`, `<=`, `>=`):

```cpp
// snippet-template: none (pseudo-code: `q` is a placeholder and the `if`s have no body)
if (q > zero)
  // ...
if (q <= zero)
  // ...
```

`zero` also initializes or resets a quantity of any unit, and a `std::chrono::duration`:

```cpp
quantity<si::metre> total = zero;
std::chrono::seconds elapsed = zero;
```

It compares against a `std::chrono::duration` as well, so a generic algorithm checks the
sign of a quantity and of a `std::chrono::duration` in the same way:

```cpp
template<typename T>
bool is_positive(const T& value)
{
  return value > zero;
}
```

`zero` is a tag rather than a number, and it doesn't compare against or convert to `int` or
`double`. The FAQ explains
[why `q > 0` doesn't compile](../../getting_started/faq.md#why-doesnt-q-0-compile-for-a-quantity-with-a-unit).

A quantity point can't be compared against `zero`, because its numerical value depends on
its origin. Compare its delta from a named origin instead, such as
`qp.delta_from(mean_sea_level) < zero`.

!!! info

    The API reference of [`zero`][mp_units::zero] says what a representation type has to
    provide for each comparison, which header a `std::chrono::duration` needs, and how
    `zero` works with the standard algorithms.


## Other maths

This chapter scopes only on the `quantity` type's operators. However, there are many named
math functions taking quantities or quantity points as arguments. Those can be found in the
_mp-units/math.h_ header file. Among others, we can find there the following:

- [`pow()`][mp_units::pow], [`sqrt()`][mp_units::sqrt], [`cbrt()`][mp_units::cbrt],
- [`abs()`][mp_units::abs],
- [`fma()`][mp_units::fma], [`fmod()`][mp_units::fmod],
  [`remainder()`][mp_units::remainder],
- [`isfinite()`][mp_units::isfinite], [`isinf()`][mp_units::isinf],
  [`isnan()`][mp_units::isnan],
- [`floor()`][mp_units::floor], [`ceil()`][mp_units::ceil], [`round()`][mp_units::round],
- [`inverse()`][mp_units::inverse],
- [`hypot()`][mp_units::hypot].

The trigonometric functions take or return an angle, so a system of units that defines
angles provides them. _mp-units/systems/si/math.h_ has

- [`sin()`][mp_units::si::sin], [`cos()`][mp_units::si::cos],
  [`tan()`][mp_units::si::tan],
- [`asin()`][mp_units::si::asin], [`acos()`][mp_units::si::acos],
  [`atan()`][mp_units::si::atan], [`atan2()`][mp_units::si::atan2],

and _mp-units/systems/angular/math.h_ provides the same functions for the `angular` system.

`floor()`, `ceil()`, and `round()` take a target unit as a template argument and round a
quantity or a quantity point to a whole number of that unit, for floating-point
representation types too. A rounding policy
passed to a conversion answers a different question, as
[Value-truncating conversions](value_conversions.md#value-truncating-conversions) explains.

In the library, we can also find _mp-units/utility/random.h_ header file with all the
pseudo-random number generators working on quantity types.
