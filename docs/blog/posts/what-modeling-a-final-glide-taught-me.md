---
date: 2027-01-07
authors:
 - mpusz
categories:
 - Best Practices
comments: true
---

# What modeling a final glide taught me and an AI

Every glider pilot knows the question: when do I leave this thermal and fly home? Our
[Final Glide Uncertainty](../../examples/final_glide_uncertainty.md) example answers it
with a flight computer's formula and the uncertainty of every input. An AI assistant that
works in the **mp-units** repository every day wrote its code, and I reviewed it. The
library had almost all the tools from the start. Deciding which values deserve a quantity
of their own, and which don't, took several rounds, and most of those rounds were modeling
decisions.

<!-- more -->

## Where we started

The first version stored every input with a unit and nothing more:

```cpp
// snippet-template: none (historical: the first version of the example, bf6a83d35b4)
template<typename Rep>
struct final_glide {
  quantity<m, Rep> height;            // above the airfield
  quantity<km, Rep> distance;         // to the airfield
  quantity<km / h, Rep> airspeed;     // the speed flown
  quantity<m, Rep> drift;             // of the circles in the thermal, away from home
  quantity<min, Rep> climb_time;      // since entering the thermal
  quantity<km / h, Rep> wind_change;  // between the thermal and the glide
  quantity<one, Rep> polar_scale;     // how well the published polar matches this glider
  quantity<percent, Rep> bugs;        // the setting of the flight computer, 100 % for a clean wing
  quantity<kg, Rep> empty_mass;       // from the weighing report
  quantity<kg, Rep> crew_mass;        // the pilot with the parachute and everything else on board
  quantity<L, Rep> water_ballast;     // in the wing tanks
};
```

The units were checked, and no conversion was written by hand. But look at what the
compiler would also have accepted:

```cpp
// snippet-template: none (historical: the first version of the example, bf6a83d35b4)
const quantity headwind = glide.drift / glide.climb_time + glide.wind_change;     // the code
const quantity headwind = glide.distance / glide.climb_time + glide.wind_change;  // the wrong length
```

Both lines are a _length_ over a _time_. The second one divides the 30 km to the airfield
by the 6 minutes of the climb and flies home against a _headwind_ of 300 km/h. Nobody
wrote that line, but nothing stopped anybody from writing it. The same was true for
reading the polar at the _true airspeed_ instead of at the _airspeed_ scaled for the
_mass_ of the glider, for multiplying the _sink rate_ by the _mass scale_ twice, and for
a few more mistakes. A library that checks only units, or only dimensions, can't help
with any of them, and that is what most units libraries check. A few add kinds, for
example so that a _frequency_ and an _activity_ can't be mixed, and stop there: such a
kind is a flat tag, which doesn't survive a multiplication. Others have only started to
experiment with hierarchies of quantities, which **mp-units** has shipped since version
2.0 in 2023. Among the production-ready C++ libraries, only **mp-units** builds
hierarchies of quantities with quantity equations, which our
[comparison of safety levels](understanding-safety-levels.md#level-5-quantity-safety)
calls quantity safety.

## Giving values their quantities

**mp-units** can tell such values apart, but only if somebody decides which quantities
the domain has. Today the whole model is seventeen quantity definitions:

```cpp
inline constexpr struct true_airspeed : quantity_spec<isq::speed> {} true_airspeed;
inline constexpr struct climb : quantity_spec<isq::height, possibly_negative> {} climb;
inline constexpr struct descent : quantity_spec<isq::depth> {} descent;
inline constexpr struct sink_rate :  // positive downwards
  quantity_spec<isq::speed, descent / isq::duration, possibly_negative> {} sink_rate;
inline constexpr struct climb_rate :  // positive upwards
  quantity_spec<isq::speed, climb / isq::duration, possibly_negative, opposite_of<sink_rate>> {} climb_rate;
inline constexpr struct wind_speed : quantity_spec<isq::speed> {} wind_speed;
inline constexpr struct headwind_share : quantity_spec<dimensionless, strict_kind> {} headwind_share;
inline constexpr struct headwind : quantity_spec<isq::speed, wind_speed * headwind_share> {} headwind;
inline constexpr struct mass_scale : quantity_spec<dimensionless, strict_kind> {} mass_scale;
inline constexpr struct polar_airspeed : quantity_spec<isq::speed, true_airspeed / mass_scale> {} polar_airspeed;
inline constexpr struct polar_sink_rate : quantity_spec<sink_rate> {} polar_sink_rate;
inline constexpr struct polar_sink_factor : quantity_spec<dimensionless, strict_kind> {} polar_sink_factor;
inline constexpr struct wing_cleanliness : quantity_spec<dimensionless, strict_kind> {} wing_cleanliness;
inline constexpr struct effective_sink_rate :
  quantity_spec<sink_rate, polar_sink_rate * mass_scale * polar_sink_factor / wing_cleanliness> {} effective_sink_rate;

inline constexpr struct departure_altitude : quantity_spec<isq::altitude> {} departure_altitude;            // where the glider leaves the thermal
inline constexpr struct arrival_altitude : quantity_spec<isq::altitude> {} arrival_altitude;                // where the glide crosses the ring
inline constexpr struct minimum_finish_altitude : quantity_spec<isq::altitude> {} minimum_finish_altitude;  // set by the organizers
```

Some decisions were clear once I asked about them. The polar factor and the bug setting
are dimensionless, and mixing them up gives a wrong number, so each became a strict kind,
and the _sink rate_ the glider really flies became a quantity defined by them. The first
typed version found a real error at once. The _speed_ over the ground had been typed as a
_true airspeed_, and an _airspeed_ less a _headwind_ isn't one. The compiler refused it,
and the numbers didn't change.

Other decisions went back and forth:

- **Too many types.** At one point the water ballast became an `isq::volume` instead of
  plain liters. It made the type longer and caught nothing, because the water only enters
  the sum of the _masses_, where nothing else could take its place. Such a type prevents
  no mistake and only gives an illusion of safety, so the _masses_ and the water stayed
  plain units.
- **Too few types.** The scale of the polar for the actual _mass_ stayed a plain
  `quantity<one>` for a while, on the assistant's recommendation. It argued that a
  _true airspeed_ divided by a typed `mass_scale` isn't a _true airspeed_ any more, so
  every place that divides by it would need a cast or an extra equation. That is the
  reason to give the result a quantity of its own, `polar_airspeed`, defined as
  `true_airspeed / mass_scale`, because the division then converts to it implicitly. The
  extra equation costs one line. In exchange, reading the polar at the _true airspeed_,
  forgetting the scale, or applying it twice doesn't compile any more without a cast.
- **The direction of an equation.** Is the _true airspeed_ the polar's _airspeed_ times
  the scale, or the polar's _airspeed_ the _true airspeed_ over it? The _true airspeed_
  exists without any polar, so it is the primary one. With the equation written that way,
  multiplying the scale back converts to a _true airspeed_ implicitly, and an explicit
  conversion could be removed from the code.

How a value is measured decides its quantity too. The drift of the glider away from home
during the climb gave a value along the course, which the first version used as the
_headwind_. The example now measures the wind the way flight computers such as LK8000 do,
from the fastest and the slowest _ground speed_ in a circle, which gives the _speed_ and
the direction of the wind. The glide meets only the part of the wind that blows against
the course, so the _wind speed_ and the _headwind_ became two quantities.

## A cast says what a value becomes

The example has one `quantity_cast`, and it states that a value changes what it is. The
MacCready speed is found by drawing a tangent to the published polar, so the _headwind_
becomes a mark on the polar's speed axis. The geographic helpers of our examples do the
same when a _radius_ times a central angle becomes a _distance_ along the sphere. A cast
written only to silence a type mismatch is a different thing, and it points to an error in
the model.

The tangent also starts from the _climb rate_ of the glider in the thermal, as a negative
sink on the sink axis of the polar the glider flies. The first version used a second cast
for it and got the sign wrong. It cast the _climb rate_ to a _sink rate_ as it was, so the
type claimed that the glider sinks at 5 m/s. The numbers were right, because the formula
still used the value as a climb. Another AI agent, run as a separate review, caught it.
The type made the wrong sign look correct. The fix negated the climb before the cast.

Nothing in the model checked that negation, because a quantity equation carries no sign,
and a `quantity_cast` changes what a value is, never its number. The _climb rate_ is
positive upwards and the _sink rate_ positive downwards, as pilots and the manufacturers
of polars use them. One signed _vertical speed_ would only move the negation to where the
published polar is read, and it would drop the words of the domain.

**mp-units** now has
[opposite quantities](../../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities)
for such pairs. The _climb rate_ is declared the opposite of the _sink rate_, so the cast
of the first version doesn't compile any more. `to_opposite` negates the value when it
makes a climb a sink.

A cast still checks something. A _headwind_ on its own doesn't cast to a `polar_airspeed`,
because the _headwind_ carries the kind of its share, the _polar airspeed_ that of the
_mass scale_, and a cast won't trade one strict kind for an unrelated one. Divided by
the scale once, it casts:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity scale = mass_scale(1.07 * one);
const quantity against = headwind(15. * km / h);

// const quantity bare = quantity_cast<polar_airspeed>(against);                // ❌ its share traded for a scale
const quantity mark = quantity_cast<polar_airspeed>(against / scale);           // the code
const quantity twice = quantity_cast<polar_airspeed>(against / scale / scale);  // compiles, wrong
// const quantity times = quantity_cast<polar_airspeed>(against * scale);       // ❌ scale on the wrong side
```

Divided twice, it casts too. The assistant called that an inconsistency in the library,
and it isn't one. A cast may drop a kind that the source carries in excess, so it removes
the second scale from the type, though not from the number, which is still divided twice.
That is the documented
[kind boundary](../../users_guide/advanced_topics/quantity_spec_conversions.md#the-kind-boundary).
The cast refuses to trade one strict kind for an unrelated one. It doesn't require the
scale, because a _true airspeed_ casts to a `polar_airspeed` without one, and it doesn't
count it.

## Quantities for the phases of the flight

While the example was written, I asked for quantities of their own for three _altitudes_:
the _altitude_ at which the glider leaves the thermal, the one at which it crosses the
finish ring, and the _minimum finish altitude_. The assistant argued against it. Its rule
was "type the quantity, not the role", and instead of three _altitudes_ it proposed to
pass the functions a single margin. For a while it sounded like a good principle, and I
agreed.

Then the assistant wrote the how-to guide, with that rule as one of its steps, and reading
it I saw that it didn't hold. The three _altitudes_ enter different steps of the
computation. A developer or an agent can pass the wrong one to a function or fill a
structure that records the flight in the wrong order, and a variable name doesn't stop
that. The assistant had proposed a step instead of these quantities, "change the function
before you add a quantity". I removed that step from the guide after a counterexample:
`average_speed(distance, duration)`. Nobody passes a precomputed _speed_ to it so that the
division can't go wrong. Moving a subtraction to the caller doesn't protect it. It only
moves it. With the specific quantities, swapped arguments don't compile anyway.

Whether a value needs a more specific quantity depends on how the code uses it. The
example has four _altitudes_. The _altitude_ the glider is at now, read from the
altimeter, stays a plain `isq::altitude`, because no calculation needs to tell it apart
from any other _altitude_. Another domain or task may need a quantity of its own for it.
The other three mark a phase of the flight: the departure, the arrival, and the
_minimum finish altitude_. Each of them gets a more specific quantity, a child of
`isq::altitude`, and a plain _altitude_ becomes one only explicitly:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity_point<isq::altitude[m], airfield> now = airfield + 1200. * m;
const quantity gain = isq::height(722. * m);
// const quantity_point<departure_altitude[m], airfield> leave = now + gain;  // ❌
const quantity_point leave = departure_altitude(now + gain);
```

That line states the intent explicitly, and a reviewer sees it. The expression inside it
can still be wrong, but it sits on the line that names its result.

## Who made these decisions

The assistant wasn't a fresh chat session. The repository gives AI agents a public guide,
more than 1,200 lines together with the contributor guide. By the end of this work, it
also said how to settle a physics question, and that a change to the modeling of
quantities is proposed before it is built. On top of that, the assistant keeps its own
notes from earlier sessions, among them a summary of the conversion rules of the systems
of quantities, and my instructions for working with me. The notes, and later the guide,
reduced the subject to one rule: use a typed quantity where it buys safety. Beyond an
example, neither said how to tell where that is. An agent that helps a team use the
library in their own project starts with much less than that.

The assistant wrote correct C++ quickly. The modeling was another matter. Its first typed
design listed the gaps itself but left out the strict kind, which I had to ask for. It
added the _volume_ type, and it twice recommended keeping the _mass scale_ a plain number.
It called closing one more gap overkill. When I asked why, it admitted that this was a
judgment by feel and that no principle backed it. It talked me out of the quantities for
the three _altitudes_, which I had been right to ask for, and it reported a documented
rule of the library as an inconsistency. Most of the strengthening of the model came from
questioning answers like these.

My guess is that a model can't learn this yet because there is little to learn from. Most
units libraries check only units or dimensions, so they can't tell a _height_ from a
_width_. Little code shows when to tell such quantities apart and when not to.

The assistant was useful where the answer could be checked. It found the gaps once asked to
look for them, it read the source of LK8000 to check the way of measuring the wind that I
had suggested, and a separate review agent found the sign hidden behind a cast. Some
flaws showed only once the rules were written down as a guide, with an example for every
step.

!!! important "Writing documentation works as a design review"

    I said it in my Meeting C++ keynote and in
    [an earlier post](documentation-is-prose-not-a-doxygen-dump.md#four-kinds-of-documentation).
    This time the design under review came from an AI assistant, and the review worked the
    same way. Two of its rules, "type the quantity, not the role" and "change the function
    before you add a quantity", read well in our conversation, and I dropped both after
    reading them in the guide.

## What the types leave to the programmer

Two things stay with the programmer by design:

- A plain value such as `17.3 * km / h` is only of the kind _speed_, so it converts to any
  _speed_ of this model, a _headwind_ included. The library leaves that choice to you.
  You may write less with plain values, but your code is less safe then. Or you name the
  quantity where a value is created and get the protection everywhere after it.
- A cast is a statement of the programmer. The cast to `polar_airspeed` refuses to trade
  one kind for an unrelated one, but it neither counts the scales nor requires one, as
  described above, so the comment above it has to say why the value may stand there.

## What version 3 will change

Three features planned for **mp-units** V3 take the model further:

- **`differs_by`** lets a quantity name the quantity of the difference of its points. An
  _altitude_ becomes a point only, and the difference of two _altitudes_ is a _height_,
  without the need for an explicit conversion.
- **Operation guides** let a quantity specification say what the result of an operation
  is. The difference of the _arrival altitude_ and the _minimum finish altitude_ can
  become a margin without the need for an explicit conversion. The reversed difference
  doesn't get that type implicitly, but an explicit conversion still accepts it, as it
  does today, so that line still needs a careful review.
- **Absolute quantities** model values measured from a natural zero, such as an
  _airspeed_ or a _mass_. Unlike points, they can be multiplied, which the polar's a·V²
  needs. Checks of non-negativity come with them. An absolute _height_ can't be negative,
  but the difference of two _heights_ is a delta that can be. Today one `quantity` type
  stands for both, so the library can't check its sign, and it checks the sign only of
  points measured from a natural zero. A check of the sign needs an amount and a
  difference to be separate types, and absolute quantities make them so.

## Learning to model a domain

The library has the features this example needs. Using them well is a different skill. It
takes experience and a view of the whole system, and an answer to "what goes wrong if these
two values are swapped?" for every pair of values that could be. That is why we wrote
[Model Your Domain](../../how_to_guides/advanced_usage/model_your_domain.md), a guide to the
decisions this post walked through, with every step shown on the same example.
[`AGENTS.md`](https://github.com/mpusz/mp-units/blob/master/AGENTS.md), the instructions
for AI agents in our repository, now tells them to read that guide before they model.
`AGENTS.md` is written for work on the library itself, so an agent in your project won't
read it on its own. Point your agent to Model Your Domain yourself.

If you would rather learn it with a trainer, the two-day workshop
[Domain Modeling with the C++ Type System](https://train-it.eu/workshops/domain-modeling-with-types/)
teaches that, and I am also available for consulting:
[get in touch](https://train-it.eu/contact).

And if your company depends on **mp-units** or wants it in the C++ standard: a lot of
engineering and standardization work is still ahead, V3 included. With enough
sponsorship, I could work on it full time. Without it, I can't, and the work takes much
longer. A corporate sponsorship could pay for that work directly
([get in touch](https://train-it.eu/contact)), and individuals can support it through
[GitHub Sponsors](https://github.com/sponsors/mpusz).
