---
tags:
- Level - Advanced
- System - ISQ
- System - SI
- System - Yard-Pound
- Feature - Affine Space
- Feature - Multi-System Units
- Feature - Runtime Conversion Functions
- Feature - Text Formatting
- Domain - Aerospace
- Domain - Aviation
- Domain - Embedded Systems
---

# UAV: Multiple Altitude Reference Systems

[Try it live on Compiler Explorer](godbolt){ .md-button }

<!-- markdownlint-disable MD013 -->
**Library:**

- [`include/geographic.h`](https://github.com/mpusz/mp-units/blob/master/example/include/geographic.h) - Geographic primitives: 6 bounded angle types (_latitude_, _longitude_, _elevation_, _azimuth_, _bearing_, _CCW bearing_) with distinct point origins, overflow policies, and `strict_kind` type safety, plus the `mean_sea_level` origin

**Example:**

- [`unmanned_aerial_vehicle.cpp`](https://github.com/mpusz/mp-units/blob/master/example/unmanned_aerial_vehicle.cpp) - the _altitude_ of a drone measured from four references
<!-- markdownlint-enable MD013 -->

*[UAV]: Unmanned Aerial Vehicle
*[AMSL]: Above Mean Sea Level
*[HAE]: Height Above Ellipsoid
*[HAL]: Height Above Launch
*[GPS]: Global Positioning System

## Overview

A drone pilot near Gdańsk launches from the edge of a hill, 62 m above mean sea level, and
flies out over the flat lowland below it, which lies 4 m above mean sea level. The flight
is in the open category of the EU drone rules, so the drone has to stay "within 120
metres from the closest point of the surface of the earth" (Regulation (EU) 2019/947,
Article 4(1)(e)). The autopilot shows the _altitude_ above the take-off point. It reads
113.51 m, and the pilot believes the drone is within the limit. The drone is far enough
from the hill that the closest ground is the lowland under it, which is 58 m lower than
the launch site, so the drone is 171.51 m above it.

The program starts from what the drone measures. Its GPS receiver reports 205 m, measured
from the WGS84 ellipsoid and not from sea level. The program answers how high the drone
is above the launch site, above the ground under it, and how far it is below the
controlled airspace, which in this story starts at 1500 ft above mean sea level.

<!-- markdownlint-disable-next-line MD013 -->
![Four references for the drone's altitude](unmanned_aerial_vehicle_datums.svg){style="width:90%;display:block;margin:0 auto"}

## Four references

Satellite navigation uses a reference ellipsoid for the shape of the Earth, a smooth,
slightly flattened surface. GPS uses the ellipsoid of the WGS84 system. A GPS receiver
computes its position in that system, so the _altitude_ it computes is measured from the
ellipsoid: the _ellipsoidal height_ $h$, or the _height_ above the ellipsoid (HAE).

Maps, aeronautical charts, and air traffic control measure from mean sea level instead.
The geoid is the equipotential surface of the Earth's gravity field that best fits the
mean sea level of the oceans, continued under the land. Mass is spread
unevenly inside the Earth, so the geoid rises and falls against the ellipsoid. The
_height_ of the geoid above the ellipsoid at a given place is the _geoid undulation_ $N$.
Near Gdańsk it is about 29.5 m, and over the whole Earth it ranges from about −106 m to
+85 m. $N$ comes from a model of the gravity field, such as EGM96 or EGM2008, and two
models give slightly different values for the same place. The _altitude_ above mean sea
level (AMSL), the _orthometric height_ $H$, follows from

$$
h \approx H + N
$$

The two heights are measured along different lines, the normal to the ellipsoid and the
curved plumb line, and the approximation neglects the difference, at most about a millimetre.

For the drone in this story the four references give different numbers at the same
moment:

| Reference             | Measured from   | Used by                 | The drone |
|-----------------------|-----------------|-------------------------|-----------|
| HAE                   | WGS84 ellipsoid | the GPS receiver        | 205 m     |
| AMSL                  | geoid           | maps, charts, airspace  | 175.51 m  |
| above the launch site | launch site     | the autopilot's display | 113.51 m  |
| above the ground      | ground below    | the 120 m limit         | 171.51 m  |

In a program that keeps them all in `double`, nothing stops a subtraction of two numbers
measured from different references. The lowland is 4 m AMSL on the map, and subtracting
that from the GPS reading of 205 m gives 201 m above the ground, 29.49 m too much.

## The origins

The program gives mean sea level, the ellipsoid, and the launch site an origin each. Mean
sea level comes from `geographic.h`:

```cpp title="geographic.h" linenums="46"
--8<-- "example/include/geographic.h:46:49"
```

The ellipsoid and the launch site are defined in the example:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="47"
--8<-- "example/unmanned_aerial_vehicle.cpp:47:56"
```

```cpp title="unmanned_aerial_vehicle.cpp" linenums="115"
--8<-- "example/unmanned_aerial_vehicle.cpp:115:119"
```

Each origin is an `absolute_point_origin` of `isq::altitude`, and `msl_altitude`,
`hae_altitude`, and `hal_altitude` are points measured from them. Their text output
appends `AMSL`, `HAE`, or `HAL` to the value, so every printed point names its
reference. The ground needs no origin of its own. Its _altitude_ comes from the map as an
`msl_altitude`, and the drone's _height_ above it is the difference of two points measured
from mean sea level.

Two points measured from different absolute origins can't be subtracted or compared. Both
mistakes below would compile with `double`:

```cpp
// snippet-after: example/unmanned_aerial_vehicle.cpp
using namespace mp_units::si::unit_symbols;
const msl_altitude ground_below = mean_sea_level + 4. * m;
const msl_altitude ceiling = ground_below + isq::height(120. * m);
const hae_altitude gps_fix = height_above_ellipsoid + 205. * m;
const hal_altitude autopilot = height_above_launch + 113.51 * m;

// const quantity agl = gps_fix - ground_below;  // ❌ the ellipsoid and the geoid
// const bool legal = autopilot < ceiling;       // ❌ the launch site and the geoid
```

A point converts to another absolute origin only through a frame projection, described
below, here one that takes the launch site as an argument:

```cpp
// snippet-continues
const msl_altitude launch_site = mean_sea_level + 62. * m;
const bool legal = autopilot.point_for(mean_sea_level, launch_site) < ceiling;
```

## From the ellipsoid to the geoid

$N$ depends on the position and the model, so a `relative_point_origin`, whose offset is
fixed at compile time, can't express it. The example defines a [frame
projection](../users_guide/framework_basics/the_affine_space.md#frame-proj) for each
direction instead:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="91"
--8<-- "example/unmanned_aerial_vehicle.cpp:91:111"
```

Both projections take the position and the gravity model as extra arguments, and
`point_for`, which converts a point to another origin, passes them on:
`gps_fix.point_for(mean_sea_level, pos, egm)`. The library
never derives one direction from the other, so the example writes both.

The ellipsoid is defined by WGS84 alone, and a GPS fix is the same number whatever model
the program uses for the geoid. Only the conversion depends on the model, so the model is
an argument of the projection.

`geoid_undulation` is a stub. It returns the EGM2008 value near Gdańsk for every position
and every model. A real program asks a geodetic library such as
[GeographicLib](https://geographiclib.sourceforge.io/C++/doc/geoid.html), which
interpolates $N$ from the model's grid at the given position.

## The flight

The drone stores its current _altitude_ and the _altitude_ of the launch site, both
measured from mean sea level. The launch site is known only at take-off, so the offset
between mean sea level and `height_above_launch` is a runtime value, as $N$ is. The
example defines a projection for each direction here too, with the launch site as the
argument, and `hal()` calls `point_for`:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="137"
--8<-- "example/unmanned_aerial_vehicle.cpp:137:164"
```

The story in `main` uses the numbers from the overview:

```cpp title="unmanned_aerial_vehicle.cpp" linenums="166"
--8<-- "example/unmanned_aerial_vehicle.cpp:166:194"
```

The program prints:

```text
launch site          : 62.00 m AMSL = 91.49 m HAE
GPS fix              : 205.00 m HAE
geoid (EGM2008-1)    : 175.51 m AMSL
above the launch site: 113.51 m HAL
above the ground     : 171.51 m (above the 120 m limit)
below the airspace   : 281.69 m
```

The first line runs the projection from mean sea level to the ellipsoid: standing on the
launch site, the GPS receiver would read 91.49 m. The third line is the GPS fix converted
to mean sea level.

The chart gives the airspace floor in feet, and the program writes it in feet. Storing it
as an `msl_altitude` converts it to meters with no factor written by hand: 1500 ft is
457.2 m, 281.69 m above the drone.

The example also takes the _altitude_ of the ground as one value from the map, where a
real system would look it up in a terrain model at the drone's position. The regulation's
exception for overflying an obstacle is left out, and the GPS fix is taken as exact.
