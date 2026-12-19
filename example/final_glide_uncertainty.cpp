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

// When should a glider leave its last thermal for the finish, and how sure is the arrival?
//
//     arrival = h - s·r·w(V/r)/β · (D - R) / (V - W),   r = √(m/m₀)
//
// with a quadratic polar w(V) = a·V² + b·V + c fitted to three points of the sailplane's
// sink-rate curve at the reference mass m₀, scaled to the actual mass m, and divided by the bug
// setting β as LK8000 does. V is the MacCready speed for the climb rate of the thermal,
// and R the radius of the finish ring around the airfield.

#include "geographic.h"
#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cmath>
#include <concepts>
#include <iostream>
#include <numbers>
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
using namespace geographic;
using mp_units::utility::independent;
using mp_units::utility::measure;
using mp_units::utility::tracked;
using mp_units::utility::uncertain;

QUANTITY_SPEC(true_airspeed, isq::speed);
// the height a glider gains in a thermal and loses on a glide, opposite to each other
QUANTITY_SPEC(climb, isq::height, possibly_negative);
QUANTITY_SPEC(descent, isq::depth);
// positive downwards, as the manufacturer publishes the polar
QUANTITY_SPEC(sink_rate, isq::speed, descent / isq::duration, possibly_negative);
// positive upwards, as a variometer shows it in a thermal, and opposite to a sink rate
QUANTITY_SPEC(climb_rate, isq::speed, climb / isq::duration, possibly_negative, opposite_of<sink_rate>);
// The glide meets only the share of the wind that blows against the course, so the headwind is
// the wind speed times that share, and the wind speed alone doesn't become one.
QUANTITY_SPEC(wind_speed, isq::speed);
QUANTITY_SPEC(headwind_share, dimensionless, strict_kind);
QUANTITY_SPEC(headwind, isq::speed, wind_speed* headwind_share);
// The polar is published for one mass. At another mass every point of it moves along its line
// through the origin, by the square root of the mass ratio, so the speed read on the published
// polar is the true airspeed over that scale.
QUANTITY_SPEC(mass_scale, dimensionless, strict_kind);
QUANTITY_SPEC(polar_airspeed, isq::speed, true_airspeed / mass_scale);
// The sink rate of the manufacturer's polar is scaled by three factors, so the one the glider
// actually flies is a quantity of its own. Each factor is a strict kind: it can't be added to or
// compared with another, a plain number doesn't become one implicitly, and a factor can't be
// left out or applied twice unnoticed.
QUANTITY_SPEC(polar_sink_rate, sink_rate);
// how many times faster this glider sinks than its polar says (1 for factory performance)
QUANTITY_SPEC(polar_sink_factor, dimensionless, strict_kind);
// the bug setting of a flight computer: 100 % for a clean wing, less with insects on the leading edge
QUANTITY_SPEC(wing_cleanliness, dimensionless, strict_kind);
QUANTITY_SPEC(effective_sink_rate, sink_rate, polar_sink_rate * mass_scale * polar_sink_factor / wing_cleanliness);

// A point of the polar, as the manufacturer publishes it: an airspeed and the sink rate at it
struct polar_point {
  quantity<polar_airspeed[km / h]> airspeed;
  quantity<polar_sink_rate[m / s]> sink;
};

// The quadratic through three points of the polar, published for one mass. The uncertainty of the
// polar is a separate sink factor.
struct glide_polar {
  quantity<(polar_sink_rate / pow<2>(polar_airspeed))[(m / s) / square(km / h)]> quad;
  quantity<(polar_sink_rate / polar_airspeed)[(m / s) / (km / h)]> lin;
  quantity<polar_sink_rate[m / s]> constant;
  quantity<kg> reference_mass;
};

glide_polar fit_polar(polar_point p1, polar_point p2, polar_point p3, quantity<kg> reference_mass)
{
  const quantity slope_12 = (p2.sink - p1.sink) / (p2.airspeed - p1.airspeed);
  const quantity slope_23 = (p3.sink - p2.sink) / (p3.airspeed - p2.airspeed);
  const quantity quad = (slope_23 - slope_12) / (p3.airspeed - p1.airspeed);
  const quantity lin = slope_12 - quad * (p1.airspeed + p2.airspeed);
  const quantity constant = p1.sink - (quad * p1.airspeed + lin) * p1.airspeed;
  return {.quad = quad, .lin = lin, .constant = constant, .reference_mass = reference_mass};
}

// The same polar written twice. The two are equal as functions, so a sound uncertainty model has
// to give them the same uncertainty too.
template<typename Rep>
quantity<polar_sink_rate[m / s], Rep> sink_rate_expanded(const glide_polar& polar,
                                                         const quantity<polar_airspeed[km / h], Rep>& airspeed)
{
  return polar.quad * pow<2>(airspeed) + polar.lin * airspeed + polar.constant;
}

template<typename Rep>
quantity<polar_sink_rate[m / s], Rep> sink_rate_horner(const glide_polar& polar,
                                                       const quantity<polar_airspeed[km / h], Rep>& airspeed)
{
  return (polar.quad * airspeed + polar.lin) * airspeed + polar.constant;
}

// Altitudes above the airfield are points measured from it, and two of them differ by an altitude.
// A climb and a descent are opposite to each other.
inline constexpr struct airfield final : absolute_point_origin<isq::altitude> {
} airfield;

// No calculation needs to tell the altitude now apart from any other altitude, so it stays a
// plain altitude. The altitudes that mark a phase of the flight are inputs to different steps of
// the computation, and passing one where another belongs is a bug. Each gets a quantity of its
// own, and code turns an altitude into one of them only explicitly.
QUANTITY_SPEC(departure_altitude, isq::altitude);       // where the glider leaves the thermal
QUANTITY_SPEC(arrival_altitude, isq::altitude);         // where the glide crosses the finish ring
QUANTITY_SPEC(minimum_finish_altitude, isq::altitude);  // set by the organizers over the ring

template<typename Rep>
struct final_glide {
  quantity_point<isq::altitude[m], airfield, Rep> altitude;  // above the airfield
  quantity<isq::distance[km], Rep> distance;                 // to the center of the airfield
  quantity<true_airspeed[km / h], Rep> airspeed_error;       // of the indicator the pilot holds the speed on
  quantity<climb[m], Rep> thermal_climb;                     // gained in the thermal during the climb time
  quantity<isq::speed[km / h], Rep> fastest_circling;        // the highest ground speed in a circle
  quantity<isq::speed[km / h], Rep> slowest_circling;        // the lowest ground speed in a circle
  bearing<Rep> fastest_track;                                // where the glider flies at the highest ground speed
  bearing<Rep> course;                                       // to the airfield
  quantity<isq::duration[min], Rep> climb_time;              // of the measured climb
  quantity<headwind[km / h], Rep> wind_change;               // between the thermal and the glide
  quantity<polar_sink_factor[one], Rep> sink_factor;         // how well the published polar matches this glider
  quantity<wing_cleanliness[percent], Rep> bugs;             // the setting of the flight computer
  quantity<kg, Rep> empty_mass;                              // from the weighing report
  quantity<kg, Rep> crew_mass;                               // the pilot, the parachute, and everything else on board
  quantity<L, Rep> water_ballast;                            // in the wing tanks
};

// a liter of water ballast counted as 1 kg, as LK8000 does (the real density is about 0.998 kg/L)
inline constexpr quantity water_density = 1. * kg / L;

// The finish is a ring around the airfield, the smallest radius the FAI rules allow. The glide
// ends where it crosses the ring.
inline constexpr quantity finish_ring_radius = isq::radius(3. * km);

// Circling at a steady airspeed, the glider flies the fastest over the ground with the wind and the
// slowest against it, so the wind is half the difference and blows where the fastest track points.
// The glide meets its component along the course, and the wind may change on the way home.
template<typename Rep>
quantity<headwind[km / h], Rep> headwind_of(const final_glide<Rep>& glide)
{
  const quantity wind = wind_speed((glide.fastest_circling - glide.slowest_circling) / 2);
  const quantity angle = isq::angular_measure(glide.fastest_track - glide.course);
  return wind * headwind_share(-si::cos(angle)) + glide.wind_change;
}

template<typename Rep>
quantity<climb_rate[m / s], Rep> climb_rate_of(const final_glide<Rep>& glide)
{
  return glide.thermal_climb / glide.climb_time;
}

// At another mass every point of the polar moves along its line through the origin: the speed and
// the sink both scale with the square root of the mass ratio.
template<typename Rep>
quantity<mass_scale[one], Rep> polar_scale(const final_glide<Rep>& glide, const glide_polar& polar)
{
  const quantity mass = glide.empty_mass + glide.crew_mass + glide.water_ballast * water_density;
  return mass_scale(sqrt(mass / polar.reference_mass));
}

// The airspeed that reaches the goal soonest when every meter of height is bought in a thermal of
// the measured climb rate: the tangent to the polar the glider flies, drawn from the headwind on the
// speed axis and the climb rate above it. The tangent is computed on the published polar, so the
// headwind is divided by the mass scale, and the climb rate by every factor that turns the
// published sink into the one the glider flies.
template<typename Rep>
quantity<true_airspeed[km / h], Rep> macready_speed(const final_glide<Rep>& glide, const glide_polar& polar)
{
  const quantity scale = polar_scale(glide, polar);
  // Marked on the speed axis of the published polar. A headwind isn't an airspeed, so a cast makes it
  // one. The division by the mass scale stays outside it, where the implicit conversion checks it.
  const quantity<polar_airspeed[km / h], Rep> wind = quantity_cast<true_airspeed>(headwind_of(glide)) / scale;
  // Marked on the sink axis of the polar the glider flies, above the speed axis: a climb is a
  // negative sink.
  const quantity climb_mark = to_opposite<effective_sink_rate>(climb_rate_of(glide));
  const quantity<polar_sink_rate[m / s], Rep> mark = climb_mark * glide.bugs / (glide.sink_factor * scale);
  return scale * (wind + sqrt(pow<2>(wind) + (polar.constant - mark + polar.lin * wind) / polar.quad));
}

// The pilot holds the commanded speed on the airspeed indicator, so the glider flies it with the
// error of the indicator.
template<typename Rep, std::invocable<const glide_polar&, const quantity<polar_airspeed[km / h], Rep>&> PolarSink>
quantity_point<arrival_altitude[m], airfield, Rep> predict_arrival(const final_glide<Rep>& glide,
                                                                   const glide_polar& polar, PolarSink polar_sink,
                                                                   quantity<true_airspeed[km / h]> speed)
{
  const quantity<true_airspeed[km / h], Rep> airspeed = speed + glide.airspeed_error;
  const quantity wind = headwind_of(glide);
  const quantity scale = polar_scale(glide, polar);
  // The type accepts only a polar sink rate times the mass scale and the sink factor over the bug
  // setting.
  const quantity<effective_sink_rate[m / s], Rep> sink =
    glide.sink_factor * scale * polar_sink(polar, airspeed / scale) / glide.bugs;
  // over the ground the glider flies its airspeed less the headwind
  const quantity ground_speed = isq::speed(airspeed) - isq::speed(wind);
  const quantity time_to_goal = (glide.distance - finish_ring_radius) / ground_speed;
  // A descent doesn't subtract from an altitude, so `to_opposite` makes the sink rate a climb
  // rate, which negates it. The altitude that remains at the ring is the arrival altitude.
  return arrival_altitude(glide.altitude + to_opposite<climb_rate>(sink) * time_to_goal);
}

// The climb from the altitude now to the altitude of the departure, at the climb rate measured in the
// thermal, and the glide at the commanded speed.
template<typename Rep>
quantity<isq::duration[min], Rep> time_to_goal(const final_glide<Rep>& glide, quantity<true_airspeed[km / h]> speed,
                                               quantity_point<departure_altitude[m], airfield> departure)
{
  const quantity<true_airspeed[km / h], Rep> airspeed = speed + glide.airspeed_error;
  return (departure - glide.altitude) / climb_rate_of(glide) +
         (glide.distance - finish_ring_radius) / (isq::speed(airspeed) - isq::speed(headwind_of(glide)));
}

// The measured inputs, each with its standard uncertainty: the altimeter, the distance from the
// GPS, the airspeed indicator, the climb from the altimeter, the ground speeds and the track of a
// circle and the course from the GPS, the duration of the climb from the logger, the change of the
// wind, the polar, the bug setting, the weighing report, and the scale the pilot stood on. The water ballast
// comes from the caller.
template<typename Model>
final_glide<uncertain<double, Model>> measure_inputs(const quantity<L, uncertain<double, Model>>& water)
{
  return {.altitude = airfield + measure<Model>(1200., 15.) * m,
          .distance = measure<Model>(30., 0.01) * km,
          .airspeed_error = measure<Model>(0., 2.) * (km / h),
          .thermal_climb = measure<Model>(600., 15.) * m,
          .fastest_circling = measure<Model>(117.3, 2.) * (km / h),
          .slowest_circling = measure<Model>(82.7, 2.) * (km / h),
          .fastest_track = north_cw + geo_bearing(measure<Model>(240., 5.) * deg),
          .course = north_cw + geo_bearing(measure<Model>(90., 0.5) * deg),
          .climb_time = measure<Model>(2., 0.02) * min,
          .wind_change = measure<Model>(0., 5.) * (km / h),
          .sink_factor = polar_sink_factor(measure<Model>(1.00, 0.05) * one),
          .bugs = wing_cleanliness(measure<Model>(90., 5.) * percent),
          .empty_mass = measure<Model>(274., 1.) * kg,
          .crew_mass = measure<Model>(98., 2.) * kg,
          .water_ballast = water};
}

// The tanks were filled up to the filler cap, and the pilot dumped water for 58 s. How much
// water the dump valves let out per minute is known only roughly.
template<typename Model>
struct water_dump {
  quantity<L, uncertain<double, Model>> capacity = measure<Model>(150., 1.) * L;
  quantity<L / min, uncertain<double, Model>> rate = measure<Model>(72., 15.) * (L / min);
  quantity<s, uncertain<double, Model>> duration = measure<Model>(58., 2.) * s;

  [[nodiscard]] quantity<L, uncertain<double, Model>> water_left() const { return capacity - rate * duration; }
};

// The arrival altitude depends on fifteen of the seventeen measurements, all but the climb and its
// duration, so a tracked value needs room for fifteen sources.
using glide_model = tracked<15>;

// The glide costs the same height whatever altitude it starts from, so to cross the ring at the
// minimum finish altitude on average, the glider climbs as much higher as it would now miss it by.
quantity<isq::height[m]> climb_for_expected_arrival(
  const quantity<isq::height[m], uncertain<double, glide_model>>& margin)
{
  return -central_value(margin);
}

// The coverage factor k of a one-sided interval: a normally distributed value is lower than its
// expected value less k standard uncertainties with the given probability. Newton's method solves
// Φ(-k) = probability, with Φ written through `std::erfc`.
double one_sided_coverage_factor(double probability)
{
  double factor = 0.;
  for (int step = 0; step < 8; ++step) {
    const double below = 0.5 * std::erfc(factor / std::numbers::sqrt2);
    const double density = std::exp(-factor * factor / 2.) / std::sqrt(2. * std::numbers::pi);
    factor += (below - probability) / density;
  }
  return factor;
}

// To be lower than the minimum finish altitude at most once in twenty glides, the glider climbs
// another expanded uncertainty of the margin, if the arrival altitude is normally distributed.
quantity<isq::height[m]> climb_for_safe_arrival(const quantity<isq::height[m], uncertain<double, glide_model>>& margin)
{
  return climb_for_expected_arrival(margin) + expanded_uncertainty(margin, one_sided_coverage_factor(1. / 20.));
}

}  // namespace

int main()
{
  // the polar of an SZD-48-3 Jantar Std 3, from the LK8000 polar files (https://github.com/LK8000/LK8000)
  const glide_polar polar = fit_polar({.airspeed = 95. * (km / h), .sink = 0.66 * (m / s)},
                                      {.airspeed = 180. * (km / h), .sink = 2.24 * (m / s)},
                                      {.airspeed = 220. * (km / h), .sink = 3.85 * (m / s)}, 326. * kg);

  // Every input is taken as a separate measurement each time it is used: the airspeed enters the formula three times,
  // twice in the polar, and each occurrence is counted as a new measurement.
  {
    const water_dump<independent> dump;
    const auto glide = measure_inputs<independent>(dump.water_left());
    const quantity speed = central_value(macready_speed(glide, polar));
    std::cout << "independent model\n";
    std::cout << MP_UNITS_STD_FMT::format(
      "  polar a·V² + b·V + c   : {::N[.1f]}\n",
      predict_arrival(glide, polar, sink_rate_expanded<uncertain<double>>, speed).delta_from(airfield));
    std::cout << MP_UNITS_STD_FMT::format(
      "  polar (a·V + b)·V + c  : {::N[.1f]}\n",
      predict_arrival(glide, polar, sink_rate_horner<uncertain<double>>, speed).delta_from(airfield));
  }

  // Every value records which measurements it depends on, so each one is counted once.
  using measured = uncertain<double, glide_model>;
  const water_dump<glide_model> dump;
  const auto glide = measure_inputs<glide_model>(dump.water_left());
  // the flight computer commands the MacCready speed for the climb rate of this thermal
  const quantity speed = central_value(macready_speed(glide, polar));
  const quantity_point arrival = predict_arrival(glide, polar, sink_rate_expanded<measured>, speed);
  std::cout << MP_UNITS_STD_FMT::format("tracked model, at {::N[.1f]}\n", speed);
  std::cout << MP_UNITS_STD_FMT::format("  polar a·V² + b·V + c   : {::N[.1f]}\n", arrival.delta_from(airfield));
  std::cout << MP_UNITS_STD_FMT::format(
    "  polar (a·V + b)·V + c  : {::N[.1f]}\n",
    predict_arrival(glide, polar, sink_rate_horner<measured>, speed).delta_from(airfield));

  // when to leave the thermal, for the minimum finish altitude the organizers set over the ring
  const quantity_point<minimum_finish_altitude[m], airfield> finish_altitude = airfield + 150. * m;
  // How far above the minimum finish altitude the glider would cross the ring if it left now. The
  // difference of two altitudes is a height only explicitly.
  const quantity margin = isq::height(arrival - finish_altitude);
  // the altitude now plus the climb still needed is where the glider departs
  const quantity_point expected_leave =
    departure_altitude(central_value(glide.altitude) + climb_for_expected_arrival(margin));
  const quantity_point leave = departure_altitude(central_value(glide.altitude) + climb_for_safe_arrival(margin));
  const quantity time = time_to_goal(glide, speed, leave);
  std::cout << MP_UNITS_STD_FMT::format("\nleave at {::N[.0f]} to cross the ring at {} on average\n",
                                        expected_leave.delta_from(airfield), finish_altitude.delta_from(airfield));
  std::cout << MP_UNITS_STD_FMT::format("leave at {::N[.0f]} to be lower at most once in twenty glides\n",
                                        leave.delta_from(airfield));
  std::cout << MP_UNITS_STD_FMT::format("time to goal: {::N[.2f]}\n", time);

  // The uncertainty budget: what each measurement contributes, and its share of the variance
  const auto print_budget = [&](const auto& result) {
    const auto show = [&](std::string_view name, const auto& input) {
      const quantity part = uncertainty_component(result, input);
      std::cout << MP_UNITS_STD_FMT::format("  {:<12} {::N[7.1f]}  {::N[5.1f]}\n", name, part,
                                            (pow<2>(part) / pow<2>(standard_uncertainty(result))).in(percent));
    };
    show("altitude", glide.altitude.delta_from(airfield));
    show("distance", glide.distance);
    show("airspeed", glide.airspeed_error);
    show("climb", glide.thermal_climb);
    show("fastest", glide.fastest_circling);
    show("slowest", glide.slowest_circling);
    show("wind track", glide.fastest_track.delta_from(north_cw));
    show("course", glide.course.delta_from(north_cw));
    show("climb time", glide.climb_time);
    show("wind change", glide.wind_change);
    show("polar", glide.sink_factor);
    show("bugs", glide.bugs);
    show("glider", glide.empty_mass);
    show("crew", glide.crew_mass);
    show("tanks", dump.capacity);
    show("dump rate", dump.rate);
    show("dump time", dump.duration);
  };
  std::cout << "\nuncertainty budget of the arrival altitude\n";
  print_budget(arrival.delta_from(airfield));
  std::cout << "\nuncertainty budget of the time to goal\n";
  print_budget(time.in(s));

  // Dry tanks and full tanks are both known well: nothing more drips out, or the water reaches the
  // filler cap. Each mass has its own MacCready speed and its own departure altitude.
  std::cout << "\nwater ballast\n";
  const auto show_ballast = [&](std::string_view label, const quantity<L, measured>& ballast) {
    const auto with_ballast = measure_inputs<glide_model>(ballast);
    const quantity commanded = central_value(macready_speed(with_ballast, polar));
    const quantity margin_at =
      isq::height(predict_arrival(with_ballast, polar, sink_rate_horner<measured>, commanded) - finish_altitude);
    const quantity_point leave_at =
      departure_altitude(central_value(with_ballast.altitude) + climb_for_safe_arrival(margin_at));
    std::cout << MP_UNITS_STD_FMT::format("  {:<4} {:>16} : {::N[.0f]}, leave at {::N[.0f]}, finish in {::N[.1f]}\n",
                                          label, MP_UNITS_STD_FMT::format("{::N[.1f]}", ballast), commanded,
                                          leave_at.delta_from(airfield),
                                          time_to_goal(with_ballast, commanded, leave_at));
  };
  show_ballast("dry", measure<glide_model>(0., 0.5) * L);
  show_ballast("half", dump.water_left());
  show_ballast("full", dump.capacity);
}
