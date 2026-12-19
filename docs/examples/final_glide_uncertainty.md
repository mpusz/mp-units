---
tags:
- Level - Advanced
- System - SI
- Feature - Custom Representation
- Domain - Aviation
- Domain - Metrology
---

# Final Glide Uncertainty

[Try it live on Compiler Explorer](godbolt){ .md-button }

## Overview

It is a competition day. The pilot took off in the morning with full water tanks: water
makes a glider heavier, and a heavier glider flies faster between thermals. The thermals
stayed weak, the heavy glider barely stayed up in them, and the pilot dumped part of the
water. Now the glider is 30 km from the airfield and 1200 m above it, circling in a strong
thermal. The pilot has to decide when to leave it. A glider that leaves too low has to
slow down to stretch its glide, crosses the finish below the minimum _altitude_, or lands
in a field short of it, and one that climbs higher than it needs to loses time to the
other pilots.

![The final glide](final_glide_situation.svg){style="width:90%;display:block;margin:0 auto"}

The finish is a ring of 3 km around the airfield, the smallest _radius_ the FAI rules for
gliding championships allow. The organizers set a minimum _altitude_ for crossing it, and
a glider crossing lower is penalized. Here it is 150 m above the airfield. Inside the ring
the pilot slows down, dumps the rest of the water, and joins the circuit to land.

The flight computer predicts the _altitude_ at which the glider will cross the finish
ring. It needs these inputs, and the pilot knows each of them only to some degree:

| Input                            | Estimate       | Where it comes from                                       |
|----------------------------------|----------------|-----------------------------------------------------------|
| _height_ above the airfield, $h$ | 1200 ± 15 m    | the altimeter                                             |
| _distance_ to the airfield, $D$  | 30 ± 0.01 km   | the GPS, to the center of the finish ring                 |
| error of the airspeed            | 0 ± 2 km/h     | the airspeed indicator the pilot holds the _speed_ on     |
| _climb_ in the thermal           | 600 ± 15 m     | the altimeter, over the _time_ of the climb               |
| fastest _ground speed_, $G_+$    | 117.3 ± 2 km/h | the GPS, in a circle of the thermal                       |
| slowest _ground speed_, $G_-$    | 82.7 ± 2 km/h  | the GPS, in the same circle                               |
| track at $G_+$, $\theta$         | 240 ± 5°       | the GPS, where the glider flies at the fastest            |
| course to the airfield, $\chi$   | 90 ± 0.5°      | the GPS                                                   |
| _time_ of the climb, $t$         | 2 ± 0.02 min   | the logger                                                |
| change of the wind, $\Delta W$   | 0 ± 5 km/h     | how far the wind on the way home may differ               |
| polar factor, $s$                | 1.00 ± 0.05    | how well the published polar fits this glider             |
| bug setting, $\beta$             | 90 ± 5 %       | the pilot's estimate from the insects on the leading edge |
| empty glider                     | 274 ± 1 kg     | the weighing report                                       |
| pilot and equipment              | 98 ± 2 kg      | the pilot on a scale, with the parachute and the rest     |
| water tanks, full                | 150 ± 1 L      | filled up to the filler cap                               |
| dump rate                        | 72 ± 15 L/min  | how fast the dump valves let the water out                |
| dump time                        | 58 ± 2 s       | the pilot's count while the valves were open              |

The thermal gives the _climb_ and the wind. The glider gained 600 m in two minutes, a
_climb rate_ of 5 m/s. While it circles at a steady airspeed, the GPS sees the _ground
speed_ rise and fall: 117.3 km/h with the wind and 82.7 km/h against it. The wind is half
the difference, 17.3 km/h, and it blows where the glider flies at the fastest, toward
240°. The course to the airfield is 90°, so the wind blows 30° off the nose, and the glide
meets a _headwind_ of 15 km/h. The pilot never holds the airspeed perfectly steady in a
circle, and the uncertainty of the two ground speeds covers that.

The circles also drift with the wind, but the drift is a worse measure of it. A thermal
rooted to a hot spot on the ground leans with the wind, because its air rises while the
wind carries it. The glider climbs slower than the air in the core, so staying in the core
it drifts less than the air does, and the drift gives too little wind. The ground speeds of
a circle measure the air around the glider instead, which is what flight computers such as
LK8000 use.

The wind is measured at the _altitude_ of the thermal, and the glide descends through
other _altitudes_, where it may blow differently. The change of the wind is the input that
says how sure the pilot is that the wind along the glide is the same.

The pilot opened the dump valves for 58 s. How much water they let out per minute is known
only roughly, so the water left, 80.4 L, is uncertain by about 15 L.

The bug setting is what the pilot enters in the flight computer, in percent: 100 % for a
clean wing and 90 % for a wing with a few insects on it. The flight computer divides the
_sink rate_ by it, as LK8000, an open-source flight computer, does. A setting of 90 % means
11 % more sink.

The pilot wants to cross the ring no lower than the _minimum finish altitude_, and to get
there as fast as that allows. The question this example answers is at which _altitude_ to
leave the thermal.

## The formula

The _arrival altitude_, the _altitude_ over the finish ring, is the _altitude_ at the
departure minus the _height_ lost on the way:

$$
h_\text{arrival} = h - \frac{s\,r\,w(V/r)}{\beta}\,\frac{D - R}{V - W},
\qquad W = -\frac{G_+ - G_-}{2}\cos(\theta - \chi) + \Delta W,
\qquad r = \sqrt{\frac{m}{m_0}}
$$

$w(V)$ is the _sink rate_ read from the glider's polar, $R$ is the _radius_ of the finish
ring, and $(D - R)/(V - W)$ is the _time_ the glide takes. The polar is published for one
_mass_ $m_0$, here 326 kg. The actual _mass_ $m$ is the sum of the empty glider, the pilot
with the equipment, and the water. The water is the full tanks minus the dump rate times
the dump time, counted as 1 kg per liter as LK8000 does. Every point of the polar of a
heavier glider moves along its line through the origin, by the factor $r$.

The airspeed $V$ comes from the theory of Paul MacCready, which flight computers
implement. Every meter of _height_ lost on the glide has to be climbed first, at the
_climb rate_ $M$ of the thermal. A faster glide is shorter, but loses more _height_ and so
needs a longer climb. The _speed_ that reaches the goal soonest is where the line from the
_climb rate_ marked above the _headwind_ touches the polar the glider flies. For the
quadratic polar $w(V) = a V^2 + b V + c$ at the reference _mass_, it is

$$
V = r\left(W' + \sqrt{W'^2 + \frac{c + M' + b\,W'}{a}}\right),
\qquad W' = \frac{W}{r},
\qquad M' = \frac{M\,\beta}{s\,r}
$$

The _headwind_ and the _climb rate_ are divided by the factors that turn the published
polar into the one the glider flies, so the tangent can be computed on the published
polar.

![The polar](final_glide_polar.svg){style="width:80%;display:block;margin:0 auto"}

The figure shows the polar the glider flies with the bug setting of 90 %, dry and with
full tanks, over the speeds the three published points cover at each _mass_. The two cross
at 120 km/h, the lowest _speed_ the points cover with full tanks, and above it the full
glider sinks less. At 209 km/h, the MacCready speed of the dry glider, the full one sinks
25 % less. At its own MacCready speed of 232 km/h,
the full glider sinks about as fast as the dry one at 209 km/h, but it flies 23 km/h
faster. On the 27 km glide against the 15 km/h _headwind_ it sinks for 7.5 min instead of
8.4 min, and loses about 1480 m of _height_ instead of 1660 m.

Each input stays in the unit the pilot reads it in: the airspeed and the wind in km/h, the
_distance_ in km, the _time_ of the climb in minutes, and the water in liters. The polar's
sink rates are in m/s, as a variometer shows them. The program never converts any of these
by hand. Where the units meet, the library finds a common unit, and the _arrival altitude_
comes out in meters because the function returns it in meters.

Some values need more than a unit. A _speed_ in this example has many faces. The _true
airspeed_ is how fast the glider moves through the air. The airspeed on the polar is the
_speed_ at which the published polar is read: at another _mass_, the _true airspeed_ over
the _mass scale_ $r$. The polar gives a _sink rate_, positive downwards, and the thermal a
_climb rate_, positive upwards. The _wind speed_ is how fast the air moves over the
ground, and the _headwind_ only the share of it that blows against the course. All of them
are speeds, often in the same unit, and passing one where the formula expects another is a
bug that the unit doesn't reveal. A units library that checks only the dimension, as most
do, accepts it. Here each of them is a quantity of its own, so the program can't pass one
for another, and a _wind speed_ used as the _headwind_, without the cosine that takes its
share along the course, doesn't compile without a cast. The _mass scale_, the _headwind
share_, the polar factor $s$, and the bug setting $\beta$ are all dimensionless, and each
is a quantity of its own too. The _headwind_ and the _sink rate_ the glider actually flies
are defined by them:

```mermaid
flowchart TD
    dimensionless["<b>dimensionless</b><br>[one]"]
    dimensionless -.- mass_scale
    dimensionless -.- headwind_share
    dimensionless -.- polar_sink_factor
    dimensionless -.- wing_cleanliness
    subgraph kind_mass_scale[" "]
        mass_scale["<b>mass_scale</b>"]
    end
    subgraph kind_headwind_share[" "]
        headwind_share["<b>headwind_share</b>"]
    end
    subgraph kind_polar_sink_factor[" "]
        polar_sink_factor["<b>polar_sink_factor</b>"]
    end
    subgraph kind_wing_cleanliness[" "]
        wing_cleanliness["<b>wing_cleanliness</b>"]
    end
```

```mermaid
flowchart TD
    speed["<b>speed</b><br>[m/s]"]
    speed --- true_airspeed["<b>true_airspeed</b>"]
    speed --- polar_airspeed["<b>polar_airspeed</b><br><i>(true_airspeed / mass_scale)</i>"]
    speed --- wind_speed["<b>wind_speed</b>"]
    speed --- headwind["<b>headwind</b><br><i>(wind_speed * headwind_share)</i>"]
    speed --- climb_rate["<b>climb_rate</b><br><i>(climb / duration)</i>"]
    speed --- sink_rate["<b>sink_rate</b><br><i>(descent / duration)</i>"]
    climb_rate <-. opposite .-> sink_rate
    sink_rate --- polar_sink_rate["<b>polar_sink_rate</b>"]
    sink_rate --- effective_sink_rate["<b>effective_sink_rate</b><br><i>(polar_sink_rate<br>* mass_scale<br>* polar_sink_factor<br>/ wing_cleanliness)</i>"]
```

A dotted line to a box marks a strict kind: a quantity of a kind of its own, which can't be
added to or compared with the other quantities of its parent. In the program:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:68:95"
```

So `predict_arrival` compiles only when the _sink rate_ is the _polar sink rate_ times
the _mass scale_ and the polar factor over the bug setting. Dividing by a factor that
multiplies, leaving one out, or applying one twice doesn't compile, and neither does
reading the polar at the _true airspeed_ instead of the _true airspeed_ over the _mass
scale_. A plain number doesn't become a factor implicitly, so `measure_inputs` names the
polar factor and the bug setting, and `polar_scale` names the _mass scale_. The
[Glide Computer](glide_computer.md) example degrades its _glide ratio_ with the same polar
factor and bug setting.

Why these values got quantities of their own, and the masses didn't, is the subject of
[Model Your Domain](../how_to_guides/advanced_usage/model_your_domain.md).

The polar is a quadratic through three points of the curve of an SZD-48-3 Jantar Std 3, as
the LK8000 polar files store them, in km/h and m/s. The coefficients come out in mixed
units such as (m/s)/(km/h)²:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:97:120"
```

`main` fits it to the three points, published for 326 kg:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:328:331"
```

The polar can be written out term by term or in Horner form, and the two are the same
function:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:122:136"
```

The inputs are gathered in one structure, generic in the representation type. An
_altitude_ above the airfield is a point measured from the airfield, and two such points
differ by an _altitude_. A _climb_ and a _descent_ are opposite to each other. Two points
can't be added, and a point can't be passed where a difference is expected. No calculation
needs to tell the _altitude_ now apart from any other _altitude_, so it stays a plain
_altitude_. The altitudes of the departure, of the arrival, and the _minimum finish
altitude_ each enter another step of the computation, so each has a quantity of its own,
and code turns an _altitude_ into one of them only explicitly. Most other members hold a
quantity, not only a unit: the _climb_ in the thermal is a _climb_, the _distance_ a
_distance_, the change of the wind a _headwind_, and the _time_ of the climb a _duration_.
The track and the course are bearings, points measured clockwise from the north, as in the
[Glide Computer](glide_computer.md) example; their difference is the _angle_ between them.
The masses and the water keep only their units: they enter nothing but the sum of the
masses, where nothing else could take their place. The wind, the _climb rate_, and the scale
of the polar each have a function of their own, because more than one calculation needs
them. The _radius_ of the finish ring is a constant:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:138:201"
```

The vertical quantities form a tree of their own. In the library today, `isq::height` is a
child of `isq::altitude`, so a _climb_ adds to an _altitude_ without a conversion, and
the three altitudes of the flight phases are its siblings. A _descent_ is the _depth_
below the _altitude_ where it started, so it is a child of `isq::depth`, which
counts downwards as the opposite of an _altitude_:

```mermaid
flowchart TD
    length["<b>length</b><br>[m]"]
    length --- altitude["<b>altitude</b>"]
    altitude --- height["<b>height</b>"]
    altitude --- departure_altitude["<b>departure_altitude</b>"]
    altitude --- arrival_altitude["<b>arrival_altitude</b>"]
    altitude --- minimum_finish_altitude["<b>minimum_finish_altitude</b>"]
    height --- climb["<b>climb</b>"]
    length --- depth["<b>depth</b>"]
    depth --- descent["<b>descent</b>"]
    altitude <-. opposite .-> depth
```

<!-- markdownlint-disable-next-line MD013 -->
<!-- TODO V3: `altitude` becomes a point only and `height` its difference (`differs_by`); redraw this tree then. -->

The MacCready speed is the formula above. The _climb rate_ is marked on the sink axis of the
polar the glider flies, above the speed axis, so the mark is a negative sink. The two rates
are declared [opposite](../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities),
so `to_opposite` places the climb there and negates it, while marking the _headwind_ on
the speed axis of the published polar takes a `quantity_cast`. Both put the value on its
axis: the bug setting, the polar factor, and the _mass scale_ then turn the mark into a sink
on the published polar, where it meets the constant of the polar:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:203:220"
```

The flight computer shows the _speed_, and the pilot holds it on the airspeed indicator,
so the glider flies the commanded _speed_ plus the error of the indicator. The glide ends
at the finish ring. The _sink rate_ times the _time_ of the glide is a _descent_, which
counts downwards, so the library doesn't add it to or subtract it from an _altitude_, and
the wrong sign, `glide.altitude + sink_rate(sink) * time_to_goal`, doesn't compile. The
code turns the _sink rate_ into a _climb rate_ with `to_opposite`, which negates it. The
_headwind_ carries the kinds of its factors, so it becomes a plain _speed_ only
explicitly. The _altitude_ that remains at the ring becomes the _arrival altitude_
explicitly too:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:222:242"
```

The time to goal is the climb to the _altitude_ of the departure plus the glide to the
ring:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:244:253"
```

## The estimates

Each estimate from the table is a measurement created by
[`measure()`](../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md#creating-measurements).
The correlation model is a template parameter, so the same function produces the inputs
for both models compared below. The water is a parameter as well, because the dry,
half-full, and full glides below pass different amounts of it:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:255:278"
```

The dump is three more measurements, and the water left is computed from them:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:280:289"
```

There are seventeen measurements, but no value depends on all of them. The _arrival
altitude_ depends on fifteen, all but the _climb_ and its _duration_: the _climb rate_
sets the commanded _speed_, and the _speed_ is an exact value. The time to goal depends on
ten. A tracked value needs room for the most sources any one value depends on:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:291:293"
```

With `tracked<14>` the calculation would violate a contract, and with contracts disabled it
would fold the smallest components into one (see [Choosing the model and the
capacity](../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md#choosing-the-model-and-the-capacity)).

## Two ways to propagate the uncertainty

The flight computer commands the MacCready speed computed from its estimates. The _speed_
is an exact value then, and only the error of the indicator makes the airspeed uncertain.
The first question is how high the glider would cross the finish ring if it left the
thermal now, at 1200 m.

With the default `independent` model, every operand of every operation is taken as a
separate measurement. The airspeed appears in the formula three times, twice in the polar
in either form, and the _mass_ twice, through $r$. Each appearance counts as a new,
independent measurement:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:333:346"
```

With `tracked`, each value records which measurements it depends on, so the airspeed and
the _mass_ are counted once however often they appear:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:348:359"
```

The output:

```text
independent model
  polar a·V² + b·V + c   : -353.8 ± 200.6 m
  polar (a·V + b)·V + c  : -353.8 ± 145.6 m
tracked model, at 221.7 km/h
  polar a·V² + b·V + c   : -353.8 ± 132.8 m
  polar (a·V + b)·V + c  : -353.8 ± 132.8 m
```

Leaving now, the glider would lack 354 m of _height_ to reach the finish ring at all. The
independent model gives a different uncertainty for each way of writing the same function,
and both overstate it, the first by half. `pow<2>` takes its argument as one measurement,
but the model adds the a·V² and b·V terms as if they were independent, although they
partly cancel, because b is negative. The Horner form keeps that cancellation inside
a·V + b, but still takes its two factors of V as independent, so its polar term comes out
a little too small rather than twice too large, and its result is closer. The tracked
model gives the same answer for both. A separate Monte Carlo simulation of the same inputs
agrees with it to about 1 %, and its mean arrival is 7 m lower. Both differences come from
the curvature of the formula, which a first-order propagation doesn't see.

## When to leave

The glide costs the same _height_ whatever _altitude_ it starts from, about 1554 m.
Leaving now, the glider would cross the ring 504 m below the _minimum finish altitude_, so
to cross it at that _altitude_ on average, it climbs 504 m higher. To be lower only once
in twenty glides, it climbs another expanded uncertainty of the margin, if the _arrival
altitude_ is normally distributed. Its coverage factor is that of a one-sided 95 %
interval, 1.645, which the program computes from the normal distribution. Both functions
take the margin, the _arrival altitude_ less the _minimum finish altitude_, as a _height_.
The difference of two points is an _altitude_ delta, so `main` converts it to a _height_
explicitly:

<!-- markdownlint-disable-next-line MD013 -->
<!-- TODO with quantity_spec operation guides, `arrival - finish_altitude` should yield a dedicated margin quantity that `climb_for_*_arrival` require, so that the reversed difference `finish_altitude - arrival` doesn't compile -->

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:295:322"
```

`main` asks for both altitudes and for the time to goal from the higher one. The
_altitude_ now plus the climb is a plain _altitude_, and it becomes a _departure altitude_
only explicitly, because `time_to_goal` accepts nothing else:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:361:375"
```

```text
leave at 1704 m to cross the ring at 150 m on average
leave at 1922 m to be lower at most once in twenty glides
time to goal: 10.24 ± 0.23 min
```

The expected arrival from 1704 m is the _minimum finish altitude_, so the glider would
cross the ring lower in about every other glide. The departure 1.645 · 132.8 m = 218 m
higher is at 1922 m. Climbing the 722 m from 1200 m at 5 m/s takes about 2.4 min, and the
27 km of the glide at 221.7 km/h against the 15 km/h _headwind_ take 7.8 min more. The
same Monte Carlo simulation crosses the ring lower from 1922 m in about 6 % of the glides
rather than 5 %. The _arrival altitude_ has a longer tail on the low side than a normal
distribution, and the division of the sink by the uncertain bug setting is half of the
reason. The glider drifts away from home during the extra climb, about 0.6 km, which
would add 35 m to the _climb_ and about 17 s to the time to goal. The example leaves that
out.

A glide that goes a little worse than planned doesn't have to end with a penalty. The
pilot sees it on the way and slows down. The glider then loses less _height_ per kilometer
and still crosses the ring high enough, only later. Flying at 222 km/h leaves room to slow
down, and the extra 218 m make that rarely needed. A glider that already flies at the
_speed_ of its best glide can't stretch the glide that way.

The example also assumes air that, on average, neither rises nor sinks along the glide, as
over green country, where the lift and the sink on the way roughly cancel. Over a desert,
wide areas of sink are common, and their uncertainty would be one more input. Flight
computers reduce the effect. LK8000 commands a higher _speed_ in sinking air and a lower
one in rising air, and on the final glide it can change the MacCready setting so that the
glide still ends at the safety altitude. The lift and the sink on the way then mostly
change the _time_ to the finish rather than the _altitude_ over the ring, as long as the
glider has _speed_ to give up.

## Where the uncertainty comes from

A tracked value keeps one component per input,
$\partial h_\text{arrival}/\partial x_i \cdot u(x_i)$, and `uncertainty_component` returns
the one that comes from a given measurement, in the unit of the result. The same lambda
prints the budget of the _arrival altitude_ and of the time to goal:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:377:405"
```

```text
uncertainty budget of the arrival altitude
  altitude        15.0 m    1.3 %
  distance        -0.6 m    0.0 %
  airspeed       -22.7 m    2.9 %
  climb            0.0 m    0.0 %
  fastest         -6.5 m    0.2 %
  slowest          6.5 m    0.2 %
  wind track      -5.7 m    0.2 %
  course           0.6 m    0.0 %
  climb time       0.0 m    0.0 %
  wind change    -37.6 m    8.0 %
  polar          -77.7 m   34.2 %
  bugs            86.3 m   42.2 %
  glider           2.9 m    0.0 %
  crew             5.8 m    0.2 %
  tanks            2.9 m    0.0 %
  dump rate      -42.2 m   10.1 %
  dump time       -7.0 m    0.3 %
```

A component is how much the _arrival altitude_ changes when that input is one standard
uncertainty higher than estimated. A positive component raises the arrival: a higher
_altitude_ now, a cleaner wing (a higher bug setting), or a heavier glider, which sinks
less at this _speed_. A negative one lowers it: more _headwind_, more sink than the polar
says, a faster dump, which leaves less water, or a higher airspeed than the commanded one.
The percentage is the square of the component divided by the variance of the _arrival
altitude_, so the percentages add up to 100 %.

At 222 km/h the glider sinks more than 3 m/s, so the polar factor and the bug setting,
each uncertain by about 5 %, scale a _height_ loss of more than 1500 m. Together they give
more than three quarters of the variance. The dump rate comes next, with 42.2 m, ahead of
the change of the wind. The wind measured in the circle costs little: 6.5 m from each
_ground speed_ and 5.7 m from the track, against 37.6 m from a different wind along the
glide. The _climb_ and its _duration_ don't change the arrival at all, because the
commanded _speed_ is an exact value.

```text
uncertainty budget of the time to goal
  altitude        -3.0 s    4.9 %
  distance         0.2 s    0.0 %
  airspeed        -4.5 s   11.2 %
  climb           -3.6 s    7.1 %
  fastest          2.0 s    2.1 %
  slowest         -2.0 s    2.1 %
  wind track       1.7 s    1.6 %
  course          -0.2 s    0.0 %
  climb time       1.4 s    1.1 %
  wind change     11.4 s   69.9 %
  polar            0.0 s    0.0 %
  bugs             0.0 s    0.0 %
  glider           0.0 s    0.0 %
  crew             0.0 s    0.0 %
  tanks            0.0 s    0.0 %
  dump rate        0.0 s    0.0 %
  dump time        0.0 s    0.0 %
```

The _altitude_ of the departure is fixed, so the polar, the bugs, and the masses change
how high the glider arrives, but not the _time_. The change of the wind gives more than
two thirds of the variance of the _time_. The _climb_ gives 3.6 s: a stronger thermal
brings the glider to the _altitude_ of the departure sooner. A higher altimeter reading
leaves less to climb, 3 s less for 15 m at 5 m/s.

## Dry, half full, and full

Two states of the tanks are known well. When nothing more drips out of the dump valves,
the tanks are empty, and when the water reaches the filler cap, they are full. Each _mass_
has its own MacCready speed and its own _altitude_ of the departure:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:407:424"
```

```text
water ballast
  dry       0.0 ± 0.5 L : 209 km/h, leave at 2036 m, finish in 11.2 ± 0.3 min
  half    80.4 ± 14.7 L : 222 km/h, leave at 1922 m, finish in 10.2 ± 0.2 min
  full    150.0 ± 1.0 L : 232 km/h, leave at 1827 m, finish in 9.6 ± 0.2 min
```

The water in full tanks is their capacity itself, the same measurement as in the dump, so
the dump rate and the dump time don't enter. With full tanks the glider flies 23 km/h
faster than dry, needs 209 m less _height_, and finishes 1.6 min sooner. The water
the pilot dumped to stay up in the weak thermals costs about 0.7 min now. Not knowing how
much of it is left costs _height_ too: without the dump rate, the dump time, and the
tanks, the standard uncertainty of the half-full arrival would be 126 m instead of
132.8 m, and the departure 12 m lower.

## How a flight computer does it

The model follows what LK8000 computes, in a simpler form:

- The polar is scaled with the _mass_ in the same way, and the sink is divided by the bug
  setting.
- The MacCready setting comes from the pilot, or the flight computer sets it itself on the
  final glide, and the commanded _speed_ follows it during the glide. The example measures
  the setting in the thermal and keeps the _speed_ it commands at the departure.
- The wind is split into a _headwind_ and a _crosswind component_. The example uses only
  the _headwind_: the crosswind of 8.7 km/h would change the _ground speed_ by about
  0.2 km/h.
- The _height_ the glider gains by slowing down can be added: the _kinetic energy_ above a
  _speed_ halfway between the _speeds_ of the least sink and of the best glide, counted at
  80 %. This option is off by default, and the example leaves it out, because the finish
  rule is set in _altitude_, not in _energy_. The pilot uses the _speed_ inside the ring,
  to slow down and join the circuit.
- The wind comes from the ground speeds of each circle too, but every measurement is kept
  with its _altitude_ and _time_. The wind used is the average of those within 1000 m of
  the current _altitude_ and from the last hour, weighted by how close and how recent they
  are, and it applies to the whole glide, as in the example.
- The default safety altitude for the arrival is 300 m. The example uses the _minimum finish
  altitude_ over the ring instead.

Each other difference is one more input or a different formula, and `tracked` propagates
its uncertainty the same way.
