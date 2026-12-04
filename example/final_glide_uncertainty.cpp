// The MIT License (MIT)
//
// Copyright (c) 2018 Mateusz Pusz
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all
// copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! Before you commit any changes to this file please make sure to check if it !!!
// !!! renders correctly in the documentation "Examples" section.                 !!!
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

// How high above the airfield does a glider arrive, and how sure is that?
//
//     arrival = h - s·r·w(V/r)/β · D / (V - W),   r = √(m/m₀)
//
// with a quadratic polar w(V) = a·V² + b·V + c fitted to three points of the sailplane's
// sink-rate curve at the reference mass m₀, scaled to the actual mass m, and divided by the bug
// setting β as flight computers do.

#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cmath>
#include <concepts>
#include <iostream>
#include <string_view>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/framework.h>
#include <mp-units/math.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using mp_units::utility::independent;
using mp_units::utility::measure;
using mp_units::utility::tracked;
using mp_units::utility::uncertain;

QUANTITY_SPEC(true_airspeed, isq::speed);
// positive downwards, as the manufacturer publishes the polar
QUANTITY_SPEC(sink_rate, isq::speed, isq::height / isq::duration);
// The sink rate of the manufacturer's polar is raised by two independent factors, so the one the
// glider actually flies is a quantity of its own. Each factor is a `subkind`: it can't be added to
// or compared with the other, a plain number doesn't become one implicitly, and a factor can't be
// applied twice unnoticed.
QUANTITY_SPEC(polar_sink_rate, sink_rate);
// how many times faster this glider sinks than its polar says (1 for factory performance)
QUANTITY_SPEC(polar_sink_factor, dimensionless, subkind);
// the bug setting of a flight computer: 100 % for a clean wing, less with insects on the leading edge
QUANTITY_SPEC(wing_cleanliness, dimensionless, subkind);
QUANTITY_SPEC(effective_sink_rate, sink_rate, polar_sink_rate* polar_sink_factor / wing_cleanliness);

// A point of the polar, as the manufacturer publishes it: an airspeed and the sink rate at it
struct polar_point {
  quantity<true_airspeed[km / h]> airspeed;
  quantity<polar_sink_rate[m / s]> sink;
};

// The quadratic through three points of the polar, published for one mass. The uncertainty of the
// polar is a separate sink factor.
struct glide_polar {
  quantity<(polar_sink_rate / pow<2>(true_airspeed))[(m / s) / square(km / h)]> quad;
  quantity<(polar_sink_rate / true_airspeed)[(m / s) / (km / h)]> lin;
  quantity<polar_sink_rate[m / s]> constant;
  quantity<kg> reference_mass;
};

glide_polar fit_polar(polar_point slow, polar_point middle, polar_point fast, quantity<kg> reference_mass)
{
  const quantity slope_low = (middle.sink - slow.sink) / (middle.airspeed - slow.airspeed);
  const quantity slope_high = (fast.sink - middle.sink) / (fast.airspeed - middle.airspeed);
  const quantity quad = (slope_high - slope_low) / (fast.airspeed - slow.airspeed);
  const quantity lin = slope_low - quad * (slow.airspeed + middle.airspeed);
  const quantity constant = slow.sink - (quad * slow.airspeed + lin) * slow.airspeed;
  return {.quad = quad, .lin = lin, .constant = constant, .reference_mass = reference_mass};
}

// The same polar written twice. The two are equal as functions, so a sound uncertainty model has
// to give them the same uncertainty too.
template<typename Rep>
quantity<polar_sink_rate[m / s], Rep> sink_rate_expanded(const glide_polar& polar,
                                                         const quantity<true_airspeed[km / h], Rep>& airspeed)
{
  return polar.quad * airspeed * airspeed + polar.lin * airspeed + polar.constant;
}

template<typename Rep>
quantity<polar_sink_rate[m / s], Rep> sink_rate_horner(const glide_polar& polar,
                                                       const quantity<true_airspeed[km / h], Rep>& airspeed)
{
  return (polar.quad * airspeed + polar.lin) * airspeed + polar.constant;
}

template<typename Rep>
struct final_glide {
  quantity<m, Rep> height;                            // above the airfield
  quantity<km, Rep> distance;                         // to the airfield
  quantity<true_airspeed[km / h], Rep> airspeed;      // the speed flown
  quantity<m, Rep> drift;                             // of the circles in the thermal, away from home
  quantity<min, Rep> climb_time;                      // since entering the thermal
  quantity<km / h, Rep> wind_change;                  // between the thermal and the glide
  quantity<polar_sink_factor[one], Rep> sink_factor;  // how well the published polar matches this glider
  quantity<wing_cleanliness[percent], Rep> bugs;      // the setting of the flight computer
  quantity<kg, Rep> empty_mass;                       // from the weighing report
  quantity<kg, Rep> crew_mass;                        // the pilot with the parachute and everything else on board
  quantity<L, Rep> water_ballast;                     // in the wing tanks
};

// a liter of water ballast counted as 1 kg, as LK8000 does (the real density is about 0.998 kg/L)
inline constexpr quantity water_density = 1. * kg / L;

template<typename Rep, std::invocable<const glide_polar&, const quantity<true_airspeed[km / h], Rep>&> PolarSink>
quantity<m, Rep> arrival_height(const final_glide<Rep>& glide, const glide_polar& polar, PolarSink polar_sink)
{
  // The wind is the drift of the circles in the thermal, and it may change on the way home.
  const quantity headwind = glide.drift / glide.climb_time + glide.wind_change;
  // At another mass every point of the polar moves along its line through the origin: the speed
  // and the sink both scale with the square root of the mass ratio.
  const quantity mass = glide.empty_mass + glide.crew_mass + glide.water_ballast * water_density;
  const quantity scale = sqrt(mass / polar.reference_mass);
  // The type accepts only a polar sink rate times the sink factor over the bug setting.
  const quantity<effective_sink_rate[m / s], Rep> sink =
    glide.sink_factor * scale * polar_sink(polar, glide.airspeed / scale) / glide.bugs;
  // over the ground the glider flies its airspeed less the headwind
  const quantity ground_speed = isq::speed(glide.airspeed) - headwind;
  const quantity time_to_goal = glide.distance / ground_speed;
  // The effective sink rate carries the kinds of its two factors, so it becomes a plain sink rate
  // only explicitly.
  return glide.height - sink_rate(sink) * time_to_goal;
}

// The measured inputs, each with its standard uncertainty: the altimeter, the distance from the
// GPS, the airspeed indicator, the drift and the duration of the climb from the GPS, the change
// of the wind, the polar, the bug setting, the weighing report, and the scale the pilot stood on.
// The water ballast comes from the caller.
template<typename Model>
final_glide<uncertain<double, Model>> measure_inputs(const quantity<L, uncertain<double, Model>>& water)
{
  return {.height = measure<Model>(1200., 15.) * m,
          .distance = measure<Model>(30., 0.01) * km,
          .airspeed = measure<Model>(130., 2.) * (km / h),
          .drift = measure<Model>(1500., 20.) * m,
          .climb_time = measure<Model>(6., 0.02) * min,
          .wind_change = measure<Model>(0., 5.) * (km / h),
          .sink_factor = polar_sink_factor(measure<Model>(1.00, 0.05) * one),
          .bugs = wing_cleanliness(measure<Model>(90., 5.) * percent),
          .empty_mass = measure<Model>(262., 1.) * kg,
          .crew_mass = measure<Model>(98., 2.) * kg,
          .water_ballast = water};
}

// The tanks were filled up to the filler cap, and the pilot dumped water for 58 s. How much
// water the dump valves let out per minute is known only roughly.
template<typename Model>
struct water_dump {
  quantity<L, uncertain<double, Model>> capacity = measure<Model>(140., 1.) * L;
  quantity<L / min, uncertain<double, Model>> rate = measure<Model>(72., 15.) * (L / min);
  quantity<s, uncertain<double, Model>> duration = measure<Model>(58., 2.) * s;

  [[nodiscard]] quantity<L, uncertain<double, Model>> water_left() const { return capacity - rate * duration; }
};

// thirteen measurements, so a tracked value needs room for thirteen sources
using glide_model = tracked<13>;

}  // namespace

int main()
{
  const glide_polar polar =
    fit_polar({.airspeed = 90. * (km / h), .sink = 0.6 * (m / s)}, {.airspeed = 130. * (km / h), .sink = 1.0 * (m / s)},
              {.airspeed = 170. * (km / h), .sink = 1.9 * (m / s)}, 400. * kg);

  // Every input is taken as a separate measurement each time it is used: the airspeed enters the formula three or four
  // times, two or three of them in the polar, and each occurrence is counted as a new measurement.
  {
    const water_dump<independent> dump;
    const auto glide = measure_inputs<independent>(dump.water_left());
    std::cout << "independent model\n";
    std::cout << MP_UNITS_STD_FMT::format("  polar a·V·V + b·V + c  : {::N[.1f]}\n",
                                          arrival_height(glide, polar, sink_rate_expanded<uncertain<double>>));
    std::cout << MP_UNITS_STD_FMT::format("  polar (a·V + b)·V + c  : {::N[.1f]}\n",
                                          arrival_height(glide, polar, sink_rate_horner<uncertain<double>>));
  }

  // Every value records which measurements it depends on, so each one is counted once.
  using measured = uncertain<double, glide_model>;
  const water_dump<glide_model> dump;
  const auto glide = measure_inputs<glide_model>(dump.water_left());
  const quantity arrival = arrival_height(glide, polar, sink_rate_expanded<measured>);
  std::cout << "tracked model\n";
  std::cout << MP_UNITS_STD_FMT::format("  polar a·V·V + b·V + c  : {::N[.1f]}\n", arrival);
  std::cout << MP_UNITS_STD_FMT::format("  polar (a·V + b)·V + c  : {::N[.1f]}\n",
                                        arrival_height(glide, polar, sink_rate_horner<measured>));

  // With a normal distribution of the result, the chance of arriving lower than a safety margin
  const quantity sigma = standard_uncertainty(arrival);
  const quantity margin = 150. * m;
  const quantity expected = central_value(arrival);
  const quantity z_score = (expected - margin) / sigma;
  std::cout << MP_UNITS_STD_FMT::format("\nP(arrival < {}) = {:.0f} %\n", margin,
                                        100. * 0.5 * std::erfc(z_score.numerical_value_in(one) / std::sqrt(2.)));

  // The uncertainty budget: what each measurement contributes, and its share of the variance
  std::cout << "\nuncertainty budget of the arrival height\n";
  const auto show = [&](std::string_view name, const auto& input) {
    const quantity part = uncertainty_component(arrival, input);
    std::cout << MP_UNITS_STD_FMT::format("  {:<12} {::N[7.1f]}  {::N[5.1f]}\n", name, part,
                                          (pow<2>(part) / pow<2>(sigma)).in(percent));
  };
  show("height", glide.height);
  show("distance", glide.distance);
  show("airspeed", glide.airspeed);
  show("drift", glide.drift);
  show("climb time", glide.climb_time);
  show("wind change", glide.wind_change);
  show("polar", glide.sink_factor);
  show("bugs", glide.bugs);
  show("glider", glide.empty_mass);
  show("crew", glide.crew_mass);
  show("tanks", dump.capacity);
  show("dump rate", dump.rate);
  show("dump time", dump.duration);

  // How much the rough estimate of the water costs: the same glide with the water known exactly
  const quantity water = dump.water_left();
  const quantity exact_water =
    arrival_height(measure_inputs<glide_model>(central_value(water)), polar, sink_rate_horner<measured>);
  std::cout << "\nwhat the water estimate costs\n";
  const auto row = [](const auto& label, const auto& result) {
    std::cout << MP_UNITS_STD_FMT::format("  {:<16} : {::N[.1f]}\n", label, result);
  };
  row(MP_UNITS_STD_FMT::format("{::N[.1f]}", water), arrival);
  row(MP_UNITS_STD_FMT::format("exactly {::N[.1f]}", central_value(water)), exact_water);

  // Dry tanks and full tanks are both known well: nothing more drips out, or the water reaches the
  // filler cap.
  std::cout << "\nwater ballast\n";
  const auto show_ballast = [&](std::string_view label, const quantity<L, measured>& ballast) {
    std::cout << MP_UNITS_STD_FMT::format(
      "  {:<4} {:>16} : {::N[.1f]}\n", label, MP_UNITS_STD_FMT::format("{::N[.1f]}", ballast),
      arrival_height(measure_inputs<glide_model>(ballast), polar, sink_rate_horner<measured>));
  };
  show_ballast("dry", measure<glide_model>(0., 0.5) * L);
  show_ballast("half", water);
  show_ballast("full", dump.capacity);
}
