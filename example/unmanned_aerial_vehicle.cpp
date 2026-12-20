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

#include "geographic.h"
#include <mp-units/compat_macros.h>
#include <cassert>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <iostream>
#include <string>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/ext/format.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>
#include <mp-units/systems/yard_pound.h>
#endif

using namespace mp_units;
using namespace geographic;

// **** HAE ****

// A GPS receiver measures the height above the WGS84 ellipsoid (HAE). The altitude above mean
// sea level (MSL) is measured from the geoid instead, and the geoid is known only through a model,
// so converting between the two needs one: h ≈ H + N, where N is the geoid undulation, the height
// of the geoid above the ellipsoid at the given position.

// clang-format off
inline constexpr struct height_above_ellipsoid final : absolute_point_origin<isq::altitude> {} height_above_ellipsoid;
// clang-format on

using hae_altitude = quantity_point<isq::altitude[si::metre], height_above_ellipsoid>;

template<class CharT, class Traits>
std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os, hae_altitude a)
{
  return os << a.delta_from(height_above_ellipsoid) << " HAE";
}

template<typename Char>
struct MP_UNITS_STD_FMT::formatter<hae_altitude, Char> : formatter<hae_altitude::quantity_type, Char> {
  template<typename FormatContext>
  auto format(hae_altitude a, FormatContext& ctx) const -> decltype(ctx.out())
  {
    ctx.advance_to(formatter<hae_altitude::quantity_type, Char>::format(a.delta_from(height_above_ellipsoid), ctx));
    return MP_UNITS_STD_FMT::format_to(ctx.out(), " HAE");
  }
};

enum class earth_gravity_model : std::int8_t { egm84_15, egm96_5, egm2008_1 };

constexpr const char* to_text(earth_gravity_model m)
{
  switch (m) {
    using enum earth_gravity_model;
    case egm84_15:
      return "EGM84-15";
    case egm96_5:
      return "EGM96-5";
    case egm2008_1:
      return "EGM2008-1";
  }
  assert(false && "unsupported enum value");
  return nullptr;
}

// A stub: a real program asks a geodetic library, such as GeographicLib, for the undulation
// (https://geographiclib.sourceforge.io/C++/doc/geoid.html). The value returned is the EGM2008
// undulation near Gdansk. N is signed and ranges from about -106 m to +85 m over the Earth.
quantity<isq::altitude[si::metre]> geoid_undulation(position<double> /* pos */, earth_gravity_model /* egm */)
{
  return isq::altitude(29.49 * si::metre);
}

// The geoid and the ellipsoid are independent origins, and the offset between them depends on
// the position and the model, so the conversion is a frame projection with runtime arguments.
template<>
inline constexpr auto mp_units::frame_projection<mean_sea_level, height_above_ellipsoid> =
  [](QuantityPointOf<isq::altitude> auto msl, position<double> pos, earth_gravity_model egm) {
    return height_above_ellipsoid + (msl.delta_from(mean_sea_level) + geoid_undulation(pos, egm));  // h ≈ H + N
  };

template<>
inline constexpr auto mp_units::frame_projection<height_above_ellipsoid, mean_sea_level> =
  [](QuantityPointOf<isq::altitude> auto hae, position<double> pos, earth_gravity_model egm) {
    return mean_sea_level + (hae.delta_from(height_above_ellipsoid) - geoid_undulation(pos, egm));  // H ≈ h - N
  };

// **** HAL ****

// clang-format off
inline constexpr struct height_above_launch final : absolute_point_origin<isq::altitude> {} height_above_launch;
// clang-format on

using hal_altitude = quantity_point<isq::altitude[si::metre], height_above_launch>;

template<class CharT, class Traits>
std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os, hal_altitude a)
{
  return os << a.delta_from(height_above_launch) << " HAL";
}

template<typename Char>
struct MP_UNITS_STD_FMT::formatter<hal_altitude, Char> : formatter<hal_altitude::quantity_type, Char> {
  template<typename FormatContext>
  auto format(hal_altitude a, FormatContext& ctx) const -> decltype(ctx.out())
  {
    ctx.advance_to(formatter<hal_altitude::quantity_type, Char>::format(a.delta_from(height_above_launch), ctx));
    return MP_UNITS_STD_FMT::format_to(ctx.out(), " HAL");
  }
};

// The launch site is known only when the drone takes off, so the offset between mean sea level
// and the launch site is a runtime value too, and the launch site is an argument of the projection.
template<>
inline constexpr auto mp_units::frame_projection<mean_sea_level, height_above_launch> =
  [](QuantityPointOf<isq::altitude> auto msl, msl_altitude launch_site) {
    return height_above_launch + (msl - launch_site);
  };

template<>
inline constexpr auto mp_units::frame_projection<height_above_launch, mean_sea_level> =
  [](QuantityPointOf<isq::altitude> auto hal, msl_altitude launch_site) {
    return launch_site + hal.delta_from(height_above_launch);
  };

// **** UAV ****

class unmanned_aerial_vehicle {
  msl_altitude current_ = mean_sea_level + 0 * si::metre;
  msl_altitude launch_ = current_;
public:
  void take_off(msl_altitude alt) { launch_ = alt; }
  [[nodiscard]] msl_altitude take_off() const { return launch_; }

  void current(msl_altitude alt) { current_ = alt; }
  [[nodiscard]] msl_altitude current() const { return current_; }

  [[nodiscard]] hal_altitude hal() const { return current_.point_for(height_above_launch, launch_); }
};

int main()
{
  using namespace mp_units::si::unit_symbols;
  using namespace mp_units::yard_pound::unit_symbols;
  constexpr earth_gravity_model egm = earth_gravity_model::egm2008_1;

  // The drone takes off from the edge of a hill and flies out over the flat lowland below it.
  const position<double> pos = {54.24772_N, 18.6745_E};
  const msl_altitude launch_site = mean_sea_level + 62. * m;              // from the map
  const msl_altitude ground_below = mean_sea_level + 4. * m;              // from the map
  const msl_altitude controlled_airspace = mean_sea_level + 1'500. * ft;  // from the aeronautical chart
  const quantity max_height = isq::height(120. * m);                      // EU open category limit

  unmanned_aerial_vehicle uav;
  uav.take_off(launch_site);

  const hae_altitude gps_fix = height_above_ellipsoid + 205. * m;  // what the GPS receiver reports
  uav.current(gps_fix.point_for(mean_sea_level, pos, egm));

  const quantity agl = uav.current().delta_from(ground_below);
  std::cout << MP_UNITS_STD_FMT::format("launch site          : {::N[.2f]} = {::N[.2f]}\n", launch_site,
                                        launch_site.point_for(height_above_ellipsoid, pos, egm));
  std::cout << MP_UNITS_STD_FMT::format("GPS fix              : {::N[.2f]}\n", gps_fix);
  std::cout << MP_UNITS_STD_FMT::format("geoid ({:9})    : {::N[.2f]}\n", to_text(egm), uav.current());
  std::cout << MP_UNITS_STD_FMT::format("above the launch site: {::N[.2f]}\n", uav.hal());
  std::cout << MP_UNITS_STD_FMT::format("above the ground     : {::N[.2f]} ({} the {} limit)\n", agl,
                                        agl > max_height ? "above" : "within", max_height);
  std::cout << MP_UNITS_STD_FMT::format("below the airspace   : {::N[.2f]}\n", controlled_airspace - uav.current());
}
