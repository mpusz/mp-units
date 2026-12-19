---
tags:
  - Level - Advanced
  - System - ISQ
  - System - SI
  - System - Yard-Pound
  - Feature - Affine Space
  - Feature - Custom Representation
  - Feature - Multi-System Units
  - Feature - Custom Quantities
  - Feature - Representation Types
  - Feature - std::chrono Interop
  - Feature - Text Formatting
  - Domain - Aerospace
  - Domain - Aviation
---

# Glide Computer: Tactical Flight Planning

[Try it live on Compiler Explorer](godbolt){ .md-button }

<!-- markdownlint-disable MD013 -->
**Library:**

- [`include/geographic.h`](https://github.com/mpusz/mp-units/blob/master/example/include/geographic.h) - Geographic primitives: bounded coordinates (_latitude_, _longitude_, _elevation_) and orientation angles (_azimuth_, _bearing_, _CCW bearing_) with overflow policies and type-safe `strict_kind` constraints

**Example:**

- [`glide_computer.cpp`](https://github.com/mpusz/mp-units/blob/master/example/glide_computer.cpp) - Flight planning simulation
<!-- markdownlint-enable MD013 -->

This example plans a cross-country flight of a glider: how high the glider has to climb in
thermals, how long each leg takes, and when it can leave the last thermal for home. A
glider has no engine, so every glide trades _height_ for _distance_, and the wind changes
that rate on every leg. The example models these quantities so that mixing them up doesn't
compile.

## Gliding in brief

A glider descends through the air all the time. Its _sink rate_ at a given _airspeed_ is
read from the glider's polar, the curve the manufacturer publishes (the [Final Glide
Uncertainty](final_glide_uncertainty.md) example draws one). The _glide ratio_ is how far
the glider flies per unit of _height_ lost, the _airspeed_ over the _sink rate_. It is the
best at one _airspeed_: an SZD-56-2 Diana 2 glides best at 98 km/h, where it sinks 0.55
m/s, so it covers 50 km for every kilometer of _height_. Slower or faster, it covers less.
In practice it covers less still. A glider usually sinks faster than its polar says, and
insects on the leading edge make it worse.

To fly further than one glide, the pilot climbs in thermals, columns of rising air under
cumulus clouds. The glider circles in a thermal until it reaches the cloud base or the
_height_ it needs, then glides to the next thermal. It doesn't descend below a safety
_height_ above the ground. Lower than that, it would have to land in a field. When the
glider is high enough to reach the finish, it leaves the last thermal for the final glide:

<!-- markdownlint-disable-next-line MD013 -->
![A cross-country flight](glide_computer_flight.svg){style="width:90%;display:block;margin:0 auto"}

The wind moves the air and everything in it. In a given time the glider loses the same
_height_ whatever the wind, but it covers a different _distance_ over the ground. So the
wind changes the _glide ratio_ over the ground, not the one through the air:

<!-- markdownlint-disable-next-line MD013 -->
![Glide ratio over the ground](glide_computer_ground_glide_ratio.svg){style="width:80%;display:block;margin:0 auto"}

A wind along the course adds to the _ground speed_ or subtracts from it. A wind across the
course costs _ground speed_ as well. The glider holds its course by turning its nose into
the crosswind by the wind correction angle. A part of its _airspeed_ then goes into
canceling the crosswind, and only the rest moves it along the course:

<!-- markdownlint-disable-next-line MD013 -->
![The wind triangle](glide_computer_wind_triangle.svg){style="width:70%;display:block;margin:0 auto"}

$$V_\text{ground} = \sqrt{V^2 - W_\text{cross}^2} + W_\text{tail}$$

One way to decide when to leave the last thermal is to compare two numbers a flight
computer such as LK8000 can show. The required _glide ratio_ is the _distance_ to the
finish over the _height_ above it (LK8000 takes the _height_ above a safety _arrival
altitude_ there). The _glide ratio_ over the ground is what the glider makes on the way.
While the first is the larger one, the glider keeps climbing.

## The quantities

Each quantity below catches a mistake:

<!-- markdownlint-disable MD013 -->
| Quantity | Defined as | The mistake it catches |
|---|---|---|
| `rate_of_climb_speed` | a _speed_, _height_ / _duration_ | a _vertical speed_ passed as a horizontal one |
| `sink_rate` | a _speed_, _height_ / _duration_, opposite to `rate_of_climb_speed` | a sink used as a climb with the same sign |
| `glide_ratio` | _speed_ / `sink_rate` | a _glide ratio_ from two unrelated speeds |
| `polar_glide_ratio` | a `glide_ratio` | the manufacturer's ratio used as the one flown |
| `polar_sink_factor`, `wing_cleanliness` | `strict_kind`s of _dimensionless_ | the two factors swapped, forgotten, or applied twice |
| `effective_glide_ratio` | `polar_glide_ratio` × `wing_cleanliness` / `polar_sink_factor` | a ratio degraded the wrong way |
| `true_airspeed`, `wind_speed`, `ground_speed` | _speeds_ | one _speed_ passed for another |
| `ground_glide_ratio` | `effective_glide_ratio` × `ground_speed` / `true_airspeed` | the two speeds swapped |
| `required_glide_ratio` | _distance_ / _height_ | a required ratio built from anything else |
| `tailwind_component`, `crosswind_component` | `wind_speed` × `tailwind_share` (`crosswind_share`) | the whole wind used as a component |
| `mass_scale` | a strict kind under _dimensionless_ | the _mass scale_ forgotten or applied twice |
| `polar_airspeed` | `true_airspeed` / `mass_scale` | the published polar read at the _true airspeed_ |
| `bank_angle` | a strict kind under _angular measure_ | a _bank angle_ mixed up with a course |
<!-- markdownlint-enable MD013 -->

### Climb and sink

_Vertical speed_ is a quantity of its own, so a _rate of climb_ can't be passed where an
_airspeed_, a _wind speed_ or a _ground speed_ is expected, even though all of them are
_length_/_time_:

```cpp title="glide_computer.cpp" linenums="82"
--8<-- "example/glide_computer.cpp:82:87"
```

The _rate of climb_ is negative while the glider sinks, so it is `possibly_negative`. The
_glide ratio_ divides the _airspeed_ by the _sink rate_, the same _vertical speed_
measured downwards. With `opposite_of`, the two are
[opposite quantities](../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities).
A cast between them doesn't compile, and `to_opposite` converts one to the other by
negating its value.

The example names the types it uses most:

```cpp title="glide_computer.cpp" linenums="124"
--8<-- "example/glide_computer.cpp:124:137"
```

### The degraded glide ratio

Two independent factors degrade the _glide ratio_ read from the manufacturer's polar: how
much faster this particular glider sinks than its polar says, and how clean its wings are
(insects on the leading edge, entered as the "bugs" setting of a flight computer):

```cpp title="glide_computer.cpp" linenums="89"
--8<-- "example/glide_computer.cpp:89:98"
```

Both factors are dimensionless numbers close to one, so with plain `quantity<one>` nothing
would stop the code from swapping them, applying one twice, forgetting one, or using the
_polar glide ratio_ where the degraded one belongs. Here each factor is a strict kind under
`dimensionless`, and the _effective glide ratio_ has an equation that names both of them:

- `polar_sink_factor` and `wing_cleanliness` can't be added or compared, and a plain
  number becomes one of them only explicitly, as in `wing_cleanliness(90. * percent)`.
- The _polar glide ratio_ times the cleanliness over the sink factor converts implicitly to
  `effective_glide_ratio`. Without a factor, with the factors swapped, or with one of them
  applied twice, it doesn't.
- An `effective_glide_ratio` doesn't convert to a `polar_glide_ratio`, and the other way
  round, without `quantity_cast`.

The function computing it states the recipe only in its return type:

```cpp title="glide_computer.cpp" linenums="140"
--8<-- "example/glide_computer.cpp:140:175"
```

### The polar

![The polars](glide_computer_polars.svg){style="width:80%;display:block;margin:0 auto"}

The polar of each glider is given by three of its points, as LK8000 stores it, published
for one _mass_, and the example fits a parabola through them. Its _airspeed_ is a _polar
airspeed_, which the section on water ballast below explains. The coefficients come out in
mixed units, such as (m/s)/(km/h)², and the library converts them:

```cpp title="glide_computer.cpp" linenums="187"
--8<-- "example/glide_computer.cpp:187:193"
```

Two _speeds_ come from the parabola: the _airspeed_ of the least sink, and the _speed_ to
fly between thermals. The latter is where a line from a point given by the headwind and
the climb expected in the next thermal touches the polar, as the section on how fast to
glide below explains. In still air, with no climb to expect, that is the _speed_ of the
best _glide ratio_, the square root of the constant term over the quadratic one. That
quotient is a _speed_ squared, so `sqrt` returns a _speed_. Into a headwind the glider
flies faster, and with a tailwind slower:

```cpp title="glide_computer.cpp" linenums="414"
--8<-- "example/glide_computer.cpp:414:446"
```

### Three speeds

The glider moves through the air at its _true airspeed_, the air moves at the _wind
speed_, and the two together give the _ground speed_. All three are _speeds_ in km/h, and
a function that takes one of them and is passed another one computes a wrong answer
without any sign of it. Each one is a quantity of its own:

```cpp title="glide_computer.cpp" linenums="100"
--8<-- "example/glide_computer.cpp:100:110"
```

None of the three converts to another one without `quantity_cast`, so a _wind speed_ or a
_ground speed_ passed where the _airspeed_ is expected doesn't compile. For the _glide
ratio over the ground_, the glider loses the same _height_ per unit of _time_, and the
_ground speed_ over the _airspeed_ scales the _distance_:

- `effective_glide_ratio * ground_speed / true_airspeed` converts implicitly to
  `ground_glide_ratio`.
- With the two _speeds_ swapped, it converts only with `quantity_cast`.
- Without the effective ratio, or with the polar one in its place, it converts only
  explicitly (a `ground_glide_ratio(...)` conversion is enough there).

The _required glide ratio_ has its own equation, a _distance_ over a _height_.

### The wind

Pilots give the wind as the direction it blows from: "20 km/h from 240°". Every formula
needs the direction it blows to, and a wind entered the wrong way round still compiles as
an _angle_ and turns a headwind into a tailwind. The example keeps the number the pilot
enters and makes `wind_from` the origin it is measured from. The origin lies half a turn
from the north, so a wind entered as 240° is the point 60° from the north, the direction
it blows to. The direction is a `quantity_point` of `wind_bearing` measured from it. The
course of a leg is a `course_bearing`. Both are bearings, so their difference is
an _angle_, but neither may be passed for the other:

```cpp title="glide_computer.cpp" linenums="195"
--8<-- "example/glide_computer.cpp:195:212"
```

Each flight has its conditions: the cloud base, the wind, and the thermals. The cloud
base, the wind, and the strength of the thermals come with the day, while how wide the
thermals are depends more on the terrain below. They are written as a pilot reads them:

```cpp title="glide_computer.cpp" linenums="685"
--8<-- "example/glide_computer.cpp:685:694"
```

`wind_from + wind_bearing(240. * deg)` prints as 240° relative to `wind_from`, while the
point itself is the direction 60°. A plain `240. * deg` doesn't say which way and from
where it is measured, so it doesn't convert implicitly to a `wind_bearing`, and the
conversion is where the pilot's reading is stated. Subtracting the course of a leg from
it gives the _angle_ between the course and the direction the wind blows to. Adding two
wind directions doesn't compile. A course passed for a wind direction, or the other way
round, doesn't compile either, not even explicitly, unless it is first made a plain
`bearing`. The half turn of the origin is a `wind_bearing` too, so the point, read from
the north, is still a `wind_bearing`.

The course of each leg comes from the positions of its waypoints:

```cpp title="geographic.h" linenums="407"
--8<-- "example/include/geographic.h:407:422"
```

The components of the wind and the _ground speed_ on a leg follow the wind triangle:

```cpp title="glide_computer.cpp" linenums="448"
--8<-- "example/glide_computer.cpp:448:478"
```

The tailwind and the crosswind are each the wind times its share, the cosine or the sine
of the _angle_ between the course and the wind, so the whole wind used as a component
doesn't compile. The components carry the kind of their share, so wherever one meets
another _speed_, in the comparison with the _airspeed_, under `asin` and `sqrt`, and in
the sum for the _ground speed_, it does so as an explicit `isq::speed(...)`.

```cpp title="glide_computer.cpp" linenums="112"
--8<-- "example/glide_computer.cpp:112:117"
```

The _ground speed_ is named with an explicit `ground_speed(...)`, and the _glide ratio
over the ground_ comes out of its recipe without a conversion.

### Circling in a thermal

A thermal lifts nearly as much across its core as in its center, and the lift falls off
steeply towards its edge. To stay in the core, the glider banks, and the steeper the
bank, the tighter the circle. A steep bank costs climb. The wings have to carry more than
the _weight_ of the glider, by the load factor $n = 1/\cos\varphi$, so the glider behaves
as if it were heavier: it has to fly faster by $\sqrt{n}$, its stall speed grows by the
same factor, and it sinks faster by $n^{3/2}$. The _radius_ of the circle is
$r = V^2 / (g \tan\varphi)$. Here, in a wide thermal the best climb comes at about 30°,
and in a narrow, strong one at more than 50°:

![The lift](glide_computer_thermal.svg){style="width:80%;display:block;margin:0 auto"}

A thermal is given by its lift in the center and its _radius_, and the _bank angle_ is a
`strict_kind`, so it can't be mixed up with a course:

```cpp title="glide_computer.cpp" linenums="214"
--8<-- "example/glide_computer.cpp:214:218"
```

```cpp title="glide_computer.cpp" linenums="320"
--8<-- "example/glide_computer.cpp:320:331"
```

Each glider may fly only between its stall speed and its never-exceed speed. These are
data of the glider type, different for each one, so they are members of `glider` and not
bounds of a type: a bound on a point origin holds for every point on it, and the speed
range differs from glider to glider. `std::max` and `std::min` apply them. The stall speed
is given at the reference mass, so it moves with the polar, and `fly_course` caps the
_speed_ to fly at the never-exceed speed.

The pilot picks the _speed_ of the circle as well as the bank. Flying slower than the
minimum sink speed tightens the circle, closer to the stronger lift, at the cost of more
sink. The cost is small. A polar stays nearly flat almost down to the stall. The
[flight manual of the Pirat](https://web.archive.org/web/20240214193219/https://www.psgc.co.uk/pdf/Pirat-SZD-30-Flight-Manual.pdf)
gives 0.70 m/s at 75 km/h and 0.78 m/s at 65 km/h, only 5 km/h above its stall speed.
Krzysztof Kubrynski, the designer of the Diana 2, shows in his
[analysis of its performance](https://sv.dianasailplanes-scandinavia.com/_files/ugd/dfc81f_0a8945205f574b15a1da899bc7c35116.pdf)
that the higher the lift coefficient a glider can circle at, the better it climbs. So,
within the margin the pilot keeps above the stall speed, the slower the circle, the better
the climb. The code takes 1.1 times the stall speed for that margin, tries every _bank
angle_ from 15° to 70° in 1° steps, and keeps the one with the best climb:

```cpp title="glide_computer.cpp" linenums="480"
--8<-- "example/glide_computer.cpp:480:511"
```

The trigonometric functions take every _angle_, so the _bank angle_ goes to them as it is,
although it is a strict kind. The standard acceleration of gravity
is an exact constant, and `g0` gives it the short name a formula uses. The _radius_ comes
out in an unusual unit, the square of km/h over $g_0$, and the code asks for meters once,
where the _radius_ is defined.

### How fast to glide

Between two thermals the pilot chooses how fast to glide. Slowly, at the best _glide
ratio_, the glider loses the least _height_, but it gets there later. Fast, it gets there
sooner but lower, and has to climb back what it lost. Which one wins depends on how fast
it will climb: in strong thermals the lost _height_ is quickly climbed back, so it pays to
fly faster. Paul MacCready's answer is a tangent again, now from the climb expected in the
next thermal, marked above the speed axis. In still air, where that tangent crosses the
speed axis is the average _speed_ over the glide and the climb:

![MacCready](glide_computer_maccready.svg){style="width:80%;display:block;margin:0 auto"}

The example sets the expected climb to the climb `circle_in` finds in the thermals, so the
circling model sets the _speed_ to fly:

```cpp title="glide_computer.cpp" linenums="595"
--8<-- "example/glide_computer.cpp:595:599"
```

The _speed_ to fly comes from the manufacturer's polar, while the glider sinks faster by
its sink factor over its cleanliness and by the _mass scale_. `fly_course` scales the
expected climb by the inverse of both before the tangent, and the conversion to a _rate of
climb_ is explicit. The scaled expected climb carries the kinds of the two factors. The
table of glide ratios in a wind, in the output below, uses no climb at all, so it shows
the _speed_ of the best _glide ratio_ over the ground.

### Water ballast

Two of the gliders can carry water in their wings: the Jantar 150 L and the Diana 2 250 L.
A heavier glider moves every point of its polar along its line through the origin, by the
square root of the mass ratio: it flies faster at the same _glide ratio_, and sinks faster
at a low _speed_. The published polar is read at the _polar airspeed_, the true one over
that scale, and the scale is a strict kind:

```cpp title="glide_computer.cpp" linenums="119"
--8<-- "example/glide_computer.cpp:119:122"
```

```cpp title="glide_computer.cpp" linenums="177"
--8<-- "example/glide_computer.cpp:177:185"
```

So the scale times the _polar airspeed_ converts to the _true airspeed_ implicitly, and a
forgotten or doubled scale, or the polar read at the true _airspeed_, doesn't convert
implicitly. The example states these mistakes, the ones the wind components catch, and a
thermal's
_radius_ used as a _height_ or a _distance_, as static assertions. The last one is the
right recipe, which must compile:

```cpp title="glide_computer.cpp" linenums="348"
--8<-- "example/glide_computer.cpp:348:371"
```

### The drift while circling

The thermal's root stays on the ground, while the glider circling in it drifts with the
air. In a headwind every minute of climbing takes the glider back along the course, and it
has to climb higher to make up for that _distance_. In a tailwind it climbs less:

```cpp title="glide_computer.cpp" linenums="542"
--8<-- "example/glide_computer.cpp:542:563"
```

### Can I make it?

The _height_ the glider needs is summed leg by leg, each at its own
_glide ratio over the ground_:

```cpp title="glide_computer.cpp" linenums="529"
--8<-- "example/glide_computer.cpp:529:540"
```

The glider climbs until it has that _height_, and then records the two _glide ratios_:

```cpp title="glide_computer.cpp" linenums="609"
--8<-- "example/glide_computer.cpp:609:639"
```

The _required glide ratio_ converts implicitly to a plain `glide_ratio`. The _glide ratio
over the ground_ of each leg carries the kinds of the two factors of the effective one, so
it becomes a plain `glide_ratio` only explicitly, and comparing it with the required one
directly doesn't compile. The calculation of the glide distance writes the same
conversion down:

```cpp title="glide_computer.cpp" linenums="400"
--8<-- "example/glide_computer.cpp:400:412"
```

## Geographic integration

The example uses a separate `geographic` module that provides type-safe geographic
primitives.

### Position and coordinates

```cpp title="geographic.h" linenums="96"
--8<-- "example/include/geographic.h:96:162"
```

The module defines six distinct angle types for geographic and aviation use:

- **_Latitude_**: reflects at ±90° boundaries
- **_Longitude_**: wraps in half-open interval [-180°, 180°)
- **_Elevation_**: reflects at ±90° (like _latitude_)
- **_Geometric Azimuth_**: 0° = East, counter-clockwise, wraps [-180°, 180°)
- **_Bearing_**: 0° = North, clockwise, wraps [-180°, 180°)
- **_CCW bearing_**: 0° = North, counter-clockwise, wraps [-180°, 180°)

All types use `strict_kind` to prevent accidental mixing (e.g., `latitude + longitude` or
`bearing + ccw_bearing` won't compile). Each has:

- Distinct point origins with appropriate overflow policies
- Custom user-defined literals for coordinates (`_N`, `_S`, `_E`, `_W`)
- Display formatting with prefixes (`"Az "`, `"BRG "`, `"CCW "`)

The heading of the glider is stored as a `bearing`, and the course of a leg as a point of
`course_bearing`, a child of `geo_bearing`. Both are clockwise from the north, unlike the
_CCW bearing_ above.

### Great circle distance

```cpp title="geographic.h" linenums="376"
--8<-- "example/include/geographic.h:376:376"
```

The `spherical_distance` function calculates the shortest _distance_ between two points
on Earth's surface using the great-circle formula. The angles from the equator and from
the prime meridian are each a strict kind, so one can't be added to the other, but the
trigonometric functions take both as they are:

```cpp title="geographic.h" linenums="383"
--8<-- "example/include/geographic.h:383:386"
```

### Waypoint definition

```cpp title="glide_computer.cpp" linenums="226"
--8<-- "example/glide_computer.cpp:226:230"
```

Each waypoint contains:

- Name (airport ICAO code)
- Geographic position with _latitude_/_longitude_ using custom literals
- _MSL altitude_ in aviation-standard feet

## Multi-system units

The example mixes unit systems as aviators do:

```cpp title="glide_computer.cpp" linenums="649"
--8<-- "example/glide_computer.cpp:649:705"
```

- **SI units** (`km/h`, `m/s`) for glider performance and the wind
- **Yard-Pound units** (`ft`) for the _altitudes_ of the waypoints
- **_Latitude_/_longitude_** in degrees with custom literals

## Points and their origins

```cpp title="glide_computer.cpp" linenums="131"
--8<-- "example/glide_computer.cpp:131:132"
```

A _timestamp_ is a point in _time_, not a _duration_, so it is a `quantity_point` with
`chrono_point_origin`. The waypoint _altitudes_ are points on
`mean_sea_level`, and the wind direction is a point measured from `wind_from`.

## The output

The `glide_computer` namespace computes, and the code after it prints. The program
describes the inputs, compares the gliders in three tables, each changing one thing at a
time, and then shows one flight in detail.

```text
Gliders (sinking 1.05 times faster than the polar, wings 90 % clean):

| Glider                |  Best glide ratio   | Effective ratio |     Least sink      |   Speed range   |
|-----------------------|---------------------|-----------------|---------------------|-----------------|
| SZD-30 Pirat          |    31.3 at  86 km/h |            26.8 | 0.69 m/s at 70 km/h |     60-195 km/h |
| SZD-51-1 Junior       |    34.4 at  79 km/h |            29.5 | 0.56 m/s at 60 km/h |     60-220 km/h |
| SZD-48-3 Jantar Std 3 |    40.8 at 104 km/h |            34.9 | 0.64 m/s at 84 km/h |     68-285 km/h |
| SZD-56-2 Diana 2      |    50.2 at  98 km/h |            43.0 | 0.49 m/s at 80 km/h |     60-265 km/h |
```

The table of gliders has no wind and no weather in it. The _effective glide ratio_ is the
polar one times 0.9 over 1.05, at the same _airspeed_. A factor that scales the _sink
rate_ doesn't move the _speed_ of the best _glide ratio_. The least sink is taken within
the speed range: the parabola of the Junior has its minimum at 59 km/h, below its stall
speed of 60 km/h.

The conditions of each kind of thermal, and the task every glider flies in them:

```text
Conditions:

| Conditions | Cloud base | Thermals (core, r) |       Wind        |
|------------|------------|--------------------|-------------------|
| Wide       | 1900 m AGL | 5.0 m/s,     200 m | 10 km/h from 270° |
| Narrow     | 1550 m AGL | 6.0 m/s,      70 m | 15 km/h from 240° |
| Weak       |  850 m AGL | 2.5 m/s,     150 m | 25 km/h from 300° |

Task: EPPR -> EPGI -> EPPR, 162.5 km
- EPPR -> EPGI: 81.2 km, course 172°
- EPGI -> EPPR: 81.2 km, course 352°
Safety height: 300 m AGL, aircraft tow: 400 m at 1.6 m/s
```

```text
Glide ratio over the ground (airspeed to fly in km/h) in a wind of so many km/h:

| Glider                | still air  |  head 10   |  head 20   |  head 30   |  tail 20   |  cross 20  |
|-----------------------|------------|------------|------------|------------|------------|------------|
| SZD-30 Pirat          | 26.8 ( 86) | 23.8 ( 88) | 20.8 ( 91) | 17.9 ( 94) | 33.2 ( 83) | 26.1 ( 86) |
| SZD-51-1 Junior       | 29.5 ( 79) | 25.8 ( 81) | 22.3 ( 85) | 19.0 ( 89) | 37.2 ( 75) | 28.6 ( 79) |
| SZD-48-3 Jantar Std 3 | 34.9 (104) | 31.6 (106) | 28.3 (108) | 25.2 (111) | 41.8 (100) | 34.3 (104) |
| SZD-56-2 Diana 2      | 43.0 ( 98) | 38.7 (101) | 34.5 (103) | 30.4 (106) | 51.9 ( 95) | 42.1 ( 98) |
```

The table of glide ratios in a wind changes only the wind, on one course, and expects no
climb. A headwind hurts a slow glider proportionally more. 30 km/h is more than a third of
the Pirat's best _speed_ of 86 km/h and takes its _glide ratio over the ground_ from 26.8
to 17.9, even though it flies faster, at 94 km/h. The Diana 2 keeps 30.4 of its 43.0. A
crosswind of 20 km/h costs each glider less than one unit of _glide ratio_.

```text
Circling in each kind of thermal:

| Glider                | Thermals | Bank  | Airspeed  | Radius  |   Climb   |
|-----------------------|----------|-------|-----------|---------|-----------|
| SZD-30 Pirat          | Wide     |   27° |   70 km/h |    75 m |   3.9 m/s |
| SZD-30 Pirat          | Narrow   |   51° |   83 km/h |    44 m |   3.4 m/s |
| SZD-30 Pirat          | Weak     |   29° |   71 km/h |    71 m |   1.4 m/s |
| SZD-51-1 Junior       | Wide     |   28° |   70 km/h |    73 m |   4.1 m/s |
| SZD-51-1 Junior       | Narrow   |   52° |   84 km/h |    43 m |   3.7 m/s |
| SZD-51-1 Junior       | Weak     |   30° |   71 km/h |    69 m |   1.6 m/s |
| SZD-48-3 Jantar Std 3 | Wide     |   32° |   81 km/h |    83 m |   3.9 m/s |
| SZD-48-3 Jantar Std 3 | Narrow   |   58° |  103 km/h |    52 m |   2.2 m/s |
| SZD-48-3 Jantar Std 3 | Weak     |   35° |   83 km/h |    77 m |   1.3 m/s |
| SZD-56-2 Diana 2      | Wide     |   29° |   71 km/h |    71 m |   4.2 m/s |
| SZD-56-2 Diana 2      | Narrow   |   53° |   85 km/h |    43 m |   3.9 m/s |
| SZD-56-2 Diana 2      | Weak     |   31° |   71 km/h |    67 m |   1.6 m/s |
```

The table of circling shows how each glider circles in each kind of thermal. The banks
are 27° to 32° in the wide thermals, 51° to 58° in the narrow ones, and 29° to 35° in the
weak ones. The Junior and the Diana 2 turn the tightest circles in the narrow thermals,
43 m, and climb 3.7 m/s and 3.9 m/s there. The Jantar stalls at the highest _speed_, so it
circles the fastest, at 103 km/h. Its circle is the widest, 52 m, and it climbs only
2.2 m/s there, against 3.9 m/s in the wide thermals.

```text
Task time and average speed:

| Glider                |         Wide         |        Narrow        |         Weak         |
|-----------------------|----------------------|----------------------|----------------------|
| SZD-30 Pirat          | 115 min,   85.1 km/h | 123 min,   79.2 km/h | 185 min,   52.8 km/h |
| SZD-51-1 Junior       | 109 min,   89.4 km/h | 115 min,   84.5 km/h | 170 min,   57.4 km/h |
| SZD-48-3 Jantar Std 3 |  93 min,  105.2 km/h | 116 min,   84.1 km/h | 147 min,   66.4 km/h |
| SZD-56-2 Diana 2      |  86 min,  113.0 km/h |  91 min,  107.6 km/h | 122 min,   80.0 km/h |
```

The table of task times runs the whole algorithm for every glider in all conditions, and
each glider glides at the MacCready speed for the climb it gets in the thermals. The
Junior, which sinks less than the Pirat at every _speed_, beats it in all conditions. The
narrow thermals cost the Jantar 23 minutes over the wide ones, and the others 5 to 8. The
Diana 2 is the fastest in all conditions, from 113.0 km/h in the wide thermals down to
80.0 km/h in the weak ones.

```text
Water ballast (task time, climb):

| Glider                | Water   |        Wide        |       Narrow       |        Weak        |
|-----------------------|---------|--------------------|--------------------|--------------------|
| SZD-48-3 Jantar Std 3 |     0 L |  93 min,   3.9 m/s | 116 min,   2.2 m/s | 147 min,   1.3 m/s |
| SZD-48-3 Jantar Std 3 |   150 L |  88 min,   3.3 m/s | too weak  -3.7 m/s | 189 min,   0.6 m/s |
| SZD-56-2 Diana 2      |     0 L |  86 min,   4.2 m/s |  91 min,   3.9 m/s | 122 min,   1.6 m/s |
| SZD-56-2 Diana 2      |   250 L |  76 min,   3.4 m/s | too weak  -4.1 m/s | 153 min,   0.7 m/s |
```

The table of water ballast flies the Jantar and the Diana 2 dry and with full tanks. In
the wide thermals the water saves the Diana 2 10 minutes and the Jantar 5, although they
climb 3.4 m/s and 3.3 m/s instead of 4.2 m/s and 3.9 m/s. Kubrynski finds the same for
the Diana 2, where the _mass_ changes the climb a lot, and heavy ballast pays in strong,
wide thermals, while near the best _mass_ the average _speed_ changes very little. A full
glider circles faster and so wider. In the narrow thermals that takes it out of the core
into the steep edge, where it sinks, so with full tanks the gliders can't climb in them.
The example has the pilot dump it in a climb under 0.5 m/s, and the table shows no time
for one. In the weak thermals the water costs both gliders more than half an hour.

```text
One flight in detail: SZD-56-2 Diana 2, Narrow thermals

| Leg          |  Course   |  Tailwind  | Crosswind  | Airspeed  |  Heading  | Ground speed | Glide ratio  |
|--------------|-----------|------------|------------|-----------|-----------|--------------|--------------|
| EPPR -> EPGI |      172° |  -5.6 km/h | -13.9 km/h |  182 km/h |      176° |   176.2 km/h |         20.5 |
| EPGI -> EPPR |      352° |   5.6 km/h |  13.9 km/h |  176 km/h |      347° |   181.2 km/h |         23.1 |
```

The leg table shows the wind on each leg of the flight in the narrow thermals. The Diana 2
climbs 3.9 m/s in them, and the MacCready speed for that climb is 182 km/h on the way out
and 176 km/h on the way back, faster into the 5.6 km/h of headwind. It points its nose 4°
and 5° into the 13.9 km/h of crosswind. At these speeds its _glide ratio over the ground_
is 20.5 and 23.1, about half of the 43.0 it gets in still air.

Each flight phase shows:

- **Duration** - _time_ for this phase and cumulative total
- **Distance** - _distance_ covered and total so far
- **Height** - _altitude_ change and resulting _MSL altitude_

```text
| Flight phase |           Duration           |          Distance          |        Height         |
|--------------|------------------------------|----------------------------|-----------------------|
| Tow          |   4.2 min (Total:   4.2 min) |   0.0 km (Total:   0.0 km) |   400 m ( 405 m AMSL) |
| Glide        |   0.7 min (Total:   4.9 min) |   2.1 km (Total:   2.1 km) |  -100 m ( 305 m AMSL) |
| Circle       |   5.4 min (Total:  10.3 min) |  -0.5 km (Total:   1.5 km) |  1251 m (1556 m AMSL) |
| Glide        |   8.7 min (Total:  19.0 min) |  25.6 km (Total:  27.2 km) | -1250 m ( 305 m AMSL) |
| Circle       |   5.5 min (Total:  24.5 min) |  -0.5 km (Total:  26.7 km) |  1260 m (1565 m AMSL) |
| Glide        |   8.7 min (Total:  33.2 min) |  25.7 km (Total:  52.4 km) | -1250 m ( 315 m AMSL) |
| Circle       |   5.5 min (Total:  38.7 min) |  -0.5 km (Total:  51.9 km) |  1260 m (1574 m AMSL) |
| Glide        |   8.8 min (Total:  47.4 min) |  25.7 km (Total:  77.6 km) | -1250 m ( 324 m AMSL) |
| Circle       |   5.5 min (Total:  52.9 min) |  -0.5 km (Total:  77.1 km) |  1260 m (1584 m AMSL) |
| Glide        |   8.8 min (Total:  61.7 min) |  25.8 km (Total: 102.9 km) | -1250 m ( 334 m AMSL) |
| Circle       |   5.4 min (Total:  67.0 min) |   0.5 km (Total: 103.4 km) |  1243 m (1577 m AMSL) |
| Glide        |   9.7 min (Total:  76.7 min) |  29.2 km (Total: 132.6 km) | -1250 m ( 327 m AMSL) |
| Circle       |   4.1 min (Total:  80.8 min) |   0.4 km (Total: 133.0 km) |   952 m (1279 m AMSL) |
| Final Glide  |   9.8 min (Total:  90.6 min) |  29.5 km (Total: 162.5 km) | -1274 m (   5 m AMSL) |
Leaving the last thermal: required glide ratio 23.1, over the ground 23.1
```

The Circle rows move along the course too. In the headwind on the first leg each climb
takes the glider 0.5 km back, and in the tailwind on the second one it takes it forward.
The first five climbs stop at the cloud base. The last one stops as soon as the required
_glide ratio_ drops to the _glide ratio over the ground_, which is the moment to leave.

## How a flight computer does it

The model follows what LK8000 and XCSoar compute, in a much simpler form:

- A flight computer computes the wind from the drift of the circles, or gets it from an
  instrument. The example takes it as an input, constant over the whole flight.
- A glide past a turn point keeps the wind of the leg it started on, and the drift across
  the course while circling is ignored.
- Like a flight computer, the example flies the MacCready speed, faster into a headwind.
  The glider also drifts with the air while it climbs, so the wind adds the same to the
  average _speed_ at any _speed_ flown, and between thermals the _speed_ to fly shouldn't
  depend on the wind. Faster into a headwind holds on the final glide. The example sets
  the expected climb to the climb it gets in the thermals of the day, while a pilot
  usually sets it lower, and lower still on the final glide.
- The final glide arrives at the finish with no margin, while a flight computer adds a
  safety _height_ there as well.

More simplifications are listed at the top of `glide_computer.cpp`.
