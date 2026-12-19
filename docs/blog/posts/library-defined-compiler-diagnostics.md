---
date: 2027-01-21
draft: true
authors:
 - mpusz
categories:
 - WG21 Updates
comments: true
---

# Library-Defined Compiler Diagnostics with Reflection

mp-units is known for user-friendly compile-time errors and a good debugging experience.
We work on that: our types are as short as we can make them, and the names of our
concepts and checks say what is wrong. Most library authors pay little attention to
that. Our errors are short and readable compared to what other libraries produce. They
are still not ideal, and we want them to be.

Converting an integer number of meters to kilometers can lose data, so mp-units refuses
to do it implicitly. A user who tries it gets this from Clang and GCC (paths shortened,
some lines left out):

=== "Clang 23"

    ```text
    t1.cpp:7:25: error: no matching member function for call to 'in'
        7 |   auto in_km = distance.in(km);
          |                ~~~~~~~~~^~
    ...
    mp-units/framework/quantity.h:1074:58: note: candidate template ignored: constraints not satisfied [with ToU = kilo_<std::remove_cvref_t<decltype(struct metre{{{{}}}})>>]
     1074 |   [[nodiscard]] constexpr QuantityOf<quantity_spec> auto in(ToU) const
          |                                                          ^
    mp-units/framework/quantity.h:1073:14: note: because 'detail::ImplicitScaling<unit, mp_units::si::kilo_<mp_units::si::metre>{}, rep>' evaluated to false
     1073 |     requires detail::ImplicitScaling<unit, ToU{}, rep>
          |              ^
    mp-units/framework/quantity.h:143:72: note: because 'NonTruncatingScaling<struct metre{{{{}}}}, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      143 | concept ImplicitScaling = UnitChangeCastable<FromUnit, ToUnit, Rep> && NonTruncatingScaling<FromUnit, ToUnit, Rep>;
          |                                                                        ^
    mp-units/framework/quantity.h:140:3: note: because 'mp_units::implicitly_scalable<struct metre{{{{}}}}, int, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      140 |   mp_units::implicitly_scalable<FromUnit, Rep, ToUnit, Rep>;
          |   ^
    ...
    ```

=== "GCC 16"

    ```text
    t1.cpp:7:27: error: no matching function for call to ‘mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>(), int>::in(const mp_units::si::kilo_<mp_units::si::metre>&)’
        7 |   auto in_km = distance.in(km);
          |                ~~~~~~~~~~~^~~~
      • there are 6 candidates
    ...
        • candidate 1: ‘template<class ToU>  requires (UnitOf<ToU, mp_units::quantity<R, Rep>::quantity_spec>) && (ImplicitScaling<mp_units::quantity<R, Rep>::unit, {}, Rep>) constexpr auto [requires mp_units::QuantityOf<<placeholder>, mp_units::quantity<R, Rep>::quantity_spec>] mp_units::quantity<R, Rep>::in(ToU) const [with auto R = mp_units::reference<mp_units::isq::length, mp_units::si::metre>(); Rep = int]’
          mp-units/framework/quantity.h:1074:58:
           1074 |   [[nodiscard]] constexpr QuantityOf<quantity_spec> auto in(ToU) const
                |                                                          ^~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • mp-units/framework/quantity.h: In substitution of ‘template<class ToU>  requires (UnitOf<ToU, mp_units::quantity<R, Rep>::quantity_spec>) && (ImplicitScaling<mp_units::quantity<R, Rep>::unit, {}, Rep>) constexpr auto [requires mp_units::QuantityOf<<placeholder>, mp_units::quantity<R, Rep>::quantity_spec>] mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>(), int>::in(ToU) const [with ToU = mp_units::si::kilo_<mp_units::si::metre>]’:
              • required from here
                t1.cpp:7:27:
                    7 |   auto in_km = distance.in(km);
                      |                ~~~~~~~~~~~^~~~
              • required for the satisfaction of ‘NonTruncatingScaling<FromUnit, ToUnit, Rep>’ [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; ToUnit = {}; Rep = int]
                mp-units/framework/quantity.h:139:9:
                  139 | concept NonTruncatingScaling MP_UNITS_EXPLAIN(non_truncating_scaling_message) =
                      |         ^~~~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘ImplicitScaling<mp_units::quantity<R, Rep>::unit, ToU{}, Rep>’ [with R = mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}; Rep = int; ToU = mp_units::si::kilo_<mp_units::si::metre>]
                mp-units/framework/quantity.h:143:9:
                  143 | concept ImplicitScaling = UnitChangeCastable<FromUnit, ToUnit, Rep> && NonTruncatingScaling<FromUnit, ToUnit, Rep>;
                      |         ^~~~~~~~~~~~~~~
              • the expression ‘implicitly_scalable<FromUnit, Rep, ToUnit, Rep> [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; Rep = int; ToUnit = {}]’ evaluated to ‘false’
                mp-units/framework/quantity.h:140:13:
                  140 |   mp_units::implicitly_scalable<FromUnit, Rep, ToUnit, Rep>;
                      |   ~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ...
    ```

The concepts in the trace say what is checked. `NonTruncatingScaling`, which
`ImplicitScaling` requires, tells the reader that the change of unit would truncate the
value. Many libraries name their concepts after the way something is checked instead.
Such a name repeats the check under it and tells the user nothing more.

Still, neither compiler names the units well. GCC prints `ToUnit = {}` where the unit
should be. Clang prints the unit as an empty object, `struct metre{{{{}}}}`
([llvm#88502](https://github.com/llvm/llvm-project/issues/88502)), and the prefixed unit
as `kilo_<std::remove_cvref_t<decltype(struct metre{{{{}}}})>>`
([llvm#96638](https://github.com/llvm/llvm-project/issues/96638)). And neither log says
how to fix the call, although the library knows. We have been experimenting with two
small language features that let the library put both in the diagnostic. They build on
reflection, but C++26 can't express them without a change to the language and to the
compilers. We implemented both in GCC and in Clang, and we plan to propose them in a
WG21 paper.

<!-- more -->

## How a failed constraint is reported today

The code that failed above is ordinary:

```cpp
quantity<isq::length[m], int> distance = 42 * isq::length[m];
auto in_km = distance.in(km);  // ❌
```

`in()` is constrained, and the constraint is a concept, so that generic code can ask
whether a conversion is allowed without breaking the build. The compiler then reports the
failure in the terms it has. It names the chain of concepts through which the check
failed and the atomic constraint that evaluated to `false`, with the template arguments
spelled out in full.

A `static_assert` could say more, and since C++26 its message can be built at compile time
([P2741](https://wg21.link/p2741)). But a `static_assert` in a function body is checked
only when the body is instantiated, after overload resolution has already picked the
function. With a deduced return type, that happens even while a `requires` checks the
call, and the result is a hard error. Generic code can no longer test the call with
`requires`, and an overload set can no longer fall back to another candidate. Since C++26
a deleted overload can also carry a message (`= delete("reason")`,
[P2573](https://wg21.link/p2573)), but the message is a string literal, so it can't name
the units involved. This is why mp-units expresses every compile-time precondition of its
interface as a constraint, and its users get error logs like the ones above.

## Two annotations

C++26 adds annotations for reflection ([P3394](https://wg21.link/p3394)): a value
attached to a declaration with `[[=expr]]`, which a program can read with reflection. Our
experiment adds two annotation types meant for the compiler instead. When the compiler
prints a diagnostic that involves an annotated concept or class, it calls the function
that the annotation names and prints its text instead of its own.

For this to work, the language rules must be extended. `std::meta::explain` goes on a
concept, and C++26 doesn't allow an annotation there:
[[dcl.attr.annotation]](https://eel.is/c++draft/dcl.attr.annotation) doesn't list a
concept among the declarations that can be annotated. So both our patches also allow
annotations on concepts, and a proposal would need the same change in the core wording.

### `std::meta::explain` on a concept

```cpp
// snippet-template: none (not this library: the proposed annotation needs the experimental GCC or Clang)
template<Unit auto From, Unit auto To, typename Rep>
consteval std::string non_truncating_scaling_message()
{
  return std::format("scaling from '{}' to '{}' is truncating for '{}' representation type; "
                     "use a rounding policy such as 'truncated' or a floating-point "
                     "representation type",
                     explain_unit(From), explain_unit(To), display_string_of(^^Rep));
}

template<auto From, auto To, typename Rep>
concept NonTruncatingScaling [[=std::meta::explain{^^non_truncating_scaling_message}]] =
  /* ... */;
```

`NonTruncatingScaling` is the mp-units concept that wraps the `implicitly_scalable` check
from the error log above. When the compiler reports it as unsatisfied, it calls the
function with the concept's template arguments and prints the text it returns. The message
is built from the types involved, so it names `si::metre`, `si::kilo<si::metre>` and
`int`. The annotation doesn't change what the concept means. The explanation function is
called only while a diagnostic is printed, so a program that compiles never calls it.

The text is formatted with `std::format`, which [P3391](https://wg21.link/p3391) makes
usable at compile time. The compiler turns the returned string into one with static
storage, using `std::define_static_string` ([P3491](https://wg21.link/p3491)).

### `std::meta::display_as` on a class

```cpp
// snippet-template: none (not this library: the proposed annotation needs the experimental GCC or Clang)
template<typename Q>
consteval std::string quantity_pretty_name()
{
  return "mp_units::quantity<" + pretty_name(Q::reference) +
         rep_argument_pretty_name<typename Q::rep>() + ">";
}

template<Reference auto R, RepresentationOf<get_quantity_spec(R)> Rep = double>
class [[=std::meta::display_as{^^quantity_pretty_name}]] quantity { /* ... */ };
```

Wherever a diagnostic names an instantiated specialization of `quantity`, the compiler
prints the text the function returns for that type. mp-units builds that text by these
rules:

- A derived unit and a derived quantity specification print as the equation a user writes
  for them, like `si::kilo<si::metre> / non_si::hour` instead of
  `mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour>>`.
  `derived_unit` and `per` are how the library stores the result of the equation, and a
  user never writes them.
- A named or prefixed unit and a quantity print by the names a user writes for them in
  code after `using namespace mp_units;`, like `si::kilo<si::metre>` and `isq::speed`. A
  unit symbol alone, like `km`, wouldn't say which system the unit comes from, and a
  diagnostic wouldn't show which unit symbols a using-directive brought into scope.
- Units are values in mp-units, so a unit is printed by the name of its object, even where
  the diagnostic shows a type.
- A scaled unit keeps the form of its symbol, like `(10³ si::metre)`.
- A prefix that a user defines without a variable template, and a common unit, print as
  their class template.
- A defaulted representation type is left out.
- A quantity prints `mp_units::` once, on `quantity` itself, and a unit type or a quantity
  specification type never prints it.
- Only `mp_units::` is removed from other names, so names from a user's own namespace,
  like `my::furlong`, keep their qualification.

`display_as` changes only how the annotated types are printed. Other names in a
diagnostic, like the function `mp_units::utility::equivalent` in the logs below, are
printed by the compiler as before, with their namespace.
GCC has an open request to strip namespaces brought in by using-directives from its
messages ([GCC PR 111474](https://gcc.gnu.org/PR111474)); `display_as` lets the library do
that for its own names.

Every unit in the library derives from one base class. The systems define more than 200
named units, and users define their own, so annotating each unit isn't an option.
Instead, `display_as` can be inherited:

```cpp
// snippet-template: none (not this library: the proposed annotation needs the experimental GCC or Clang)
struct [[=std::meta::display_as{^^unit_pretty_name, true}]] unit_interface { /* ... */ };
```

A class without an annotation of its own takes its text from the nearest bases, reached
through public derivation, whose annotation is inherited, and the function is called with
the derived class. An empty text means "no spelling", which is how `unit_pretty_name`
declines for the helper bases that aren't units themselves. mp-units does the same for
quantity specifications and dimensions, so that `isq::length / isq::duration` and
`isq::dim_length / isq::dim_time` print in that form wherever a diagnostic names them.

Nothing in `display_as` is specific to mp-units. A standard library could annotate
`std::basic_string`, and GCC would finally print `std::vector<std::string>` instead of
`std::vector<std::__cxx11::basic_string<char> >` ;-) Clang with libc++ already prints the
short form, through Clang's `preferred_name` attribute.

## Before and after

The cases below are real output of the same mp-units sources, compiled with our
compilers: Clang on top of Bloomberg's
[clang-p2996](https://github.com/bloomberg/clang-p2996) reflection fork, which is based
on Clang 21, and GCC on top of GCC 17 trunk. "Before" turns the annotations off with
`-fno-diagnostics-explain -fno-diagnostics-display-as`, and "after" keeps them on.
Clang 21 spells the prefixed unit without the `std::remove_cvref_t` that Clang 23 printed
at the beginning of this post. Paths are shortened, and some lines are left out where
marked with `...`.

### Kinetic energy without the square

```cpp
void f(quantity<isq::mass[kg]> mass, quantity<isq::speed[m / s]> v)
{
  quantity<isq::kinetic_energy[J]> e = mass * v / 2;  // ❌
}
```

=== "Clang: before"

    ```text
    t2.cpp:6:36: error: no viable conversion from 'quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::mass, mp_units::isq::speed>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::gram>, mp_units::si::metre, mp_units::per<mp_units::si::second>>>{{}}, [...]>' to 'quantity<reference<mp_units::isq::kinetic_energy, mp_units::si::joule>{{}}, [...]>'
        6 |   quantity<isq::kinetic_energy[J]> e = mass * v / 2;
          |                                    ^   ~~~~~~~~~~~~
    mp-units/framework/quantity.h:892:57: note: candidate constructor (the implicit copy constructor) not viable: no known conversion from 'quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::mass, mp_units::isq::speed>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::gram>, mp_units::si::metre, mp_units::per<mp_units::si::second>>>{}, double>' to 'const quantity<reference<mp_units::isq::kinetic_energy, mp_units::si::joule>{{}}> &' for 1st argument
      892 | class MP_UNITS_DISPLAY_AS(detail::quantity_pretty_name) quantity : public detail::quantity_iface {
          |                                                         ^~~~~~~~
    mp-units/framework/quantity.h:892:57: note: candidate constructor (the implicit move constructor) not viable: no known conversion from 'quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::mass, mp_units::isq::speed>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::gram>, mp_units::si::metre, mp_units::per<mp_units::si::second>>>{}, double>' to 'quantity<reference<mp_units::isq::kinetic_energy, mp_units::si::joule>{{}}> &&' for 1st argument
      892 | class MP_UNITS_DISPLAY_AS(detail::quantity_pretty_name) quantity : public detail::quantity_iface {
          |                                                         ^~~~~~~~
    ...
    ```

=== "Clang: after"

    ```text
    t2.cpp:6:36: error: no viable conversion from 'mp_units::quantity<(isq::mass * isq::speed)[si::kilo<si::gram> * si::metre / si::second]>' to 'mp_units::quantity<isq::kinetic_energy[si::joule]>'
        6 |   quantity<isq::kinetic_energy[J]> e = mass * v / 2;
          |                                    ^   ~~~~~~~~~~~~
    mp-units/framework/quantity.h:892:57: note: candidate constructor (the implicit copy constructor) not viable: no known conversion from 'mp_units::quantity<(isq::mass * isq::speed)[si::kilo<si::gram> * si::metre / si::second]>' to 'const mp_units::quantity<isq::kinetic_energy[si::joule]> &' for 1st argument
      892 | class MP_UNITS_DISPLAY_AS(detail::quantity_pretty_name) quantity : public detail::quantity_iface {
          |                                                         ^~~~~~~~
    mp-units/framework/quantity.h:892:57: note: candidate constructor (the implicit move constructor) not viable: no known conversion from 'mp_units::quantity<(isq::mass * isq::speed)[si::kilo<si::gram> * si::metre / si::second]>' to 'mp_units::quantity<isq::kinetic_energy[si::joule]> &&' for 1st argument
      892 | class MP_UNITS_DISPLAY_AS(detail::quantity_pretty_name) quantity : public detail::quantity_iface {
          |                                                         ^~~~~~~~
    ...
    ```

=== "GCC: before"

    ```text
    t2.cpp: In function ‘void f(mp_units::quantity<mp_units::reference<mp_units::isq::mass, mp_units::si::kilo_<mp_units::si::gram> >()>, mp_units::quantity<mp_units::reference<mp_units::isq::speed, mp_units::derived_unit<mp_units::si::metre, mp_units::per<mp_units::si::second> > >()>)’:
    t2.cpp:6:49: error: conversion from ‘quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::mass, mp_units::isq::speed>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::gram>, mp_units::si::metre, mp_units::per<mp_units::si::second> > >(),[...]>’ to non-scalar type ‘quantity<mp_units::reference<mp_units::isq::kinetic_energy, mp_units::si::joule>(),[...]>’ requested
        6 |   quantity<isq::kinetic_energy[J]> e = mass * v / 2;
          |                                        ~~~~~~~~~^~~
    ```

=== "GCC: after"

    ```text
    t2.cpp: In function ‘void f(mp_units::quantity<isq::mass[si::kilo<si::gram>]>, mp_units::quantity<isq::speed[si::metre / si::second]>)’:
    t2.cpp:6:49: error: conversion from ‘mp_units::quantity<(isq::mass * isq::speed)[si::kilo<si::gram> * si::metre / si::second]>’ to non-scalar type ‘mp_units::quantity<isq::kinetic_energy[si::joule]>’ requested
        6 |   quantity<isq::kinetic_energy[J]> e = mass * v / 2;
          |                                        ~~~~~~~~~^~~
    ```

[Try it with Clang](https://godbolt.org/z/fThjEeE3K){ .md-button }
[Try it with GCC](https://godbolt.org/z/99zTGEM68){ .md-button }

With the annotations, the mistake is visible in the type itself. The result of the
expression is `isq::mass * isq::speed` in `si::kilo<si::gram> * si::metre / si::second`,
and `isq::kinetic_energy` is defined as `isq::mass * pow<2>(isq::speed)`.

### Truncating conversion

The truncating conversion from the beginning of this post:

=== "Clang: before"

    ```text
    t1.cpp:7:25: error: no matching member function for call to 'in'
        7 |   auto in_km = distance.in(km);
          |                ~~~~~~~~~^~
    ...
    mp-units/framework/quantity.h:1074:58: note: candidate template ignored: constraints not satisfied [with ToU = kilo_<decltype(struct metre{{{{}}}})>]
     1074 |   [[nodiscard]] constexpr QuantityOf<quantity_spec> auto in(ToU) const
          |                                                          ^
    mp-units/framework/quantity.h:1073:14: note: because 'detail::ImplicitScaling<unit, mp_units::si::kilo_<mp_units::si::metre>{}, rep>' evaluated to false
     1073 |     requires detail::ImplicitScaling<unit, ToU{}, rep>
          |              ^
    mp-units/framework/quantity.h:143:72: note: because 'NonTruncatingScaling<struct metre{{{{}}}}, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      143 | concept ImplicitScaling = UnitChangeCastable<FromUnit, ToUnit, Rep> && NonTruncatingScaling<FromUnit, ToUnit, Rep>;
          |                                                                        ^
    mp-units/framework/quantity.h:140:3: note: because 'mp_units::implicitly_scalable<struct metre{{{{}}}}, int, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      140 |   mp_units::implicitly_scalable<FromUnit, Rep, ToUnit, Rep>;
          |   ^
    ...
    ```

=== "Clang: after"

    ```text
    t1.cpp:7:25: error: no matching member function for call to 'in'
        7 |   auto in_km = distance.in(km);
          |                ~~~~~~~~~^~
    ...
    mp-units/framework/quantity.h:1074:58: note: candidate template ignored: constraints not satisfied [with ToU = si::kilo<si::metre>]
     1074 |   [[nodiscard]] constexpr QuantityOf<quantity_spec> auto in(ToU) const
          |                                                          ^
    mp-units/framework/quantity.h:143:72: note: because scaling from 'si::metre' to 'si::kilo<si::metre>' is truncating for 'int' representation type; use a rounding policy such as 'truncated' or a floating-point representation type
      143 | concept ImplicitScaling = UnitChangeCastable<FromUnit, ToUnit, Rep> && NonTruncatingScaling<FromUnit, ToUnit, Rep>;
          |                                                                        ^
    ...
    ```

=== "GCC: before"

    ```text
    t1.cpp:7:27: error: no matching function for call to ‘mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>(), int>::in(const mp_units::si::kilo_<mp_units::si::metre>&)’
        7 |   auto in_km = distance.in(km);
          |                ~~~~~~~~~~~^~~~
      • there are 6 candidates
    ...
        • candidate 1: ‘template<class ToU>  requires (UnitOf<ToU, mp_units::quantity<R, Rep>::quantity_spec>) && (ImplicitScaling<mp_units::quantity<R, Rep>::unit, {}, Rep>) constexpr auto [requires mp_units::QuantityOf<<placeholder>, mp_units::quantity<R, Rep>::quantity_spec>] mp_units::quantity<R, Rep>::in(ToU) const [with auto R = mp_units::reference<mp_units::isq::length, mp_units::si::metre>(); Rep = int]’
          mp-units/framework/quantity.h:1074:58:
           1074 |   [[nodiscard]] constexpr QuantityOf<quantity_spec> auto in(ToU) const
                |                                                          ^~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • mp-units/framework/quantity.h: In substitution of ‘template<class ToU>  requires (UnitOf<ToU, mp_units::quantity<R, Rep>::quantity_spec>) && (ImplicitScaling<mp_units::quantity<R, Rep>::unit, {}, Rep>) constexpr auto [requires mp_units::QuantityOf<<placeholder>, mp_units::quantity<R, Rep>::quantity_spec>] mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>(), int>::in(ToU) const [with ToU = mp_units::si::kilo_<mp_units::si::metre>]’:
              • required from here
                t1.cpp:7:27:
                    7 |   auto in_km = distance.in(km);
                      |                ~~~~~~~~~~~^~~~
              • required for the satisfaction of ‘NonTruncatingScaling<FromUnit, ToUnit, Rep>’ [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; ToUnit = {}; Rep = int]
                mp-units/framework/quantity.h:139:9:
                  139 | concept NonTruncatingScaling MP_UNITS_EXPLAIN(non_truncating_scaling_message) =
                      |         ^~~~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘ImplicitScaling<mp_units::quantity<R, Rep>::unit, ToU{}, Rep>’ [with R = mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}; Rep = int; ToU = mp_units::si::kilo_<mp_units::si::metre>]
                mp-units/framework/quantity.h:143:9:
                  143 | concept ImplicitScaling = UnitChangeCastable<FromUnit, ToUnit, Rep> && NonTruncatingScaling<FromUnit, ToUnit, Rep>;
                      |         ^~~~~~~~~~~~~~~
              • the expression ‘implicitly_scalable<FromUnit, Rep, ToUnit, Rep> [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; Rep = int; ToUnit = {}]’ evaluated to ‘false’
                mp-units/framework/quantity.h:140:13:
                  140 |   mp_units::implicitly_scalable<FromUnit, Rep, ToUnit, Rep>;
                      |   ~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ...
    ```

=== "GCC: after"

    ```text
    t1.cpp:7:27: error: no matching function for call to ‘mp_units::quantity<isq::length[si::metre], int>::in(const si::kilo<si::metre>&)’
        7 |   auto in_km = distance.in(km);
          |                ~~~~~~~~~~~^~~~
      • there are 6 candidates
    ...
        • candidate 1: ‘template<class ToU>  requires (UnitOf<ToU, mp_units::quantity<R, Rep>::quantity_spec>) && (ImplicitScaling<mp_units::quantity<R, Rep>::unit, {}, Rep>) constexpr auto [requires mp_units::QuantityOf<<placeholder>, mp_units::quantity<R, Rep>::quantity_spec>] mp_units::quantity<R, Rep>::in(ToU) const [with auto R = isq::length[si::metre]; Rep = int]’
          mp-units/framework/quantity.h:1074:58:
           1074 |   [[nodiscard]] constexpr QuantityOf<quantity_spec> auto in(ToU) const
                |                                                          ^~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • scaling from 'si::metre' to 'si::kilo<si::metre>' is truncating for 'int' representation type; use a rounding policy such as 'truncated' or a floating-point representation type
    ...
    ```

[Try it with Clang](https://godbolt.org/z/qsEhc11WM){ .md-button }
[Try it with GCC](https://godbolt.org/z/vYW3eoWET){ .md-button }

Both compilers print the explanation in place of the trace of how the constraint was
checked. The explanation covers the only failure of this candidate, so the chain of
concepts that ends in the `implicitly_scalable` expression adds nothing that a user of the
library needs. The compilers find the explanation at any depth, also below GCC's default
`-fconcepts-diagnostics-depth=1`. `-fno-diagnostics-explain` turns the explanations off
and prints the trace instead, for the author of the library, who needs to see which check
failed. A candidate that also fails for a reason no explanation covers, like the other
operand of a disjunction, keeps its trace.

### Adding quantities of different kinds

```cpp
void f(quantity<isq::height[m]> start, quantity<isq::speed[km / h]> climb,
       quantity<isq::duration[min]> elapsed)
{
  auto end = start + climb / elapsed;  // ❌ should be `climb * elapsed`
}
```

=== "Clang: before"

    ```text
    t3.cpp:7:20: error: invalid operands to binary expression ('quantity<isq::height[m]>' and 'quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration>>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute>>>{}, double>')
        7 |   auto end = start + climb / elapsed;
          |              ~~~~~ ^ ~~~~~~~~~~~~~~~
    mp-units/framework/quantity.h:472:48: note: candidate template ignored: constraints not satisfied [with R1 = reference<mp_units::isq::height, mp_units::si::metre>{{}}, Rep1 = double, R2 = mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration>>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute>>>{{}}, Rep2 = double]
      472 |   [[nodiscard]] friend constexpr Quantity auto operator+(const quantity<R1, Rep1>& lhs, const quantity<R2, Rep2>& rhs)
          |                                                ^
    mp-units/framework/quantity.h:471:14: note: because 'CommonlyInvocableQuantities<std::plus<>, quantity<reference<mp_units::isq::height, mp_units::si::metre>{{}}, double>, quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration>>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute>>>{{}}, double>>' evaluated to false
      471 |     requires CommonlyInvocableQuantities<std::plus<>, quantity<R1, Rep1>, quantity<R2, Rep2>>
          |              ^
    mp-units/framework/quantity.h:325:3: note: because 'QuantitiesOfTheSameKind<mp_units::quantity<reference<mp_units::isq::height, mp_units::si::metre>{{}}>, mp_units::quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration>>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute>>>{{}}>>' evaluated to false
      325 |   QuantitiesOfTheSameKind<Q1, Q2> && HaveCommonReference<Q1::reference, Q2::reference> &&
          |   ^
    mp-units/framework/quantity.h:288:35: note: because 'QuantitySpecsOfTheSameKind<quantity<reference<mp_units::isq::height, mp_units::si::metre>{{}}>::quantity_spec, quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration>>, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute>>>{{}}>::quantity_spec>' evaluated to false
      288 |   Quantity<Q1> && Quantity<Q2> && QuantitySpecsOfTheSameKind<Q1::quantity_spec, Q2::quantity_spec>;
          |                                   ^
    mp-units/framework/quantity.h:284:3: note: because 'have_common_quantity_spec(mp_units::isq::height{{{}, {}, {{}}}}, std::invoke_result_t<std::divides<>, decltype((mp_units::isq::speed)(quantity<reference<mp_units::isq::speed, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour>>>{{}}, double>::quantity_spec)), decltype((mp_units::isq::duration)(quantity<reference<mp_units::isq::duration, mp_units::non_si::minute>{{}}, double>::quantity_spec))>{{{{}}, {}}})' evaluated to false
      284 |   have_common_quantity_spec(QS1, QS2);
          |   ^
    ...
    ```

=== "Clang: after"

    ```text
    t3.cpp:7:20: error: invalid operands to binary expression ('mp_units::quantity<isq::height[si::metre]>' and 'mp_units::quantity<(isq::speed / isq::duration)[si::kilo<si::metre> / (non_si::hour * non_si::minute)]>')
        7 |   auto end = start + climb / elapsed;
          |              ~~~~~ ^ ~~~~~~~~~~~~~~~
    mp-units/framework/quantity.h:472:48: note: candidate template ignored: constraints not satisfied [with R1 = isq::height[si::metre], Rep1 = double, R2 = (isq::speed / isq::duration)[si::kilo<si::metre> / (non_si::hour * non_si::minute)], Rep2 = double]
      472 |   [[nodiscard]] friend constexpr Quantity auto operator+(const quantity<R1, Rep1>& lhs, const quantity<R2, Rep2>& rhs)
          |                                                ^
    mp-units/framework/quantity.h:288:35: note: because 'isq::height' and 'isq::speed / isq::duration' are quantities of different kinds and have no common quantity
      288 |   Quantity<Q1> && Quantity<Q2> && QuantitySpecsOfTheSameKind<Q1::quantity_spec, Q2::quantity_spec>;
          |                                   ^
    ...
    ```

=== "GCC: before"

    ```text
    t3.cpp:7:20: error: no match for ‘operator+’ (operand types are ‘mp_units::quantity<mp_units::reference<mp_units::isq::height, mp_units::si::metre>()>’ and ‘mp_units::quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >(), double>’)
        7 |   auto end = start + climb / elapsed;
          |              ~~~~~ ^ ~~~~~~~~~~~~~~~
          |              |             |
          |              |             quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >(),[...]>
          |              quantity<mp_units::reference<mp_units::isq::height, mp_units::si::metre>(),[...]>
      • there are 4 candidates
    ...
        • candidate 4: ‘template<auto R1, class Rep1, auto R2, class Rep2>  requires  CommonlyInvocableQuantities<std::plus<void>, mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> > constexpr auto [requires mp_units::Quantity<<placeholder>, >] mp_units::detail::operator+(const mp_units::quantity<R, Rep>&, const mp_units::quantity<R2, Rep2>&)’
          mp-units/framework/quantity.h:472:48:
            472 |   [[nodiscard]] friend constexpr Quantity auto operator+(const quantity<R1, Rep1>& lhs, const quantity<R2, Rep2>& rhs)
                |                                                ^~~~~~~~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • mp-units/framework/quantity.h: In substitution of ‘template<auto R1, class Rep1, auto R2, class Rep2>  requires  CommonlyInvocableQuantities<std::plus<void>, mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> > constexpr auto [requires mp_units::Quantity<<placeholder>, >] mp_units::detail::operator+(const mp_units::quantity<R, Rep>&, const mp_units::quantity<R2, Rep2>&) [with auto R1 = mp_units::reference<mp_units::isq::height, mp_units::si::metre>(); Rep1 = double; auto R2 = mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >(); Rep2 = double]’:
              • required from here
                t3.cpp:7:30:
                    7 |   auto end = start + climb / elapsed;
                      |                              ^~~~~~~
              • required for the satisfaction of ‘QuantitySpecsOfTheSameKind<Q1::quantity_spec, Q2::quantity_spec>’ [with Q1 = mp_units::quantity<mp_units::reference<mp_units::isq::height, mp_units::si::metre>{}, double>; Q2 = mp_units::quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >{}, double>]
                mp-units/framework/quantity.h:283:9:
                  283 | concept QuantitySpecsOfTheSameKind MP_UNITS_EXPLAIN(quantity_specs_of_the_same_kind_message) =
                      |         ^~~~~~~~~~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘QuantitiesOfTheSameKind<Q1, Q2>’ [with Q1 = mp_units::quantity<mp_units::reference<mp_units::isq::height, mp_units::si::metre>{}, double>; Q2 = mp_units::quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >{}, double>]
                mp-units/framework/quantity.h:287:9:
                  287 | concept QuantitiesOfTheSameKind =
                      |         ^~~~~~~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘CommonlyInvocableQuantities<std::plus<void>, mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >’ [with R1 = mp_units::reference<mp_units::isq::height, mp_units::si::metre>{}; Rep1 = double; R2 = mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >{}; Rep2 = double]
                mp-units/framework/quantity.h:324:9:
                  324 | concept CommonlyInvocableQuantities =
                      |         ^~~~~~~~~~~~~~~~~~~~~~~~~~~
              • the expression ‘mp_units::detail::have_common_quantity_spec(QS1, QS2) [with QS1 = mp_units::quantity<mp_units::reference<mp_units::isq::height, mp_units::si::metre>{}, double>::quantity_spec; QS2 = mp_units::quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >{}, double>::quantity_spec]’ evaluated to ‘false’
                mp-units/framework/quantity.h:284:28:
                  284 |   have_common_quantity_spec(QS1, QS2);
                      |   ~~~~~~~~~~~~~~~~~~~~~~~~~^~~~~~~~~~
    ```

=== "GCC: after"

    ```text
    t3.cpp:7:20: error: no match for ‘operator+’ (operand types are ‘mp_units::quantity<mp_units::reference<mp_units::isq::height, mp_units::si::metre>()>’ and ‘mp_units::quantity<mp_units::reference<mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration> >, mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour, mp_units::non_si::minute> > >(), double>’)
        7 |   auto end = start + climb / elapsed;
          |              ~~~~~ ^ ~~~~~~~~~~~~~~~
          |              |             |
          |              |             quantity<(isq::speed / isq::duration)[si::kilo<si::metre> / (non_si::hour * non_si::minute)],[...]>
          |              quantity<isq::height[si::metre],[...]>
      • there are 4 candidates
    ...
        • candidate 4: ‘template<auto R1, class Rep1, auto R2, class Rep2>  requires  CommonlyInvocableQuantities<std::plus<void>, mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> > constexpr auto [requires mp_units::Quantity<<placeholder>, >] mp_units::detail::operator+(const mp_units::quantity<R, Rep>&, const mp_units::quantity<R2, Rep2>&)’
          mp-units/framework/quantity.h:472:48:
            472 |   [[nodiscard]] friend constexpr Quantity auto operator+(const quantity<R1, Rep1>& lhs, const quantity<R2, Rep2>& rhs)
                |                                                ^~~~~~~~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • 'isq::height' and 'isq::speed / isq::duration' are quantities of different kinds and have no common quantity
    ```

[Try it with Clang](https://godbolt.org/z/c36zchfYc){ .md-button }
[Try it with GCC](https://godbolt.org/z/Koq8bz3eh){ .md-button }

Here the biggest change is the type of `climb / elapsed`. Clang printed its quantity
specification as
`mp_units::derived_quantity_spec<mp_units::isq::speed, mp_units::per<mp_units::isq::duration>>`
and its unit as
`mp_units::derived_unit<mp_units::si::kilo_<mp_units::si::metre>, mp_units::per<mp_units::non_si::hour,
mp_units::non_si::minute>>`,
and GCC nearly the same. Both now print
`mp_units::quantity<(isq::speed / isq::duration)[si::kilo<si::metre> / (non_si::hour * non_si::minute)]>`,
the equation from the code: a speed divided by a duration, which can't be added to a
height.

### Several candidates

```cpp
void f(quantity<isq::length[m], int> distance)
{
  quantity<isq::length[km], int> d(distance);  // ❌
}
```

=== "Clang: before"

    ```text
    t4.cpp:7:34: error: no matching constructor for initialization of 'quantity<isq::length[km], int>'
        7 |   quantity<isq::length[km], int> d(distance);
          |                                  ^ ~~~~~~~~
    ...
    mp-units/framework/quantity.h:1034:5: note: candidate template ignored: constraints not satisfied [with R2 = reference<mp_units::isq::length, mp_units::si::metre>{{}}, Rep2 = int]
     1034 |     quantity(const quantity<R2, Rep2>& q) :
          |     ^
    mp-units/framework/quantity.h:1028:14: note: because 'detail::QuantityConstructibleFrom<quantity<reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre>>{{}}, int>, quantity<reference<mp_units::isq::length, mp_units::si::metre>{{}}, int>>' evaluated to false
     1028 |     requires detail::QuantityConstructibleFrom<quantity, quantity<R2, Rep2>> &&
          |              ^
    mp-units/framework/quantity.h:174:3: note: because 'ImplicitConversion<quantity<reference<mp_units::isq::length, mp_units::si::metre>{{}}, int>::unit, typename quantity<reference<mp_units::isq::length, mp_units::si::metre>{{}}, int>::rep, quantity<reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre>>{{}}, int>::unit, typename quantity<reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre>>{{}}, int>::rep>' evaluated to false
      174 |   ImplicitConversion<QFrom::unit, typename QFrom::rep, QTo::unit, typename QTo::rep>;
          |   ^
    mp-units/framework/quantity.h:167:50: note: because 'NonTruncatingConversion<struct metre{{{{}}}}, int, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      167 |   ExplicitlyCastable<FromUnit, ToUnit, ToRep> && NonTruncatingConversion<FromUnit, FromRep, ToUnit, ToRep>;
          |                                                  ^
    mp-units/framework/quantity.h:156:3: note: because 'mp_units::implicitly_scalable<struct metre{{{{}}}}, int, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      156 |   mp_units::implicitly_scalable<FromUnit, FromRep, ToUnit, ToRep>;
          |   ^
    mp-units/framework/quantity.h:1050:5: note: candidate template ignored: constraints not satisfied [with R2 = reference<mp_units::isq::length, mp_units::si::metre>{{}}, Rep2 = int]
     1050 |     quantity(const quantity<R2, Rep2>& q) :
          |     ^
    mp-units/framework/quantity.h:1044:14: note: because 'detail::QuantityConstructibleFrom<quantity<reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre>>{{}}, int>, quantity<reference<mp_units::isq::length, mp_units::si::metre>{{}}, int>>' evaluated to false
     1044 |     requires detail::QuantityConstructibleFrom<quantity, quantity<R2, Rep2>> &&
          |              ^
    mp-units/framework/quantity.h:174:3: note: because 'ImplicitConversion<quantity<reference<mp_units::isq::length, mp_units::si::metre>{{}}, int>::unit, typename quantity<reference<mp_units::isq::length, mp_units::si::metre>{{}}, int>::rep, quantity<reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre>>{{}}, int>::unit, typename quantity<reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre>>{{}}, int>::rep>' evaluated to false
      174 |   ImplicitConversion<QFrom::unit, typename QFrom::rep, QTo::unit, typename QTo::rep>;
          |   ^
    mp-units/framework/quantity.h:167:50: note: because 'NonTruncatingConversion<struct metre{{{{}}}}, int, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      167 |   ExplicitlyCastable<FromUnit, ToUnit, ToRep> && NonTruncatingConversion<FromUnit, FromRep, ToUnit, ToRep>;
          |                                                  ^
    mp-units/framework/quantity.h:156:3: note: because 'mp_units::implicitly_scalable<struct metre{{{{}}}}, int, mp_units::si::kilo_<mp_units::si::metre>{{{{}}, {}}}, int>' evaluated to false
      156 |   mp_units::implicitly_scalable<FromUnit, FromRep, ToUnit, ToRep>;
          |   ^
    ...
    ```

=== "Clang: after"

    ```text
    t4.cpp:7:34: error: no matching constructor for initialization of 'mp_units::quantity<isq::length[si::kilo<si::metre>], int>'
        7 |   quantity<isq::length[km], int> d(distance);
          |                                  ^ ~~~~~~~~
    ...
    mp-units/framework/quantity.h:1034:5: note: candidate template ignored: constraints not satisfied [with R2 = isq::length[si::metre], Rep2 = int]
     1034 |     quantity(const quantity<R2, Rep2>& q) :
          |     ^
    mp-units/framework/quantity.h:167:50: note: because conversion from 'si::metre' as 'int' to 'si::kilo<si::metre>' as 'int' is truncating; use a rounding policy such as 'truncated' or a floating-point representation type
      167 |   ExplicitlyCastable<FromUnit, ToUnit, ToRep> && NonTruncatingConversion<FromUnit, FromRep, ToUnit, ToRep>;
          |                                                  ^
    mp-units/framework/quantity.h:1050:5: note: candidate template ignored: constraints not satisfied [with R2 = isq::length[si::metre], Rep2 = int]
     1050 |     quantity(const quantity<R2, Rep2>& q) :
          |     ^
    mp-units/framework/quantity.h:167:50: note: because conversion from 'si::metre' as 'int' to 'si::kilo<si::metre>' as 'int' is truncating; use a rounding policy such as 'truncated' or a floating-point representation type
      167 |   ExplicitlyCastable<FromUnit, ToUnit, ToRep> && NonTruncatingConversion<FromUnit, FromRep, ToUnit, ToRep>;
          |                                                  ^
    ...
    ```

=== "GCC: before"

    ```text
    t4.cpp:7:44: error: no matching function for call to ‘mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >(), int>::quantity(mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>(), int>&)’
        7 |   quantity<isq::length[km], int> d(distance);
          |                                            ^
      • there are 14 candidates
    ...
        • candidate 2: ‘template<auto R2, class Rep2>  requires (QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >) && !mp_units::utility::equivalent(mp_units::quantity<R, Rep>::unit, get_unit(R2)) constexpr mp_units::quantity<R, Rep>::quantity(const mp_units::quantity<R2, Rep2>&) [with auto R2 = R2; auto R = mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >(); Rep = int]’
          mp-units/framework/quantity.h:1050:5:
           1050 |     quantity(const quantity<R2, Rep2>& q) :
                |     ^~~~~~~~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • mp-units/framework/quantity.h: In substitution of ‘template<auto R2, class Rep2>  requires (QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >) && !mp_units::utility::equivalent(mp_units::quantity<R, Rep>::unit, get_unit(R2)) constexpr mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >(), int>::quantity(const mp_units::quantity<R, Rep>&) [with auto R2 = mp_units::reference<mp_units::isq::length, mp_units::si::metre>(); Rep2 = int]’:
              • required from here
                t4.cpp:7:44:
                    7 |   quantity<isq::length[km], int> d(distance);
                      |                                            ^
              • required for the satisfaction of ‘NonTruncatingConversion<FromUnit, FromRep, ToUnit, ToRep>’ [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; FromRep = int; ToUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}, int>::unit; ToRep = int]
                mp-units/framework/quantity.h:155:9:
                  155 | concept NonTruncatingConversion MP_UNITS_EXPLAIN(non_truncating_conversion_message) =
                      |         ^~~~~~~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘ImplicitConversion<QFrom::unit, typename QFrom::rep, QTo::unit, typename QTo::rep>’ [with QFrom = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>; QTo = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}, int>]
                mp-units/framework/quantity.h:166:9:
                  166 | concept ImplicitConversion =
                      |         ^~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >’ [with R = mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}; Rep = int; R2 = mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}; Rep2 = int]
                mp-units/framework/quantity.h:170:9:
                  170 | concept QuantityConstructibleFrom =
                      |         ^~~~~~~~~~~~~~~~~~~~~~~~~
              • the expression ‘implicitly_scalable<FromUnit, FromRep, ToUnit, ToRep> [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; FromRep = int; ToUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}, int>::unit; ToRep = int]’ evaluated to ‘false’
                mp-units/framework/quantity.h:156:13:
                  156 |   mp_units::implicitly_scalable<FromUnit, FromRep, ToUnit, ToRep>;
                      |   ~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
        • candidate 3: ‘template<auto R2, class Rep2>  requires (QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >) && mp_units::utility::equivalent(mp_units::quantity<R, Rep>::unit, get_unit(R2)) constexpr mp_units::quantity<R, Rep>::quantity(const mp_units::quantity<R2, Rep2>&) [with auto R2 = R2; auto R = mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >(); Rep = int]’
          mp-units/framework/quantity.h:1034:5:
           1034 |     quantity(const quantity<R2, Rep2>& q) :
                |     ^~~~~~~~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • mp-units/framework/quantity.h: In substitution of ‘template<auto R2, class Rep2>  requires (QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >) && mp_units::utility::equivalent(mp_units::quantity<R, Rep>::unit, get_unit(R2)) constexpr mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >(), int>::quantity(const mp_units::quantity<R, Rep>&) [with auto R2 = mp_units::reference<mp_units::isq::length, mp_units::si::metre>(); Rep2 = int]’:
              • required from here
                t4.cpp:7:44:
                    7 |   quantity<isq::length[km], int> d(distance);
                      |                                            ^
              • required for the satisfaction of ‘NonTruncatingConversion<FromUnit, FromRep, ToUnit, ToRep>’ [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; FromRep = int; ToUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}, int>::unit; ToRep = int]
                mp-units/framework/quantity.h:155:9:
                  155 | concept NonTruncatingConversion MP_UNITS_EXPLAIN(non_truncating_conversion_message) =
                      |         ^~~~~~~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘ImplicitConversion<QFrom::unit, typename QFrom::rep, QTo::unit, typename QTo::rep>’ [with QFrom = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>; QTo = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}, int>]
                mp-units/framework/quantity.h:166:9:
                  166 | concept ImplicitConversion =
                      |         ^~~~~~~~~~~~~~~~~~
              • required for the satisfaction of ‘QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >’ [with R = mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}; Rep = int; R2 = mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}; Rep2 = int]
                mp-units/framework/quantity.h:170:9:
                  170 | concept QuantityConstructibleFrom =
                      |         ^~~~~~~~~~~~~~~~~~~~~~~~~
              • the expression ‘implicitly_scalable<FromUnit, FromRep, ToUnit, ToRep> [with FromUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::metre>{}, int>::unit; FromRep = int; ToUnit = mp_units::quantity<mp_units::reference<mp_units::isq::length, mp_units::si::kilo_<mp_units::si::metre> >{}, int>::unit; ToRep = int]’ evaluated to ‘false’
                mp-units/framework/quantity.h:156:13:
                  156 |   mp_units::implicitly_scalable<FromUnit, FromRep, ToUnit, ToRep>;
                      |   ~~~~~~~~~~^~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~~
    ...
    ```

=== "GCC: after"

    ```text
    t4.cpp:7:44: error: no matching function for call to ‘mp_units::quantity<isq::length[si::kilo<si::metre>], int>::quantity(mp_units::quantity<isq::length[si::metre], int>&)’
        7 |   quantity<isq::length[km], int> d(distance);
          |                                            ^
      • there are 14 candidates
    ...
        • candidate 2: ‘template<auto R2, class Rep2>  requires (QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >) && !mp_units::utility::equivalent(mp_units::quantity<R, Rep>::unit, get_unit(R2)) constexpr mp_units::quantity<R, Rep>::quantity(const mp_units::quantity<R2, Rep2>&) [with auto R2 = R2; auto R = isq::length[si::kilo<si::metre>]; Rep = int]’
          mp-units/framework/quantity.h:1050:5:
           1050 |     quantity(const quantity<R2, Rep2>& q) :
                |     ^~~~~~~~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • conversion from 'si::metre' as 'int' to 'si::kilo<si::metre>' as 'int' is truncating; use a rounding policy such as 'truncated' or a floating-point representation type
        • candidate 3: ‘template<auto R2, class Rep2>  requires (QuantityConstructibleFrom<mp_units::quantity<R, Rep>, mp_units::quantity<R2, Rep2> >) && mp_units::utility::equivalent(mp_units::quantity<R, Rep>::unit, get_unit(R2)) constexpr mp_units::quantity<R, Rep>::quantity(const mp_units::quantity<R2, Rep2>&) [with auto R2 = R2; auto R = isq::length[si::kilo<si::metre>]; Rep = int]’
          mp-units/framework/quantity.h:1034:5:
           1034 |     quantity(const quantity<R2, Rep2>& q) :
                |     ^~~~~~~~
          • template argument deduction/substitution failed:
            • constraints not satisfied
              • conversion from 'si::metre' as 'int' to 'si::kilo<si::metre>' as 'int' is truncating; use a rounding policy such as 'truncated' or a floating-point representation type
    ...
    ```

[Try it with Clang](https://godbolt.org/z/YbTbWhnbq){ .md-button }
[Try it with GCC](https://godbolt.org/z/hT9esx5nY){ .md-button }

Two constructors of `quantity` take another quantity, one for an equivalent unit and one
for a different unit, and both fail on the same check, which comes first in their
constraints. Each prints the explanation in place of its trace:
with Clang, the 30 lines of these two candidates become 12, and with GCC, 54 lines become
14. The other candidates fail for reasons that the library doesn't explain, and their
traces stay.

With the paths shortened as above, the truncating example shrinks with Clang from 2,756 to
2,284 bytes, and with GCC from 7,944 to 5,784 bytes.

Clang prints one line per step of the trace and leaves out the requires-clause of each
candidate, so its log was short to begin with, and the annotations mostly fix the names
in it. GCC prints the full signature and
requires-clause of every candidate, and `display_as` shortens those lines but doesn't
remove them.

## Try it

Both annotations need reflection. mp-units also needs a `constexpr` `std::format` (or
{fmt}) to build its texts. The libc++ of our Clang doesn't have one, so the Clang buttons
of the mp-units examples select {fmt} with `-DMP_UNITS_API_STD_FORMAT=0`.

Our compilers are on Compiler Explorer as "x86-64 clang (experimental diagnostic
annotations)" and "x86-64 gcc (experimental diagnostic annotations)". An example there
uses both annotations without mp-units:
a `Sendable` concept that explains why a type can't be sent as raw bytes, and a small
expression template whose types print as the expression they hold:

```text
error: could not convert ‘operator+<vec, (vec * vec)>(a, operator*<vec, vec>(b, c))’ from ‘(vec + (vec * vec))’ to ‘vec’
```

Without the annotation, which `-fno-diagnostics-display-as` shows, the same line names
`expr<vec, '+', expr<vec, '*', vec> >`.

[Try it with Clang](https://godbolt.org/z/a6vxsTa83){ .md-button }
[Try it with GCC](https://godbolt.org/z/janYdG19W){ .md-button }

## What the language needs

C++26 gives us most of the parts: annotations, reflections of functions, and compile-time
evaluation that can build a string. The rest needs a paper:

1. An annotation has to be allowed on a concept.
2. The standard library has to define the two annotation types, `std::meta::explain` and
   `std::meta::display_as`, so that every compiler looks for the same ones.
3. The standard has to say what a compiler is encouraged to do with them: call the
   function when it reports a constraint that came from an annotated concept, or when it
   names a class with an annotation, and print the returned text.
4. A compiler that calls a function that fails should report the failure as an error,
   as it does for any other compile-time code.

## What the compilers do

Each patch is 600 to 800 lines, without its tests, mostly in the C++ front end. Both
patches made the same decisions:

- **Names in the program.** Outside diagnostics, every name stays as
  declared. `typeid`, `std::meta::display_string_of`, `__PRETTY_FUNCTION__` and debug
  information keep the declared name. A debugger evaluates expressions with those names,
  so replacing them would break it.
- **Broken annotations.** If the function is ill-formed for its arguments, throws, or
  returns something that can't be made into text, the compiler prints the diagnostic it
  was writing as if there were no annotation. Then it reports the failure as a separate
  error, with the call, its cause, and the annotated entity, once for each function and
  arguments. `display_as` also runs for a warning, so a function that fails there breaks
  the build of a program that compiles without the annotation. Templates the function
  instantiated stay instantiated, whether the call succeeds or fails, as after any other
  constant evaluation.
- **Nested concepts.** When annotated concepts nest, the compiler prints the explanation
  of the innermost one, and for a failed disjunction it prints the explanations of both
  sides. An
  explanation replaces the trace only when explanations cover every failure of the
  candidate. Otherwise the trace stays.
- **Inheritance.** An annotation is inherited only when its second member is `true`, so
  that a base class used only for the implementation doesn't change how every class
  derived from it is printed. A class without an annotation of its own takes the text of
  its nearest bases, reached through public derivation, that give one. If they give
  different texts, the class keeps the compiler's own spelling.
- **Turning them off.** The user can turn off each annotation:
  `-fno-diagnostics-display-as` prints types in the compiler's own spelling, for when the
  text hides a detail that someone needs, and `-fno-diagnostics-explain` prints the trace
  of how the constraints were checked instead of the explanations.
- **Detection.** Both patches define `__cpp_diagnostic_annotations`, and
  mp-units uses the annotations only when that macro and a `constexpr` `std::format` (or
  {fmt}) are available. Every other compiler sees no annotation, and the library behaves
  as before.

In standard wording, both features would be *recommended practice*, like the message of
`[[deprecated]]`. The standard says little about the content of diagnostics, and a
proposal wouldn't try to say more. The text doesn't have to be a type-id either. mp-units
prints a unit as code names it, and `si::kilo<si::metre>` names a variable.

We have annotated more than 50 concepts in mp-units, and it took some judgment to decide
where an explanation helps and where the plain trace is enough.

We would love to hear from other library maintainers whether these two features would
help their users, and what they would need the features to do differently.
