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

#pragma once

#include <mp-units/compat_macros.h>
//
#include "geographic.h"
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <array>
#include <chrono>
#include <concepts>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <string>  // IWYU pragma: keep
#include <vector>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/math.h>  // IWYU pragma: keep
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>
#endif

// An example of a really simplified tactical glide computer
// Simplifications:
// - no influence of the ballast (pilot weight, water, etc) to glider performance
// - only one point on a glider polar curve
// - no influence of bank angle (during circling) on a glider performance
// - no wind
// - constant thermals strength
// - thermals exactly where and when we need them ;-)
// - no airspaces
// - ground level changes linearly between waypoints
// - no ground obstacles (e.g. mountains) to pass
// - flight path exactly on a shortest possible line to destination

namespace glide_computer {

// https://en.wikipedia.org/wiki/Flight_planning#Units_of_measurement
QUANTITY_SPEC(rate_of_climb_speed, mp_units::isq::speed, mp_units::isq::height / mp_units::isq::duration);

// The glide ratio of the manufacturer's polar is degraded by two independent factors, so the one the glider
// actually flies is a quantity of its own. Each factor is a `subkind`: it can't be added to or compared with
// the other, a plain number doesn't become one implicitly, and a factor can't be applied twice unnoticed.
QUANTITY_SPEC(glide_ratio, mp_units::dimensionless, mp_units::isq::speed / rate_of_climb_speed);
QUANTITY_SPEC(polar_glide_ratio, glide_ratio);
// how many times faster this glider sinks than its polar says (1 for factory performance)
QUANTITY_SPEC(polar_sink_factor, mp_units::dimensionless, mp_units::subkind);
// the bug setting of a flight computer: 100 % for a clean wing, less with insects on the leading edge
QUANTITY_SPEC(wing_cleanliness, mp_units::dimensionless, mp_units::subkind);
QUANTITY_SPEC(effective_glide_ratio, glide_ratio, polar_glide_ratio* wing_cleanliness / polar_sink_factor);

// length
using distance = mp_units::quantity<mp_units::isq::distance[mp_units::si::kilo<mp_units::si::metre>]>;
// TODO change to isq::height in V3
using height = mp_units::quantity<mp_units::isq::altitude[mp_units::si::metre]>;

// time
using duration = mp_units::quantity<mp_units::isq::duration[mp_units::si::second]>;
using timestamp = mp_units::quantity_point<mp_units::isq::time[mp_units::si::second],
                                           mp_units::chrono_point_origin<std::chrono::system_clock>>;

// speed
using airspeed = mp_units::quantity<mp_units::isq::speed[mp_units::si::kilo<mp_units::si::metre> / mp_units::si::hour]>;
using rate_of_climb = mp_units::quantity<rate_of_climb_speed[mp_units::si::metre / mp_units::si::second]>;

// definition of glide computer databases and utilities
struct glider {
  struct polar_point {
    airspeed v;
    rate_of_climb climb;
  };

  std::string name;
  std::array<polar_point, 1> polar;
};

// how this particular glider differs from its type's polar on this particular day
struct glider_condition {
  mp_units::quantity<polar_sink_factor[mp_units::one]> sink_factor;
  mp_units::quantity<wing_cleanliness[mp_units::percent]> cleanliness;
};

constexpr mp_units::quantity<polar_glide_ratio[mp_units::one]> polar_glide_ratio_at(const glider::polar_point& polar)
{
  return polar_glide_ratio(polar.v / -polar.climb);
}

// The return type accepts only a polar glide ratio times the cleanliness over the sink factor: leaving a factor
// out, swapping them, or applying one twice doesn't compile.
constexpr mp_units::quantity<effective_glide_ratio[mp_units::one]> effective_glide_ratio_at(
  const glider::polar_point& polar, const glider_condition& c)
{
  return polar_glide_ratio_at(polar) * c.cleanliness / c.sink_factor;
}

struct weather {
  height cloud_base;
  rate_of_climb thermal_strength;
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
  public:
    // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
    leg(const waypoint& b, const waypoint& e) noexcept : begin_(&b), end_(&e) {}
    [[nodiscard]] constexpr const waypoint& begin() const { return *begin_; };
    [[nodiscard]] constexpr const waypoint& end() const { return *end_; }
    [[nodiscard]] constexpr distance get_distance() const { return length_; }
  };
  using legs = std::vector<leg>;

  template<std::ranges::input_range R>
    requires std::same_as<std::ranges::range_value_t<R>, waypoint>
  explicit task(const R& r) : waypoints_(std::ranges::begin(r), std::ranges::end(r))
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

geographic::msl_altitude terrain_level_alt(const task& t, const flight_point& pos);

constexpr height agl(geographic::msl_altitude glider_alt, geographic::msl_altitude terrain_level)
{
  return glider_alt - terrain_level;
}

inline mp_units::quantity<mp_units::isq::length[mp_units::si::kilo<mp_units::si::metre>]> length_3d(distance dist,
                                                                                                    height h)
{
  return hypot(dist, h);
}

distance glide_distance(const flight_point& pos, mp_units::quantity<effective_glide_ratio[mp_units::one]> ratio,
                        const task& t, const safety& s, geographic::msl_altitude ground_alt);

void estimate(timestamp start_ts, const glider& g, const glider_condition& c, const weather& w, const task& t,
              const safety& s, const aircraft_tow& at);

}  // namespace glide_computer
