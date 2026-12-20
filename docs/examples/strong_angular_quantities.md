---
tags:
- Level - Intermediate
- System - ISQ
- System - SI
- System - Strong Angular
- Feature - Quantity Concepts
- Feature - Unit Conversions
- Domain - Mechanics
---

# Strong Angular Quantities: Tightening a Wheel Nut

[Try it live on Compiler Explorer](godbolt){ .md-button }

The wheel of a car is back on, and the handbook says to tighten its nuts to 120 N m. The
torque wrench is 40 cm long from the nut to the middle of its grip. The program computes
how hard the hand has to push on the grip when it can't push at right angles to the handle,
and how much _work_ the last turn of the nut takes.

In the SI, the newton meter of the _torque_ and the joule of the _work_ are the same unit,
even though _torque_ and _energy_ are different quantities. This example uses `isq_angle`,
a system of quantities in which an _angle_ has a dimension of its own and the unit of
_torque_ is N m/rad. The program keeps _torque_ and _energy_ apart, and the _work_ done by
a _torque_ turning through an _angle_ comes out in joules without a cast.

## Torque on a wrench

A _force_ on the handle turns the nut only with its part at right angles to the handle.
When the hand pushes at an _angle_ θ to the handle, that part is F sin θ, and the _torque_
is the lever arm times it, in the SI τ = r F sin θ. At right angles, the 120 N m from the
handbook takes 300 N on a 40 cm lever arm. At 70° to the handle, it takes about 6% more.

<!-- markdownlint-disable-next-line MD013 -->
![A torque wrench on a wheel nut](strong_angular_quantities_lever.svg){style="width:85%;display:block;margin:0 auto"}

Once the nut is snug, the _torque_ grows in proportion to how far the nut turns. The stud
stretches like a stiff spring, and the threads pull it out further with each degree. The
stud and the parts it clamps stretch and compress by an eighth of a millimeter or so, and
a thread pitch of 1.5 mm makes that a turn of about 30°. While the _torque_ grows from
about zero at snug to 120 N m, the hand does _work_. A constant _torque_ turning through an
_angle_ φ does the _work_ W = τ φ, and a _torque_ that grows linearly from zero does half
of it. Most of that _work_ is lost to friction under the nut and in the threads.
According to [Bolt Science](https://www.boltscience.com/pages/tighten.htm), friction
usually takes 85 to 95 percent of the applied _torque_, so only the remaining 5 to 15
percent of the _work_, about a tenth, stretches the stud.

## Torque or energy?

ISO 80000-4 (item 4-12.2) gives _torque_ the unit N m. The joule is a newton meter too,
but the [SI Brochure](../reference/bibliography.md#SIBrochure) (section 2.3.4) says that
the joule is never used for expressing _torque_. It describes _torque_ as the cross
product of a _position vector_ and a _force_, which gives the newton meter. _Torque_ can
also be read as _energy_ per _angle_, which suggests the joule per radian. For the joule
per radian to differ from the joule, the radian needs a dimension of its own. The SI
treats the radian as the number one instead.

`isq_angle` makes the radian the unit of a base quantity, _angle_ (see
[Strong Angular System](../users_guide/systems/strong_angular_system.md)). An _angle_ is
then no longer the ratio of the _arc length_ to the _radius_, which has no dimension. The
equation θ = s / r needs a constant that turns that ratio into an _angle_:

$$\theta = \theta_\text{C} \, \frac{s}{r}, \qquad \theta_\text{C} = 1\ \text{rad}$$

The constant $\theta_\text{C}$ is the _angle_ of one radian.
[Quincey](../reference/bibliography.md#Quincey) calls it the Cotes angle, after Roger
Cotes, who seems to have been the first to see this _angle_ as a natural unit, in work
published after his death, in 1722. The library calls it
`isq_angle::cotes_angle`. It stands for exactly 1 rad, so multiplying by it changes the
unit and the dimension of a result and leaves the number as it is.

A _force_ at the grip moves its point of application along an arc. When the wrench turns
through φ, the arc is $s = r \varphi / \theta_\text{C}$, and the _work_ is the _force_
along the arc times its _length_, $W = F \sin\theta \cdot r \varphi / \theta_\text{C}$.
For W = τ φ to hold, the _torque_ has to be

$$\tau = \frac{r F \sin\theta}{\theta_\text{C}}$$

which is r F sin θ in N m divided by 1 rad, a _torque_ in N m/rad. `isq_angle` defines
_moment of force_ as **r** × **F** / $\theta_\text{C}$, with _torque_ as its scalar
component, so its unit is the joule per radian.

## The program

The _force_ on the handle is the formula for τ above solved for F. The function takes a
_torque_, a _position vector_ from the nut to the grip, and an _angle_. An _energy_ passed
for the _torque_ doesn't compile:

```cpp title="strong_angular_quantities.cpp" linenums="43"
--8<-- "example/strong_angular_quantities.cpp:43:49"
```

`angular::sin` takes an _angle_ and returns a dimensionless quantity. The function
multiplies by the Cotes angle where the formula divides by it,
F = τ $\theta_\text{C}$ / (r sin θ), and the result converts to `isq_angle::force` in N.

The `using`-declarations of `deg` and `rad` inside `main` hide the ones from
`si::unit_symbols`, which are dimensionless, and bring in the `angular` units with the
dimension of an _angle_:

```cpp title="strong_angular_quantities.cpp" linenums="53"
--8<-- "example/strong_angular_quantities.cpp:53:66"
```

The 120 N m from the handbook is 120 N m/rad here, because $\theta_\text{C}$ is 1 rad.
The library prints the newton meter as `m N`:

```text
Tightening to 120 m N/rad with a 40 cm lever arm takes
  300 N at 90° to the handle
  319.253 N at 70° to the handle
```

The _work_ of the last 30° is half of the final _torque_ times the _rotational
displacement_ of the nut, the _angle_ φ it turns through:

```cpp title="strong_angular_quantities.cpp" linenums="68"
--8<-- "example/strong_angular_quantities.cpp:68:72"
```

```text
Turning the nut 30° from snug takes 31.4159 J of work
```

The product of a _torque_ in N m/rad and an _angle_ in degrees has the dimension of
_energy_. The degrees convert to radians and cancel the radian of the _torque_, which
leaves a newton meter, a joule. A _torque_ times a _rotational displacement_ reduces to a
_force_ times a _length_, the defining equation of _work_, so the product converts to
`isq::work` without a cast.

## Torque and energy stay apart

A _torque_ doesn't convert to a _work_, and N m/rad doesn't convert to J:

```cpp
// snippet-template: systems
using mp_units::angular::unit_symbols::rad;

const quantity torque = isq_angle::torque(120. * N * m / rad);
// const quantity<isq::work[J]> work = torque;    // ❌ different dimensions
// const quantity energy = torque.in(J);          // ❌ N m/rad isn't J
```

In the plain `isq`, the dimensions match, but _torque_ and _work_ are different kinds,
so the first line doesn't compile there either. The units are the same, so
`isq::torque(120. * N * m)` converts to J and prints as 120 J. W = τ φ needs a conversion
written by hand because the _angle_ has a kind of its own and the _torque_ has no _angle_
in it:
`isq::work((torque * turn).in(J))`. The
[Strong Angular System](../users_guide/systems/strong_angular_system.md#rotational-mechanics-in-isq-and-in-isq_angle)
chapter shows the same for _power_ and _kinetic energy_.
