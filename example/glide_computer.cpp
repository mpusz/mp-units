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

#include <mp-units/ext/contracts.h>
// the include above stays before the `import mp_units;` in `geographic.h`: after it, Clang 17 skips the header,
// which the global module fragment of `mp_units` already included, and `gsl_Expects` is undeclared
#include "geographic.h"
#include <mp-units/bits/diagnostics.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <array>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <initializer_list>
#include <iostream>
#include <iterator>
#include <numeric>
#include <ranges>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/math.h>
#include <mp-units/systems/codata/adopted_values.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/yard_pound.h>
#endif

// An example of a really simplified tactical glide computer
// Simplifications:
// - the glider with its crew weighs the reference mass of its polar; only the water ballast adds to it
// - the speed flown is the MacCready speed for the climb in the day's thermals and the wind along the course; it
//   ignores the crosswind, and with the drift while circling the wind should change it only on the final glide
// - sea-level air density: the true airspeed is the indicated one
// - constant wind; the drift across the course while circling is ignored
// - a glide past a turn point keeps the wind of the leg it started on
// - all thermals of a flight are alike: round, steady, as wide near the ground as under the cloud base, with the
//   lift nearly as strong across the core as in the center and falling off steeply towards the edge
// - thermals exactly where and when we need them ;-)
// - no airspaces
// - ground level changes linearly between waypoints
// - no ground obstacles (e.g. mountains) to pass
// - flight path exactly on a shortest possible line to destination

namespace glide_computer {

using namespace mp_units;

// https://en.wikipedia.org/wiki/Rate_of_climb
QUANTITY_SPEC(rate_of_climb_speed, mp_units::isq::speed, mp_units::isq::height / mp_units::isq::duration,
              mp_units::possibly_negative);
// The glide ratio divides by how fast the glider sinks, which is the rate of climb measured downwards. Unlike in the
// Final Glide example, it is a height over a duration, so that a distance over a height is a glide ratio.
QUANTITY_SPEC(sink_rate, mp_units::isq::speed, mp_units::isq::height / mp_units::isq::duration,
              mp_units::possibly_negative, mp_units::opposite_of<rate_of_climb_speed>);

// The glide ratio of the manufacturer's polar is degraded by two independent factors, so the one the glider
// actually flies is a quantity of its own. Each factor is a strict kind: it can't be added to or compared with
// the other, a plain number doesn't become one implicitly, and a factor can't be applied twice unnoticed.
QUANTITY_SPEC(glide_ratio, mp_units::dimensionless, mp_units::isq::speed / sink_rate);
QUANTITY_SPEC(polar_glide_ratio, glide_ratio);
// how many times faster this glider sinks than its polar says (1 for factory performance)
QUANTITY_SPEC(polar_sink_factor, mp_units::dimensionless, mp_units::strict_kind);
// the bug setting of a flight computer: 100 % for a clean wing, less with insects on the leading edge
QUANTITY_SPEC(wing_cleanliness, mp_units::dimensionless, mp_units::strict_kind);
QUANTITY_SPEC(effective_glide_ratio, glide_ratio, polar_glide_ratio* wing_cleanliness / polar_sink_factor);

// The airspeed moves the glider through the air, the wind moves the air, and the ground speed is what the two
// make together. All three are speeds, but none of them may be passed for another.
QUANTITY_SPEC(true_airspeed, mp_units::isq::speed);
QUANTITY_SPEC(wind_speed, mp_units::isq::speed);
QUANTITY_SPEC(ground_speed, mp_units::isq::speed);

// The wind changes the distance flown over the ground in a given time, but not the height lost in it, so the glide
// ratio over the ground is the effective one scaled by the ground speed over the airspeed.
QUANTITY_SPEC(ground_glide_ratio, glide_ratio, effective_glide_ratio* ground_speed / true_airspeed);
// the glide ratio needed to reach a place: the distance to it over the height available
QUANTITY_SPEC(required_glide_ratio, glide_ratio, mp_units::isq::distance / mp_units::isq::height);

// The wind on a course splits into a component along it (positive from behind) and one across it (positive to the
// right). Each is the wind times its share, so the whole wind used as one of them doesn't compile.
QUANTITY_SPEC(tailwind_share, mp_units::dimensionless, mp_units::strict_kind);
QUANTITY_SPEC(tailwind_component, mp_units::isq::speed, wind_speed* tailwind_share);
QUANTITY_SPEC(crosswind_share, mp_units::dimensionless, mp_units::strict_kind);
QUANTITY_SPEC(crosswind_component, mp_units::isq::speed, wind_speed* crosswind_share);

// At another mass every point of the polar moves along its line through the origin, by the square root of the mass
// ratio. The published polar is read at the polar airspeed, the true airspeed over that scale.
QUANTITY_SPEC(mass_scale, mp_units::dimensionless, mp_units::strict_kind);
QUANTITY_SPEC(polar_airspeed, mp_units::isq::speed, true_airspeed / mass_scale);

// length
using distance = mp_units::quantity<mp_units::isq::distance[mp_units::si::kilo<mp_units::si::metre>]>;
// TODO change to isq::height in V3
using height = mp_units::quantity<mp_units::isq::altitude[mp_units::si::metre]>;

// time
using duration = mp_units::quantity<mp_units::isq::duration[mp_units::si::second]>;
using timestamp = mp_units::quantity_point<mp_units::isq::time[mp_units::si::second],
                                           mp_units::chrono_point_origin<std::chrono::system_clock>>;

// speed
using airspeed = mp_units::quantity<true_airspeed[mp_units::si::kilo<mp_units::si::metre> / mp_units::si::hour]>;
using polar_speed = mp_units::quantity<polar_airspeed[mp_units::si::kilo<mp_units::si::metre> / mp_units::si::hour]>;
using rate_of_climb = mp_units::quantity<rate_of_climb_speed[mp_units::si::metre / mp_units::si::second]>;

// definition of glide computer databases and utilities
struct glider {
  struct polar_point {
    polar_speed speed;
    rate_of_climb climb;
  };

  std::string name;
  // three points of the manufacturer's polar, published for the reference mass
  std::array<polar_point, 3> polar;
  mp_units::quantity<mp_units::si::kilogram> reference_mass;
  mp_units::quantity<mp_units::si::litre> water_tanks;
  // the speed range the glider may fly: below the stall speed it can't (at the reference mass, so it moves with the
  // polar), above the never-exceed speed it mustn't
  polar_speed stall_speed;
  airspeed never_exceed_speed;
};

// how this particular glider differs from its type's polar on this particular day
struct glider_condition {
  mp_units::quantity<polar_sink_factor[mp_units::one]> sink_factor;
  mp_units::quantity<wing_cleanliness[mp_units::percent]> cleanliness;
  mp_units::quantity<mp_units::si::litre> water{};
};

constexpr mp_units::quantity<polar_glide_ratio[mp_units::one]> polar_glide_ratio_at(const glider::polar_point& polar)
{
  return polar_glide_ratio(polar.speed / to_opposite<sink_rate>(polar.climb));
}

// The return type accepts only a polar glide ratio times the cleanliness over the sink factor: leaving a factor
// out, swapping them, or applying one twice doesn't compile.
constexpr mp_units::quantity<effective_glide_ratio[mp_units::one]> effective_glide_ratio_at(
  const glider::polar_point& polar, const glider_condition& c)
{
  return polar_glide_ratio_at(polar) * c.cleanliness / c.sink_factor;
}

// a liter of water ballast counted as 1 kg, as flight computers do
inline constexpr mp_units::quantity water_density = 1. * mp_units::si::kilogram / mp_units::si::litre;

inline mp_units::quantity<mass_scale[mp_units::one]> polar_scale(const glider& g, const glider_condition& c)
  MP_UNITS_PRE(!(c.water > g.water_tanks))
{
  MP_UNITS_EXPECTS(!(c.water > g.water_tanks));
  return mass_scale(sqrt((g.reference_mass + c.water * water_density) / g.reference_mass));
}

// The polar as a parabola through its three points: the rate of climb (negative) at an airspeed.
struct glide_polar {
  mp_units::quantity<(rate_of_climb_speed / pow<2>(polar_airspeed))[rate_of_climb::unit / pow<2>(polar_speed::unit)]>
    quad;
  mp_units::quantity<(rate_of_climb_speed / polar_airspeed)[rate_of_climb::unit / polar_speed::unit]> lin;
  rate_of_climb constant;
};

// The direction of a leg and the direction of the wind are both bearings, but neither may be passed for the other.
QUANTITY_SPEC(course_bearing, geographic::geo_bearing);
QUANTITY_SPEC(wind_bearing, geographic::geo_bearing);

using course_direction = mp_units::quantity_point<course_bearing[mp_units::si::degree], geographic::north_cw>;

// Pilots give the wind as the direction it blows from. A point on this origin stores that number, while the point
// itself is the direction the wind blows to. The half turn is a wind bearing, so read from north the point is one too.
inline constexpr struct wind_from final :
    mp_units::relative_point_origin<geographic::north_cw + wind_bearing(180. * mp_units::si::degree)> {
} wind_from;

using wind_direction = mp_units::quantity_point<wind_bearing[mp_units::si::degree], wind_from>;

struct wind {
  mp_units::quantity<wind_speed[mp_units::si::kilo<mp_units::si::metre> / mp_units::si::hour]> speed;
  wind_direction direction;
};

// A thermal lifts nearly as much across its core as in its center, and the lift falls off steeply towards its edge.
struct thermal {
  rate_of_climb core_lift;
  mp_units::quantity<mp_units::isq::radius[mp_units::si::metre]> radius;
};

struct weather {
  height cloud_base;
  struct thermal thermal;
  struct wind wind;
};

struct waypoint {
  std::string name;
  geographic::position<double> pos;
  geographic::msl_altitude alt;
};

class task {
public:
  using waypoints = std::vector<waypoint>;

  class leg {
    const waypoint* begin_;
    const waypoint* end_;
    distance length_ = spherical_distance(begin().pos, end().pos);
    course_direction course_{initial_bearing(begin().pos, end().pos)};
  public:
    // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
    leg(const waypoint& from, const waypoint& to) noexcept : begin_(&from), end_(&to) {}
    [[nodiscard]] constexpr const waypoint& begin() const { return *begin_; };
    [[nodiscard]] constexpr const waypoint& end() const { return *end_; }
    [[nodiscard]] constexpr distance get_distance() const { return length_; }
    [[nodiscard]] constexpr course_direction get_course() const { return course_; }
  };
  using legs = std::vector<leg>;

  template<std::ranges::input_range R>
    requires std::same_as<std::ranges::range_value_t<R>, waypoint>
  explicit task(const R& wpts) : waypoints_(std::ranges::begin(wpts), std::ranges::end(wpts))
  {
  }

  task(std::initializer_list<waypoint> wpts) : waypoints_(wpts) {}

  [[nodiscard]] const waypoints& get_waypoints() const { return waypoints_; }
  [[nodiscard]] const legs& get_legs() const { return legs_; }

  [[nodiscard]] const waypoint& get_start() const { return waypoints_.front(); }
  [[nodiscard]] const waypoint& get_finish() const { return waypoints_.back(); }

  [[nodiscard]] distance get_distance() const { return length_; }

  [[nodiscard]] distance get_leg_dist_offset(std::size_t leg_index) const
  {
    return leg_index == 0 ? distance{} : leg_total_distances_[leg_index - 1];
  }
  [[nodiscard]] std::size_t get_leg_index(distance dist) const
  {
    return static_cast<std::size_t>(
      std::ranges::distance(leg_total_distances_.cbegin(), std::ranges::lower_bound(leg_total_distances_, dist)));
  }

private:
  waypoints waypoints_;
  legs legs_ = make_legs(waypoints_);
  std::vector<distance> leg_total_distances_ = make_leg_total_distances(legs_);
  distance length_ = leg_total_distances_.back();

  static legs make_legs(const task::waypoints& wpts);
  static std::vector<distance> make_leg_total_distances(const legs& legs);
};

struct safety {
  height min_agl_height;
};

struct aircraft_tow {
  height height_agl;
  rate_of_climb performance;
};

struct flight_point {
  timestamp ts;
  geographic::msl_altitude alt;
  std::size_t leg_idx = 0;
  distance dist{};
};

constexpr height agl(geographic::msl_altitude glider_alt, geographic::msl_altitude terrain_level)
{
  return glider_alt - terrain_level;
}

// How the wind changes one leg for one glider. The glider holds the course by pointing its nose into the
// crosswind, so a part of its airspeed goes into canceling the crosswind and only the rest moves it along the leg.
struct leg_performance {
  airspeed speed_flown;
  mp_units::quantity<tailwind_component[mp_units::si::kilo<mp_units::si::metre> / mp_units::si::hour]> tailwind;
  // positive when the wind pushes the glider to the right of the course
  mp_units::quantity<crosswind_component[mp_units::si::kilo<mp_units::si::metre> / mp_units::si::hour]> crosswind;
  geographic::bearing<> heading;
  mp_units::quantity<ground_speed[mp_units::si::kilo<mp_units::si::metre> / mp_units::si::hour]> speed;
  mp_units::quantity<ground_glide_ratio[mp_units::one]> ratio;
};

// The angle the wings are tilted by in a turn. It is a strict kind, so it can't be mixed up with a course or a
// heading.
QUANTITY_SPEC(bank_angle, mp_units::isq::angular_measure, mp_units::strict_kind);

// How a glider circles in a thermal: the bank angle it chooses, the airspeed and the radius that follow from it, and
// the rate of climb it gets.
struct circling {
  mp_units::quantity<bank_angle[mp_units::si::degree]> bank;
  airspeed speed;
  mp_units::quantity<mp_units::isq::radius[mp_units::si::metre]> radius;
  rate_of_climb climb;
};

struct flight_phase {
  enum kind_t : std::uint8_t { tow, glide, circle, final_glide };
  kind_t kind;
  flight_point start;
  flight_point end;
};

struct flight_estimate {
  std::vector<leg_performance> legs;
  std::vector<flight_phase> phases;
  // when the glider leaves the last thermal
  mp_units::quantity<required_glide_ratio[mp_units::one]> required;
  mp_units::quantity<glide_ratio[mp_units::one]> over_ground;
};

// The mistakes the quantities above catch: each conversion below gives a wrong number, and each is rejected. The last
// check is the right recipe, which must convert.
template<typename From, typename To>
concept converts_implicitly = std::convertible_to<From, To>;
using wind_component_speed = quantity<tailwind_component[airspeed::unit]>;

// the whole wind used as one of its components, the cosine forgotten
static_assert(
  !converts_implicitly<decltype(quantity<wind_speed[airspeed::unit]>{} * quantity<one>{}), wind_component_speed>);
static_assert(!converts_implicitly<quantity<wind_speed[airspeed::unit]>, wind_component_speed>);

// the two components swapped
static_assert(!converts_implicitly<wind_component_speed, quantity<crosswind_component[airspeed::unit]>>);

// the published polar read at the true airspeed, the mass scale forgotten
static_assert(!converts_implicitly<airspeed, polar_speed>);

// the mass scale applied twice
static_assert(
  !converts_implicitly<decltype(quantity<mass_scale[one]>{} * quantity<mass_scale[one]>{} * polar_speed{}), airspeed>);

// a thermal's radius copied where a height or a leg distance belongs, or the other way round
static_assert(!converts_implicitly<decltype(thermal::radius), height>);
static_assert(!converts_implicitly<height, decltype(thermal::radius)>);
static_assert(!converts_implicitly<decltype(thermal::radius), distance>);
static_assert(!converts_implicitly<distance, decltype(thermal::radius)>);

// and the right recipe: the scale times the polar airspeed is the true airspeed
static_assert(converts_implicitly<decltype(quantity<mass_scale[one]>{} * polar_speed{}), airspeed>);

task::legs task::make_legs(const waypoints& wpts)
{
  task::legs res;
  res.reserve(wpts.size() - 1);
  auto to_leg = [](const waypoint& w1, const waypoint& w2) { return task::leg(w1, w2); };
  std::ranges::transform(wpts.cbegin(), prev(wpts.cend()), next(wpts.cbegin()), wpts.cend(), std::back_inserter(res),
                         to_leg);
  return res;
}

std::vector<distance> task::make_leg_total_distances(const legs& legs)
{
  std::vector<distance> res;
  res.reserve(legs.size());
  auto to_length = [](const leg& l) { return l.get_distance(); };
  std::transform_inclusive_scan(legs.cbegin(), legs.cend(), std::back_inserter(res), std::plus(), to_length,
                                distance::zero());
  return res;
}

geographic::msl_altitude terrain_level_alt(const task& t, const flight_point& pos)
{
  const task::leg& l = t.get_legs()[pos.leg_idx];
  const height alt_diff = l.end().alt - l.begin().alt;
  return l.begin().alt + alt_diff * ((pos.dist - t.get_leg_dist_offset(pos.leg_idx)) / l.get_distance());
}

// Returns `x` of the intersection of a glide line and a terrain line.
// y = -x / glide_ratio + pos.alt;
// y = (finish_alt - ground_alt) / dist_to_finish * x + ground_alt + min_agl_height;
// The glide ratio over the ground carries the kinds of the two factors of the effective one, so it becomes a plain
// glide ratio only explicitly.
distance glide_distance(const flight_point& pos, quantity<ground_glide_ratio[one]> ratio, const task& t,
                        const safety& s, geographic::msl_altitude ground_alt)
{
  const auto dist_to_finish = t.get_distance() - pos.dist;
  // A height over a slope is a horizontal distance; the cast states it.
  return quantity_cast<isq::distance>(ground_alt + s.min_agl_height - pos.alt) /
         ((ground_alt - t.get_finish().alt) / dist_to_finish - 1 / glide_ratio(ratio));
}

glide_polar fit_polar(const std::array<glider::polar_point, 3>& points)
{
  const auto& [p1, p2, p3] = points;
  const quantity slope_12 = (p2.climb - p1.climb) / (p2.speed - p1.speed);
  const quantity slope_23 = (p3.climb - p2.climb) / (p3.speed - p2.speed);
  const quantity quad = (slope_23 - slope_12) / (p3.speed - p1.speed);
  const quantity lin = slope_12 - quad * (p1.speed + p2.speed);
  const quantity constant = p1.climb - (quad * p1.speed + lin) * p1.speed;
  return {.quad = quad, .lin = lin, .constant = constant};
}

rate_of_climb climb_at(const glide_polar& polar, polar_speed speed)
{
  return (polar.quad * speed + polar.lin) * speed + polar.constant;
}

polar_speed min_sink_speed(const glide_polar& polar) { return -polar.lin / (2 * polar.quad); }

// where a line from the origin touches the published polar
polar_speed best_glide_speed(const glide_polar& polar) { return sqrt(polar.constant / polar.quad); }

// The airspeed to fly with this wind along the course when the next thermal is expected to give `expected_climb`: the
// tangent to the polar from (-tailwind, expected_climb). With no climb expected, it is the speed of the best glide
// ratio over the ground: the one of still air, faster into a headwind and slower with a tailwind.
airspeed speed_to_fly(const glide_polar& polar, quantity<mass_scale[one]> scale,
                      quantity<tailwind_component[si::kilo<si::metre> / non_si::hour]> tailwind,
                      rate_of_climb polar_climb)
{
  // The tangent is drawn on the published polar, from the point (-tailwind, expected climb) scaled to it. The wind is
  // a mark on the airspeed axis of that polar, where a ground speed of zero lies, so it is placed there by a cast.
  const quantity wind = quantity_cast<polar_airspeed>(-tailwind / scale);
  return scale * (wind + sqrt(pow<2>(wind) + (polar.constant - polar_climb + polar.lin * wind) / polar.quad));
}

leg_performance fly_course(course_direction course, const glider& g, const glider_condition& c, const wind& air_mass,
                           rate_of_climb expected_climb)
{
  const glide_polar polar = fit_polar(g.polar);
  // the angle from the course to the direction the wind blows to
  const quantity wind_angle = air_mass.direction - course;
  const quantity<tailwind_component[si::kilo<si::metre> / non_si::hour]> tailwind =
    air_mass.speed * tailwind_share(si::cos(wind_angle));
  const quantity<crosswind_component[si::kilo<si::metre> / non_si::hour]> crosswind =
    air_mass.speed * crosswind_share(si::sin(wind_angle));
  // The speed to fly comes from the published polar, while the glider sinks faster by the sink factor over the
  // cleanliness and by the mass scale, so the expected climb is scaled to that polar the other way round.
  const quantity scale = polar_scale(g, c);
  const rate_of_climb polar_climb = rate_of_climb_speed(expected_climb * c.cleanliness / (c.sink_factor * scale));
  const airspeed speed_flown = std::min(speed_to_fly(polar, scale, tailwind, polar_climb), g.never_exceed_speed);
  // The components carry their share in their kind, so they meet other speeds only as a plain `isq::speed`.
  if (!(isq::speed(abs(crosswind)) < speed_flown))
    throw std::invalid_argument("the crosswind is too strong for the glider to hold its course");
  const polar_speed on_polar = speed_flown / scale;
  const quantity ratio = effective_glide_ratio_at({on_polar, climb_at(polar, on_polar)}, c);
  // The glider turns its nose into the crosswind until the crosswind part of its airspeed cancels it. What is left
  // of the airspeed moves it along the course, and the tailwind adds to that.
  const quantity correction_angle = si::asin(isq::speed(crosswind) / speed_flown);
  const quantity speed = ground_speed(sqrt(pow<2>(speed_flown) - pow<2>(isq::speed(crosswind))) + isq::speed(tailwind));
  return {.speed_flown = speed_flown,
          .tailwind = tailwind,
          .crosswind = crosswind,
          .heading = course - geographic::geo_bearing(correction_angle),
          .speed = speed,
          .ratio = ratio * speed / speed_flown};
}

// the standard acceleration of gravity, under the short name physics uses
inline constexpr quantity g0 = 1. * codata::standard_gravity;

circling circle_in(const thermal& lift, const glider& g, const glider_condition& c)
{
  const glide_polar polar = fit_polar(g.polar);
  const quantity scale = polar_scale(g, c);
  // The polar stays nearly flat almost down to the stall, so the slower the glider circles, the tighter the circle
  // for little more sink. The pilot keeps a margin above the stall speed, which grows with the bank angle as every
  // speed does.
  const polar_speed on_polar = 1.1 * g.stall_speed;
  const airspeed straight_speed = scale * on_polar;
  const quantity straight_sink = to_opposite<rate_of_climb_speed>(
    sink_rate(straight_speed / effective_glide_ratio_at({on_polar, climb_at(polar, on_polar)}, c)));
  circling best{};
  bool first = true;
  for (quantity bank = 15. * bank_angle[si::degree]; bank <= 70. * bank_angle[si::degree];
       bank += 1. * bank_angle[si::degree]) {
    // In a turn the wings carry more than the weight, as if the glider were heavier by the load factor: its speeds
    // grow with the square root of it, and its sink with the power of 3/2.
    const quantity load_factor = 1. / si::cos(bank);
    const airspeed speed = straight_speed * sqrt(load_factor);
    const rate_of_climb sink = straight_sink * pow<3, 2>(load_factor);
    const quantity<isq::radius[si::metre]> radius = isq::radius(pow<2>(speed) / (g0 * si::tan(bank)));
    // nearly the full lift across the core, falling off steeply towards the edge
    const rate_of_climb lift_here = lift.core_lift * (1. - pow<4>(radius / lift.radius));
    const rate_of_climb climb = lift_here + sink;
    if (first || climb > best.climb) best = {bank, speed, radius, climb};
    first = false;
  }
  return best;
}

}  // namespace glide_computer

namespace {

using namespace glide_computer;

flight_point takeoff(timestamp start_ts, const task& t) { return {start_ts, t.get_start().alt}; }

flight_point tow(const flight_point& pos, const aircraft_tow& at)
{
  const duration tow_time = (at.height_agl / at.performance);
  const flight_point new_pos{pos.ts + tow_time, pos.alt + at.height_agl, pos.leg_idx, pos.dist};

  return new_pos;
}

// The height the glider loses on the way to the finish, leg by leg, each at its own glide ratio over the ground.
height height_to_finish(const task& route, const flight_point& pos, const std::vector<leg_performance>& legs)
{
  height res = height::zero();
  for (std::size_t leg_idx = pos.leg_idx; leg_idx < legs.size(); ++leg_idx) {
    const distance leg_from = leg_idx == pos.leg_idx ? pos.dist : route.get_leg_dist_offset(leg_idx);
    const distance leg_left = route.get_leg_dist_offset(leg_idx + 1) - leg_from;
    // A distance over a glide ratio is the height lost on it.
    res += leg_left / glide_ratio(legs[leg_idx].ratio);
  }
  return res;
}

flight_point circle(const flight_point& pos, rate_of_climb circling_rate, height cloud_base, const task& t,
                    const std::vector<leg_performance>& legs, height& height_to_gain)
{
  const leg_performance& on_leg = legs[pos.leg_idx];
  const height h_agl = agl(pos.alt, terrain_level_alt(t, pos));
  // The thermal's root stays on the ground, while the glider circling in it drifts with the air. A headwind takes it
  // back along the course while it climbs, so every meter of the climb has to pay for the distance lost in it as well.
  const quantity<one> drift_cost = isq::speed(on_leg.tailwind) / (circling_rate * glide_ratio(on_leg.ratio));
  if (!(1. + drift_cost > 0.))
    throw std::invalid_argument("the headwind takes the glider back faster than the thermal lifts it");
  const height height_wanted = height_to_gain / (1. + drift_cost);
  const height circling_height = std::min(cloud_base - h_agl, height_wanted);
  const duration circling_time = circling_height / circling_rate;
  const distance new_distance = pos.dist + isq::distance(on_leg.tailwind * circling_time);
  const flight_point new_pos{pos.ts + circling_time, pos.alt + circling_height, t.get_leg_index(new_distance),
                             new_distance};

  height_to_gain =
    circling_height < height_wanted ? (height_wanted - circling_height) * (1. + drift_cost) : height::zero();

  return new_pos;
}

flight_point glide(const flight_point& pos, const std::vector<leg_performance>& legs, const task& t, const safety& s)
{
  const leg_performance& on_leg = legs[pos.leg_idx];
  const auto ground_alt = terrain_level_alt(t, pos);
  const auto dist = glide_distance(pos, on_leg.ratio, t, s, ground_alt);
  const auto new_distance = pos.dist + dist;
  const duration glide_time = dist / on_leg.speed;
  const flight_point new_pos{pos.ts + glide_time, terrain_level_alt(t, pos) + s.min_agl_height,
                             t.get_leg_index(new_distance), new_distance};

  return new_pos;
}

flight_point final_glide(const flight_point& pos, const std::vector<leg_performance>& legs, const task& t)
{
  // each leg is flown at its own ground speed
  duration time_left = duration::zero();
  for (std::size_t leg_idx = pos.leg_idx; leg_idx < legs.size(); ++leg_idx)
    time_left +=
      (t.get_leg_dist_offset(leg_idx + 1) - (leg_idx == pos.leg_idx ? pos.dist : t.get_leg_dist_offset(leg_idx))) /
      legs[leg_idx].speed;
  const flight_point new_pos{pos.ts + time_left, t.get_finish().alt, t.get_legs().size() - 1, t.get_distance()};

  return new_pos;
}

}  // namespace

namespace glide_computer {

// `climb` is what `circle_in` gives this glider in today's thermals. It sets how fast the glider glides between them
// (the MacCready setting), and how long it circles in them.
flight_estimate estimate(timestamp start_ts, const glider& g, const glider_condition& c, const weather& w,
                         rate_of_climb climb, const task& t, const safety& s, const aircraft_tow& at)
  MP_UNITS_PRE(!(climb <= climb.zero()))
{
  MP_UNITS_EXPECTS(!(climb <= climb.zero()));
  flight_estimate res;

  // what the wind does to each leg
  res.legs.reserve(t.get_legs().size());
  for (const task::leg& route_leg : t.get_legs())
    res.legs.push_back(fly_course(route_leg.get_course(), g, c, w.wind, climb));

  flight_point pos = takeoff(start_ts, t);
  auto fly = [&](flight_phase::kind_t kind, const flight_point& new_pos) {
    res.phases.push_back({kind, pos, new_pos});
    pos = new_pos;
  };

  // estimate aircraft towing
  fly(flight_phase::tow, tow(pos, at));

  height height_to_gain;
  do {
    // glide to the next thermal
    fly(flight_phase::glide, glide(pos, res.legs, t, s));

    // how much height we still need to gain in the thermals to reach the destination?
    height_to_gain = t.get_finish().alt + height_to_finish(t, pos, res.legs) - pos.alt;

    // circle in a thermal to gain height
    if (height_to_gain > height::zero())
      fly(flight_phase::circle, circle(pos, climb, w.cloud_base, t, res.legs, height_to_gain));
  } while (height_to_gain > height::zero());

  // Can I make it? The glide ratio the rest of the way needs, against the one the glider makes over the ground on it.
  const distance dist_to_finish = t.get_distance() - pos.dist;
  res.required = required_glide_ratio(dist_to_finish / (pos.alt - t.get_finish().alt));
  res.over_ground = glide_ratio(dist_to_finish / height_to_finish(t, pos, res.legs));

  // final glide
  fly(flight_phase::final_glide, final_glide(pos, res.legs, t));
  return res;
}

}  // namespace glide_computer

namespace {

using namespace geographic;
using namespace glide_computer;
using namespace mp_units;

auto get_gliders()
{
  using namespace mp_units::si::unit_symbols;
  MP_UNITS_DIAGNOSTIC_PUSH
  MP_UNITS_DIAGNOSTIC_IGNORE_MISSING_BRACES
  // three points of each polar, the reference mass and the water ballast are from the polar files of LK8000
  // (https://github.com/LK8000/LK8000); the stall and the never-exceed speeds follow them
  static const std::array gliders = {
    glider{"SZD-30 Pirat",
           {{{75. * km / h, -0.7 * m / s}, {83. * km / h, -0.739 * m / s}, {150. * km / h, -2.46 * m / s}}},
           340. * kg,
           0. * L,
           60. * km / h,
           195. * km / h},
    glider{"SZD-51-1 Junior",
           {{{70. * km / h, -0.58 * m / s}, {130. * km / h, -1.6 * m / s}, {180. * km / h, -3.6 * m / s}}},
           333. * kg,
           0. * L,
           60. * km / h,
           220. * km / h},
    glider{"SZD-48-3 Jantar Std 3",
           {{{95. * km / h, -0.66 * m / s}, {180. * km / h, -2.24 * m / s}, {220. * km / h, -3.85 * m / s}}},
           326. * kg,
           150. * L,
           68. * km / h,
           285. * km / h},
    glider{"SZD-56-2 Diana 2",
           {{{100.5 * km / h, -0.557 * m / s}, {146.3 * km / h, -1.147 * m / s}, {185.6 * km / h, -2.146 * m / s}}},
           270. * kg,
           250. * L,
           60. * km / h,
           265. * km / h}};
  MP_UNITS_DIAGNOSTIC_POP
  return gliders;
}

auto get_weather_conditions()
{
  using namespace mp_units::si::unit_symbols;
  // the wind as pilots give it: its speed and the direction it blows from
  static const std::array weather_conditions = {
    std::pair{"Wide", weather{1900 * m, {5. * m / s, 200. * m}, {10. * km / h, wind_from + wind_bearing(270. * deg)}}},
    std::pair{"Narrow", weather{1550 * m, {6. * m / s, 70. * m}, {15. * km / h, wind_from + wind_bearing(240. * deg)}}},
    std::pair{"Weak", weather{850 * m, {2.5 * m / s, 150. * m}, {25. * km / h, wind_from + wind_bearing(300. * deg)}}}};
  return weather_conditions;
}

auto get_waypoints()
{
  using namespace geographic::literals;
  using namespace mp_units::yard_pound::unit_symbols;
  static const std::array waypoints = {
    waypoint{"EPPR", {54.24772_N, 18.6745_E}, mean_sea_level + 16. * ft},   // N54°14'51.8" E18°40'28.2"
    waypoint{"EPGI", {53.52442_N, 18.84947_E}, mean_sea_level + 115. * ft}  // N53°31'27.9" E18°50'58.1"
  };
  return waypoints;
}

// pilots read a direction from 0° to 360°
quantity<geo_bearing[si::degree]> compass(bearing<> direction)
{
  const quantity angle = direction.delta_from(north_cw);
  return angle < angle.zero() ? angle + geo_bearing(360. * si::degree) : angle;
}

template<std::ranges::input_range R>
  requires(std::same_as<std::ranges::range_value_t<R>, glider>)
void print(const R& gliders, const glider_condition& condition)
{
  using namespace mp_units::si::unit_symbols;
  std::cout << MP_UNITS_STD_FMT::format(
    "Gliders (sinking {::N[.2f]} times faster than the polar, wings {::N[.0f]} clean):\n\n", condition.sink_factor,
    condition.cleanliness);
  std::cout << MP_UNITS_STD_FMT::format("| {:<21} | {:^19} | {:^15} | {:^19} | {:^15} |\n", "Glider",
                                        "Best glide ratio", "Effective ratio", "Least sink", "Speed range");
  std::cout << MP_UNITS_STD_FMT::format("|{0:-^23}|{0:-^21}|{0:-^17}|{0:-^21}|{0:-^17}|\n", "");
  for (const glider& sailplane : gliders) {
    const glide_polar polar = fit_polar(sailplane.polar);
    const polar_speed best = best_glide_speed(polar);
    // the least sink within the speed range the glider may fly
    const polar_speed least_sink = std::max(min_sink_speed(polar), sailplane.stall_speed);
    std::cout << MP_UNITS_STD_FMT::format(
      "| {:<21} | {:>7:N[.1f]} at {:>8:N[.0f]} | {:>15:N[.1f]} | {:>5:N[.2f]} at {:>7:N[.0f]} | "
      "{:>6%N:N[.0f]}-{:>3%N:N[.0f]} km/h |\n",
      sailplane.name, polar_glide_ratio_at({best, climb_at(polar, best)}).in(one), best,
      effective_glide_ratio_at({best, climb_at(polar, best)}, condition).in(one), -climb_at(polar, least_sink),
      least_sink, sailplane.stall_speed, sailplane.never_exceed_speed);
  }
  std::cout << "\n";
}

template<std::ranges::input_range R>
  requires(std::same_as<std::ranges::range_value_t<R>, std::pair<const char*, weather>>)
void print(const R& conditions)
{
  std::cout << "Conditions:\n\n";
  std::cout << MP_UNITS_STD_FMT::format("| {:<10} | {:^10} | {:^18} | {:^17} |\n", "Conditions", "Cloud base",
                                        "Thermals (core, r)", "Wind");
  std::cout << MP_UNITS_STD_FMT::format("|{0:-^12}|{0:-^12}|{0:-^20}|{0:-^19}|\n", "");
  for (const auto& [name, today] : conditions)
    std::cout << MP_UNITS_STD_FMT::format(
      "| {:<10} | {:>6:N[.0f]} AGL | {:>7:N[.1f]}, {:>9:N[.0f]} | {:>7:N[.0f]} from {:>4:N[.0f]} |\n", name,
      today.cloud_base, today.thermal.core_lift, today.thermal.radius, today.wind.speed,
      today.wind.direction.quantity_ref_from(wind_from));
  std::cout << "\n";
}

void print(const task& route, const safety& margin, const aircraft_tow& tow)
{
  std::cout << "Task: " << route.get_start().name;
  for (const auto& route_leg : route.get_legs()) std::cout << " -> " << route_leg.end().name;
  std::cout << MP_UNITS_STD_FMT::format(", {::N[.1f]}\n", route.get_distance());
  for (const auto& route_leg : route.get_legs())
    std::cout << MP_UNITS_STD_FMT::format("- {} -> {}: {::N[.1f]}, course {::N[.0f]}\n", route_leg.begin().name,
                                          route_leg.end().name, route_leg.get_distance(),
                                          compass(route_leg.get_course()));
  std::cout << MP_UNITS_STD_FMT::format("Safety height: {::N[.0f]} AGL, aircraft tow: {::N[.0f]} at {::N[.1f]}\n\n",
                                        margin.min_agl_height, tow.height_agl, tow.performance);
}

// The wind alone, on a course to the north: the airspeed to fly and the glide ratio over the ground it gives.
template<std::ranges::input_range R>
  requires(std::same_as<std::ranges::range_value_t<R>, glider>)
void print_wind_effect(const R& gliders, const glider_condition& condition)
{
  using namespace mp_units::si::unit_symbols;
  const course_direction course = north_cw + course_bearing(0. * deg);
  const std::array winds = {std::pair{"still air", wind{0. * km / h, wind_from + wind_bearing(0. * deg)}},
                            std::pair{"head 10", wind{10. * km / h, wind_from + wind_bearing(0. * deg)}},
                            std::pair{"head 20", wind{20. * km / h, wind_from + wind_bearing(0. * deg)}},
                            std::pair{"head 30", wind{30. * km / h, wind_from + wind_bearing(0. * deg)}},
                            std::pair{"tail 20", wind{20. * km / h, wind_from + wind_bearing(180. * deg)}},
                            std::pair{"cross 20", wind{20. * km / h, wind_from + wind_bearing(90. * deg)}}};

  std::cout << "Glide ratio over the ground (airspeed to fly in km/h) in a wind of so many km/h:\n\n";
  std::cout << MP_UNITS_STD_FMT::format("| {:<21} |", "Glider");
  for (const auto& [name, air_mass] : winds) std::cout << MP_UNITS_STD_FMT::format(" {:^10} |", name);
  std::cout << MP_UNITS_STD_FMT::format("\n|{:-^23}|", "");
  for (std::size_t col = 0; col < winds.size(); ++col) std::cout << MP_UNITS_STD_FMT::format("{:-^12}|", "");
  std::cout << "\n";
  for (const glider& sailplane : gliders) {
    std::cout << MP_UNITS_STD_FMT::format("| {:<21} |", sailplane.name);
    for (const auto& [name, air_mass] : winds) {
      const leg_performance perf = fly_course(course, sailplane, condition, air_mass, rate_of_climb::zero());
      std::cout << MP_UNITS_STD_FMT::format(" {:>4:N[.1f]} ({:>3%N:N[.0f]}) |", perf.ratio.in(one), perf.speed_flown);
    }
    std::cout << "\n";
  }
  std::cout << "\n";
}

// How each glider circles in each kind of thermal.
template<std::ranges::input_range G, std::ranges::input_range W>
  requires(std::same_as<std::ranges::range_value_t<G>, glider> &&
           std::same_as<std::ranges::range_value_t<W>, std::pair<const char*, weather>>)
void print_circling(const G& gliders, const W& conditions, const glider_condition& condition)
{
  std::cout << "Circling in each kind of thermal:\n\n";
  std::cout << MP_UNITS_STD_FMT::format("| {:<21} | {:^8} | {:^5} | {:^9} | {:^7} | {:^9} |\n", "Glider", "Thermals",
                                        "Bank", "Airspeed", "Radius", "Climb");
  std::cout << MP_UNITS_STD_FMT::format("|{0:-^23}|{0:-^10}|{0:-^7}|{0:-^11}|{0:-^9}|{0:-^11}|\n", "");
  for (const glider& sailplane : gliders)
    for (const auto& [name, today] : conditions) {
      const circling turn = circle_in(today.thermal, sailplane, condition);
      std::cout << MP_UNITS_STD_FMT::format(
        "| {:<21} | {:<8} | {:>5:N[.0f]} | {:>9:N[.0f]} | {:>7:N[.0f]} | {:>9:N[.1f]} |\n", sailplane.name, name,
        turn.bank, turn.speed, turn.radius, turn.climb);
    }
  std::cout << "\n";
}

duration flight_time(const flight_estimate& flight)
{
  return flight.phases.back().end.ts - flight.phases.front().start.ts;
}

inline constexpr rate_of_climb weakest_climb_worth_water = 0.5 * si::metre / si::second;

// The gliders with water tanks, flown dry and with full tanks in all conditions: the task time and the climb.
template<std::ranges::input_range G, std::ranges::input_range W>
  requires(std::same_as<std::ranges::range_value_t<G>, glider> &&
           std::same_as<std::ranges::range_value_t<W>, std::pair<const char*, weather>>)
void print_ballast(const G& gliders, const W& conditions, const glider_condition& condition, timestamp start_time,
                   const task& route, const safety& margin, const aircraft_tow& tow)
{
  std::cout << "Water ballast (task time, climb):\n\n";
  std::cout << MP_UNITS_STD_FMT::format("| {:<21} | {:<7} |", "Glider", "Water");
  for (const auto& [name, today] : conditions) std::cout << MP_UNITS_STD_FMT::format(" {:^18} |", name);
  std::cout << MP_UNITS_STD_FMT::format("\n|{:-^23}|{:-^9}|", "", "");
  for (std::size_t col = 0; col < std::ranges::size(conditions); ++col)
    std::cout << MP_UNITS_STD_FMT::format("{:-^20}|", "");
  std::cout << "\n";
  for (const glider& sailplane : gliders) {
    if (sailplane.water_tanks == sailplane.water_tanks.zero()) continue;
    for (const auto water : {sailplane.water_tanks.zero(), sailplane.water_tanks}) {
      glider_condition loaded = condition;
      loaded.water = water;
      std::cout << MP_UNITS_STD_FMT::format("| {:<21} | {:>7:N[.0f]} |", sailplane.name, water);
      for (const auto& [name, today] : conditions) {
        const rate_of_climb climb = circle_in(today.thermal, sailplane, loaded).climb;
        // In a climb this weak a pilot dumps the water rather than circle with it.
        if (climb >= weakest_climb_worth_water)
          std::cout << MP_UNITS_STD_FMT::format(" {:>7:N[.0f]}, {:>9:N[.1f]} |",
                                                value_cast<si::minute>(flight_time(estimate(
                                                  start_time, sailplane, loaded, today, climb, route, margin, tow))),
                                                climb);
        else
          std::cout << MP_UNITS_STD_FMT::format(" {:<8}{:>10:N[.1f]} |", "too weak", climb);
      }
      std::cout << "\n";
    }
  }
  std::cout << "\n";
}

void print_legs(const task& route, const flight_estimate& flight)
{
  std::cout << MP_UNITS_STD_FMT::format("| {:<12} | {:^9} | {:^10} | {:^10} | {:^9} | {:^9} | {:^12} | {:^12} |\n",
                                        "Leg", "Course", "Tailwind", "Crosswind", "Airspeed", "Heading", "Ground speed",
                                        "Glide ratio");
  std::cout << MP_UNITS_STD_FMT::format("|{0:-^14}|{0:-^11}|{0:-^12}|{0:-^12}|{0:-^11}|{0:-^11}|{0:-^14}|{0:-^14}|\n",
                                        "");
  for (std::size_t leg_idx = 0; leg_idx < flight.legs.size(); ++leg_idx) {
    const task::leg& route_leg = route.get_legs()[leg_idx];
    const leg_performance& perf = flight.legs[leg_idx];
    std::cout << MP_UNITS_STD_FMT::format(
      "| {:<12} | {:>9:N[.0f]} | {:>10:N[.1f]} | {:>10:N[.1f]} | {:>9:N[.0f]} | {:>9:N[.0f]} | {:>12:N[.1f]} | "
      "{:>12:N[.1f]} |\n",
      route_leg.begin().name + " -> " + route_leg.end().name, compass(route_leg.get_course()), perf.tailwind,
      perf.crosswind, perf.speed_flown, compass(perf.heading), perf.speed, perf.ratio.in(one));
  }
  std::cout << "\n";
}

void print_phases(const flight_estimate& flight)
{
  static constexpr std::array names = {"Tow", "Glide", "Circle", "Final Glide"};
  const timestamp start_ts = flight.phases.front().start.ts;
  std::cout << MP_UNITS_STD_FMT::format("| {:<12} | {:^28} | {:^26} | {:^21} |\n", "Flight phase", "Duration",
                                        "Distance", "Height");
  std::cout << MP_UNITS_STD_FMT::format("|{0:-^14}|{0:-^30}|{0:-^28}|{0:-^23}|\n", "");
  for (const flight_phase& phase : flight.phases)
    std::cout << MP_UNITS_STD_FMT::format(
      "| {:<12} | {:>9:N[.1f]} (Total: {:>9:N[.1f]}) | {:>8:N[.1f]} (Total: {:>8:N[.1f]}) | {:>7:N[.0f]} "
      "({:>6:N[.0f]}) "
      "|\n",
      names[phase.kind], value_cast<si::minute>(phase.end.ts - phase.start.ts),
      value_cast<si::minute>(phase.end.ts - start_ts), phase.end.dist - phase.start.dist, phase.end.dist,
      phase.end.alt - phase.start.alt, phase.end.alt);
  std::cout << MP_UNITS_STD_FMT::format(
    "Leaving the last thermal: required glide ratio {::N[.1f]}, over the ground {::N[.1f]}\n\n",
    flight.required.in(one), flight.over_ground.in(one));
}

void example()
{
  using namespace mp_units::si::unit_symbols;

  const safety sfty = {300 * m};
  const auto gliders = get_gliders();
  // an older airframe that sinks 5 % faster than its polar, with insects on the wings after a few hours of flying
  const glider_condition condition = {polar_sink_factor(1.05 * one), wing_cleanliness(90. * percent)};
  const auto waypoints = get_waypoints();
  const auto weather_conditions = get_weather_conditions();
  const task flight_task = {waypoints[0], waypoints[1], waypoints[0]};
  const aircraft_tow tow = {400 * m, 1.6 * m / s};
  const timestamp start_time(std::chrono::system_clock::now());

  print(gliders, condition);
  print(weather_conditions);
  print(flight_task, sfty, tow);
  print_wind_effect(gliders, condition);

  print_circling(gliders, weather_conditions, condition);

  // every glider in all conditions: how long the task takes and the average speed over it
  std::cout << "Task time and average speed:\n\n";
  std::cout << MP_UNITS_STD_FMT::format("| {:<21} |", "Glider");
  for (const auto& [name, today] : weather_conditions) std::cout << MP_UNITS_STD_FMT::format(" {:^20} |", name);
  std::cout << MP_UNITS_STD_FMT::format("\n|{:-^23}|", "");
  for (std::size_t col = 0; col < weather_conditions.size(); ++col)
    std::cout << MP_UNITS_STD_FMT::format("{:-^22}|", "");
  std::cout << "\n";
  for (const glider& sailplane : gliders) {
    std::cout << MP_UNITS_STD_FMT::format("| {:<21} |", sailplane.name);
    for (const auto& [name, today] : weather_conditions) {
      const rate_of_climb climb = circle_in(today.thermal, sailplane, condition).climb;
      const duration time =
        flight_time(estimate(start_time, sailplane, condition, today, climb, flight_task, sfty, tow));
      std::cout << MP_UNITS_STD_FMT::format(" {:>7:N[.0f]}, {:>11:N[.1f]} |", value_cast<min>(time),
                                            (flight_task.get_distance() / time).in(km / h));
    }
    std::cout << "\n";
  }
  std::cout << "\n";

  print_ballast(gliders, weather_conditions, condition, start_time, flight_task, sfty, tow);

  // one flight in detail
  const glider& sailplane = gliders[3];
  const auto& [name, today] = weather_conditions[1];
  std::cout << "One flight in detail: " << sailplane.name << ", " << name << " thermals\n\n";
  const flight_estimate flight = estimate(start_time, sailplane, condition, today,
                                          circle_in(today.thermal, sailplane, condition).climb, flight_task, sfty, tow);
  print_legs(flight_task, flight);
  print_phases(flight);
}

}  // namespace

int main()
{
  try {
    example();
  } catch (const std::exception& ex) {
    std::cerr << "Unhandled std exception caught: " << ex.what() << '\n';
  } catch (...) {
    std::cerr << "Unhandled unknown exception caught\n";
  }
}
