---
tags:
- Level - Intermediate
- System - SI
- System - ISQ
- Feature - Custom Quantities
- Feature - Faster-Than-Lightspeed Constants
- Feature - Physical Constants
- Feature - Quantity Concepts
- Feature - std::chrono Interop
- Feature - Unit Conversions
- Feature - Text Formatting
- Domain - Engineering
---

# Storage Tank: Fill Level from a Weighing System

[Try it live on Compiler Explorer](godbolt){ .md-button }

A rectangular tank, 1000 mm long, 800 mm wide and 1200 mm high, stands on four legs, with
a load cell under each of them. A pump fills it with water, and a float switch near the
top stops the pump before the tank overflows. The program reads the weighing indicator
twice, a minute apart, and works out how high the water stands, how much room is left,
how fast the water comes in, and when the float switch will stop the pump. It also checks
what the full tank does to the load cells and to the floor.

<!-- markdownlint-disable-next-line MD013 -->
![A rectangular tank on four load cells, with a float switch near the top](storage_tank_setup.svg){style="width:90%;display:block;margin:0 auto"}

## From a reading to a level

A load cell measures a _force_, but the weighing indicator is calibrated with test weights,
so it shows the _mass_ on the load cells. That is the gross _mass_, the tank and the water
together. The tare, the _mass_ of the empty tank, was recorded when the system was
commissioned, and the difference of the two is the _mass_ of the water.

The _mass_ of the water is its _density_ times its _volume_, and in a tank with vertical
walls the _volume_ is the _area_ of the base times the _height_ of the water. So the
_fill level_ is the _mass_ of the water divided by the _density_ and the base _area_:

<!-- markdownlint-disable-next-line MD013 -->
$$h = \frac{m_\text{gross} - m_\text{tare}}{\rho A} = \frac{404\ \text{kg} - 180\ \text{kg}}{1000\ \text{kg/m}^3 \cdot 0.8\ \text{m}^2} = 0.28\ \text{m}$$

The _spare capacity_ is the empty _height_ times the base _area_. The difference of the two
readings over the minute between them is the _mass change rate_ of the inflow, and the
difference of the two _fill levels_ is the _speed_ at which the water rises. The float
switch doesn't depend on the load cells. The program works out when it trips, assuming the
inflow stays constant.

The full tank is checked twice. Its gross _mass_ is compared with the four load cells
together, each rated for 500 kg. Its _weight_, shared by the four legs, is the _force_
each leg puts on the floor, which a structural engineer needs. The example assumes that
the legs share the _weight_ equally.

## A base area made of horizontal lengths

A wall of the tank is an _area_ too, so code that passes a wall for the base compiles and
gives a wrong _fill level_. The example gives the base a quantity of its own,
`horizontal_area`, whose recipe, the quantity equation in the third argument of
`QUANTITY_SPEC`, is a `horizontal_length` times an `isq::width`:

```cpp title="storage_tank.cpp" linenums="54"
--8<-- "example/storage_tank.cpp:54:75"
```

The `static_assert`s list the mistakes these quantities catch. A _height_ times a _width_,
or a `horizontal_length` times a _height_, is a wall, and doesn't convert to
`horizontal_area`. A plain `isq::area` doesn't convert either. It is the parent of
`horizontal_area`, and going down the tree takes an explicit cast. The _height_ and the
_width_ are different quantities as well, so the tank's _height_ can't be passed where its
_width_ belongs. A `horizontal_length` times a _width_, in either order, converts.

These checks need typed arguments, like the ones in `main`. A number with only a unit,
such as `1 * m`, converts to any quantity of the kind _length_, so
`RectangularStorageTank(1 * m, 0.5 * m, 0.2 * m, 180 * kg, 1'000 * kg / m3)` compiles
with the three lengths in any order. In the same way, `1 * m2` converts to
`horizontal_area`.

## The tank

`StorageTank` stores the base, the _height_ of the tank, its tare, and the _density_ of
its contents:

```cpp title="storage_tank.cpp" linenums="77"
--8<-- "example/storage_tank.cpp:77:111"
```

- `contents_mass()` subtracts the tare from a reading.
- `fill_level()` is the formula above. Its result is a _length_ but not yet a _height_.
  mp-units defines _volume_ as a _length_ cubed, so _volume_ over a base _area_ leaves a
  plain _length_, and `isq::height(...)` converts it to a _height_ explicitly.
- `spare_capacity()` multiplies a _height_ by the base, and the result converts to
  `isq::volume` without a cast.
- `full_gross_mass()` adds the water of a full tank to the tare. A _density_ times a
  _volume_ is a _mass_, and the sum converts to `isq::mass` without a cast.
- The constructor requires a positive _density_, as a precondition.

A cylindrical tank computes its base from the _radius_:

```cpp title="storage_tank.cpp" linenums="113"
--8<-- "example/storage_tank.cpp:113:130"
```

π *r*² isn't a `horizontal_length` times a _width_, so the recipe doesn't apply, and
`quantity_cast` converts this _area_ to `horizontal_area` explicitly.

## The program

```cpp title="storage_tank.cpp" linenums="134"
--8<-- "example/storage_tank.cpp:134:170"
```

`main` takes the _duration_ between the two readings as a `std::chrono::seconds` and
converts it to a quantity with a `double` value. `g0` is one `codata::standard_gravity`,
the standard _acceleration of free fall_. That constant is a unit with the symbol `g₀`, so
the load on each leg has `g₀` in its unit until it is converted to kilonewtons. The
program prints:

```text
full tank = 1140 kg (57 % of the load cell capacity)
load on each leg = 285 g₀ kg (2.79 kN)
fill level = 0.28 m (23.3 % full)
spare capacity = 0.736 m³ (736 L)
inflow = 0.4 kg/s
level rises at 0.5 mm/s
float switch trips in 1640 s
```

A full tank holds 960 kg of water, 1140 kg with the tank, which is 57 % of the 2000 kg the
four load cells carry together. Each leg then puts 2.79 kN on the floor. At the second
reading the water stands 280 mm high, and 0.736 m³ of the tank is still empty. The water
comes in at 0.4 kg/s and rises 0.5 mm every second, so the remaining 820 mm to the float
switch take another 1640 s.
