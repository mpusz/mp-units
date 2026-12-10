# Concepts

This chapter enumerates all the user-facing concepts in the **mp-units** library.


## `Dimension<T>` { #Dimension }

[`Dimension`][mp_units::Dimension] concept matches a
[dimension](../../reference/glossary.md#dimension) of either a base or derived
[quantity](../../reference/glossary.md#quantity):

<!-- markdownlint-disable MD013 -->
- [Base dimensions](../../reference/glossary.md#base-dimension) are explicitly defined by the
  user by inheriting from the instantiation of a
  [`base_dimension`][mp_units::base_dimension] class template. It should be instantiated
  with a unique symbol identifier describing this dimension in a specific
  [system of quantities](../../reference/glossary.md#system-of-quantities).
- [Derived dimensions](../../reference/glossary.md#derived-dimension) are implicitly created
  by the library's framework based on the [quantity equation](../../reference/glossary.md#quantity-equation)
  provided in the [quantity specification](../../reference/glossary.md#quantity_spec).
<!-- markdownlint-enable MD013 -->


### `DimensionOf<T, V>` { #DimensionOf }

[`DimensionOf`][mp_units::DimensionOf] concept is satisfied when both arguments satisfy a
[`Dimension`](#Dimension) concept and when they compare equal.

!!! warning "Deprecated"

    `DimensionOf` is deprecated. Compare the dimensions instead, as in
    `requires(get_dimension(QS) == isq::dim_length)`.


## `QuantitySpec<T>` { #QuantitySpec }

[`QuantitySpec`][mp_units::QuantitySpec] concept matches all the
[quantity specifications](../../reference/glossary.md#quantity_spec) including:

<!-- markdownlint-disable MD013 -->
- [Base quantities](../../reference/glossary.md#base-quantity) defined by a user by inheriting
  from the [`quantity_spec`][mp_units::quantity_spec] class template instantiated with a
  [base dimension](../../reference/glossary.md#base-dimension) argument.
- [Derived named quantities](../../reference/glossary.md#derived-quantity) defined by a user
  by inheriting from the `quantity_spec` class template instantiated with a result of a
  [quantity equation](../../reference/glossary.md#quantity-equation) passed as an argument.
- Other named quantities forming a
  [hierarchy of quantities](../../reference/glossary.md#quantity-hierarchy) of the same
  [kind](../../reference/glossary.md#kind) defined by a user by inheriting from the
  `quantity_spec` class template instantiated with another "parent" quantity specification
  passed as an argument.
- [Quantity kinds](../../reference/glossary.md#kind) describing a family of mutually comparable
  quantities.
- Intermediate [derived quantity](../../reference/glossary.md#derived-quantity) specifications
  being a result of a [quantity equations](../../reference/glossary.md#quantity-equation) on
  other specifications.
<!-- markdownlint-enable MD013 -->


### `QuantitySpecOf<T, V>` { #QuantitySpecOf }

[`QuantitySpecOf`][mp_units::QuantitySpecOf] concept is satisfied when `T` satisfies a
[`QuantitySpec`](#QuantitySpec) concept and matches the following value `V`:

| `V`            | Condition                                  |
|----------------|--------------------------------------------|
| `QuantitySpec` | `T` is implicitly convertible to `V`.      |
| a character    | `T` **admits** the character named by `V`. |

A character is a bare [`quantity_tensor_order`][mp_units::quantity_tensor_order], a bare
[`quantity_field`][mp_units::quantity_field], or a full
[`quantity_character`][mp_units::quantity_character]. A concrete specification admits
exactly one character. A [quantity kind](../../reference/glossary.md#kind) admits every
character, because a _quantity_ of that kind may hold any.

Ask this where no _quantity_ exists yet to ask [`QuantityOf`](#QuantityOf) about,
such as constraining a _reference_ taken as a template parameter.


## `UnitMagnitude<T>` { #UnitMagnitude }

[`UnitMagnitude`][mp_units::UnitMagnitude] concept is satisfied by all types defining a
unit magnitude.

!!! info

    Unit magnitude implementation is a private implementation detail of the library.


## `Unit<T>` { #Unit }

[`Unit`][mp_units::Unit] concept matches all the [units](../../reference/glossary.md#unit)
in the library including:

- [Base units](../../reference/glossary.md#base-unit) defined by a user by inheriting from
  the [`named_unit`][mp_units::named_unit] class template instantiated with a unique
  symbol identifier describing this unit in a specific
  [system of units](../../reference/glossary.md#system-of-units).
- Named scaled units defined by a user by inheriting from the `named_unit` class template
  instantiated with a unique symbol identifier and a product of multiplying another unit
  with some magnitude.
- Prefixed units defined by a user by inheriting from the
  [`prefixed_unit`][mp_units::prefixed_unit] class template instantiated with a prefix
  symbol, a magnitude, and a unit to be prefixed.
- [Derived named units](../../reference/glossary.md#derived-unit) defined by a user by
  inheriting from the `named_unit` class template instantiated with a unique symbol identifier
  and a result of [unit equation](../../reference/glossary.md#unit-equation) passed as
  an argument.
- [Derived unnamed units](../../reference/glossary.md#derived-unit) being a result of a
  [unit equations](../../reference/glossary.md#unit-equation) on other units.
- Physical constants defined by a user by inheriting from the
  [`named_constant`][mp_units::named_constant] class template instantiated with a unique
  symbol identifier and a product of multiplying another unit with some magnitude.


### `PrefixableUnit<T>` { #PrefixableUnit }

[`PrefixableUnit`][mp_units::PrefixableUnit] concept is satisfied by all units derived
from a `named_unit` class template. Such units can be passed as an argument to a
`prefixed_unit` class template.


### `MeasuredConstant<T>` { #MeasuredConstant }

[`MeasuredConstant`][mp_units::MeasuredConstant] concept is satisfied by the physical
constants that are measured rather than exact by definition, which are the ones defined
with a [`uncertainty`][mp_units::uncertainty] or a
[`relative_uncertainty`][mp_units::relative_uncertainty] argument to the `named_constant`
class template. For such constants
[`get_standard_uncertainty(constant)`][mp_units::get_standard_uncertainty] and
[`get_relative_standard_uncertainty(constant)`][mp_units::get_relative_standard_uncertainty]
return its standard and its relative standard uncertainty, and
[`utility::uncertain{1.0} * constant`][mp_units::utility::uncertain] yields a quantity
carrying its uncertainty.

Constants that are exact by definition (for example, the defining constants of the SI or the
IAU nominal values) do not satisfy this concept, so asking either function for their uncertainty
is a compile-time error rather than a zero result. See
[Working with Measurement Uncertainty][uncertainty-guide] for the complete workflow.

[uncertainty-guide]: ../../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md


### `UnitOf<T, V>` { #UnitOf }

[`UnitOf`][mp_units::UnitOf] concept is satisfied for all units `T` for which an
associated quantity spec is implicitly convertible to the provided
[`QuantitySpec`](#QuantitySpec) value.


## `Reference<T>` { #Reference }

[`Reference`][mp_units::Reference] concept is satisfied by all
[quantity reference](../../reference/glossary.md#reference) types. Such types provide all
the meta-information required to create a [`Quantity`](#Quantity). A `Reference` can
either be:

- A [`Unit`](#Unit).
- The instantiation of a [`reference`][mp_units::reference] class template with a
  [`QuantitySpec`](#QuantitySpec) passed as the first template argument and a
  [`Unit`](#Unit) passed as the second one.


### `ReferenceOf<T, V>` { #ReferenceOf }

[`ReferenceOf`][mp_units::ReferenceOf] concept is satisfied by references `T` which have a
quantity specification that satisfies [`QuantitySpecOf<V>`](#QuantitySpecOf) concept.

`V` may also be a character. A _reference_ has no representation, so only its
specification is asked. To ask about a _quantity_, use [`QuantityOf`](#QuantityOf).


## `RepresentationOf<T, V>` { #RepresentationOf }

[`RepresentationOf`][mp_units::RepresentationOf] concept constrains a type `T` of a number
that stores the
[numerical value of a quantity](../../reference/glossary.md#numerical-value).

Every representation type must satisfy a common baseline:

- **Weakly regular**: copyable and equality comparable (default-constructibility is not required).
- **`UnitMagnitudeScalable`**: the library must be able to apply a unit magnitude ratio
  to it internally. Most standard types satisfy this automatically via the built-in
  scaling paths.
  Custom types may additionally provide `operator*(T, UnitMagnitude)` for
  [unit-magnitude-aware scaling](representation_types.md#unit-magnitude-aware-scaling) that
  can change the representation type during unit conversion. See
  [Representation Types](representation_types.md#how-scaling-works) for details.
- **Character-specific operations**: additional operations required by the type's character
  (e.g. total ordering for real scalars, `real()`/`imag()`/`modulus()` CPOs for complex
  scalars, the `magnitude()` CPO for vectors and tensors).

The second template argument `V` selects which characters are accepted. A representation is
matched on two independent axes: the **field** (real or complex, reported by the
[`numeric_field<T>`](representation_types.md#numeric_field) trait) and the **order** (scalar,
vector, or tensor, reported by the [`tensor_order<T>`](representation_types.md#tensor_order)
trait):

- if the type of `V` satisfies [`QuantitySpec`](#QuantitySpec): by representation types
  whose field and order match the [character](../../reference/glossary.md#character) `V`
  admits. A [quantity kind](../../reference/glossary.md#kind) admits every character, so
  every representation type matches a kind.
- if `V` is a `quantity_character`, or a bare `quantity_tensor_order` or `quantity_field`
  axis: by representation types matching the stated axis, with the other axis left free.

Field matching is **exact**: a real quantity needs a real representation and a complex quantity
a complex one. Order matching is **rank-ordered**: a lower-order representation fills a
higher-order slot, so a scalar backs a vector or tensor quantity and a vector backs a tensor
quantity.

See [Representation Types](representation_types.md) for the full requirements and available
customization points.

To ask about a _quantity_, pass the same character to [`QuantityOf`](#QuantityOf), which
weighs the specification and the representation together.


## `Quantity<T>` { #Quantity }

[`Quantity`][mp_units::Quantity] concept matches every
  [quantity](../../reference/glossary.md#quantity) in the library and is satisfied by all
  types being or deriving from an instantiation of a [`quantity`][mp_units::quantity]
  class template.


### `QuantityOf<T, V>` { #QuantityOf }

[`QuantityOf`][mp_units::QuantityOf] concept is satisfied by all the quantities `T` that
match the following value `V`:

| `V`            | Condition                                                                               |
|----------------|-----------------------------------------------------------------------------------------|
| `QuantitySpec` | The quantity reference satisfies [`ReferenceOf<V>`](#ReferenceOf) concept.              |
| a character    | `T`'s specification admits that character **and** its representation can fill the slot. |

A character is a bare `quantity_tensor_order`, a bare `quantity_field`, or a full
`quantity_character`.

The character reading needs both halves. A
[quantity kind](../../reference/glossary.md#kind) admits every character, so only its
representation can restrict it. A `double` fills every order slot, so it can't say what
the quantity is on its own.

The representation half is rank-ordered. The library lets a scalar representation fill a
vector or a tensor slot and a vector one fill a tensor slot, generalizing clause 18 of
ISO 80000-2:2019. This is why a 1D _velocity_ stored in a `double` is a vector _quantity_.
The specification half stays exact, so an `isq::speed` quantity is never a vector one,
whatever its representation.

```cpp
// snippet-template: utility
static_assert(QuantityOf<quantity<isq::speed[m / s], double>, quantity_tensor_order::scalar>);
static_assert(!QuantityOf<quantity<isq::speed[m / s], double>, quantity_tensor_order::vector>);
static_assert(QuantityOf<quantity<isq::velocity[m / s], double>, quantity_tensor_order::vector>);
static_assert(QuantityOf<quantity<isq::stress[Pa], utility::cartesian_tensor<double>>, quantity_tensor_order::tensor>);
static_assert(QuantityOf<quantity<km / h, utility::cartesian_vector<double>>, quantity_tensor_order::vector>);  // a kind
```

!!! info

    The API reference of [`QuantityOf`][mp_units::QuantityOf] says which orders a
    _quantity_ of a kind matches and what that means for overloads constrained on them.

The field axis isn't rank-ordered: a _quantity_ is either real or complex.

```cpp
static_assert(QuantityOf<quantity<isq::speed[m / s], double>, quantity_field::real>);
static_assert(QuantityOf<quantity<V, std::complex<double>>, quantity_field::complex>);
```


## `PointOrigin<T>` { #PointOrigin }

[`PointOrigin`][mp_units::PointOrigin] concept matches all
  [quantity point origins](../../reference/glossary.md#point-origin) in the library. It is
  satisfied by either:

- All types derived from an [`absolute_point_origin`][mp_units::absolute_point_origin]
  class template.
- All types derived from a [`relative_point_origin`][mp_units::relative_point_origin]
  class template.

!!! warning "Deprecated"

    `PointOrigin` is deprecated. To constrain an origin, use
    [`PointOriginFor`](#PointOriginFor), which also pins the quantity it is an origin for.


### `PointOriginFor<T, V>` { #PointOriginFor }

[`PointOriginFor`][mp_units::PointOriginFor] concept is satisfied by all
  [`PointOrigin`](#PointOrigin) types that have quantity type implicitly convertible from
  quantity specification `V`, which means that `V` must satisfy
  [`QuantitySpecOf<T::quantity_spec>`](#QuantitySpecOf).

??? abstract "Examples"

    `si::ice_point` can serve as a point origin for _points_ of `isq::Celsius_temperature` because this
    quantity type implicitly converts to `isq::thermodynamic_temperature`.

    However, if we define `mean_sea_level` in the following way:

    ```cpp
    inline constexpr struct mean_sea_level : absolute_point_origin<isq::altitude> {} mean_sea_level;
    ```

    then it can't be used as a point origin for _points_ of `isq::length` or `isq::width` as none of them
    is implicitly convertible to `isq::altitude`:

    - not every _length_ is an _altitude_,
    - _width_ is not compatible with _altitude_.


## `QuantityPoint<T>` { #QuantityPoint }

[`QuantityPoint`][mp_units::QuantityPoint] concept is satisfied by all types being either
  a specialization or derived from [`quantity_point`][mp_units::quantity_point] class
  template.


### `QuantityPointOf<T, V>` { #QuantityPointOf }

[`QuantityPointOf`][mp_units::QuantityPointOf] concept is satisfied by all the quantity
  points `T` that match the following value `V`:

| `V`            | Condition                                                                                     |
|----------------|-----------------------------------------------------------------------------------------------|
| `QuantitySpec` | The quantity point quantity specification satisfies [`ReferenceOf<V>`](#ReferenceOf) concept. |
| `PointOrigin`  | The _point_ and `V` have the same absolute point origin.                                      |
| a character    | The _point_ satisfies the condition [`QuantityOf<V>`](#QuantityOf) states for a _quantity_.   |

A _point_ isn't a [`Quantity`](#Quantity), so [`QuantityOf`](#QuantityOf) can't be asked
about one. A _point_ asks `QuantityPointOf` instead, and the answer agrees with the
_quantity_ of the same _reference_ and representation.

```cpp
static_assert(QuantityPointOf<quantity_point<isq::velocity[m / s]>, quantity_tensor_order::vector>);
```
