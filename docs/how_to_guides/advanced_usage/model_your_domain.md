# Model Your Domain

A units library stops a _length_ from being passed where a _time_ is expected. A program
in a real domain also mixes up values that share a dimension: an _airspeed_ and a _wind
speed_, a _climb rate_ and a _sink rate_, two dimensionless correction factors.
**mp-units** can tell them apart, but each quantity you add for that is a decision with a
cost. This guide is about those decisions: when a value needs a quantity of its own, which
relation to give it, and what it costs. How to write the definitions is described in
[Systems of Quantities](../../users_guide/framework_basics/systems_of_quantities.md).

!!! tip "Background reading"

    Every sample on this page uses the quantities of the
    [Final Glide Uncertainty](../../examples/final_glide_uncertainty.md) example, which
    predicts at what altitude a glider crosses the finish of a competition. Its page shows
    the hierarchy of the speeds and of the dimensionless factors defined there.

## The Problem

Most units libraries check only the dimension. To them a _wind speed_ and a _headwind_
are both _speeds_, so this line compiles. The glide computed from it is wrong whenever the
wind doesn't blow straight against the course:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity<isq::speed[km / h]> wind = 17.3 * km / h;
const quantity<isq::speed[km / h]> against = wind;  // compiles, and the glide is wrong
```

The opposite extreme gives every value a quantity of its own. The formulas still compile,
because the sum of two quantities of one kind is their common quantity, but a quantity
with no bug behind it is one more definition to read and to maintain.

## The Solution

### Step 1: Name the Bug First

Introduce a quantity when you can write the wrong line that compiles today and gives a
wrong number. In the glide, the wind measured in a thermal isn't the _headwind_. It is
mostly its share along the course that slows the glider down. With `wind_speed` and
`headwind` as quantities of their own, the line from above doesn't compile, and the share
has to be written out:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity wind = wind_speed(17.3 * km / h);
// const quantity<headwind[km / h]> against = wind;  // ❌ a wind speed isn't a headwind
const quantity<headwind[km / h]> against = wind * headwind_share(-si::cos(150. * deg));
```

A plain `17.3 * km / h` is only of the kind _speed_, so it converts to any _speed_, a
_headwind_ included. The protection starts where a value first gets its quantity, here
`wind_speed`.

A library that checks only the dimension leaves such a bug to specific variable names or
to comments, and the compiler checks neither of them. A quantity of its own is checked,
but it pays off only where a mix-up gives a wrong number. The example keeps the _masses_
of the glider and the pilot in kilograms and the water in liters, converted to a _mass_
before the sum. A swap of the two _masses_ changes nothing, because only their sum is
used.

A wrong line that compiles is the reason to look for protection, but not by itself a
reason for a new quantity. Pick the cheapest tool that rejects the line: a point instead
of a delta (Step 8), a more specific child quantity with an explicit conversion (Step 3),
and only then another relation (Step 4).

### Step 2: Take the Quantity from ISO 80000, Then from the Domain

Look a quantity up before you invent one. ISO 80000-3 defines _height_ (also called
_depth_ or _altitude_), _distance_, _duration_, and _speed_, and the example uses
`isq::altitude`, `isq::height`, `isq::distance`, and `isq::duration` as they are. For what
ISO doesn't name, use the words of the domain: pilots speak of a _climb_ and a _descent_,
a _sink rate_, a _climb rate_, a _true airspeed_, and a _headwind_. A value then reads the
way an expert in the domain would say it:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity<climb_rate[m / s]> rate = climb(600. * m) / isq::duration(2. * min);
```

A _climb rate_ is a _climb_ over a _duration_, and a _sink rate_ a _descent_ over a
_duration_. A _descent_ is a child of `isq::depth`, which the library counts
downwards, as the opposite of an _altitude_, so a sink rate times a duration doesn't
convert to a climb.

A quantity invented only to satisfy the type system has a name that the domain doesn't
use, so a reader can't tell whether a value belongs to it.

### Step 3: Specialize a Quantity When Values Can Be Mixed Up

Whether a value needs a more specific quantity depends on how the code uses it. In this
example, no calculation needs to tell the _altitude_ now apart from any other _altitude_,
so it stays an `isq::altitude`. In another domain or task, it may need a quantity of its
own.

The _altitudes_ that mark a phase of the flight are a different case. The _altitude_ at
which the glider leaves the thermal, the _altitude_ at which it crosses the finish ring,
and the minimum finish _altitude_ set by the organizers are inputs to different steps of
the computation. A developer or an AI agent can pass the wrong variable to a function,
use it in a calculation in place of the right one, or fill a structure that records the
flight in the wrong order, and a variable name or a comment doesn't stop that. The example
gives each of them a child of `isq::altitude`: `departure_altitude`, `arrival_altitude`, and
`minimum_finish_altitude`. A plain _altitude_ becomes one of them only explicitly:

<!-- markdownlint-disable-next-line MD013 -->
<!-- TODO this step depends on the version of the library. With quantity_spec operation guides (V3) the result of an operation can be specified without a cast (`arrival - finish_altitude` -> margin), so the correct difference needs no conversion. The reversed difference `finish_altitude - arrival` doesn't convert to the margin implicitly, but an explicit conversion still accepts it, as today. Revisit this step, the example's margin and `climb_for_*_arrival`, and the matching TODO in docs/examples/final_glide_uncertainty.md when the guides land. -->

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
struct glide_plan {
  quantity_point<departure_altitude[m], airfield> departure;
  quantity_point<arrival_altitude[m], airfield> arrival;
};

const quantity_point<isq::altitude[m], airfield> now = airfield + 1200. * m;
const quantity gain = isq::height(722. * m);
// const quantity_point<departure_altitude[m], airfield> leave = now + gain;  // ❌
const quantity_point leave = departure_altitude(now + gain);
const quantity_point arrival = arrival_altitude(leave - isq::height(1554. * m));
// const glide_plan plan{arrival, leave};  // ❌ the altitudes are swapped
const glide_plan plan{leave, arrival};
```

The line that writes `departure_altitude(...)` states that this _altitude_ is now the
departure, a reviewer sees the statement, and from there on the compiler keeps the value
apart from its siblings in every variable, member, and parameter typed with its quantity.
The expression inside the conversion can still be wrong, for example a difference written
the wrong way round, but it sits on the line that names its result, and that line tells a
reviewer what to check. A future version of the library is planned to let a quantity
specify the result of such an operation, so that the correct expression gets its type
without a conversion. An explicit conversion will still accept a wrong expression.
The difference of two such altitudes is a delta of their common parent, `isq::altitude`, so
the arithmetic on them needs no casts.

<!-- markdownlint-disable-next-line MD013 -->
<!-- TODO in V3 `altitude` is a point only, and the difference of two altitudes is a `height`. Today the difference of two `isq::altitude` points is an `isq::altitude` delta, so the example converts the margin to its child `isq::height` explicitly (`isq::height(arrival - finish_altitude)`). Also today the difference of two points of one quantity (`departure - departure`) is a `departure_altitude` delta, which means little; with `differs_by` in V3 it becomes a `height`. Drop that conversion from the example (`main`) when V3 lands. -->

The same test applies to different physical things measured in the same unit. The _true
airspeed_ is how fast the glider moves through the air, and the _wind speed_ how fast the
air moves over the ground. Both are _speeds_ in km/h, and using one where the other
belongs gives a wrong ground speed, so the example keeps them apart as `true_airspeed`
and `wind_speed`.

### Step 4: Pick the Weakest Relation That Forbids the Bug

Each relation between two quantities allows some conversions and forbids the others. The
weakest relation is the one that forbids the fewest conversions. Pick the one that forbids
the bug of Step 1 and lets every correct line compile without a cast:

| Relation                  | In the example                                        | What it forbids implicitly                                                                                             |
|---------------------------|-------------------------------------------------------|------------------------------------------------------------------------------------------------------------------------|
| a child of a parent       | `polar_sink_rate` under `sink_rate`                   | a parent used as the child                                                                                             |
| two siblings              | `true_airspeed` and `wind_speed`                      | one used as the other, in either direction, without a `quantity_cast`                                                  |
| [opposite quantities][oq] | `climb_rate` and `sink_rate`                          | one used as the other, in either direction; `to_opposite`, the only direct conversion, negates the value               |
| a [quantity equation][qe] | `headwind`, `polar_airspeed`, `effective_sink_rate`   | a value of another named quantity computed other than by the equation; the right expression converts implicitly        |
| a strict kind                 | `mass_scale`, `headwind_share`, and the other factors | adding or comparing it with a quantity of another kind, its parent included, and a plain number becoming it implicitly |

[qe]: ../../reference/glossary.md#quantity-equation
[oq]: ../../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities

A child is used as its parent freely, unless it is a strict kind itself or an equation on
the way holds one.

The _sink rate_ the glider flies is the published one scaled by three dimensionless
factors.
Each factor is a strict kind, so the factors can't stand in for one another. From typed
values, the quantity equation of `effective_sink_rate` accepts the published _sink
rate_ scaled by all three, each once, and rejects a factor left out or applied twice:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity scale = mass_scale(1.07 * one);
const quantity factor = polar_sink_factor(1. * one);
const quantity bugs = wing_cleanliness(90. * percent);
const quantity<polar_sink_rate[m / s]> published = 1.2 * m / s;

const quantity<effective_sink_rate[m / s]> sink = factor * scale * published / bugs;
// const quantity<effective_sink_rate[m / s]> clean = factor * scale * published;  // ❌ a factor left out
// const quantity<effective_sink_rate[m / s]> heavy = factor * scale * scale * published / bugs;  // ❌ one applied twice
// const quantity sum = scale + bugs;  // ❌ two different factors
// const quantity<mass_scale[one]> plain = 1.07 * one;  // ❌ a plain number isn't a mass scale
```

### Step 5: Define the Derived Quantity from the Primary One

Define the quantity that depends on the polar in terms of the one that doesn't. A _true
airspeed_ exists without any polar. The _airspeed on the polar_ exists only relative to a
polar that was published for one _mass_ and one air density, and the example ignores the
density. So the equation defines the second from the first: `polar_airspeed` is
`true_airspeed / mass_scale`. Once defined, the equation
converts both ways. The scale times an _airspeed on the polar_ converts to a _true
airspeed_ implicitly, and leaving the scale out of a typed _airspeed_ doesn't compile in
either direction:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity scale = mass_scale(1.07 * one);
const quantity<true_airspeed[km / h]> airspeed = 150. * km / h;

const quantity<polar_airspeed[km / h]> on_polar = airspeed / scale;
const quantity<true_airspeed[km / h]> back = scale * on_polar;
// const quantity<polar_airspeed[km / h]> unscaled = airspeed;  // ❌ the scale left out
// const quantity<true_airspeed[km / h]> forgotten = on_polar;  // ❌ the scale left out
```

### Step 6: Treat a Cast as a Statement of Physics

`quantity_cast` checks more than the dimension, but it doesn't check where the value came
from, so it accepts wrong values too:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity scale = mass_scale(1.07 * one);
const quantity wind = wind_speed(17.3 * km / h);
const quantity against = headwind(15. * km / h);

// const quantity<polar_airspeed[km / h]> mark = against / scale;  // ❌ a headwind isn't an airspeed
// The MacCready tangent is drawn on the published polar, so the headwind is marked on its
// speed axis, divided by the mass scale.
const quantity<polar_airspeed[km / h]> mark = quantity_cast<true_airspeed>(against) / scale;
const quantity<polar_airspeed[km / h]> no_share = quantity_cast<true_airspeed>(wind) / scale;  // compiles, wrong
```

The cast takes only the _headwind_, so the implicit conversion still checks the division
by the _mass scale_. A cast of the whole `against / scale` would also accept the
_headwind_ divided by the scale twice.

The MacCready speed is found by marking the _headwind_ on the speed axis of the polar,
so the example needs this cast, and the comment above it says why the _headwind_ may stand
there. Give every cast in your code such a comment. A quantity for "a headwind on the
polar" wouldn't add protection here. The value is used only in the function that casts
it, so the type would guard nothing after the cast.

A `quantity_cast` marks a change of what the value is. In `example/include/geographic.h`,
the distance between two GPS positions is
`quantity_cast<isq::distance>((earth_radius * central_angle).in(earth_radius.unit))`,
because a radius times an angle becomes a distance along the sphere. The cast of the
example is of the same kind. A _headwind_ becomes a mark on the speed axis of the
published polar. A climb also becomes a mark, a negative sink on the sink axis. A cast
would keep the sign while the meaning flips. `to_opposite` negates it. A cast written only
to silence a type mismatch points to an error in the model.

### Step 7: Count the Conversions

A quantity costs one line to define and a few to test, plus every explicit conversion and
cast it forces on the code that uses it. `polar_airspeed` forces none, as the division by
the _mass scale_ converts to it implicitly, and in return a _true airspeed_ can't be passed
to a function that reads the polar:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
// snippet-setup: const glide_polar polar{};
const quantity scale = mass_scale(1.07 * one);
const quantity<true_airspeed[km / h]> airspeed = 150. * km / h;

const quantity sink = sink_rate_horner<double>(polar, airspeed / scale);
// const quantity wrong = sink_rate_horner<double>(polar, airspeed);  // ❌ the scale left out
```

When a new quantity forces explicit conversions or casts in many places, the boundary of
the model is probably in the wrong place. Check whether the values on the two sides of
those conversions are really different quantities.

### Step 8: Use Points for Values Measured from an Arbitrary Origin

An _altitude_ depends on where its zero is, which may be the airfield, the mean sea level,
or any other reference, and a climb or a loss of _height_ doesn't. So the _altitudes_ are
points measured from an origin, `airfield` in the example, and the climbs, the losses, and
the margins are deltas. Two points can't be added, and a point can't be passed where a
delta is expected:

<!-- markdownlint-disable-next-line MD013 -->
<!-- TODO absolute quantities (V3, P4185) are the abstraction for values measured from a natural zero (airspeed, sink rate, mass): they keep the multiplication (a·V²) that points forbid. Add the three abstractions (absolute, delta, point) and when to use which once they ship. -->

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity_point<isq::altitude[m], airfield> now = airfield + 1200. * m;
const quantity_point<minimum_finish_altitude[m], airfield> finish_altitude = airfield + 150. * m;

const quantity margin = now - finish_altitude;
// const quantity_point sum = now + finish_altitude;       // ❌ two points can't be added
// const quantity gain = climb_for_expected_arrival(now);  // ❌ a point where a delta is expected
```

### Step 9: Give Every Quantity a Negative Test

A quantity introduced against a potential bug needs a test that the bug still doesn't
compile. Positive tests can't tell whether the protection is still there. They check
that the correct lines compile and say nothing about the wrong one. A `static_assert`
next to the definitions checks both:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
static_assert(!utility::implicitly_convertible(wind_speed, headwind));
static_assert(utility::implicitly_convertible(wind_speed * headwind_share, headwind));
static_assert(!utility::implicitly_convertible(true_airspeed, polar_airspeed));
static_assert(utility::implicitly_convertible(true_airspeed / mass_scale, polar_airspeed));
static_assert(!utility::implicitly_convertible(isq::altitude, departure_altitude));
static_assert(!utility::implicitly_convertible(arrival_altitude, departure_altitude));
```

## How It Works

Most checks on this page are conversions that the library refuses to make implicitly. The
rest are operations it doesn't define, such as adding two points or two quantities of
different kinds. For two quantities of one dimension, the position in the hierarchy
decides:

| From → to                                               | Conversion                                                   |
|---------------------------------------------------------|--------------------------------------------------------------|
| a child to its parent                                   | implicit                                                     |
| a child whose equation holds a strict kind, to its parent   | explicit: `sink_rate(sink)`                                  |
| a parent to its child                                   | explicit: `polar_sink_rate(sink_rate(sink))`                 |
| one sibling to another                                  | directly, only with a `quantity_cast`                        |
| one opposite to another                                 | directly, only with `to_opposite<sink_rate>(rate)`, negated  |
| a strict kind to its parent                                 | explicit: `dimensionless(scale)`                             |
| a strict kind to another kind                               | never directly, not even with a cast                         |

An expression converts implicitly to a quantity whose own quantity equation it matches.
That is why `wind * headwind_share(...)` becomes a `headwind` and `scale * on_polar` a
`true_airspeed`. The library expands the named quantities on both sides into their
equations and compares the factors. A factor left out of a value of a named quantity, or
applied twice, gives an expression of another quantity, and no implicit conversion leads
from it to the target. A strict kind is a kind of its own and doesn't simplify away, so the
factors stay in the type until a matching equation converts them. The full rules are in
[Quantity Specification Conversions](../../users_guide/advanced_topics/quantity_spec_conversions.md).

## See Also

<!-- markdownlint-disable MD013 -->
- [Final Glide Uncertainty](../../examples/final_glide_uncertainty.md) - the example whose quantities every sample uses
- [Systems of Quantities](../../users_guide/framework_basics/systems_of_quantities.md) - how to define a quantity, its place in a hierarchy, and a [`strict_kind`](../../users_guide/framework_basics/systems_of_quantities.md#strict-kinds)
- [Quantity Specification Conversions](../../users_guide/advanced_topics/quantity_spec_conversions.md) - the complete conversion rules
- [The Affine Space](../../users_guide/framework_basics/the_affine_space.md) - points, deltas, and point origins
- [Workshop: Custom Quantity Specifications](../../workshops/extensions/custom_quantity_specifications.md) - the same decisions, practiced on an elevator
- [Workshop: Preventing Confusion with Distinct Kinds](../../workshops/extensions/distinct_quantity_kinds.md) - `strict_kind` in hydraulic engineering
<!-- markdownlint-enable MD013 -->
