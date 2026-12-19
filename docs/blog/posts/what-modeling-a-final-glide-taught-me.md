---
date: 2027-01-07
authors:
 - mpusz
categories:
 - Best Practices
comments: true
---

# What modeling a final glide taught me and an AI

Every glider pilot knows the question: when do I leave this thermal and fly home? The
[Final Glide Uncertainty](../../examples/final_glide_uncertainty.md) example answers it
with a flight computer's formula and the uncertainty of every input. An AI agent that
works in the **mp-units** repository every day wrote its code, and I reviewed it. Most of
the three weeks we spent on it went into one question: which values deserve a quantity of
their own?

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

The units were checked, and that was all. Dividing the 30 km to the airfield by the
6 minutes of the climb would have compiled too, and sent the glider home against a
_headwind_ of 300 km/h.

Nobody wrote that line, but the AI wrote a similar one. It had computed the _speed_ over
the ground and stored it as a _true airspeed_. An _airspeed_ less a _headwind_ isn't a
_true airspeed_ any more, and the first typed version refused to compile it.

Most units libraries check only units or dimensions, so they wouldn't catch it either.
**mp-units** has the
[quantity safety](understanding-safety-levels.md#level-5-quantity-safety) for it, and my
agent knew the library well. We still spent about ten sessions arguing where to use it.

## Too many types, too few types

I asked the agent to use strong types in `struct final_glide`. Among other things, it
typed the water ballast as `isq::volume[L]`. Look at the last line of the struct above.
There is one _volume_ in the whole example. What could it be mixed up with?

I wrote back that it probably gives nothing, and added: "If we want to add things that
give nothing, the _masses_ should be typed too. But it only gives a false sense of
safety. It lengthens types, increases code to analyze, and doesn't improve safety,
right?"

"You're right about `isq::volume`, I reverted it."

Good. In the very same reply, the agent added a `quantity_cast<effective_sink_rate>` that
turned the _climb rate_ in the thermal into a _sink rate_. One is measured upwards and the
other downwards, so a climb of 5 m/s is a sink of −5 m/s. A cast doesn't add the minus. It
was a plain sign error, and nobody noticed it for a while.

The _mass scale_ went the other way. It adapts the published polar to the actual _mass_ of
the glider, and the agent kept it a plain dimensionless number, "because it's a ratio of
masses". When I asked again, it considered a separate dimensionless `mass_scale` and
recommended against it:

> It costs a lot. The scale divides speeds in three or four places, and
> `true_airspeed / mass_scale` is no longer `true_airspeed`, so each would need a cast...
> Recommendation: keep `quantity<one>`.

I quoted the middle sentence back: "`true_airspeed / mass_scale` is no longer
`true_airspeed`." Should it be? Maybe a new type is needed here too?

That question became `polar_airspeed`, a _speed_ defined as `true_airspeed / mass_scale`.
The division converts to it implicitly, so the casts the agent was afraid of never
appeared. Forgetting the scale or applying it twice doesn't compile without an explicit
conversion, and putting it on the wrong side doesn't compile at all:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity scale = mass_scale(1.07 * one);
const quantity against = headwind(15. * km / h);

const quantity as_airspeed = quantity_cast<true_airspeed>(against);
const quantity<polar_airspeed[km / h]> mark = as_airspeed / scale;              // the code
// const quantity<polar_airspeed[km / h]> twice = as_airspeed / scale / scale;  // ❌ the scale twice
// const quantity<polar_airspeed[km / h]> times = as_airspeed * scale;          // ❌ scale on the wrong side
// const quantity<polar_airspeed[km / h]> bare = as_airspeed;                   // ❌ the scale left out
```

The reply that finally accepted `mass_scale` and `polar_airspeed` still left one gap. The
wind went into the MacCready speed without the scale. Closing it would need another
quantity, "and that I consider overkill".

"Why? I am asking because I want to know what rules to introduce for modeling domains."

"Good question, and I have to correct myself. 'Overkill' was a judgment by feel, not a
conclusion from a principle."

I make such judgments all the time, so I can't blame it much. I just can't put a feeling
into a guide for other people. The same reply drafted the first rules anyway, and I
suggested turning them into the how-to guide that became
[Model Your Domain](../../how_to_guides/advanced_usage/model_your_domain.md). It plays a
bigger role in this story than I expected.

In the [glide computer](../../examples/glide_computer.md) example, the direction of the
wind, `wind_bearing`, belongs to the strict kind `geo_bearing`. I asked whether
`wind_from + 240°` really needs the explicit `wind_bearing(240. * deg)`. The agent
recommended allowing it, and I replied: "That was my intuition here too." Within an hour,
[#972](https://github.com/mpusz/mp-units/pull/972) was implemented, tested, and
documented. It let an angle given only by its unit, such as `240. * deg`, be added to the
origin of a bearing. The next morning I wrote: "On reflection I think #972 was not a good
idea." It was inconsistent with `q += 40 * one;` on an _angular measure_, which still
wouldn't compile, and strict kinds may exist to tell domains apart, such as clockwise and
counterclockwise. The agent agreed that its recommendation was "a rule built for one
case". The pull request was closed unmerged. Sleeping on an idea is part of design, and
left to itself, the agent would have kept it.

The model ends with seventeen quantity definitions, shown on the
[example page](../../examples/final_glide_uncertainty.md#the-formula). The _wind speed_
comes from the ground speeds of one circle, as the open-source glide computer LK8000 does
with many circles, and the _headwind_ the glide meets is a separate quantity.

## The sinking glider

Back to that cast. A climb of +5 m/s became a sink of +5 m/s. So the type said that the
glider sinks at 5 m/s in a thermal. Show me a pilot who keeps circling in the air where
the glider sinks.

The numbers came out right anyway, because the formula still used the value as a _climb
rate_.

I didn't catch it, because I hadn't read that code yet. The agent was racing ahead and
modeling without me, and I said I would review it later. A second agent, a reviewer run in
a separate context, got there first: "The types did not catch the sign; they hid it." So
one AI wrote the bug, another AI found it, and the human was still planning to look at it.

Back then, a `quantity_cast` checked only that the two quantities are related, never
where the value came from. Nothing in the model knew that a _climb rate_ and a _sink
rate_ have opposite signs.

That bug ended up as a library feature. **mp-units** now has
[opposite quantities](../../users_guide/framework_basics/systems_of_quantities.md#opposite-quantities).
The _climb rate_ is declared the opposite of the _sink rate_, so the cast of the first
version doesn't compile any more, and `to_opposite<effective_sink_rate>` negates the value
when a _climb rate_ becomes a mark on the sink axis.

The opposite quantities raised one more question: should a _sink rate_ be defined via a
_depth_? I wrote: "Talking about a sink rate of a glider in the air, defined via a depth,
is most likely very confusing." The agent proposed `height_loss`, and I liked it until I
saw it in a sentence: "When I read 'height lost', to me it means someone got shorter,
because they are old and stooped, not that they have a negative height." Then it wanted
`ascent` and `descent`, and it avoided `climb` because a member of `final_glide` already
had that name. I replied: "You can always consider renaming the member... and keep the
physically correct name for the quantity."

Now `climb` is a _height_ that may be negative and `descent` is a _depth_, and the two
rates are defined through them. So the _sink rate_ is defined via a _depth_ after all,
under a name a pilot would use. The change also closed a second hole: the wrong sign,
`glide.altitude + sink_rate(sink) * time_to_goal`, used to compile. Neither `+` nor `-`
compiles now, and the code says `to_opposite<climb_rate>(sink)`.

## Altitudes for the phases of the flight

Then I suggested more of them: "Should we have more quantity_specs in the length tree?
`arrival_height`, `thermal_exit_altitude`, or `current_altitude`? Something like that..."

The agent said no:

> They're the same quantity at different moments... They differ by *role*, not by
> quantity. A good candidate for the next rule in the how-to: **type the quantity, not
> the role.**

It had one more: "I'd fix the argument swap by changing the signature instead of adding
types... another rule: sometimes a better function shape gives more than a new type."

Two rules in one reply, both sounding like something you would print on a mug. I agreed,
and that lasted until the next day.

The agent wrote the guide, and I reviewed it. With "type the quantity, not the role" as a
step of its own and an example under it, I didn't buy it any more. A flight has the
_altitude_ of the departure, of the tow release, of the cloud base, the maximum
_altitude_, and the _altitude_ of the landing. With that rule they would all be one type,
on one list, and easy to confuse.

"You're right, and the rule as worded is too strong. Your example refutes it."

I added that a conversion that gives a value its role is the place where the user says
what the value means. The agent retracted the rule and defined `departure_altitude`,
`arrival_altitude`, and `minimum_finish_altitude`. Where is the line? The _altitude_
after 1, 2, and 3 seconds is one quantity progressing in time. An _altitude_ that marks a
phase of the flight, and that the equations require, deserves a strong type of its own,
even if it needs an explicit conversion:

```cpp
// snippet-after: example/final_glide_uncertainty.cpp:decls
const quantity_point<isq::altitude[m], airfield> now = airfield + 1200. * m;
const quantity gain = isq::height(722. * m);
// const quantity_point<departure_altitude[m], airfield> leave = now + gain;  // ❌
const quantity_point leave = departure_altitude(now + gain);
```

That is the cost. What it buys is in `time_to_goal(glide, speed, leave)`, which takes a
`departure_altitude`. Such _altitudes_ usually travel together, in one data structure or
in the arguments of one function. With one plain `isq::altitude` for all of them, passing
the _arrival altitude_ or the _minimum finish altitude_ there would compile and quietly
give the wrong time. The agent didn't see that and wanted one generic type for all of
them.

The _altitude_ the glider is at now, read from the altimeter, stays a plain
`isq::altitude`, because no calculation needs to tell it apart from any other _altitude_.
A more specific quantity isn't a silver bullet, though. Another domain or task may need
one for the _altitude_ read from the altimeter too. So it always depends: on your domain,
on your requirements, and on the level of safety you expect.

The second rule died the same way. I gave the agent `average_speed(distance, duration)`.
By the logic of "change the function before you add a quantity", the caller should pass
the finished _speed_, so that the division can't go wrong.

"You're right, this step doesn't hold... I invented that rule myself."

!!! important "Writing documentation works as a design review"

    I said it in my Meeting C++ keynote and in
    [an earlier post](documentation-is-prose-not-a-doxygen-dump.md#four-kinds-of-documentation).
    This time I reviewed the design of an AI agent that way.

So I suggested those _altitudes_ at the start, the agent talked me out of it, and its own
guide proved me right. "I told you so, and you didn't listen." To be fair, I didn't listen
to myself either. The agent got me with a plausible explanation that felt right and
turned out wrong in the end, and agents do that often.

## What version 3 will change

In version 3 of **mp-units**, still in the works, the difference of two _altitudes_ will
be a _height_ without an explicit conversion. And an absolute _height_ won't be able to
be negative, while the difference of two _heights_ will.

## Learning to model a domain

The agent wasn't a fresh chat session. It had all the **mp-units** documentation, the
source code of the library and of its examples to learn from, the repository's whole agent
guidance, and its own notes from earlier sessions. In practice, all of that came down to
"a typed quantity where it buys safety", and nothing said how to tell where that is. My
guess is that a model can't learn it yet, because little code out there shows it.

Some of it isn't in any code at all. In the glide computer, the agent described the
weather as a "good day" and a "narrow day". I told it that the width of thermals "mostly
depends on the terrain", and that "from my flying experience thermals have a very steep
edge of the profile... It isn't like you drew here on the graph." The thermals are now
called Wide, Narrow, and Weak, and each lifts nearly as much across its core as in its
center, while the lift falls off steeply towards its edge. It took someone who has circled
in thermals to model it right.

What we learned now lives in
[Model Your Domain](../../how_to_guides/advanced_usage/model_your_domain.md), with every
step shown on this example.
[`AGENTS.md`](https://github.com/mpusz/mp-units/blob/master/AGENTS.md) tells agents in
the **mp-units** repository to read it before they model. An agent in your project won't
read ours, so point it to the guide yourself.

One more word about the agent itself. You have seen three of its habits above, and I
watch for them now: a judgment by feel (I have those too), a rule built from one case
([#972](https://github.com/mpusz/mp-units/pull/972), until I slept on it), and "You're
right" almost every time I correct it, so its agreement tells me little. There are two
more. In the opposite quantities work, the agent wrote a User's Guide chapter that handled
every corner case, and the page grew to 1150 lines. "People will be afraid of those
hierarchies instead of using them," I wrote. Since
[#994](https://github.com/mpusz/mp-units/pull/994), the User's Guide introduces each
feature and the API Reference holds the details. The other habit is explaining where
it checked, even when the standard already decides. A review comment it drafted for
a contributor said "With Clang 21 and two function-local units...", and I replied:
"And you are justifying yourself again. Why do you say which compiler you checked it
on? If the standard says so, then that is how it is."

It also forgets rules no tool checks. For two months I kept reminding the agent that
quantity names are in italics in our documentation ("Finally remember it. I have told
you so many times."), and a written rule said so all along. Now a hook checks them, so I
don't have to.

So where does that leave AI? The code it writes gets better every month. A good design of
a product is still far away, especially in a domain that nobody has modeled before. My
agent knew the library well, and it still couldn't tell where a quantity buys safety,
which name a pilot would use, or which rule only sounds good. That still takes someone who
knows the library, the domain, and how to design an interface.

If you would rather learn to model a domain with a trainer, try my two-day workshop
[Domain Modeling with the C++ Type System](https://train-it.eu/workshops/domain-modeling-with-types/),
or [get in touch](https://train-it.eu/contact) for consulting. And if your company
depends on **mp-units** or wants it in the C++ standard: a lot of work is still ahead, V3
included. With enough sponsorship, I could do it full time.
[Get in touch](https://train-it.eu/contact) about a corporate sponsorship, or support it
through [GitHub Sponsors](https://github.com/sponsors/mpusz).
