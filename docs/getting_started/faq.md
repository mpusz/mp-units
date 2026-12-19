# Frequently Asked Questions

## Why do we spell `metre` instead of `meter`?

This is how the BIPM defines it in the
[SI Brochure](../reference/bibliography.md#SIBrochure)
(British English spelling is used by default).


## Why don't we use UDLs to create quantities?

Many reasons make UDLs a poor choice for a physical units library:

1. UDLs work only with literals (compile-time known values). Our observation is that,
   aside from unit tests, there are only a few compile-time known quantity values used in
   production code. Please note that for physical constants, we recommend using
   [Faster-than-lightspeed Constants]
   (../users_guide/framework_basics/faster_than_lightspeed_constants.md).

2. Typical implementations of UDLs tend to always use the widest representation type
  available. In the case of `std::chrono::duration`, the following is true:

    ```cpp
    using namespace std::chrono_literals;
    auto d1 = 42s;
    auto d2 = 42.s;
    static_assert(std::is_same_v<decltype(d1)::rep, std::int64_t>);
    static_assert(std::is_same_v<decltype(d2)::rep, long double>);
    ```

    When such a UDL is intermixed in arithmetic with any quantity type of a shorter
    representation type, it will always expand to the longest one. In other words, the long
    type propagates until all types use it everywhere.

3. While increasing the coverage for the library, we learned that many unit symbols conflict
   with built-in types or numeric extensions. A few of these are: `F` (farad), `J` (joule),
   `W` (watt), `K` (kelvin), `d` (day), `l` or `L` (litre), `erg`, `ergps`. Usage of the `_`
   prefix would make it work for **mp-units**, but if the library is standardized, those
   naming collisions would be a significant issue. This is why we came up with the `_q_`
   prefix that would become `q_` after standardization (e.g., `42q_s`), which is not as nice
   anymore.

4. UDLs with the same identifiers defined in different namespaces can't be disambiguated
   in the C++ language. If both SI and CGS systems define `_q_s` UDL for a second unit,
   then it would not be possible to specify which one to use if both namespaces are
   "imported" with using directives.

5. Another drawback of UDLs is that they do not compose. A coherent unit of
   _angular momentum_ would have a UDL specified as `_q_kg_m2_per_s`. Now imagine that we
   want to make every possible user happy. How many variations of that unit would we need
   to predefine for differently scaled versions of all unit ingredients?

6. UDLs are also expensive to define and maintain. Typically, for each unit, we need two
   definitions: one for integral and another for floating-point representation. Before the
   V2 framework, the coherent unit of _angular momentum_ was defined as:

    ```cpp
    // snippet-template: none (historical: the pre-V2 UDL definitions quoted as the old design)
    constexpr auto operator"" _q_kg_m2_per_s(unsigned long long l)
    {
      gsl_Expects(std::in_range<std::int64_t>(l));
      return angular_momentum<kilogram_metre_sq_per_second, std::int64_t>(static_cast<std::int64_t>(l));
    }

    constexpr auto operator"" _q_kg_m2_per_s(long double l)
    {
      return angular_momentum<kilogram_metre_sq_per_second, long double>(l);
    }
    ```


## Why can't I create a quantity by passing a number to a constructor?

In the **mp-units** library, a quantity class template has no publicly available constructor
taking a raw value. Such support is provided by `std::chrono::duration` and was pointed out
to us as a red flag safety issue by several parties already.

Consider the following structure and a code using it:

```cpp
struct X {
  std::vector<std::chrono::milliseconds> vec;
  // ...
};
```

```cpp
// snippet-continues
X x;
x.vec.emplace_back(42);
```

Everything works fine for years until, at some point, someone changes the structure to:

```cpp
struct X {
  std::vector<std::chrono::microseconds> vec;
  // ...
};
```

The code continues to compile just fine, but all the calculations are now incorrect.
This is why we decided not to follow this path.

In the **mp-units** library, both a number and a unit must always be explicitly provided
in order to form a quantity.

!!! note

    The same applies to the construction of `quantity_point` using an explicit point origin.
    To prevent similar safety issues during maintenance, initialization always requires
    providing both a `quantity` and a
    [`PointOrigin`](../users_guide/advanced_topics/concepts.md#PointOrigin)
    to use as a reference point.


## Why doesn't `q > 0` compile for a quantity with a unit?

Code written for `double` compares against `0`, and the same spelling would read like the
formula it implements. However, it puts a number without a unit next to a quantity that has
one, which the library otherwise allows only for a dimensionless quantity in `one`. It also
can't be made reliable in generic code:

- A literal `0` stops being a literal once it is passed to a function, so
  `std::ranges::find(v, 0)` and `std::less<>{}(q, 0)` can't accept it.
- Every way of accepting only a literal `0` has a cost. A `consteval` check is invisible
  to a requires-expression, so a constrained template that probes `q == 1` takes the wrong
  overload. A null pointer constant makes the probe agree, but triggers
  `-Wzero-as-null-pointer-constant` in user code and rejects `0.0`.

Compare against `zero` instead. It is a tag type, and overload resolution sees it like any
other argument. It is spelled out, so a reader sees that the unit is omitted on purpose. It
doesn't convert to an arithmetic type either. When an expression's result isn't a quantity,
a comparison against `zero` can't end up calling another library's comparison against
`int`.


## Why can I add newton metres to joules?

Because `40 * N * m` and `40 * J` never claimed to be a _moment of force_ or an _energy_.
Each provides a unit, and with it a dimension, but neither names a quantity:

```cpp
quantity sum = 40 * N * m + 40 * J;   // OK
```

A quantity created from units alone converts down to the quantity it is combined with, so
the same operand is accepted on either side of the addition:

```cpp
quantity torque = isq::torque(40 * N * m);
quantity work = isq::mechanical_work(40 * J);

quantity a = torque + 40 * N * m;   // OK, converts down to isq::torque
quantity b = work + 40 * N * m;     // OK, converts down to isq::mechanical_work
quantity c = torque + 40 * J;       // OK as well, the joule is a plain `N * m`
```

This is also what makes a strict interface free for the caller. A function template may
constrain its parameter as tightly as `QuantityOf<isq::torque>` while the call site still
passes a plain `40 * N * m`.

The kind check fires as soon as both operands name their quantity:

```cpp
// snippet-continues
// auto sum = torque + work;   // ❌ quantities of different kinds
```

_Work_ and _moment of force_ have different defining equations and sit in different
quantity trees, so they are quantities of different kinds, and no conversion between them
exists. The units carry no such distinction.

!!! note

    Some units do restrict the kind on their own, and for those the units alone are enough
    to reject the operation. `Gy` is `kind_of<isq::absorbed_dose>` while `Sv` is
    `kind_of<isq::dose_equivalent>`, so `1.5 * Gy + 2.0 * Sv` is ill-formed even though
    both are defined as `J / kg`. The same holds for `Hz` and `Bq`.

!!! note

    More information can be found in
    [the Simple and Typed Quantities chapter](../users_guide/framework_basics/simple_and_typed_quantities.md)
    and in
    [the Systems of Quantities chapter](../users_guide/framework_basics/systems_of_quantities.md).

## Why doesn't `1 * rad + 1 * one` compile?

We want an _angle_ and a plain number to stay apart. The SI Brochure (9th edition,
Table 4) lists the radian as `m/m`, so the two share a dimension and the unit `one`
measures both. The library models _angular measure_ as a strict kind under
_dimensionless_, which makes it a kind of its own:

```cpp
// auto sum = 1 * rad + 1 * one;   // Compile-time error: quantities of different kinds
// bool eq = 1 * rad == 1 * one;   // Compile-time error: quantities of different kinds
```

An _angle_ can't become a number implicitly, because that drops the _angle_. If a number
became an _angle_ implicitly, the conversion would work in one direction only, and
`1 * rad + 1 * one` would compile while `1 * rad + 1 * percent` would not. Whether a
number is an _angle_ is the author's decision, so the library asks for it in both
directions:

```cpp
quantity angle = isq::angular_measure(1 * rad) + isq::angular_measure(1 * one);  // 2 rad
quantity number = dimensionless((1. * rad).in(one)) + 1 * one;                   // 2
```

The unit `one` still measures an _angular measure_, so `isq::angular_measure[one]` is a
valid reference. The same rule applies to every strict kind, such as _storage capacity_ or
the axes of a
[vector decomposition](../how_to_guides/advanced_usage/decompose_vector_quantity.md).

## Why a Dimensionless Quantity Is Not Just a Fundamental Arithmetic Type

In the initial design of this library, the resulting type of division of two quantities was
their common representation type:

```cpp
// snippet-template: none (historical: the initial design in which km / km yielded int)
static_assert(std::is_same_v<decltype(10 * km / (5 * km)), int>);
```

First of all, this was consistent with
[`std::chrono::duration`](https://en.cppreference.com/w/cpp/chrono/duration/operator_arith4)
behavior. Another reason was to avoid giving a false impression of a strong `quantity` type
for something that looks and feels like a regular number. Also, all of the mathematical and
trigonometric functions worked fine out of the box with such representation types, so we did
not have to rewrite `sin()`, `cos()`, `exp()`, and others.

However, feedback from production usage showed that such an approach is really bad for
generic programming. It is hard to handle the result of dividing (or multiplying) two
quantities, as it might be either a quantity or a fundamental type. If we want to raise
such a result to some power, we must use `units::pow` or `std::pow` depending on the
resulting type. These are just a few issues related to such an approach.

Moreover, suppose we divide quantities of the same dimension but with units of significantly
different magnitudes. In that case, we may end up with a very small or a huge floating-point
value, which may result in significant loss of precision. Returning a dimensionless quantity
from such cases allows us to benefit from all the properties of scaled units and is consistent
with the rest of the library.

!!! note

    More information on the current design can be found in
    [the Dimensionless Quantities chapter](../users_guide/framework_basics/dimensionless_quantities.md).


## Why doesn't the library provide `exp` and `log` for quantities?

The exponential, the logarithm, and the other functions that take a number and return a
number accept only a quantity of dimension one, and their result is a number as well.

An overload for `quantity` would convert the argument to the unit `one` and refuse a
quantity that has a dimension. `numerical_value_in(one)` does both too. `<cmath>` has many
such functions, and overloading each of them for `quantity` would add little. `exp` for a
quantity is deprecated for this reason, and the others aren't provided.

Call the function on the number in the unit `one`:

```cpp
quantity p = 101'325. * Pa;
double x = std::log((p / kPa).numerical_value_in(one));       // ln(101.325)
double y = std::exp((50. * percent).numerical_value_in(one));  // e^0.5
```

Generic code calls the function unqualified, after `using std::exp;`. Argument-dependent
lookup then also finds the `exp` of a representation type that provides its own, such as a
type with an uncertainty.

`numerical_value_in(one)` doesn't compile for an integral representation in a scaled unit,
such as `5 * percent`, as the conversion would truncate. Such a quantity is converted to a
floating-point representation first. `numerical_value_in(one)` accepts a quantity of a
strict kind under `dimensionless`, such as an _angle_ or a _storage capacity_, and the
function then treats its number as a plain number.


## Why Derived Units Order Is Not Preserved from the Multiplication

It might be surprising, but the order of multiplication of quantities and units does not impact
the order of components in the derived unit. Let's try the following example:

```cpp
std::println("{}", 42 * kW * h);
constexpr auto kWh = kW * h;
std::println("{}", 42 * kWh);
```

The above prints:

```text
42 h kW
42 h kW
```

Some users might expect to see `42 kWh` or `42 kW h` in the output. That is not the case,
and for a very good reason. As stated in [Simplifying the resulting symbolic expressions]
(../users_guide/framework_basics/interface_introduction.md#simplifying-the-resulting-symbolic-expressions),
to be able to reason about and simplify units, the library needs to order them in a
consistent way.

Maybe this default order could be improved, but according to international standards,
there is no generic ordering rule. Various quantities use different, often domain-specific,
ordering of derived unit components.

Let's see what [SI](../reference/bibliography.md#SIBrochure) says here:

| Derived quantity           | Symbol | Derived unit expressed in terms of base units |
|----------------------------|:------:|:---------------------------------------------:|
| _electric field strength_  | V m⁻¹  |                 kg m s⁻³ A⁻¹                  |
| _electric charge density_  | C m⁻³  |                    A s m⁻³                    |
| _exposure (x- and γ-rays)_ | C kg⁻¹ |                   A s kg⁻¹                    |

However, there is a workaround. A user can define their own named unit for a derived unit
and provide custom symbol text that suits the project's requirements. For example, the
above case could be addressed with:

```cpp
inline constexpr struct kilowatt_hour : named_unit<"kWh", kW * h> {} kilowatt_hour;
inline constexpr auto kWh = kilowatt_hour;
```

With the above, we can refactor the above code to:

```cpp
// snippet-continues
std::println("{}", 42 * kWh);
std::println("{}", (42 * kW * h).in(kWh));
```

Both lines will produce an expected "42 kWh" unit in the output.

!!! important

    Please note that this makes the entire "kWh" a single, indivisible entity that is not
    subject to simplification rules. This means that `42 * kWh / (2 * h)` will result in
    `21 kWh/h` rather than `21 kW`. To get the latter, the user needs to explicitly provide a
    new derived unit:

    ```cpp
    // snippet-continues
    std::println("{}", (42 * kWh / (2 * h)).in(kW));
    ```


## Why do the identifiers for concepts in the library use `CamelCase`?

Initially, C++20 was meant to use `CamelCase` for all the concept identifiers. All the concepts
from the `std::ranges` library were merged with such names into the standard document draft.
Frustratingly, `CamelCase` concepts got dropped from the C++ standard at the last moment before
releasing C++20. Now, we are facing the predictable consequences of running out of names.

While some concepts in the library could be easily named with a `standard_case`, there are
some that are hard to distinguish from the corresponding type names, such as `Quantity`,
`QuantityPoint`, `QuantitySpec`, or `Reference`. This is why we decided to use `CamelCase`
consistently for all the concept identifiers to make it clear when we are talking about a
type or a concept identifier.

However, we are aware that this might be a temporary solution. If the library gets
standardized, we can expect the ISO C++ Committee to bikeshed/rename all of the concept
identifiers to a `standard_case`, even if it results in harder-to-understand code.

!!! note

    In case you have a good idea of how to rename
    [existing concepts](../users_guide/advanced_topics/concepts.md) to the `standard_case`,
    please let us know in the associated [GitHub Issue](https://github.com/mpusz/mp-units/issues/93).


## Why UTF-8 Quantity Symbols Are Used by Default Instead of Portable Characters

Both C++ and [ISO 80000](../reference/bibliography.md#ISO80000) are standardized by the ISO.
[ISO 80000](../reference/bibliography.md#ISO80000) and the [SI](../reference/bibliography.md#SIBrochure)
standards specify UTF-8 symbols as the official unit names for some quantities (e.g. `Ω` symbol
for the _resistance_ quantity). As the **mp-units** library will be proposed for standardization
as part of the C++ Standard Library, we have to follow the rules and be consistent with ISO
specifications.

!!! note

    We do understand engineering reality and the constraints of some environments. This is why
    the library has the option of
    [Portable Quantity Symbols](../users_guide/framework_basics/text_output.md#unit_symbol_formatting).


## Why don't we have CMake options to disable the building of tests and examples?

Over time, many people provided PRs proposing adding options to build tests and examples conditionally.
Here are a few examples:

- [Add CMake options for disabling docs, examples and tests](https://github.com/mpusz/mp-units/pull/124)
- [build: add options to disable part of the build](https://github.com/mpusz/mp-units/pull/402)
- [CMake Refactoring and Option Cleanup](https://github.com/mpusz/mp-units/pull/456)

We admit this is a common practice in the industry, but we also believe this is a bad pattern.

First, the only need for such options comes when a user wants to use `add_subdirectory()`
in CMake to handle dependencies. Such an approach does not scale and should be
discouraged. There is little need for such a practice in times when we have dedicated
package managers like Conan.

Secondly, we have observed that many people focus on disabling "unneeded" subdirectories from
compilation, but they do not see or address the biggest issue, which is polluting the user's
build environment with our development-specific settings. Propagating our restrictive
compilation flags to the user's project is not the best idea, as it might cause a lot of harm
if their project stops compiling because of that.

Last but not least, not having those options is intentional. The top-level _CMakeLists.txt_
file should only be used by **mp-units** developers and contributors as an entry point for
the project's development. We want to ensure that everyone builds **ALL** the code correctly
before pushing a commit. Having such options would allow unintended issues to leak into PRs
and CI.

This is why our projects have two entry points:

- _./CMakeLists.txt_ is to be used by projects developers to build **ALL** the project code
  with really restrictive compilation flags,
- _./src/CMakeLists.txt_ contains only a pure library definition and should be used by the
  customers that prefer to use CMake's `add_subdirectory()` to handle the dependencies.

!!! note

    For more details on this please refer to the
    [CMake + Conan: 3 Years Later - Mateusz Pusz](https://youtu.be/mrSwJBJ-0z8?t=1931)
    lecture that Mateusz Pusz gave at the C++Now 2021 conference.


## Why can't I convert a `double&` to a `quantity&`?

You might have a `double` and want to treat it as a `quantity` of the same
representation:

```cpp
double d = 5.0;
quantity<si::metre, double>& q = reinterpret_cast<quantity<si::metre, double>&>(d);  // undefined behavior
```

This is undefined behavior. The object at that address has dynamic type `double`,
and no `quantity` object was ever created there. The type-access rule forbids
accessing it as a `quantity`, and object lifetime is what decides that no
exception applies. The compiler is allowed to assume the two references point
to different objects and may reorder or optimize reads and writes.

There is no standards-compliant way to perform this conversion for that direction.

!!! note

    `numerical_value_ref_in()` serves the opposite direction: it hands out a
    reference to the numerical value of a `quantity` you already hold.

    ```cpp
    quantity<si::metre, double> q = 5.0 * m;
    double& d = q.numerical_value_ref_in(si::metre);  // OK
    ```

Reusing the storage would mean ending the `double`'s lifetime and putting a
`quantity` there. This requires C++23 facilities such as `std::start_lifetime_as`,
and it only applies if the `double` is not needed afterwards. For most cases —
including linear algebra storage — this is not viable.

Restructuring your code so that the `quantity` is the stored type avoids the
problem instead of working around it:

```cpp
quantity<si::metre, double> storage = 5.0 * m;  // OK
```

_This entry is based on discussion [#779](https://github.com/mpusz/mp-units/discussions/779)._

## Why shouldn't I instantiate `derived_unit` (or other `derived_XXX` types) myself?

Following a unit equation through the docs, you might try to spell the resulting type
directly:

```cpp
derived_unit<si::metre, per<si::second>> speed_unit;   // ❌
```

This fails because `derived_unit` and `per` both take *types* as their template arguments,
while `si::metre` and `si::second` are objects, not types. The same holds for
`derived_dimension` and `derived_quantity_spec`: none of the `derived_XXX` family is meant
to be named by a user.

These types exist purely as the result of a unit, dimension, or quantity equation. The
library's own operators build and canonicalize them internally, applying the sorting and
simplification rules described in
[Simplifying the resulting symbolic expressions](../users_guide/framework_basics/interface_introduction.md#simplifying-the-resulting-symbolic-expressions).
That canonical form isn't part of the public interface, so you never write it by hand. You
write the equation instead, and let the compiler produce and name the type for you:

```cpp
constexpr auto speed_unit = si::metre / si::second;
quantity q = 42 * speed_unit;
```

This is the same pattern used throughout [Quick Start](quick_start.md#quantities) and the
rest of the documentation. If you ever find yourself typing `derived_unit<...>`,
`derived_dimension<...>`, or `derived_quantity_spec<...>` in your own code, that's the
signal to replace it with the equivalent arithmetic expression.

!!! note

    [Design Overview](../users_guide/framework_basics/design_overview.md#unit) walks
    through how these canonical types get built from unit, dimension, and quantity
    equations.

_This entry is based on discussion [#712](https://github.com/mpusz/mp-units/discussions/712)._


## Why don't `QuantityOf` and `QuantityPointOf` take a `Reference`?

It's natural to expect these concepts to accept a `Reference`, a quantity specification
paired with a unit, the same way a `quantity` type is parameterized. They don't:
`QuantityOf<T, V>` and `QuantityPointOf<T, V>` check `V` as a quantity specification (or,
for `QuantityPointOf`, optionally as a `PointOrigin`). A `Reference` isn't itself a
`QuantitySpec`, so passing one in `V`'s place simply never satisfies the concept. It doesn't
fail to compile; it's just never `true`.

This is deliberate. Whether something is a _length_ measured in metres specifically,
rather than kilometres or feet, is rarely what a generic algorithm needs to know. See
[Generic Interfaces](../users_guide/framework_basics/generic_interfaces.md) for the
trade-offs involved in picking a unit-specific interface at all. What `QuantityOf` and
`QuantityPointOf` actually check is convertibility to the quantity specification you name,
in whatever unit the caller happens to be using, not merely that both share a broad kind.
`QuantityOf<quantity<isq::height[m]>, isq::width>` is false, even though _height_ and
_width_ are both _lengths_, because a _height_ doesn't convert to a _width_: naming
`isq::width` asks for exactly that, or something that specializes it, not for "any
length". `QuantityPointOf`'s second mode extends this to point types, matching the same
absolute origin, since two points measured from different origins aren't comparable even
when their quantity specifications agree.

When you genuinely need to require one specific unit, check it explicitly alongside the
specification:

```cpp
template<typename QP, auto R>
concept is_quantity_point_of =
  Reference<decltype(R)> &&
  QuantityPointOf<std::remove_cvref_t<QP>, get_quantity_spec(R)> &&
  (std::remove_cvref_t<QP>::unit == get_unit(R));
```

The same pattern applies to a plain `quantity`, using `QuantityOf` in place of
`QuantityPointOf`.

!!! note

    See [Concepts](../users_guide/advanced_topics/concepts.md#QuantityOf) for the exact
    definitions, including `QuantityPointOf`'s `PointOrigin` case.

_This entry is based on discussion [#699](https://github.com/mpusz/mp-units/discussions/699)._
