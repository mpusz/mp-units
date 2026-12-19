# The Affine Space

The affine space has two types of entities:

- **_Point_** - a position specified with coordinate values (e.g., location, address, etc.)
- **_Displacement vector_** - the difference between two points (e.g., shift, offset,
  displacement, duration, etc.)

In the following subchapters, we will often refer to _displacement vectors_ simply as
_vectors_ for brevity.

!!! note

    The _displacement vector_ described here is specific to the affine space theory and is not the same
    thing as the quantity of a vector character that we discussed in the
    ["Scalars, vectors, and tensors" chapter](character_of_a_quantity.md#scalars-vectors-and-tensors)
    (although, in some cases, those terms may overlap).


## Operations in the affine space

Here are the primary operations one can do in the affine space:

- _vector_ + _vector_ -> _vector_
- _vector_ - _vector_ -> _vector_
- -_vector_ -> _vector_
- _vector_ * scalar -> _vector_
- scalar * _vector_ -> _vector_
- _vector_ / scalar -> _vector_
- _point_ - _point_ -> _vector_
- _point_ + _vector_ -> _point_
- _vector_ + _point_ -> _point_
- _point_ - _vector_ -> _point_

!!! important

    It is not possible to:

    - add two _points_,
    - subtract a _point_ from a _vector_,
    - multiply nor divide _points_ with anything else.


## _Points_ are more common than most of us imagine

_Point_ abstractions should be used more often in the C++ software.
They are not only about _temperature_ or _time_. _Points_ are everywhere around us and
should become more popular in the products we implement. They can be used to implement:

- _temperature_ points,
- timestamps,
- daily _mass_ readouts from the scale,
- _altitudes_ of mountain peaks on a map,
- current _path length_ measured by the car's odometer,
- today's _price_ of instruments on the market,
- and many more.

Improving the affine space's _Points_ intuition will allow us to write better and safer
software.


## _Displacement vector_ is modeled by `quantity`

Up until now, each time we used a `quantity` in our code, we were modeling some kind of a
difference between two things:

- the _distance_ between two points,
- _duration_ between two time points,
- the difference in _speed_ (even if relative to zero).

As we already know, a `quantity` type provides all operations required for a
_displacement vector_ abstraction in the affine space. It can be constructed with:

- the multiply syntax (works for most of the units),
- [`delta<Reference>`][mp_units::delta] construction helper (e.g.,
  `delta<isq::height[m]>(42)`, `delta<deg_C>(3)`),
- two-parameter constructor taking a number and a quantity reference/unit.

!!! note

    The multiply syntax support is disabled for units that provide a point origin in their
    definition (i.e., units of _temperature_ like `K`, `deg_C`, and `deg_F`).


## _Point_ is modeled by `quantity_point` and `PointOrigin`

In the **mp-units** library, the _Point_ abstraction is modelled by:

- [`PointOrigin` concept](../advanced_topics/concepts.md#PointOrigin) that specifies
  measurement origin, and
- [`quantity_point`][mp_units::quantity_point] class template that specifies a _Point_
  relative to a specific predefined origin.


### `quantity_point`

The `quantity_point` class template specifies an absolute quantity measured from a predefined
origin:

```cpp
template<Reference auto R,
         PointOriginFor<get_quantity_spec(R)> auto PO = default_point_origin(R),
         RepresentationOf<get_quantity_spec(R)> Rep = double>
class quantity_point;
```

As we can see above, the `quantity_point` class template exposes one additional parameter
compared to `quantity`. The `PO` parameter satisfies a [`PointOriginFor`
concept](../advanced_topics/concepts.md#PointOriginFor) and specifies the origin of our
measurement scale.

Each `quantity_point` internally stores a `quantity` object, which represents a
_displacement vector_ from the predefined origin. Thanks to this, an instantiation of
a `quantity_point` can be considered as a model of a vector space from such an origin.

Forcing the user to manually predefine an origin for every domain may be cumbersome and
discourage users from using such abstractions at all. This is why, by default, the `PO`
template parameter is initialized with the
[`default_point_origin(R)`][mp_units::default_point_origin] that provides the quantity
points' scale origin using the following rules:

- if the measurement unit of a quantity specifies its point origin in its definition
  (e.g., degree Celsius), then this origin is being used,
- otherwise, an instantiation of
  [`natural_point_origin<QuantitySpec>`][mp_units::natural_point_origin] is being used
  which provides a well-established natural origin for a specific quantity type.

Quantity points with default point origins may be constructed with the
[`point`][mp_units::point] construction helper or forcing an explicit conversion from the
`quantity`:

```cpp
// quantity_point qp1 = 42 * m;           // ❌
// quantity_point qp2 = 42 * K;           // ❌
// quantity_point qp3 = delta<deg_C>(42); // ❌
quantity_point qp4(42 * m);
quantity_point qp5(delta<K>(42));
quantity_point qp6(delta<deg_C>(42));
quantity_point qp7 = point<m>(42);
quantity_point qp8 = point<K>(42);
quantity_point qp9 = point<deg_C>(42);
```

!!! tip

    The `quantity_point` definition can be found in the `mp-units/quantity_point.h` header file.


#### `natural_point_origin<QuantitySpec>`

`natural_point_origin<QuantitySpec>` is meant to be used in cases where the specific
domain has a well-established, non-controversial, and unique natural origin on the
measurement scale. This saves the user from the need to write a boilerplate code that
would predefine such a type for this domain.

![affine_space_1](affine_space_1.svg){style="width:80%;display: block;margin: 0 auto;"}

```cpp
quantity_point<isq::distance[si::metre]> qp1(100 * m);
quantity_point<isq::distance[si::metre]> qp2 = point<m>(120);

assert(qp1.delta_from_zero() == 100 * m);
assert(qp2.delta_from_zero() == 120 * m);
assert(qp2.delta_from(qp1) == 20 * m);
assert(qp1.delta_from(qp2) == -20 * m);

assert(qp2 - qp1 == 20 * m);
assert(qp1 - qp2 == -20 * m);

// auto res = qp1 + qp2;   // ❌
```

In the above code `100 * m` and `120 * m` still create two quantities that serve as
_displacement vectors_ here. Quantity point objects can be explicitly constructed from
such quantities only when their origin is an instantiation of the `natural_point_origin<QuantitySpec>`.

It is really important to understand that even though we can use `.delta_from_zero()`
to obtain the _displacement vector_ of a point from its default origin, the point by itself
does not represent or have any associated physical value. It is just a point in some space.
The same point can be expressed with different _displacement vectors_ from different origins.

It is also worth mentioning that simplicity comes with a safety cost here. For some users,
it might be surprising that the usage of `natural_point_origin<QuantitySpec>` makes various
quantity point objects compatible as long as quantity types used in the origin and reference
are compatible:

```cpp
quantity_point<si::metre> qp1{isq::distance(100 * m)};
quantity_point<si::metre> qp2 = point<isq::height[m]>(120);

assert(qp2.delta_from(qp1) == 20 * m);
assert(qp1.delta_from(qp2) == -20 * m);
assert(qp2 - qp1 == 20 * m);
assert(qp1 - qp2 == -20 * m);
```


#### Quantity types and points { #quantity-types-and-points }

Quantity types combine differently depending on whether we operate on _vectors_ or _points_.

For _vectors_, mixing sibling quantity types widens the result to their nearest common
ancestor, exactly as required by ISO 80000:

```cpp
quantity v = isq::height(1 * m) + isq::width(1 * m);  // isq::length(2 * m)
```

For _points_, the rules are stricter, because a _point_ carries information a _vector_ does
not: the axis it lives on. A _vector_ is free. It can be reinterpreted along any direction,
so combining a vertical and a horizontal _displacement_ into a plain _length_ is
meaningful. A _point_ is bound to its axis. A point of _height_ lives on a vertical axis
and a point of _width_ on a horizontal one. Forcing them onto a common _length_ axis would
strip away the very information that makes a _point_ subtractable and comparable. Two
rules follow from this.

**A _point_ keeps its own quantity type.** Offsetting a _point_ by a _vector_ always yields
a _point_ of the _point's_ quantity type, and the _vector_ must be implicitly convertible
to that type:

```cpp
quantity_point h = point<isq::height[m]>(100);

quantity_point h1 = h + isq::height(2 * m);  // quantity_point<isq::height[m]>
quantity_point h2 = h + 2 * m;               // quantity_point<isq::height[m]>

// quantity_point bad1 = h + isq::width(2 * m);   // ❌
// quantity_point bad2 = h + isq::length(2 * m);  // ❌
```

The raw `2 * m` works because it is a quantity of _kind_ `kind_of<isq::length>` ("any
length"), which is convertible to any specific _length_ including _height_. The specific
`isq::width(2 * m)` and `isq::length(2 * m)` do not convert to _height_, so they are
rejected. This is the opposite of the _vector_ + _vector_ case above, where the result
widens instead of staying fixed to the _point's_ type.

**Two _points_ combine only when they share the same space.** For `natural_point_origin`,
two points share a space exactly when their quantity types are _interconvertible_. A _kind_
("any length", the type of `1 * m` or of a `quantity_point<si::metre>`) is interconvertible
with every _length_ child, so it mixes with all of them, as shown in the previous example.
Two distinct named children such as _height_ and _width_ are not interconvertible, and
neither is the generic `isq::length` with any specific child. Each of those gets its own
natural axis, so their points do not subtract, compare, or convert:

```cpp
quantity_point height = point<isq::height[m]>(1);
quantity_point width  = point<isq::width[m]>(1);
quantity_point length = point<isq::length[m]>(1);

// quantity d1 = height - width;   // ❌ distinct natural axes
// quantity d2 = height - length;  // ❌ distinct natural axes
```

### Absolute _point_ origin

In cases where we want to implement an isolated independent space in which points are not
compatible with other spaces, even of the same quantity type, we should manually predefine
an absolute point origin by deriving a type from
[`absolute_point_origin`][mp_units::absolute_point_origin].

![affine_space_2](affine_space_2.svg){style="width:80%;display: block;margin: 0 auto;"}

```cpp
inline constexpr struct origin : absolute_point_origin<isq::distance> {} origin;

// quantity_point<si::metre, origin> qp1{100 * m};        // ❌
// quantity_point<si::metre, origin> qp2{delta<m>(120)};  // ❌
quantity_point<si::metre, origin> qp1 = origin + 100 * m;
quantity_point<si::metre, origin> qp2 = 120 * m + origin;

// assert(qp1.delta_from_zero() == 100 * m);   // ❌
// assert(qp2.delta_from_zero() == 120 * m);   // ❌
assert(qp1.delta_from(origin) == 100 * m);
assert(qp2.delta_from(origin) == 120 * m);
assert(qp2.delta_from(qp1) == 20 * m);
assert(qp1.delta_from(qp2) == -20 * m);

assert(qp1 - origin == 100 * m);
assert(qp2 - origin == 120 * m);
assert(qp2 - qp1 == 20 * m);
assert(qp1 - qp2 == -20 * m);

assert(origin - qp1 == -100 * m);
assert(origin - qp2 == -120 * m);

// assert(origin - origin == 0 * m);   // ❌
```

We can't construct a quantity point directly from the quantity anymore when a custom,
named origin is used. To prevent potential safety and maintenance issues, we always need
to explicitly provide both a compatible origin and a quantity measured from it to construct
a quantity point.

Said otherwise, a quantity point defined in terms of a specific origin is the result of
adding the origin and the _displacement vector_ measured from it to the point we create.

!!! info

    A rationale for this longer construction syntax can be found in the
    [Why can't I create a quantity by passing a number to a constructor?](../../getting_started/faq.md#why-cant-i-create-a-quantity-by-passing-a-number-to-a-constructor)
    chapter.

Similarly to [creation of a quantity](../../getting_started/quick_start.md#quantities), if
someone does not like the operator-based syntax to create a `quantity_point`, the same
results can be achieved with a two-parameter constructor:

```cpp
// snippet-continues
quantity_point qp1{100 * m, origin};
```

Again, CTAD always helps to use precisely the type we need in a current case.

Additionally, if a quantity point is defined in terms of a custom, named origin, then we
can't use a `delta_from_zero()` member function anymore. This is to prevent surprises,
as our origin may not necessarily be perceived as an absolute zero in the domain we model.
Also, as we will learn soon, we can define several related origins in one space, and then
it gets harder to understand which one is the zero one. This is why, to be specific and
always correct about the points we use, a `delta_from(QP)` member function can be used
(where `QP` can either be an origin or another quantity point).

Finally, please note that it is not allowed to subtract two point origins defined in terms
of `absolute_point_origin` (e.g., `origin - origin`) as those do not contain information
about the unit, so we cannot determine a resulting `quantity` type.

#### Modeling independent spaces in one domain

Absolute point origins are also perfect for establishing independent spaces even if the
same quantity type and unit is being used:

![affine_space_3](affine_space_3.svg){style="width:80%;display: block;margin: 0 auto;"}

```cpp
inline constexpr struct origin1 : absolute_point_origin<isq::distance> {} origin1;
inline constexpr struct origin2 : absolute_point_origin<isq::distance> {} origin2;

quantity_point qp1 = origin1 + 100 * m;
quantity_point qp2 = origin2 + 120 * m;

assert(qp1.delta_from(origin1) == 100 * m);
assert(qp2.delta_from(origin2) == 120 * m);

assert(qp1 - origin1 == 100 * m);
assert(qp2 - origin2 == 120 * m);
assert(origin1 - qp1 == -100 * m);
assert(origin2 - qp2 == -120 * m);

// assert(qp2 - qp1 == 20 * m);                    // ❌
// assert(qp1 - origin2 == 100 * m);               // ❌
// assert(qp2 - origin1 == 120 * m);               // ❌
// assert(qp2.delta_from(qp1) == 20 * m);          // ❌
// assert(qp1.delta_from(origin2) == 100 * m);     // ❌
// assert(qp2.delta_from(origin1) == 120 * m);     // ❌
```


### Relative _Point_ origin

We often do not have only one ultimate "zero" point when we measure things. Often, we have
one common scale, but we measure various quantities relative to different points and
expect those points to be compatible. There are many examples here, but probably the most
common are temperatures, timestamps, and altitudes.

For such cases, relative point origins should be used. Each derives from
[`relative_point_origin`][mp_units::relative_point_origin]:

![affine_space_4](affine_space_4.svg){style="width:80%;display: block;margin: 0 auto;"}

```cpp
// snippet-template: scoped
inline constexpr struct A : absolute_point_origin<isq::distance> {} A;
inline constexpr struct B : relative_point_origin<A + 10 * m> {} B;
inline constexpr struct C : relative_point_origin<B + 10 * m> {} C;
inline constexpr struct D : relative_point_origin<A + 30 * m> {} D;

quantity_point qp1 = C + 100 * m;
quantity_point qp2 = D + 120 * m;

assert(qp1.quantity_ref_from(qp1.point_origin) == 100 * m);
assert(qp2.quantity_ref_from(qp2.point_origin) == 120 * m);

assert(qp2.delta_from(qp1) == 30 * m);
assert(qp1.delta_from(qp2) == -30 * m);
assert(qp2 - qp1 == 30 * m);
assert(qp1 - qp2 == -30 * m);

assert(qp1.delta_from(A) == 120 * m);
assert(qp1.delta_from(B) == 110 * m);
assert(qp1.delta_from(C) == 100 * m);
assert(qp1.delta_from(D) == 90 * m);
assert(qp1 - A == 120 * m);
assert(qp1 - B == 110 * m);
assert(qp1 - C == 100 * m);
assert(qp1 - D == 90 * m);

assert(qp2.delta_from(A) == 150 * m);
assert(qp2.delta_from(B) == 140 * m);
assert(qp2.delta_from(C) == 130 * m);
assert(qp2.delta_from(D) == 120 * m);
assert(qp2 - A == 150 * m);
assert(qp2 - B == 140 * m);
assert(qp2 - C == 130 * m);
assert(qp2 - D == 120 * m);

assert(B - A == 10 * m);
assert(C - A == 20 * m);
assert(D - A == 30 * m);
assert(D - C == 10 * m);

assert(B - B == 0 * m);
// assert(A - A == 0 * m);  // ❌
```

!!! note

    Even though we can't subtract two absolute point origins from each other, it is possible to
    subtract relative ones or relative and absolute ones.


### Converting between different representations of the same _point_

As we might represent the same _point_ with _displacement vectors_ from various origins, the
library provides facilities to convert the same _point_ to the `quantity_point` class templates
expressed in terms of different origins.

![affine_space_5](affine_space_5.svg){style="width:80%;display: block;margin: 0 auto;"}

For this purpose, we can use either:

- A converting constructor:

    ```cpp
    // snippet-continues
    quantity_point<si::metre, C> qp2C = qp2;  // implicit — safe conversion within the same root
    assert(qp2C.quantity_ref_from(qp2C.point_origin) == 130 * m);
    ```

- A dedicated conversion interface:

    ```cpp
    // snippet-continues
    quantity_point qp2B = qp2.point_for(B);
    quantity_point qp2A = qp2.point_for(A);

    assert(qp2B.quantity_ref_from(qp2B.point_origin) == 140 * m);
    assert(qp2A.quantity_ref_from(qp2A.point_origin) == 150 * m);
    ```

It is important to understand that all such translations still describe exactly the same point
(e.g., all of them compare equal):

```cpp
// snippet-continues
assert(qp2 == qp2C);
assert(qp2 == qp2B);
assert(qp2 == qp2A);
```

Between origins that share an absolute origin, the converting constructor is implicit when
the quantity types convert implicitly and the offset between the origins converts as well.
Two independent absolute origins need a
[frame projection](#frame-proj), and the conversion is then explicit.


### Frame projections between independent origins { #frame-proj }

`relative_point_origin` handles compile-time offsets within a single origin tree. Some
conversions cannot be expressed that way:

- **Axis-inverting transformations** — _altitude_ ↔ _depth_: the physical magnitude is the
  same but the axis direction flips (`depth = −altitude`). The two are
  [opposite quantities](systems_of_quantities.md#opposite-quantities), and `to_opposite`
  negates the value along with the change of the quantity.
- **Formula-based conversions** — _geometric azimuth_ ↔ _bearing_:
  `bearing = 90° − azimuth` involves negation, which is not a pure offset.
- **Runtime-parameter conversions** — world frame ↔ camera frame: the transformation
  depends on calibration data that is not known at compile time.

The [`frame_projection`][mp_units::frame_projection] customization point bridges pairs of
`absolute_point_origin` values with user-supplied callables:

| Property                     | `relative_point_origin`      | `frame_projection`                                    |
|:-----------------------------|:-----------------------------|:------------------------------------------------------|
| Transformation location      | Compile time (NTTP)          | Runtime (callable specialization)                     |
| Rep-type requirement         | Structural type              | No restriction                                        |
| Automatic inverse            | Yes                          | No — both directions must be explicit                 |
| Compile-time chain discovery | Yes (origin-tree walk)       | No — only direct pairs connected                      |
| Runtime parameters           | No                           | Yes — extra `point_for` args forwarded to the functor |
| Suitable for                 | Celsius↔Kelvin, epoch shifts | Axis inversions, camera calibration                   |

#### Defining a projection

Specialize `frame_projection` for each `(From, To)` pair. The specialization must be a
callable invocable as:

```cpp
// snippet-template: none (pseudo-code: signature sketch with `From`, `To` and `extra_args...` placeholders)
frame_projection<From, To>(quantity_point_at_From, extra_args...) -> quantity_point_at_To
```

```cpp
inline constexpr struct sea_level : absolute_point_origin<isq::altitude> {} sea_level;
inline constexpr struct ocean_surface : absolute_point_origin<isq::depth> {} ocean_surface;

// A point in meters may hold any length, so the projection names its distance from sea level an
// altitude before turning it into a depth.
template<>
inline constexpr auto mp_units::frame_projection<sea_level, ocean_surface> =
    [](QuantityPointOf<isq::altitude> auto qp) {
        return ocean_surface + to_opposite<isq::depth>(isq::altitude(qp.delta_from(sea_level)));
    };

// The inverse must be provided explicitly — the library never derives it automatically:
template<>
inline constexpr auto mp_units::frame_projection<ocean_surface, sea_level> =
    [](QuantityPointOf<isq::depth> auto qp) {
        return sea_level + to_opposite<isq::altitude>(isq::depth(qp.delta_from(ocean_surface)));
    };
```

#### Using `point_for` with a frame projection

Call `point_for` exactly as you would for same-origin conversions:

```cpp
// snippet-continues
// snippet-id: altitude-below
quantity_point altitude = sea_level + (-100. * m);            // 100 m below sea level
quantity_point depth    = altitude.point_for(ocean_surface);  // depth = 100 m (positive downward)
quantity_point alt2     = depth.point_for(sea_level);         // altitude = −100 m
```

If the requested origin is a `relative_point_origin` whose absolute root can be reached via
a `frame_projection`, the library first projects to that absolute root and then walks down
the origin tree automatically:

```cpp
// snippet-continues
// shallow_water is defined 10 m "below" ocean_surface in the depth frame
inline constexpr struct shallow_water :
    relative_point_origin<ocean_surface + 10. * isq::depth[m]> {} shallow_water;

quantity_point from_shallow = altitude.point_for(shallow_water);
// Steps: sea_level → ocean_surface (depth 100 m), walk-down: 100 − 10 = 90 m from shallow_water
```

#### Chaining projections

`point_for` uses only a projection defined for the pair of absolute origins. A conversion
through an intermediate origin is written as consecutive `point_for` calls, each with the
arguments of its own step. In the
[UAV example](../../examples/unmanned_aerial_vehicle.md), a GPS fix becomes a _height_
above the launch site in two such steps, first to mean sea level with the position and the
gravity model, then to the launch site.

The library doesn't search for such a path. Several paths may connect two origins and
give different results, and the best one doesn't have to pass through a common neighbor.
With the GPS fix recorded at take-off, the _height_ above the launch site follows from two
ellipsoidal heights, and the geoid model is needed only for the small change of the geoid
undulation between the two positions. When a pair is converted often, define a direct
projection for it.

#### Explicit constructor as an alternative

When no runtime arguments are needed, the explicit `quantity_point` constructor is a compact
alternative to `point_for` — useful when you are already spelling out the destination type:

```cpp
// snippet-after: altitude-below:decls
// snippet-setup: quantity_point altitude = sea_level + (-100. * m);
quantity_point<isq::depth[m], ocean_surface> depth{altitude};
// equivalent to: altitude.point_for(ocean_surface)
```

The constructor invokes the same registered `frame_projection` internally. It is always
`explicit` — implicit conversion across independent origins is never permitted.

Use `.point_for()` when extra runtime arguments must be forwarded to the projection functor
(see below), or when you prefer to let the compiler deduce the destination type.

#### Runtime arguments

Any extra arguments passed to `point_for` are forwarded to the projection functor, enabling
runtime-parameter-dependent transformations:

```cpp
// snippet-template: none (pseudo-code: `world_frame`, `camera_frame`, `world_pt`, `forward_transform` and `load_calibration` are placeholders declared nowhere)
struct CameraCalibration { double R[3][3]; double t[3]; };

template<>
inline constexpr auto mp_units::frame_projection<world_frame, camera_frame> =
    [](QuantityPointOf<isq::length> auto qp, const CameraCalibration& cal) {
        return camera_frame + forward_transform(cal, qp.delta_from(world_frame));
    };

// Different call sites supply different calibrations — no global state required:
CameraCalibration cal = load_calibration("cam.json");
quantity_point cam_pt = world_pt.point_for(camera_frame, cal);
```

!!! info

    The API reference of [`frame_projection`][mp_units::frame_projection] says how a
    projection combines with relative origins and that projections are not chained.


## Range-Validated Quantity Points { #range-validated-quantity-points }

!!! tip "Background reading"

    For a deeper discussion of the motivation, design trade-offs, and open questions,
    see the blog article
    [Range-Validated Quantity Points](../../blog/posts/range-validated-quantity-points.md).

In many domains, quantity points must stay within specific bounds. For example:

- Geographic coordinates: latitude ∈ [-90°, 90°], longitude ∈ [-180°, 180°)
- Temperature sensors: operating range [−40°C, 85°C]
- Control systems: valid input range [0, 100] units

The library provides six overflow policies that can be passed as template parameters to
point origins. These policies enforce bounds during construction, unit conversion, and
arithmetic operations. The API reference of
[`absolute_point_origin`][mp_units::absolute_point_origin] says what a policy has to
provide.

??? info "Production Use Case: Geographic Coordinate Systems"

    This feature was specifically designed to support production requirements for
    geographic/navigation systems, where different angle types require different wrapping
    behaviors:

    - **_Latitude_** (symmetric): reflects at ±90° boundaries (can't go past poles)
    - **_Longitude_** (mirrored): wraps circularly at -180° to +180°
    - **_Elevation_** (symmetric): reflects at ±90° like _latitude_
    - **_Geometric Azimuth_** (mirrored): 0° = East, counter-clockwise, wraps [-180°, 180°)
    - **_CCW bearing_** (mirrored): 0° = North, counter-clockwise, wraps [-180°, 180°)
        - Conversion: `ccw_bearing = geometric_azimuth - 90°` (simple offset)
        - Uses `relative_point_origin<east + delta<geometric_azimuth[degree]>(90.)>`
    - **_Bearing_** (mirrored): 0° = North, clockwise, wraps [-180°, 180°)
        - Conversion: `bearing = 90° - geometric_azimuth` (involves negation)
        - Cannot use `relative_point_origin` (requires separate `absolute_point_origin`)
        - Use `frame_projection<north_cw, east>` / `frame_projection<east, north_cw>` —
          see [Frame projections between independent origins](#frame-proj)

    These requirements came from companies working with coordinate reference systems (CRS),
    navigation, and geodesy. See the complete discussion in
    [GitHub #782](https://github.com/mpusz/mp-units/discussions/782).

    **Key Insight**: `relative_point_origin` can only model offset transformations (addition/subtraction).
    Transformations involving negation or sign flips (like _bearing_ ↔ _azimuth_) require
    separate `absolute_point_origin` types connected via `frame_projection`. This ensures
    type safety while allowing the framework to handle coordinate transformations automatically.

    **Type Safety with `strict_kind`**: All geographic quantity specs use `strict_kind` to prevent
    accidental mixing of different angle types (e.g., `latitude + longitude`, `bearing + ccw_bearing`).
    A trigonometric function takes every angle, so a latitude needs no conversion:

    ```cpp
    // snippet-after: example/include/geographic.h
    // snippet-setup: const geographic::latitude<double> lat = geographic::equator + 45. * geographic::geo_latitude[si::degree];
    const quantity result = si::sin(lat.delta_from(geographic::equator));  // a geo_latitude
    ```

    The current framework handles all wrapping schemes and coordinate transformations expressible
    as offsets. Advanced geodetic calculations (ellipsoid parameters, distance formulas for WGS84,
    etc.) require additional domain-specific extensions beyond the core library. For a complete
    working example, see [`geographic.h`](https://github.com/mpusz/mp-units/blob/master/example/include/geographic.h)
    and the [UAV: Multiple Altitude Reference Systems](../../examples/unmanned_aerial_vehicle.md)
    example, which demonstrates multiple point origins, bounds checking policies, overflow handling,
    and coordinate reference conversions.

### Available Overflow Policies

A policy either checks a value or adjusts it:

- A **checking** policy tells whether the value lies in its domain. The value is stored
  unchanged, and the library reports a rejected one as the note below the table describes.
- An **adjusting** policy returns the value to store.

| Policy                                               | Behavior                                             | Error Handling       | Use Case                                                   |
|------------------------------------------------------|------------------------------------------------------|----------------------|------------------------------------------------------------|
| [`check_in_range`][mp_units::check_in_range]         | Tests whether the value lies between `min` and `max` | Depends on rep type  | Bounds checking with customizable error behavior           |
| [`clamp_to_range`][mp_units::clamp_to_range]         | Clamps to nearest boundary: `clamp(value, min, max)` | Silent correction    | Saturating arithmetic, sensor limits, UI controls          |
| [`wrap_to_range`][mp_units::wrap_to_range]           | Wraps circularly to `[min, max)`: modulo arithmetic  | Value transformation | Periodic quantities (_angles_, _time-of-day_, _longitude_) |
| [`reflect_in_range`][mp_units::reflect_in_range]     | Reflects at boundaries (like a bouncing ball)        | Value transformation | Geographic _elevation angle_, physical boundaries          |
| [`check_non_negative`][mp_units::check_non_negative] | Tests whether the value is zero or positive          | Depends on rep type  | Inherently non-negative quantities (_length_, _mass_)      |
| [`clamp_non_negative`][mp_units::clamp_non_negative] | Clamps negative values to zero                       | Silent correction    | FP rounding noise in non-negative domains                  |

A plain quantity given as `min` or `max` is included in the range.
[`exclusive_bound`][mp_units::exclusive_bound] marks an end as excluded:

```cpp
// snippet-template: none (pseudo-code: bare initializer expressions, not statements)
check_in_range{0 * deg, exclusive_bound{360 * deg}}  // [0°, 360°)
check_in_range{exclusive_bound{0 * m}, 100 * m}      // (0 m, 100 m]
```

!!! info

    The API reference of each of the four range policies says which of its ends may be
    excluded.

!!! info "Error behavior of checking policies"

    What happens to a value that a checking policy such as `check_in_range` rejects
    depends on the representation type:

    - If the rep has a [`constraint_violation_handler`](../advanced_topics/representation_types.md#constraint-violation-handler)
      specialization (e.g. `constrained<double, throw_policy>`), the library calls the
      handler's `on_violation()` in every build mode. The handler may throw, terminate, or
      log and return.
    - Otherwise, the value must lie within the bounds as a precondition of the operation
      that stores it. How a violation is handled follows the
      [contract configuration](../../how_to_guides/integration/wide_compatibility.md#contract-checking-macros)
      of the build.

    To test a value before storing it, use `is_within_bounds` or `try_make`, described in
    [Validating Untrusted Values](#validating-untrusted-values).

    See [Tutorial: Custom Contract Handlers](../../tutorials/affine_space/custom_contract_handlers.md)
    for a step-by-step guide to implementing custom error policies, or
    [How to: Ensure Ultimate Safety](../../how_to_guides/advanced_usage/ultimate_safety.md) for a
    complete example of combining `check_in_range` with `constrained` rep types.

### Example Usage

```cpp
// snippet-id: geo
// Define quantity specifications and origins
inline constexpr struct geo_latitude : quantity_spec<isq::angular_measure> {} geo_latitude;
inline constexpr struct geo_longitude : quantity_spec<isq::angular_measure> {} geo_longitude;

inline constexpr struct equator :
    absolute_point_origin<geo_latitude, reflect_in_range{-90 * si::degree, 90 * si::degree}> {} equator;
inline constexpr struct prime_meridian :
    absolute_point_origin<geo_longitude, wrap_to_range{-180 * si::degree, 180 * si::degree}> {} prime_meridian;

// Define bounded quantity point types
template<typename T = double> using latitude = quantity_point<si::degree, equator, T>;
template<typename T = double> using longitude = quantity_point<si::degree, prime_meridian, T>;

void example()
{
  latitude<> lat = equator + 45.0 * deg;           // Valid: within [-90, 90]
  lat = equator + 95.0 * deg;                      // Reflects to 85° (reflect_in_range mirrors at boundary)

  longitude<> lon = prime_meridian + 270.0 * deg;  // Wraps to -90° (wrap_to_range treats range as circular)
  lon += 200.0 * deg;                              // Result wraps: -90 + 200 = 110°
}
```

!!! tip "Simplified"

    True geodetic _latitude_ reflection also requires shifting _longitude_ by 180° (crossing a pole puts
    you on the opposite side of the globe).


### How It Works

Bounds are enforced at these points:

1. **Construction** from a quantity: `quantity_point{value * unit, origin}`
2. **Unit conversion**: `qp.in(other_unit)`, `qp.in(other_unit, policy)`
3. **Arithmetic operations**: `operator+=`, `operator-=`, `operator++`, `operator--`
4. **Origin conversion**: `qp.point_for(new_origin)`

After each mutation the library transparently applies the bounds policy specified on the origin.

A bounded point is default-constructed at its origin, so it never holds an indeterminate
value. Its default constructor exists only where the origin lies within the range of the
policy.

!!! info

    A policy compares a value with its bounds in the quantity type of the point, so that
    type has to hold each bound exactly. A `float` point, for example, needs an origin with
    `float` bounds. The API reference of [`quantity_point`][mp_units::quantity_point] says
    what a point offers when its quantity type can't hold a bound.

### Origin Inheritance

A `relative_point_origin` that defines **no own bounds** automatically inherits the
enforcement of its nearest bounded ancestor. Bounds translate through the chain at compile
time. The relative value is translated to the owning ancestor's frame and the policy is
applied there. A value the policy changed is translated back, and a value it let through is
stored as it was:

```cpp
inline constexpr struct sea_level :
    absolute_point_origin<isq::altitude, clamp_to_range{-500 * m, 12'000 * m}> {} sea_level;

// Relative origin — no own bounds; inherits clamping from sea_level.
inline constexpr struct airport_elevation :
    relative_point_origin<sea_level + 200 * m> {} airport_elevation;

// 11'900 m above airport = 12'100 m MSL → exceeds 12'000 m cap → clamped to 11'800 m from airport.
quantity_point takeoff = airport_elevation + 11'900.0 * m;
```

This applies to all bound policies — including the `check_non_negative` bounds that are
automatically attached to `natural_point_origin` of a non-negative quantity spec.  A relative
origin *above* the ground floor may therefore hold negative values, as long as the absolute
position stays ≥ 0:

```cpp
inline constexpr struct height_spec : quantity_spec<isq::height> {} height_spec;

// natural_point_origin<height_spec> auto-gets check_non_negative (isq::height is non_negative).
inline constexpr struct average_height_origin :
    relative_point_origin<natural_point_origin<height_spec> + 1700.0 * m> {} average_height_origin;

// −1500 m relative = 200 m absolute (≥ 0) → valid, unchanged.
quantity_point low = average_height_origin - 1500.0 * m;

// −1701 m relative = −1 m absolute → check_non_negative fires.
// quantity_point bad = average_height_origin - 1701.0 * m;  // fails at runtime
```

When a `relative_point_origin` defines its **own bounds**, they have to fit within the
bounds of every bounded origin above it. The library checks it at compile time, when a
point type of the origin is completed or its bounds are first used, so defining the origin
alone doesn't run the check.
If you model origin `B` as relative to origin `A`, and `A` has operational constraints,
then `B` is subject to them as well: a room's _temperature_ range shouldn't exceed the
capability of the building's HVAC system, and a drone's _altitude_ above its launch point
shouldn't exceed the airspace authorization limits.

`std::numeric_limits` of a bounded point reports the bounds, own or inherited:

```cpp
// snippet-after: geo:decls
// prime_meridian defined with wrap_to_range{-180 * deg, 180 * deg}
using longitude = quantity_point<geo_longitude[deg], prime_meridian>;

quantity_point lon_min = std::numeric_limits<longitude>::min();  // prime_meridian - 180°
// auto lon_max = std::numeric_limits<longitude>::max();         // ❌ 180° is excluded
```

!!! info

    The API reference of [`relative_point_origin`][mp_units::relative_point_origin] says
    how bounds are inherited and nested, and the API reference of
    [`quantity_point`][mp_units::quantity_point] says what `std::numeric_limits` offers
    for a bounded point.

### Validating Untrusted Values

A value read from a sensor, a bus, or persistent storage often has to be rejected without
stopping the program. Catching the violation works only when the representation throws, and
code built without exceptions has nothing to catch.

The static member function
[`is_within_bounds`][mp_units::quantity_point::is_within_bounds] tells whether constructing
the point from the same arguments would satisfy the bounds. It doesn't construct the point:

```cpp
inline constexpr struct trim_zero :
    absolute_point_origin<isq::angular_measure, check_in_range{-10. * deg, 10. * deg}> {} trim_zero;

using trim_angle =
    quantity_point<si::degree, trim_zero, utility::constrained<double, utility::terminate_policy>>;

std::optional<trim_angle> make_trim(quantity<si::degree> raw)
{
  if (!trim_angle::is_within_bounds(raw, trim_zero)) return std::nullopt;
  return trim_angle{raw, trim_zero};
}
```

Where `<expected>` is available (C++23), the static member function
[`try_make`][mp_units::quantity_point::try_make] does the same in one call and returns a
rejection as an error value:

```cpp
// snippet-continues
std::expected<trim_angle, bounds_violation> try_make_trim(quantity<si::degree> raw)
{
  return trim_angle::try_make(raw, trim_zero);
}
```

A rejected value is never passed to the constructor. The representation's violation
handler is not called and no precondition is violated, so both functions work in code
built with `-fno-exceptions` and under any contract evaluation semantic, apart from
anything the representation type or a frame projection does itself, such as throwing.

Both functions also take a point of another type, such as one measured from another
origin, and test the conversion that constructing the point from it performs. They are
available when the point's bounds are enforced by a
[checking policy](#available-overflow-policies), a user-defined one included, or when the
point has no bounds. An adjusting policy replaces an out-of-range value instead of
rejecting it, so neither function is offered for it.

!!! info

    The API reference of
    [`is_within_bounds`][mp_units::quantity_point::is_within_bounds] says exactly which
    value is tested and when a function is offered for a point that comes through a
    [frame projection](#frame-proj).

### Custom Policies (One-Sided Bounds)

The library ships two built-in one-sided halfline policies for `[0, +∞)` domains:
`check_non_negative` (rejects a negative or NaN value) and
`clamp_non_negative` (silently clamps negative values to zero). These are automatically
applied to any `quantity_point` whose origin is a `natural_point_origin` of a non-negative
quantity spec (such as `isq::length`, `isq::mass`, or `isq::duration`).

For other one-sided constraints, you can create a fully custom policy. This one is an
adjusting policy:

```cpp
template<Quantity Q>
struct clamp_bottom {
  Q min;  // Public member enables std::numeric_limits support

  template<Quantity V>
  constexpr V operator()(V v) const { return v < min ? min : v; }
};

// Usage: hydraulic system with minimum operating pressure
inline constexpr struct atmospheric_pressure :
    absolute_point_origin<isq::pressure, clamp_bottom{1000 * si::kilo<si::pascal>}> {} atmospheric_pressure;

using hydraulic_pressure = quantity_point<si::kilo<si::pascal>, atmospheric_pressure>;
hydraulic_pressure p1 = atmospheric_pressure + 2000 * kPa;  // OK: 2000 kPa
hydraulic_pressure p2 = atmospheric_pressure + 500 * kPa;   // Clamped to 1000 kPa (min operating pressure)
```

A range with an excluded end doesn't need a custom policy. A _heading_ in `[0°, 360°)` is
`check_in_range` with an `exclusive_bound` maximum:

```cpp
inline constexpr struct heading_zero :
    absolute_point_origin<isq::angular_measure, check_in_range{0. * deg, exclusive_bound{360. * deg}}> {} heading_zero;
```

A custom checking policy is for a domain that is not an interval. A transmitter, for
example, may only be tuned within its allowed bands, here from 2.4 GHz to 2.4835 GHz and
from 5.725 GHz to 5.875 GHz:

```cpp
template<Quantity Q>
struct check_in_bands {
  Q min;              // first band: [min, first_band_max]
  Q first_band_max;
  Q second_band_min;  // second band: [second_band_min, max]
  Q max;

  template<Quantity V>
  constexpr bool operator()(const V& v) const
  {
    return (v >= V{min} && v <= V{first_band_max}) || (v >= V{second_band_min} && v <= V{max});
  }
};

inline constexpr struct tuning_zero :
    absolute_point_origin<isq::frequency, check_in_bands{2.4 * GHz, 2.4835 * GHz, 5.725 * GHz, 5.875 * GHz}> {} tuning_zero;

using tx_frequency = quantity_point<isq::frequency[GHz], tuning_zero>;

static_assert(tx_frequency::is_within_bounds(2.45 * GHz, tuning_zero));
static_assert(!tx_frequency::is_within_bounds(3. * GHz, tuning_zero));
```

Its `min` and `max` declare the outer ends of the domain, which `quantity_point::min()` and
`max()` report.

!!! note

    That a relative origin with bounds of its own is limited by the origins above it is a
    design decision based on typical use cases. If you encounter a scenario where
    nested relative origins need independent bounds, please
    [share your feedback](https://github.com/mpusz/mp-units/discussions).

??? note "Implementation reference"

    See [`geographic.h`](https://github.com/mpusz/mp-units/blob/master/example/include/geographic.h)
    and [`overflow_policies.h`](https://github.com/mpusz/mp-units/blob/master/src/core/include/mp-units/overflow_policies.h)
    for complete examples.


## Temperature support

Support for _temperature_ quantity points is probably one of the most common examples of relative
point origins in action that we use in daily life.

The [SI](../../reference/bibliography.md#SIBrochure) definition in the library provides a
few predefined point origins for this purpose:

```cpp
// snippet-template: excerpt
namespace si {

inline constexpr struct absolute_zero : absolute_point_origin<isq::thermodynamic_temperature> {} absolute_zero;

inline constexpr struct ice_point : relative_point_origin<::mp_units::point<milli<kelvin>>(273'150)> {} ice_point;

}

namespace usc {

inline constexpr struct fahrenheit_zero :
  relative_point_origin<::mp_units::point<mag_ratio<5, 9> * si::degree_Celsius>(-32)> {} fahrenheit_zero;

}
```

The above is a great example of how point origins can be stacked on top of each other:

- `usc::fahrenheit_zero` is defined relative to `si::ice_point`
- `si::ice_point` is defined relative to `si::absolute_zero`.

!!! note

    Notice that while stacking point origins, we can use different representation types and units
    for origins and a _point_. In the above example, the relative point origin for degree Celsius
    is defined in terms of `si::kelvin`, while the quantity point for it will use
    `si::degree_Celsius` as a unit.

The _temperature_ point origins defined above are provided explicitly in the respective units'
definitions:

```cpp
// snippet-continues
namespace si {

inline constexpr struct kelvin :
    named_unit<"K", kind_of<isq::thermodynamic_temperature>, absolute_zero> {} kelvin;
inline constexpr struct degree_Celsius :
    named_unit<{u8"°C", "`C"}, kelvin, ice_point> {} degree_Celsius;

}

namespace usc {

inline constexpr struct degree_Fahrenheit :
    named_unit<{u8"°F", "`F"}, mag_ratio<5, 9> * si::degree_Celsius,
               fahrenheit_zero> {} degree_Fahrenheit;

}
```

As it was described above, `default_point_origin(R)` returns a `natural_point_origin<QuantitySpec>`
when a unit does not provide any origin in its definition. As of today, the units of _temperature_
are the only ones in the entire **mp-units** library that provide such origins.

Now, let's see how we can benefit from the above definitions. We have quite a few alternatives
to choose from here. Depending on our needs or tastes, we can:

- be explicit about the unit and origin:

    ```cpp
    quantity_point<si::degree_Celsius, si::ice_point> q1 = si::ice_point + delta<deg_C>(20.5);
    quantity_point<si::degree_Celsius, si::ice_point> q2{delta<deg_C>(20.5), si::ice_point};
    quantity_point<si::degree_Celsius, si::ice_point> q3{delta<deg_C>(20.5)};
    quantity_point<si::degree_Celsius, si::ice_point> q4 = point<deg_C>(20.5);
    ```

- specify a unit and use its point origin implicitly:

    ```cpp
    quantity_point<si::degree_Celsius> q5 = si::ice_point + delta<deg_C>(20.5);
    quantity_point<si::degree_Celsius> q6{delta<deg_C>(20.5), si::ice_point};
    quantity_point<si::degree_Celsius> q7{delta<deg_C>(20.5)};
    quantity_point<si::degree_Celsius> q8 = point<deg_C>(20.5);
    ```

- benefit from CTAD:

    ```cpp
    quantity_point q9 = si::ice_point + delta<deg_C>(20.5);
    quantity_point q10{delta<deg_C>(20.5), si::ice_point};
    quantity_point q11{delta<deg_C>(20.5)};
    quantity_point q12 = point<deg_C>(20.5);
    ```

In all of the above cases, we end up with the `quantity_point` of the same type and value.

To play a bit more with _temperatures_, we can implement a simple room AC temperature controller
in the following way:

![affine_space_6](affine_space_6.svg){style="width:80%;display: block;margin: 0 auto;"}

Now that the `Range-Validated Quantity Points` infrastructure is available, we can attach
a `clamp_to_range` policy so the controller silently enforces the comfort band:

```cpp
// snippet-template: systems
constexpr struct room_reference_temp :
    relative_point_origin<point<deg_C>(21), clamp_to_range{delta<deg_C>(-3), delta<deg_C>(3)}> {} room_reference_temp;
using room_temp = quantity_point<deg_C, room_reference_temp>;

constexpr auto step_delta = delta<deg_C>(0.5);
constexpr int number_of_steps = 6;

room_temp room_ref{};
room_temp room_low  = room_ref - number_of_steps * step_delta;  // −3 °C: exactly at lower bound
room_temp room_high = room_ref + number_of_steps * step_delta;  // +3 °C: exactly at upper bound

// Any attempt to exceed the ±3 °C comfort range is silently clamped
room_temp clamped = room_ref + delta<deg_C>(10.0);              // → auto-clamped to +3 °C from reference

std::println("Room reference temperature: {} ({}, {::N[.2f]})\n",
             room_ref.point_for(si::ice_point).in(deg_C),
             room_ref.point_for(usc::fahrenheit_zero).in(usc::degree_Fahrenheit),
             room_ref.point_for(si::absolute_zero).in(si::kelvin));

std::println("| {:<18} | {:^18} | {:^18} | {:^18} |",
             "Temperature delta", "Room reference", "Ice point", "Absolute zero");
std::println("|{0:=^20}|{0:=^20}|{0:=^20}|{0:=^20}|", "");

auto print_temp = [&](std::string_view label, auto v) {
  std::println("| {:<18} | {:^18} | {:^18} | {:^18:N[.2f]} |", label,
               v - room_reference_temp, (v - si::ice_point).in(deg_C), (v - si::absolute_zero).in(deg_C));
};

print_temp("Lowest", room_low);
print_temp("Default", room_ref);
print_temp("Highest", room_high);
print_temp("Clamped to max", clamped);
```

The above prints:

```text
Room reference temperature: 21 °C (69.8 °F, 294.15 K)

| Temperature delta  |   Room reference   |     Ice point      |   Absolute zero    |
|====================|====================|====================|====================|
| Lowest             |       -3 °C        |       18 °C        |     291.15 °C      |
| Default            |        0 °C        |       21 °C        |     294.15 °C      |
| Highest            |        3 °C        |       24 °C        |     297.15 °C      |
| Clamped to max     |        3 °C        |       24 °C        |     297.15 °C      |
```


## Text output for _Points_

Text output is supported for `quantity_point` when its point origin equals
`default_point_origin(R)` — the library-chosen default for the given reference.

- For references without an offset unit (e.g., `quantity_point<isq::length[m]>`),
  `default_point_origin` is `natural_point_origin<QuantitySpec>`, which represents the
  mathematical zero. The stored quantity is unambiguous:

    ```cpp
    quantity_point qp{42 * m};
    std::cout << qp;  // 42 m
    ```

- For references whose unit carries a built-in origin (e.g., `quantity_point<deg_C>`),
  `default_point_origin` is the unit's canonical reference point (`si::ice_point`). The
  output matches the conventional notation:

    ```cpp
    quantity_point temp = point<deg_C>(20.);
    std::cout << temp;  // 20 °C
    ```

Text output is **not** provided when a non-default origin is used, for example:

```cpp
// snippet-id: altitude-amsl
inline constexpr struct sea_level : absolute_point_origin<isq::altitude> {} sea_level;
quantity_point<isq::altitude[m], sea_level> altitude = sea_level + 42 * m;
std::cout << altitude;  // ❌ — does not compile
```

The stored quantity is a displacement from a domain-specific reference whose name the
library cannot know. The same numeric value can describe entirely different physical
locations depending on the choice of origin — "42 m" above sea level, a mountain top, or
the centre of Mars are all distinct points. Providing a meaningful text representation
would require origin-aware formatting that is beyond what the library can infer from the
type alone.

To print such a point, extract the displacement from a known origin explicitly and add
the appropriate label so the value is unambiguous:

```cpp
// snippet-continues
std::cout << altitude.quantity_ref_from(sea_level) << " AMSL";  // 42 m AMSL
```


## Extracting a raw numerical value from a _Point_

At the boundary of our program (serialization, hardware registers, a user interface) we often
need the plain number stored in a _point_. For a _point_ that uses `default_point_origin(R)`,
the `numerical_value_in(Unit)` member function returns that value directly. It is the exact
inverse of the `point<Unit>(value)` helper and reads the _point_ on the scale of the requested
unit, re-anchoring across offset units when needed:

```cpp
quantity_point temp = point<deg_C>(20.5);

double celsius = temp.numerical_value_in(deg_C);  // 20.5
double kelvin = temp.numerical_value_in(K);       // 293.65 (measured from absolute zero)
```

A truncating variant, `numerical_value_in(Unit, policy)`, is provided for conversions
that would otherwise be rejected as value-preserving (e.g., an integer representation
scaled to a coarser unit).

Both member functions are available under exactly the same condition as
[text output](#text-output-for-points): only when the _point_ uses `default_point_origin(R)`.
A _point_ with a custom origin has no unique numerical representation, so its value must be
requested from an explicit origin instead:

```cpp
// snippet-after: altitude-amsl
double above_sea_level = altitude.delta_from(sea_level).numerical_value_in(m);
```


## The affine space is about type-safety

The following operations are not allowed in the affine space:

- **adding** two `quantity_point` objects
    - It is physically impossible to add positions of home and Denver airports.
- **subtracting** a `quantity_point` from a `quantity`
    - What would it mean to subtract the DEN airport location from the _distance_ to it?
- **multiplying/dividing** a `quantity_point` with a scalar
    - What is the position of `2 *` DEN airport location?
- **multiplying/dividing** a `quantity_point` with a quantity
    - What would multiplying the _distance_ with the DEN airport location mean?
- **multiplying/dividing** two `quantity_point` objects
    - What would multiplying home and DEN airport location mean?
- **mixing** `quantity_points` of different quantity kinds
    - It is physically impossible to subtract _time_ from _length_.
- **mixing** `quantity_points` of quantity types on distinct natural axes (e.g., _height_
  and _width_, or _distance_ and _altitude_), even though their _vectors_ widen to a common
  ancestor (see [Quantity types and points](#quantity-types-and-points))
    - What does subtracting a _distance_ point to DEN airport from the Mount Everest base
      camp _altitude_ mean?
- **mixing** `quantity_points` of convertible quantities but with unrelated origins
    - How do we subtract a point on our trip to CppCon measured relatively to our home
      location from a point measured relative to the center of the Solar System?

!!! important "Important: The affine space improves safety"

    The usage of `quantity_point` and affine space types, in general, improves expressiveness and
    type-safety of the code we write.
