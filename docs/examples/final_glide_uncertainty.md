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

It is late afternoon and the thermals are getting weaker. A glider pilot 30 km from home
is climbing in a thermal 1200 m above the airfield and has to decide whether to leave for
home now or to climb higher first. A glider that leaves too early and runs out of height a
few kilometers short lands in a field.

![The final glide](final_glide_situation.svg){style="width:90%;display:block;margin:0 auto"}

The flight computer predicts the height at which the glider will arrive over the airfield.
It needs these inputs, and the pilot knows each of them only to some degree:

| Input                          | Estimate      | Where it comes from                                       |
|--------------------------------|---------------|-----------------------------------------------------------|
| height above the airfield, $h$ | 1200 ± 15 m   | the altimeter                                             |
| distance to the airfield, $D$  | 30 ± 0.01 km  | the GPS                                                   |
| true airspeed, $V$             | 130 ± 2 km/h  | the airspeed indicator, converted by the flight computer  |
| drift in the thermal, $d$      | 1500 ± 20 m   | the GPS, away from home, since entering the thermal       |
| time of the climb, $t$         | 6 ± 0.02 min  | the logger, since entering the thermal                    |
| change of the wind, $\Delta W$ | 0 ± 5 km/h    | how far the wind on the way home may differ               |
| polar factor, $s$              | 1.00 ± 0.05   | how well the published polar fits this glider             |
| bug setting, $\beta$           | 90 ± 5 %      | the pilot's estimate from the insects on the leading edge |
| empty glider                   | 262 ± 1 kg    | the weighing report                                       |
| pilot and equipment            | 98 ± 2 kg     | the pilot on a scale, with the parachute and the rest     |
| water tanks, full              | 140 ± 1 L     | filled up to the filler cap                               |
| dump rate                      | 72 ± 15 L/min | how fast the dump valves let the water out                |
| dump time                      | 58 ± 2 s      | the pilot's count while the valves were open              |

The wind is estimated from the drift of the thermal. While the glider circles, the thermal
and the glider drift with the wind, and the GPS sees the circles move. 1500 m away from
home in six minutes is a headwind of 15 km/h. Whether the same wind blows on
the way home is not known. The change of the wind is the input that says how sure the
pilot is that the wind stays the same.

The water comes from a dump. The pilot took off with full tanks, which makes the glider
faster between thermals. When the thermals got weaker, the pilot opened the dump valves
for 58 s. How much water they let out per minute is known only roughly, so the water left,
70.4 L, is uncertain by about 15 L.

The bug setting is what the pilot enters in the flight computer, in percent: 100 % for a
clean wing and 90 % for a wing with a few insects on it. The flight computer divides the
sink rate by it, as LK8000, an open-source flight computer, does. A setting of 90 % means
11 % more sink.

The pilot wants at least 150 m of height to spare over the airfield. The question this
example answers is how likely that is.

## The formula

The arrival height is the height now minus the height lost on the way:

$$h_\text{arrival} = h - \frac{s\,r\,w(V/r)}{\beta}\,\frac{D}{V - W},
\qquad W = \frac{d}{t} + \Delta W,
\qquad r = \sqrt{\frac{m}{m_0}}$$

$w(V)$ is the sink rate read from the glider's polar, and $D/(V - W)$ is the time the glide
takes. The polar is published for one mass $m_0$, here 400 kg. The actual mass $m$ is the
sum of the empty glider, the pilot with the equipment, and the water. The water is the full
tanks minus the dump rate times the dump time, counted as 1 kg per liter as flight
computers do. A heavier glider sinks faster at a low speed and slower at a high one, and
every point of the polar moves along its line through the origin, by the factor $r$.

![The polar](final_glide_polar.svg){style="width:80%;display:block;margin:0 auto"}

Each input stays in the unit the pilot reads it in: the airspeed and the wind in km/h, the
distance in km, the time of the climb in minutes, and the water in liters. The polar's sink
rates are in m/s, as a variometer shows them. The program never converts any of these by
hand, and it doesn't choose a unit for any intermediate result either. Where the units
meet, the library finds a common unit, and the arrival height comes out in meters because
the function returns it in meters.

Some values need more than a unit. The airspeed is a true airspeed and the polar
gives a sink rate: both are speeds, but the program can't pass one for the other. The polar
factor $s$ and the bug setting $\beta$ are both dimensionless, and each is a quantity of its
own. The sink rate the glider actually flies is defined by them:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:64:76"
```

So `arrival_height` compiles only when the sink rate is the polar sink rate times the polar
factor over the bug setting. Swapping the two factors, leaving one out, or applying one twice
doesn't compile. A plain number doesn't become a factor implicitly, so `measure_inputs` names
both. The [Glide Computer](glide_computer.md) example degrades its glide ratio with the same
two factors.

The polar is a quadratic through three points of the manufacturer's curve. The points are
given as the manufacturer publishes them, in km/h and m/s. The coefficients come out in
mixed units such as (m/s)/(km/h)²:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:78:101"
```

`main` fits it to three points, published for 400 kg:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:195:197"
```

The polar can be written out term by term or in Horner form, and the two are the same
function:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:103:117"
```

The inputs are gathered in one structure, and the formula is written once, generic in the
representation type. The sink rate times the time of the glide is a height. The sink rate
the glider flies carries the kinds of its two factors, so it becomes a plain sink rate, and
the product a height, only explicitly:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:119:155"
```

## The estimates

Each estimate from the table is a measurement created by
[`measure()`](../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md#creating-measurements).
The correlation model is a template parameter, so the same function produces the inputs for
both models compared below. The water is a parameter as well, because how well it is known
depends on the flight:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:157:175"
```

The dump is three more measurements, and the water left is computed from them:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:177:189"
```

There are thirteen measurements, and the arrival height depends on all of them, so a
tracked value needs room for thirteen sources. With `tracked<12>` the calculation would
violate a contract, and with contracts disabled it would fold the smallest components into
one (see
[Choosing the model and the capacity](../how_to_guides/advanced_usage/working_with_measurement_uncertainty.md#choosing-the-model-and-the-capacity)).

## Two ways to propagate the uncertainty

With the default `independent` model, every operand of every operation is taken as a
separate measurement. The airspeed appears in the formula three or four times. Two or
three of these are in the polar, depending on how the polar is written. The mass appears
twice, through $r$. Each appearance counts as a new, independent measurement:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:199:209"
```

With `tracked`, each value records which measurements it depends on, so the airspeed and the
mass are counted once however often they appear:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:211:219"
```

The output:

```text
independent model
  polar a·V·V + b·V + c  : 196.1 ± 147.7 m
  polar (a·V + b)·V + c  : 196.1 ± 111.3 m
tracked model
  polar a·V·V + b·V + c  : 196.1 ± 90.8 m
  polar (a·V + b)·V + c  : 196.1 ± 90.8 m
```

The independent model gives a different answer for each way of writing the same function,
and both overstate the uncertainty, the first by more than half. The tracked model gives
the same answer for both. A Monte Carlo simulation of the same inputs agrees with it to
within 2 %, and its mean arrival is a few meters lower. Both differences come from the
curvature of the formula, which a first-order propagation does not see.

## Is 1200 m enough?

If the arrival height is normally distributed, its standard uncertainty gives the
probability of arriving with less than 150 m to spare:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:221:227"
```

```text
P(arrival < 150 m) = 31 %
```

The expected arrival, 196.1 m, is 46 m above the margin, and its standard uncertainty is
90.8 m. The pilot misses the margin about once in three glides like this one. To miss it
only once in twenty, the expected arrival has to be 1.645 standard uncertainties above the
margin, at 150 m + 1.645 · 90.8 m = 299 m. That is 103 m higher than predicted, so the pilot
has to climb at least another 103 m. The thermal drifts away from home during that climb,
so the extra climb has to cover the height lost on the extra distance too.

## Where the uncertainty comes from

A tracked value keeps one component per input,
$\partial h_\text{arrival}/\partial x_i \cdot u(x_i)$, and `uncertainty_component` returns
the one that comes from a given measurement, in the unit of the result:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:229:248"
```

```text
uncertainty budget of the arrival height
  height          15.0 m    2.7 %
  distance        -0.3 m    0.0 %
  airspeed       -13.4 m    2.2 %
  drift           -1.7 m    0.0 %
  climb time       0.4 m    0.0 %
  wind change    -43.6 m   23.1 %
  polar          -50.2 m   30.6 %
  bugs            55.8 m   37.7 %
  glider           1.2 m    0.0 %
  crew             2.3 m    0.1 %
  tanks            1.2 m    0.0 %
  dump rate      -16.9 m    3.5 %
  dump time       -2.8 m    0.1 %
```

A component is how much the arrival height changes when that input is one standard
uncertainty higher than estimated. A positive component raises the arrival: more height,
a cleaner wing (a higher bug setting), or a heavier glider, which sinks less at this speed.
A negative one lowers it: more headwind, more sink than the polar says, or a faster dump,
which leaves less water. The percentage is the square of the component divided by the
variance of the arrival height, so the percentages add up to 100 %.

The altimeter, the GPS, and the weighing of the glider and the pilot hardly matter. The
drift and the time of the climb are measured well too, with components of 1.7 m and 0.4 m.
What matters is whether the wind on the way home is the same. More than nine
tenths of the variance come from the change of the wind, the polar, and the insects. The
change of the wind, an assumed input, contributes more than all the instrument readings
together.

## What the water estimate costs

The water is the least certain of the masses, 70.4 ± 14.7 L. Its uncertainty comes almost
entirely from the dump rate. In the budget, the dump rate contributes 16.9 m, the dump
time 2.8 m, and the tanks 1.2 m. The same glide with the water known exactly shows what a
perfect estimate would buy:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:250:259"
```

```text
what the water estimate costs
  70.4 ± 14.7 L    : 196.1 ± 90.8 m
  exactly 70.4 L   : 196.1 ± 89.2 m
```

Knowing the water exactly would reduce the uncertainty from 90.8 m to 89.2 m, by 1.6 m.
The dump rate contributes 16.9 m, against 43.6 m from the change of the wind.

## Dry and full tanks

Two states of the tanks are known well. When nothing more drips out of the dump valves, the
tanks are empty, and when the water reaches the filler cap, they are full. The same glide
flown dry, half full, and full:

```cpp title="final_glide_uncertainty.cpp"
--8<-- "example/final_glide_uncertainty.cpp:261:271"
```

```text
water ballast
  dry       0.0 ± 0.5 L : 89.3 ± 99.2 m
  half    70.4 ± 14.7 L : 196.1 ± 90.8 m
  full    140.0 ± 1.0 L : 259.2 ± 83.2 m
```

The full tanks are the same measurement as the full tanks in the dump calculation, so the
glide with full tanks needs no dump rate and no dump time. At 130 km/h the full glider
arrives 170 m higher than the dry one. Its uncertainty is smaller too, because the heavier
glider sinks less at this speed. The uncertain factors $s$ and $\beta$ scale a smaller
height loss. The comparison keeps the airspeed at 130 km/h, while a pilot would fly a
heavier glider faster.

## How a flight computer does it

The model follows what LK8000 computes, in a simpler form:

- LK8000 scales the polar with the mass in the same way, and divides the sink by the bug
  setting.
- LK8000 doesn't assume a fixed speed. It computes the glide at the MacCready speed for the
  wind, faster into a headwind than in still air.
- LK8000 splits the wind into a headwind and a crosswind component, and adds the height the
  glider can gain by slowing down. The example has neither.
- LK8000 computes the wind from the ground speed while circling, not from the drift.
- LK8000's default safety margin is 300 m, and the example uses 150 m, a margin the pilot
  chose.

Each other difference is one more input or a different formula, and `tracked` propagates
its uncertainty the same way.
