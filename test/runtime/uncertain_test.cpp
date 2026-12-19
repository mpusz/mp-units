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

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <sstream>
#include <string>
#include <type_traits>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/math.h>
#include <mp-units/systems/codata.h>
#include <mp-units/systems/hep.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#endif

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using namespace Catch::Matchers;
using mp_units::utility::as_measurement;
using mp_units::utility::independent;
using mp_units::utility::measure;
using mp_units::utility::measure_correlated;
using mp_units::utility::source_id;
using mp_units::utility::source_overflow;
using mp_units::utility::tracked;
using mp_units::utility::tracked_uncertain;
using mp_units::utility::uncertain;

TEST_CASE("uncertain observers", "[uncertain]")
{
  const uncertain val{10.0, 0.1};
  CHECK(val.central_value() == 10.0);
  CHECK(val.standard_uncertainty() == 0.1);
  CHECK_THAT(val.relative_standard_uncertainty(), WithinRel(0.01));
  CHECK_THAT(val.lower_bound(), WithinRel(9.9));
  CHECK_THAT(val.upper_bound(), WithinRel(10.1));

  const uncertain<double> exact = 5.0;
  CHECK(exact.central_value() == 5.0);
  CHECK(exact.standard_uncertainty() == 0.0);

  // GUM and the VIM define the relative standard uncertainty as u(x)/|x|, so it is a magnitude
  // and never negative, even though the central value may be (CODATA publishes negative magnetic
  // moments and g-factors).
  const uncertain negative{-2.00231930436092, 3.6e-13};
  CHECK(negative.central_value() < 0.0);
  CHECK(negative.relative_standard_uncertainty() > 0.0);
  CHECK_THAT(negative.relative_standard_uncertainty(), WithinRel(3.6e-13 / 2.00231930436092));
}

TEST_CASE("metrological compatibility", "[uncertain]")
{
  SECTION("two measurements agree when their difference is within k times its uncertainty")
  {
    // the difference is 0.5 with a standard uncertainty of √(0.3² + 0.4²) = 0.5
    CHECK(metrologically_compatible(uncertain{10., 0.3}, uncertain{10.5, 0.4}));
    CHECK(metrologically_compatible(uncertain{10., 0.3}, uncertain{10.9, 0.4}));
    CHECK_FALSE(metrologically_compatible(uncertain{10., 0.3}, uncertain{11.1, 0.4}));
    CHECK_FALSE(metrologically_compatible(uncertain{10., 0.3}, uncertain{10.9, 0.4}, 1.));
  }

  SECTION("a measurement is checked against an exact reference value")
  {
    CHECK(metrologically_compatible(uncertain{10., 0.1}, 10.15));
    CHECK(metrologically_compatible(10.15, uncertain{10., 0.1}));
    CHECK_FALSE(metrologically_compatible(uncertain{10., 0.1}, 10.3));
  }

  SECTION("two exact values are compatible only when they are equal")
  {
    CHECK(metrologically_compatible(uncertain{10., 0.}, 10.));
    CHECK_FALSE(metrologically_compatible(uncertain{10., 0.}, 10.001));
  }

  SECTION("the relation is not transitive")
  {
    const uncertain lhs{10., 0.3};
    const uncertain mid{10.8, 0.3};
    const uncertain rhs{11.6, 0.3};
    CHECK(metrologically_compatible(lhs, mid));
    CHECK(metrologically_compatible(mid, rhs));
    CHECK_FALSE(metrologically_compatible(lhs, rhs));
  }

  SECTION("an integral representation") { CHECK(metrologically_compatible(uncertain{10, 3}, uncertain{18, 4})); }
}

TEST_CASE("metrological compatibility and limits of quantities and points", "[uncertain]")
{
  SECTION("two quantities are compared in their common unit")
  {
    // 1000 ± 30 cm against 1090 ± 40 cm: the difference is 90 cm with an uncertainty of 50 cm
    CHECK(metrologically_compatible(uncertain{10., 0.3} * m, uncertain{1090., 40.} * cm));
    CHECK_FALSE(metrologically_compatible(uncertain{10., 0.3} * m, uncertain{1090., 40.} * cm, 1.));
  }

  SECTION("a measured quantity is checked against an exact one")
  {
    CHECK(metrologically_compatible(uncertain{10., 0.1} * m, 10.15 * m));
    CHECK(metrologically_compatible(1015. * cm, uncertain{10., 0.1} * m));
    CHECK_FALSE(metrologically_compatible(uncertain{10., 0.1} * m, 10.3 * m));
  }

  SECTION("two points are compared across their origins")
  {
    // 20 ± 0.1 °C is 293.15 ± 0.1 K
    CHECK(metrologically_compatible(point<deg_C>(uncertain{20., 0.1}), point<K>(293.3)));
    CHECK_FALSE(metrologically_compatible(point<deg_C>(uncertain{20., 0.1}), point<K>(293.4)));
  }

  SECTION("a quantity is checked against limits in another unit")
  {
    const quantity reading = uncertain{10., 0.5} * m;
    CHECK(certainly_within(reading, 900. * cm, 11. * m));
    CHECK_FALSE(certainly_within(reading, 900. * cm, 1050. * cm));
    CHECK(possibly_within(reading, 1050. * cm, 12. * m));
    CHECK_FALSE(possibly_within(reading, 1060. * cm, 12. * m, 1.));
  }

  SECTION("a point is checked against limits on another origin")
  {
    const quantity_point reading = point<deg_C>(uncertain{20., 0.1});
    CHECK(certainly_within(reading, point<deg_C>(19.), point<K>(293.5)));
    CHECK_FALSE(certainly_within(reading, point<deg_C>(19.), point<K>(293.3)));
    CHECK(possibly_within(reading, point<K>(293.3), point<deg_C>(21.)));
    CHECK_FALSE(possibly_within(reading, point<K>(293.4), point<deg_C>(21.)));
  }
}

TEST_CASE("a point keeps its uncertainty when its unit and origin change", "[uncertain]")
{
  // the conversion scales the value and adds the offset in `uncertain<double>` itself, not in the
  // `double` it holds
  const quantity_point reading = point<mK>(uncertain{300'000., 500.});
  const auto celsius =
    value_cast<quantity_point<si::degree_Celsius, si::ice_point, uncertain<double>>>(reading).delta_from(si::ice_point);
  CHECK_THAT(celsius.numerical_value_in(deg_C).central_value(), WithinAbs(26.85, 1e-9));
  CHECK_THAT(celsius.numerical_value_in(deg_C).standard_uncertainty(), WithinAbs(0.5, 1e-12));
}

TEST_CASE("a coverage factor or a limit that is NaN is accepted and nothing passes", "[uncertain][nan]")
{
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const uncertain val{10., 0.5};

  CHECK(std::isnan(val.expanded_uncertainty(nan)));
  CHECK_FALSE(metrologically_compatible(val, val, nan));
  CHECK_FALSE(metrologically_compatible(val, uncertain{nan, 0.5}));
  CHECK_FALSE(certainly_within(val, 9., 11., nan));
  CHECK_FALSE(certainly_within(val, nan, 11.));
  CHECK_FALSE(certainly_within(val, 9., nan));
  CHECK_FALSE(possibly_within(val, 9., 11., nan));
  CHECK_FALSE(possibly_within(val, nan, 11.));
  CHECK_FALSE(possibly_within(val, 9., nan));
}

TEST_CASE("uncertainty propagation for independent values", "[uncertain]")
{
  const uncertain lhs{3.0, 0.3};
  const uncertain rhs{4.0, 0.4};

  SECTION("addition adds uncertainties in quadrature")
  {
    const auto res = lhs + rhs;
    CHECK(res.central_value() == 7.0);
    CHECK_THAT(res.standard_uncertainty(), WithinRel(0.5));
  }

  SECTION("subtraction adds uncertainties in quadrature")
  {
    const auto res = rhs - lhs;
    CHECK(res.central_value() == 1.0);
    CHECK_THAT(res.standard_uncertainty(), WithinRel(0.5));
  }

  SECTION("multiplication combines the partial derivatives in quadrature")
  {
    const auto res = lhs * rhs;
    CHECK(res.central_value() == 12.0);
    CHECK_THAT(res.standard_uncertainty(), WithinRel(12.0 * std::hypot(0.1, 0.1)));
  }

  SECTION("division combines the partial derivatives in quadrature")
  {
    const auto res = lhs / rhs;
    CHECK(res.central_value() == 0.75);
    CHECK_THAT(res.standard_uncertainty(), WithinRel(0.75 * std::hypot(0.1, 0.1)));
  }

  SECTION("a zero central value is handled without NaN")
  {
    // a measurement consistent with zero is ordinary; the relative-uncertainty form would divide
    // by zero here, so the absolute form must be used
    const uncertain about_zero{0.0, 0.1};
    const auto product = about_zero * rhs;
    CHECK(product.central_value() == 0.0);
    CHECK_THAT(product.standard_uncertainty(), WithinRel(4.0 * 0.1));

    const auto quotient = about_zero / rhs;
    CHECK(quotient.central_value() == 0.0);
    CHECK_THAT(quotient.standard_uncertainty(), WithinRel(0.1 / 4.0));
  }

  SECTION("an exact scalar scales the uncertainty")
  {
    CHECK((lhs * 2.0).central_value() == 6.0);
    CHECK_THAT((lhs * 2.0).standard_uncertainty(), WithinRel(0.6));
    CHECK_THAT((2.0 * lhs).standard_uncertainty(), WithinRel(0.6));
    CHECK_THAT((lhs / 2.0).standard_uncertainty(), WithinRel(0.15));
    CHECK_THAT((12.0 / rhs).standard_uncertainty(), WithinRel(3.0 * 0.1));
  }
}

TEST_CASE("uncertain math functions", "[uncertain]")
{
  SECTION("sqrt")
  {
    const auto res = sqrt(uncertain{4.0, 0.4});
    CHECK(res.central_value() == 2.0);
    CHECK_THAT(res.standard_uncertainty(), WithinRel(0.1));
  }

  SECTION("pow")
  {
    const auto res = pow(uncertain{2.0, 0.1}, 3.0);
    CHECK(res.central_value() == 8.0);
    CHECK_THAT(res.standard_uncertainty(), WithinRel(3.0 * 8.0 / 2.0 * 0.1));
  }

  SECTION("pow of a quantity propagates the uncertainty of one value, not of a product")
  {
    const quantity res = pow<2>(uncertain{300.0, 3.0} * m);
    CHECK(res.numerical_value_in(m2).central_value() == 90'000.0);
    CHECK_THAT(res.numerical_value_in(m2).standard_uncertainty(), WithinRel(1'800.0));
  }

  SECTION("pow of an integral value")
  {
    const auto res = pow(uncertain{300, 3}, 2);
    CHECK(res.central_value() == 90'000);
    CHECK(res.standard_uncertainty() == 1'800);
    const quantity area = pow<2>(uncertain{300, 3} * m);
    CHECK(area.numerical_value_in(m2).central_value() == 90'000);
    CHECK(area.numerical_value_in(m2).standard_uncertainty() == 1'800);
    // a fractional exponent isn't truncated to the integral value type
    CHECK(pow(uncertain{16, 0}, 0.5).central_value() == 4);
    CHECK(pow<1, 2>(uncertain{16, 0} * m2).numerical_value_in(m).central_value() == 4);
  }

  SECTION("exp and log are inverse-consistent")
  {
    const uncertain arg{2.0, 0.02};
    const auto exp_result = exp(arg);
    CHECK_THAT(exp_result.central_value(), WithinRel(std::exp(2.0)));
    CHECK_THAT(exp_result.standard_uncertainty(), WithinRel(std::exp(2.0) * 0.02));
    const auto log_result = log(exp_result);
    CHECK_THAT(log_result.central_value(), WithinRel(2.0));
    CHECK_THAT(log_result.standard_uncertainty(), WithinRel(0.02));
  }

  SECTION("abs preserves the uncertainty")
  {
    const auto res = abs(-uncertain{3.0, 0.3});
    CHECK(res.central_value() == 3.0);
    CHECK(res.standard_uncertainty() == 0.3);
  }

  SECTION("cbrt")
  {
    const auto res = cbrt(uncertain{8.0, 0.6});
    CHECK_THAT(res.central_value(), WithinRel(2.0));
    CHECK_THAT(res.standard_uncertainty(), WithinRel(0.6 / (3.0 * 4.0)));
  }

  SECTION("log10 and log2")
  {
    const auto res10 = log10(uncertain{100.0, 1.0});
    CHECK_THAT(res10.central_value(), WithinRel(2.0));
    CHECK_THAT(res10.standard_uncertainty(), WithinRel(1.0 / (100.0 * std::log(10.0))));

    const auto res2 = log2(uncertain{8.0, 0.1});
    CHECK_THAT(res2.central_value(), WithinRel(3.0));
    CHECK_THAT(res2.standard_uncertainty(), WithinRel(0.1 / (8.0 * std::log(2.0))));
  }
}

TEST_CASE("uncertain trigonometric functions", "[uncertain]")
{
  SECTION("sin and cos propagate through the derivative")
  {
    const uncertain arg{0.5, 0.01};
    const auto sin_result = sin(arg);
    CHECK_THAT(sin_result.central_value(), WithinRel(std::sin(0.5)));
    CHECK_THAT(sin_result.standard_uncertainty(), WithinRel(std::abs(std::cos(0.5)) * 0.01));

    const auto cos_result = cos(arg);
    CHECK_THAT(cos_result.central_value(), WithinRel(std::cos(0.5)));
    CHECK_THAT(cos_result.standard_uncertainty(), WithinRel(std::abs(std::sin(0.5)) * 0.01));
  }

  SECTION("sin has zero sensitivity at its extremum")
  {
    // at x = π/2 the derivative of sin vanishes, so the first-order uncertainty does too
    const auto res = sin(uncertain{std::numbers::pi / 2, 0.01});
    CHECK_THAT(res.central_value(), WithinRel(1.0));
    CHECK_THAT(res.standard_uncertainty(), WithinAbs(0.0, 1e-15));
  }

  SECTION("tan")
  {
    const auto res = tan(uncertain{0.5, 0.01});
    CHECK_THAT(res.central_value(), WithinRel(std::tan(0.5)));
    CHECK_THAT(res.standard_uncertainty(), WithinRel(0.01 / (std::cos(0.5) * std::cos(0.5))));
  }

  SECTION("inverse trigonometric functions")
  {
    const auto asin_result = asin(uncertain{0.5, 0.01});
    CHECK_THAT(asin_result.central_value(), WithinRel(std::asin(0.5)));
    CHECK_THAT(asin_result.standard_uncertainty(), WithinRel(0.01 / std::sqrt(1.0 - 0.25)));

    const auto acos_result = acos(uncertain{0.5, 0.01});
    CHECK_THAT(acos_result.central_value(), WithinRel(std::acos(0.5)));
    CHECK_THAT(acos_result.standard_uncertainty(), WithinRel(0.01 / std::sqrt(1.0 - 0.25)));

    const auto atan_result = atan(uncertain{0.5, 0.01});
    CHECK_THAT(atan_result.central_value(), WithinRel(std::atan(0.5)));
    CHECK_THAT(atan_result.standard_uncertainty(), WithinRel(0.01 / 1.25));
  }

  SECTION("atan2 combines both uncertainties")
  {
    const uncertain y{3.0, 0.03};
    const uncertain x{4.0, 0.04};
    const auto res = atan2(y, x);
    CHECK_THAT(res.central_value(), WithinRel(std::atan2(3.0, 4.0)));
    CHECK_THAT(res.standard_uncertainty(), WithinRel(std::hypot(4.0 * 0.03, 3.0 * 0.04) / 25.0));
  }

  SECTION("sin round-trips through asin")
  {
    const uncertain arg{0.3, 0.005};
    const auto round_tripped = asin(sin(arg));
    CHECK_THAT(round_tripped.central_value(), WithinRel(0.3));
    CHECK_THAT(round_tripped.standard_uncertainty(), WithinRel(0.005));
  }
}

TEST_CASE("uncertain as a quantity representation type", "[uncertain]")
{
  const quantity length = uncertain{10.0, 0.1} * m;
  const quantity width = uncertain{5.0, 0.05} * m;

  SECTION("arithmetic propagates through quantities")
  {
    const quantity area = length * width;
    CHECK(area.numerical_value_in(m2).central_value() == 50.0);
    CHECK_THAT(area.numerical_value_in(m2).standard_uncertainty(), WithinRel(50.0 * std::hypot(0.01, 0.01)));
  }

  SECTION("unit conversion scales the value and the uncertainty together")
  {
    const quantity in_mm = length.in(mm);
    CHECK(in_mm.numerical_value_in(mm).central_value() == 10'000.0);
    CHECK_THAT(in_mm.numerical_value_in(mm).standard_uncertainty(), WithinRel(100.0));
    CHECK_THAT(in_mm.numerical_value_in(mm).relative_standard_uncertainty(),
               WithinRel(length.numerical_value_in(m).relative_standard_uncertainty()));
  }

  SECTION("an exact quantity joins propagation as value ± 0")
  {
    const quantity total = length + 5.0 * m;
    CHECK(total.numerical_value_in(m).central_value() == 15.0);
    CHECK_THAT(total.numerical_value_in(m).standard_uncertainty(), WithinRel(0.1));
  }
}

TEST_CASE("one of a measured constant as a quantity", "[uncertain]")
{
  const quantity G_measured = uncertain{1.0} * iau::newtonian_constant_of_gravitation;

  SECTION("in its own unit the constant is exactly 1")
  {
    // the uncertainty is relational: it belongs to the conversion factor between units, not to
    // the count of the constant's own unit
    const auto& val = G_measured.numerical_value_ref_in(G_measured.unit);
    CHECK(val.central_value() == 1.0);
    CHECK(val.standard_uncertainty() == 0.0);
  }

  SECTION("conversion to SI materializes the relative uncertainty")
  {
    // CODATA 2018: G = 6.674 30(15) x 10^-11, so u_r derives as the exact ratio of the two
    const quantity in_si = G_measured.in(m3 / kg / s2);
    CHECK_THAT(in_si.numerical_value_in(m3 / kg / s2).central_value(), WithinRel(6.6743e-11));
    CHECK_THAT(in_si.numerical_value_in(m3 / kg / s2).relative_standard_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("cancellation against the constant unit stays symbolic and exact")
  {
    const quantity ratio = G_measured / (1.0 * iau::newtonian_constant_of_gravitation);
    // parenthesized: Catch2's decomposer would otherwise call the consteval unit `operator==` at runtime
    CHECK((ratio.unit == one));
    CHECK(ratio.numerical_value_in(one).central_value() == 1.0);
    CHECK(ratio.numerical_value_in(one).standard_uncertainty() == 0.0);
  }

  SECTION("solar mass derived at the quantity level propagates G's uncertainty")
  {
    const quantity solar_mass = (1.0 * iau::nominal_solar_mass_parameter) / G_measured;
    CHECK_THAT(solar_mass.numerical_value_in(kg).central_value(), WithinRel(1.98841e30, 1e-4));
    CHECK_THAT(solar_mass.numerical_value_in(kg).relative_standard_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("a unit defined from a measured constant embeds its central value")
  {
    // `iau::solar_mass` is defined as (GM)_sun/G, so its magnitude carries G's central value.
    // "two solar masses" is therefore an exact statement, and the conversion to kilograms uses
    // the sanctioned value with no uncertainty attached for an exact representation type.
    const quantity mass = 2.0 * iau::solar_mass;
    CHECK_THAT(mass.numerical_value_in(kg), WithinRel(3.97682e30, 1e-4));
    static_assert(std::is_same_v<decltype(mass)::rep, double>);
  }
}

TEST_CASE("conversion factors built from measured constants carry their uncertainty", "[uncertain]")
{
  const quantity mass = 2.0 * iau::solar_mass;

  SECTION("value_cast to an uncertain representation folds the factor's uncertainty in")
  {
    const quantity in_kg = value_cast<kg, uncertain<double>>(mass);
    CHECK_THAT(in_kg.numerical_value_in(kg).central_value(), WithinRel(3.97682e30, 1e-4));
    // solar mass = (GM)_sun/G, so the kg conversion inherits exactly G's relative uncertainty
    CHECK_THAT(in_kg.numerical_value_in(kg).relative_standard_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("in<Rep>(unit) spells the same opt-in")
  {
    const quantity in_kg = mass.in<uncertain<double>>(kg);
    CHECK_THAT(in_kg.numerical_value_in(kg).central_value(), WithinRel(3.97682e30, 1e-4));
    CHECK_THAT(in_kg.numerical_value_in(kg).relative_standard_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("an uncertain representation folds the factor in on a plain in(unit)")
  {
    const quantity counted = uncertain{2.0, 0.1} * iau::solar_mass;
    const quantity in_kg = counted.in(kg);
    // the value's own 5% and the factor's u_r(G) combine in quadrature
    CHECK_THAT(in_kg.numerical_value_in(kg).relative_standard_uncertainty(),
               WithinRel(std::hypot(0.05, 1.5e-15 / 6.6743e-11)));
  }

  SECTION("a shared measured constant cancels, exactly as its central value does")
  {
    // both solar and terrestrial masses are defined as (GM)ᴺ/G, so their ratio is exact by
    // definition and no uncertainty may be reported for the conversion
    const quantity counted = uncertain<double>{2.0} * iau::solar_mass;
    const quantity in_earth_masses = counted.in(iau::terrestrial_mass);
    CHECK(in_earth_masses.numerical_value_in(iau::terrestrial_mass).standard_uncertainty() == 0.0);
    CHECK_THAT(in_earth_masses.numerical_value_in(iau::terrestrial_mass).central_value(),
               WithinRel(2.0 * 1.3271244e20 / 3.986004e14));
  }

  SECTION("the direction of the conversion does not matter")
  {
    const quantity in_kg = uncertain<double>{3.97682e30} * kg;
    const quantity in_solar_masses = in_kg.in(iau::solar_mass);
    CHECK_THAT(in_solar_masses.numerical_value_in(iau::solar_mass).relative_standard_uncertainty(),
               WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("a fractional power of a measured constant scales its uncertainty contribution")
  {
    const quantity q = uncertain<double>{1.0} * sqrt(iau::newtonian_constant_of_gravitation);
    const quantity converted = q.in(sqrt(m3 / kg / s2));
    CHECK_THAT(converted.numerical_value_in(sqrt(m3 / kg / s2)).relative_standard_uncertainty(),
               WithinRel(0.5 * (1.5e-15 / 6.6743e-11)));
  }

  SECTION("an exact representation type stays exact")
  {
    const quantity in_kg = mass.in(kg);
    static_assert(std::is_same_v<decltype(in_kg)::rep, double>);
    CHECK_THAT(in_kg.numerical_value_in(kg), WithinRel(3.97682e30, 1e-4));
  }

  SECTION("implicit conversions in mixed-unit arithmetic fold the factor's uncertainty too")
  {
    // no `.in()` is spelled here; the common-unit machinery converts the solar-mass operand,
    // and that conversion's factor carries G's uncertainty
    const quantity solar = uncertain<double>{1.0} * iau::solar_mass;
    const quantity in_kg = uncertain<double>{1.0e30} * kg;
    const quantity sum = solar + in_kg;
    const auto expected_sigma = 1.98841e30 * (1.5e-15 / 6.6743e-11);
    CHECK_THAT(sum.numerical_value_in(kg).central_value(), WithinRel(2.98841e30, 1e-4));
    CHECK_THAT(sum.numerical_value_in(kg).standard_uncertainty(), WithinRel(expected_sigma, 1e-3));
  }
}

TEST_CASE("SI CODATA constants carry their adjustment's uncertainty", "[uncertain]")
{
  // Until the 2019 SI the ampere was defined through mu_0, making it exactly 4*pi*1e-7 H/m.
  // Since the redefinition it is measured and departs from that in the tenth digit.
  const quantity mu = (uncertain{1.0} * codata::magnetic_constant).in(H / m);
  CHECK_THAT(mu.numerical_value_in(H / m).central_value(), WithinRel(1.25663706127e-6));
  // CODATA 2022 publishes 1.256 637 061 27(20) x 10^-6, and the sigma folded into the value is
  // exactly the published one, so u_r comes out as their ratio
  CHECK_THAT(mu.numerical_value_in(H / m).relative_standard_uncertainty(), WithinRel(2.0e-16 / 1.25663706127e-6));

  std::ostringstream os;
  os << mu;
  CHECK(os.str() == "1.25664e-06 ± 2e-16 H/m");
}

TEST_CASE("uncertain text output", "[uncertain]")
{
  SECTION("stream insertion")
  {
    std::ostringstream os;
    os << uncertain{2.5, 0.25};
    CHECK(os.str() == "2.5 ± 0.25");
  }

  SECTION("formatting")
  {
    CHECK(MP_UNITS_STD_FMT::format("{}", uncertain{2.5, 0.25}) == "2.5 ± 0.25");
    CHECK(MP_UNITS_STD_FMT::format("{}", uncertain{2.5, 0.25} * m) == "2.5 ± 0.25 m");
  }

  SECTION("concise notation")
  {
    // ISO 80000-1:2022, 7.2.4: `l = 23,478 2(32) m` denotes a standard uncertainty of 0,003 2
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{23.4782, 0.0032}) == "23.4782(32)");

    // CODATA publishes the Newtonian constant of gravitation as 6.674 30(15) × 10⁻¹¹
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{6.67430e-11, 1.5e-15}) == "6.67430(15)e-11");
  }

  SECTION("concise notation honors the precision as significant digits of the uncertainty")
  {
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{6.67430e-11, 1.8e-15}) == "6.6743(2)e-11");
    CHECK(MP_UNITS_STD_FMT::format("{:.3~}", uncertain{6.67430e-11, 1.5e-15}) == "6.674300(150)e-11");
  }

  SECTION("concise notation rounds the uncertainty as it is written")
  {
    // The nearest `double` to each of these lies just below the decimal tie, and the
    // uncertainty still rounds as written, to the even digit.
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{6.67430e-11, 1.5e-15}) == "6.6743(2)e-11");
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{1.0, 0.35}) == "1.0(4)");
    // a tie whose kept digit is even stays
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{1.0, 0.25}) == "1.0(2)");
    // rounding up carries into the next power of ten, which moves the last quoted digit
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{1.0, 0.0095}) == "1.00(1)");
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{1.0, 0.0996}) == "1.00(10)");
  }

  SECTION("concise notation rounds the value as it is written")
  {
    // the nearest `double` lies below the tie, and the value rounds up to the even digit
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{2.675, 0.01}) == "2.68(1)");
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{-2.675, 0.01}) == "-2.68(1)");
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{6.67435e-11, 1e-15}) == "6.6744(1)e-11");
    // the nearest `double` lies above the tie, and the value rounds down to the even digit
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{2.665, 0.01}) == "2.66(1)");
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{0.005, 0.01}) == "0.00(1)");
    // a tie that a `double` represents exactly
    CHECK(MP_UNITS_STD_FMT::format("{:.1~}", uncertain{0.125, 0.01}) == "0.12(1)");
    // the options of the underlying formatter still apply to the moved value
    CHECK(MP_UNITS_STD_FMT::format("{:#.1~}", uncertain{2.675, 0.01}) == "2.68(1)");
  }

  SECTION("concise notation honors the presentation type")
  {
    CHECK(MP_UNITS_STD_FMT::format("{:e~}", uncertain{23.4782, 0.0032}) == "2.34782(32)e+01");
    CHECK(MP_UNITS_STD_FMT::format("{:f~}", uncertain{6.67430e-11, 1.5e-15}) == "0.0000000000667430(15)");
    CHECK(MP_UNITS_STD_FMT::format("{:E~}", uncertain{23.4782, 0.0032}) == "2.34782(32)E+01");
  }

  SECTION("concise notation switches to the scientific form to keep every shown digit significant")
  {
    // The uncertainty reaches the units digit, so a fixed form would not need trailing zeros
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{1234., 15.}) == "1234(15)");

    // Here it reaches the tens digit; `1230(15)` would wrongly read as 15 units of the last
    // digit shown, so the value is quoted as a significand instead
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{1234., 150.}) == "1.23(15)e+03");

    // Explicitly asking for the fixed form instead scales the count to the last digit shown
    CHECK(MP_UNITS_STD_FMT::format("{:f~}", uncertain{1234., 150.}) == "1234(150)");
  }

  SECTION("concise notation edge cases")
  {
    // Rounding the uncertainty up carries into the next power of ten (0.0999 -> 0.10)
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{1.0, 0.0999}) == "1.00(10)");

    // An uncertainty larger than the value is still expressible
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{10.0, 30.0}) == "10(30)");
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{0.0, 0.5}) == "0.00(50)");

    // Without an uncertainty there is no rounding rule, so every digit is kept
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{2.5}) == "2.5(0)");

    // A non-finite component has no common decimal place; fall back to the `±` form
    CHECK(MP_UNITS_STD_FMT::format("{:~}", uncertain{1.0, std::numeric_limits<double>::infinity()}) == "1 ± inf");
  }

  SECTION("concise notation honors the '#' and 'L' options")
  {
    // ISO 80000-1:2022, 7.2.2 permits the decimal sign to be either a comma or a point
    struct comma_decimal : std::numpunct<char> {
      [[nodiscard]] char do_decimal_point() const override { return ','; }
    };
    const std::locale comma{std::locale::classic(), new comma_decimal};
    CHECK(MP_UNITS_STD_FMT::format(comma, "{:L~}", uncertain{23.4782, 0.0032}) == "23,4782(32)");

    // '#' keeps the radix separator even when the uncertainty leaves no digit after it
    CHECK(MP_UNITS_STD_FMT::format("{:#~}", uncertain{10.0, 30.0}) == "10.(30)");
  }

  SECTION("concise notation composes with fill, align, width, and sign")
  {
    CHECK(MP_UNITS_STD_FMT::format("{:>15~}", uncertain{23.4782, 0.0032}) == "    23.4782(32)");
    CHECK(MP_UNITS_STD_FMT::format("{:*^15~}", uncertain{23.4782, 0.0032}) == "**23.4782(32)**");
    CHECK(MP_UNITS_STD_FMT::format("{:{}~}", uncertain{23.4782, 0.0032}, 15) == "23.4782(32)    ");
    CHECK(MP_UNITS_STD_FMT::format("{:+~}", uncertain{23.4782, 0.0032}) == "+23.4782(32)");
    // a dynamic width still resolves when a sign precedes it, as in `std-format-spec`
    CHECK(MP_UNITS_STD_FMT::format("{:+{}~}", uncertain{23.4782, 0.0032}, 15) == "+23.4782(32)   ");
    CHECK(MP_UNITS_STD_FMT::format("{:+~}", uncertain{-23.4782, 0.0032}) == "-23.4782(32)");
  }

  SECTION("concise notation reaches the representation through a quantity")
  {
    CHECK(MP_UNITS_STD_FMT::format("{::N[~]}", uncertain{23.4782, 0.0032} * m) == "23.4782(32) m");

    // CODATA publishes G as 6.674 30(15) × 10⁻¹¹ m³ kg⁻¹ s⁻², so the concise form reproduces
    // the notation of the source the definition was transcribed from
    const quantity G = (uncertain{1.0} * iau::newtonian_constant_of_gravitation).in(m3 / kg / s2);
    CHECK(MP_UNITS_STD_FMT::format("{::N[~]}", G) == "6.67430(15)e-11 m³ kg⁻¹ s⁻²");
  }
}

// The constructor's precondition is `!(err < 0)` and not `err >= 0`. Every comparison with a NaN is
// false, so the positive form rejects a NaN uncertainty - and the propagation operators build their
// results by calling this constructor, so `uncertain{NaN, 1.0} * uncertain{2.0, 0.5}` computed a
// NaN uncertainty and aborted inside `operator*`, on two values this class had itself handed out.
// Rewriting the predicate the positive way makes this abort again.
TEST_CASE("uncertain does not reject a NaN uncertainty", "[uncertain][nan]")
{
  const double nan = std::numeric_limits<double>::quiet_NaN();

  SECTION("a NaN uncertainty is constructible")
  {
    const uncertain value{1.0, nan};
    REQUIRE(std::isnan(value.standard_uncertainty()));
  }

  SECTION("a NaN value propagates through multiplication")
  {
    REQUIRE(std::isnan((uncertain{nan, 1.0} * uncertain{2.0, 0.5}).central_value()));
  }

  SECTION("a NaN value propagates through addition")
  {
    REQUIRE(std::isnan((uncertain{nan, 1.0} + uncertain{2.0, 0.5}).central_value()));
  }

  SECTION("ordinary values are unaffected") { REQUIRE(uncertain{2.0, 0.5}.standard_uncertainty() == 0.5); }

  // `relative_uncertainty` divides by the central value. That is undefined for an integral
  // representation and merely an infinity for a floating-point one, so the precondition is a
  // disjunction rather than an unconditional check.
  SECTION("a zero central value is an infinity, not a violation, for a floating-point rep")
  {
    // The zero comes through a variable rather than a literal on purpose: with a literal, MSVC
    // constant-propagates it into the division inside the header and reports C4723, which that
    // build treats as an error.
    const double zero_value = std::stod("0.0");
    REQUIRE(std::isinf(uncertain{zero_value, 0.5}.relative_standard_uncertainty()));
  }
}


// ---------------------------------------------------------------------------------------------
// the `tracked` correlation model
// ---------------------------------------------------------------------------------------------

namespace {

// the arrival height of a glider above the goal, h - s·(1 + k)·w(V)·D / (V - W), with a quadratic
// polar w(V) through 0.6, 1.0 and 1.9 m/s of sink at 25, 36 and 47 m/s, written three ways
constexpr double polar_a = 0.5 / 242;
constexpr double polar_b = (0.4 - 671 * polar_a) / 11;
constexpr double polar_c = 0.6 - 625 * polar_a - 25 * polar_b;

template<typename T>
T arrival(const T& height, const T& dist, const T& speed, const T& wind, const T& scale, const T& bugs, int variant)
{
  using std::pow;
  T sink;
  if (variant == 0)
    sink = polar_a * (speed * speed) + polar_b * speed + polar_c;
  else if (variant == 1)
    sink = polar_a * pow(speed, 2.) + polar_b * speed + polar_c;
  else
    sink = (polar_a * speed + polar_b) * speed + polar_c;
  return height - scale * (1. + bugs) * sink * dist / (speed - wind);
}

constexpr std::array<double, 6> glide_values{1200., 30000., 36., 4.17, 1.0, 0.10};
constexpr std::array<double, 6> glide_uncertainties{15., 10., 0.5, 1.5, 0.05, 0.05};

// the first-order reference: a central-difference Jacobian, each column scaled by its input's uncertainty
std::array<double, 6> glide_jacobian()
{
  std::array<double, 6> columns{};
  for (std::size_t input = 0; input < 6; ++input) {
    auto plus = glide_values;
    auto minus = glide_values;
    const double step = glide_uncertainties[input] * 1e-4;
    plus[input] += step;
    minus[input] -= step;
    columns[input] = (arrival(plus[0], plus[1], plus[2], plus[3], plus[4], plus[5], 0) -
                      arrival(minus[0], minus[1], minus[2], minus[3], minus[4], minus[5], 0)) /
                     (2 * step) * glide_uncertainties[input];
  }
  return columns;
}

// a capacity that folds on overflow, for the tests that overflow on purpose
template<std::size_t N>
using folding = tracked<N, source_overflow::fold>;

template<typename Model>
uncertain<double, Model> glide(int variant)
{
  std::array<uncertain<double, Model>, 6> in{};
  for (std::size_t input = 0; input < 6; ++input)
    in[input] = measure<Model>(glide_values[input], glide_uncertainties[input]);
  return arrival(in[0], in[1], in[2], in[3], in[4], in[5], variant);
}

}  // namespace

TEST_CASE("a tracked measurement entering a calculation several times is counted once", "[uncertain][tracked]")
{
  const auto first_reading = measure(10.0, 1.0);

  CHECK((first_reading - first_reading).standard_uncertainty() == 0.0);
  CHECK((first_reading / first_reading).standard_uncertainty() == 0.0);
  CHECK((first_reading * first_reading).standard_uncertainty() == 20.0);
  CHECK((first_reading + first_reading).standard_uncertainty() == 2.0);
  CHECK_THAT(pow(first_reading, 2.).standard_uncertainty(), WithinRel(20.0));
  CHECK_THAT((sin(first_reading) * sin(first_reading) + cos(first_reading) * cos(first_reading)).standard_uncertainty(),
             WithinAbs(0.0, 1e-15));
  CHECK_THAT((exp(log(first_reading)) - first_reading).standard_uncertainty(), WithinAbs(0.0, 1e-14));

  // the default model counts each occurrence as a new measurement
  const uncertain independent_x{10.0, 1.0};
  CHECK_THAT((independent_x - independent_x).standard_uncertainty(), WithinRel(std::sqrt(2.0)));
  CHECK_THAT((independent_x * independent_x).standard_uncertainty(), WithinRel(10.0 * std::sqrt(2.0)));
}

TEST_CASE("tracked uncertainty does not depend on how the formula is written", "[uncertain][tracked]")
{
  const auto columns = glide_jacobian();
  double variance = 0;
  for (double column : columns) variance += column * column;
  const double reference = std::sqrt(variance);

  for (int variant = 0; variant < 3; ++variant) {
    const auto res = glide<tracked<8>>(variant);
    CHECK_THAT(res.standard_uncertainty(), WithinRel(reference, 1e-6));

    // the budget is the scaled Jacobian, one component per input in the order of measurement
    const auto budget = res.components();
    REQUIRE(budget.size() == 6);
    for (std::size_t input = 0; input < 6; ++input) CHECK_THAT(budget[input].value, WithinAbs(columns[input], 1e-4));
  }

  // the independent model gives a different answer for each of the three writings
  CHECK_THAT(glide<independent>(0).standard_uncertainty(), WithinAbs(113.7, 0.05));
  CHECK_THAT(glide<independent>(1).standard_uncertainty(), WithinAbs(126.1, 0.05));
  CHECK_THAT(glide<independent>(2).standard_uncertainty(), WithinAbs(96.6, 0.05));
}

TEST_CASE("a tracked value that overflows its capacity degrades gracefully", "[uncertain][tracked]")
{
  SECTION("folding keeps the uncertainty of the folded value")
  {
    const auto sum = measure<folding<2>>(1., 0.3) + measure<folding<2>>(2., 0.4) + measure<folding<2>>(3., 1.2);
    CHECK(sum.components().size() == 2);
    CHECK_THAT(sum.standard_uncertainty(), WithinRel(1.3));
    CHECK(sum.components()[0].value == 1.2);  // the largest component is kept as it is
  }

  SECTION("a folded value cancels against itself")
  {
    const auto sum = measure<folding<1>>(1., 0.1) + measure<folding<1>>(2., 0.2);
    CHECK((sum - sum).standard_uncertainty() == 0.0);
  }

  SECTION("two different combinations of the same sources are not mistaken for one")
  {
    const auto first_reading = measure<folding<1>>(1., 1.);
    const auto second_reading = measure<folding<1>>(2., 1.);
    // (x + y) - (x - y) = 2y, so the uncertainty is 2; folding both by their source ids alone
    // would report 0
    CHECK_THAT(((first_reading + second_reading) - (first_reading - second_reading)).standard_uncertainty(),
               WithinRel(2.0));
  }

  SECTION("fewer slots than sources stays between the exact and the independent result")
  {
    const double reference = glide<tracked<8>>(0).standard_uncertainty();
    for (int variant = 0; variant < 3; ++variant) {
      CHECK_THAT(glide<folding<4>>(variant).standard_uncertainty(), WithinRel(reference, 1e-9));
      CHECK(glide<folding<3>>(variant).standard_uncertainty() > reference);
      CHECK(glide<folding<3>>(variant).standard_uncertainty() < glide<independent>(1).standard_uncertainty());
    }
  }

  SECTION("narrowing the capacity folds and keeps the uncertainty")
  {
    const auto wide = glide<tracked<8>>(0);
    const uncertain<double, folding<3>> narrow(wide);
    CHECK(narrow.components().size() == 3);
    CHECK_THAT(narrow.standard_uncertainty(), WithinRel(wide.standard_uncertainty(), 1e-12));
  }
}

TEST_CASE("pow has the derivative of the power at zero", "[uncertain]")
{
  // `n·f/x` is `0/0` at zero, which used to report a NaN uncertainty
  CHECK(pow(uncertain{0.0, 0.1}, 2.0).standard_uncertainty() == 0.0);
  CHECK(pow(uncertain{0.0, 0.1}, 1.0).standard_uncertainty() == 0.1);
  const auto at_zero = measure(0.0, 0.1);
  CHECK(pow(at_zero, 2.).standard_uncertainty() == (at_zero * at_zero).standard_uncertainty());
}

TEST_CASE("tracked sources and their identities", "[uncertain][tracked]")
{
  SECTION("measurements are independent wherever they were created")
  {
    const auto first_reading = measure(1.0, 1.0);
    const auto second_reading = measure(1.0, 1.0);
    CHECK(first_reading.components()[0].source < second_reading.components()[0].source);
    CHECK_THAT((first_reading - second_reading).standard_uncertainty(), WithinRel(std::sqrt(2.0)));
  }

  SECTION("an explicit id is the same measurement wherever it appears")
  {
    const auto reading = measure(5.0, 0.5, source_id{42});
    const auto reread = measure(5.0, 0.5, source_id{42});
    CHECK((reading - reread).standard_uncertainty() == 0.0);

    // never one that `measure(value, u)` issues
    CHECK_THAT((reading - measure(5.0, 0.5)).standard_uncertainty(), WithinRel(0.5 * std::sqrt(2.0)));
    CHECK(measure(5.0, 0.5).components()[0].source > source_id{0xFFFF'FFFFU});
  }

  SECTION("the accessors as non-member functions, for a value, a quantity, and a point")
  {
    const auto reading = measure(2.0, 0.02);
    CHECK(central_value(reading) == reading.central_value());
    CHECK(standard_uncertainty(reading) == reading.standard_uncertainty());
    CHECK(relative_standard_uncertainty(reading) == reading.relative_standard_uncertainty());
    CHECK(expanded_uncertainty(reading) == reading.expanded_uncertainty());
    CHECK(expanded_uncertainty(reading, 3.0) == reading.expanded_uncertainty(3.0));

    const quantity length = reading * si::metre;
    static_assert(std::same_as<decltype(central_value(length)), quantity<si::metre, double>>);
    CHECK(central_value(length) == 2.0 * si::metre);
    CHECK(standard_uncertainty(length) == 0.02 * si::metre);
    CHECK(expanded_uncertainty(length) == 0.04 * si::metre);
    CHECK(relative_standard_uncertainty(length) == reading.relative_standard_uncertainty());
    // in its own unit, so the number does not depend on the unit chosen
    CHECK_THAT(relative_standard_uncertainty(length.in(si::milli<si::metre>)),
               WithinRel(reading.relative_standard_uncertainty()));

    const quantity_point position = point<si::metre>(reading);
    CHECK(central_value(position) == point<si::metre>(2.0));
    CHECK(standard_uncertainty(position) == 0.02 * si::metre);
    CHECK(relative_standard_uncertainty(position) == reading.relative_standard_uncertainty());

    // a point measured from another origin is divided by its distance from zero: 5 kPa above the
    // standard atmosphere is 5 kPa of 321.325 kPa, not of 220 kPa
    const quantity_point atmosphere = point<si::pascal>(101'325.);
    const quantity_point tyre = atmosphere + measure(220'000., 5'000.) * si::pascal;
    CHECK_THAT(relative_standard_uncertainty(tyre), WithinRel(5'000. / 321'325.));
  }

  SECTION("the component of one measurement, of a value or of a quantity")
  {
    const auto base = measure(10.0, 0.1);
    const auto height = measure(5.0, 0.2);
    const auto area = base * height / 2.;
    CHECK_THAT(uncertainty_component(area, base), WithinRel(0.25));
    CHECK_THAT(uncertainty_component(area, height), WithinRel(1.0));
    CHECK(uncertainty_component(area, measure(1.0, 1.0)) == 0.0);

    const quantity length = measure(2.0, 0.02) * si::metre;
    const quantity width = measure(300.0, 6.0) * si::centi<si::metre>;
    const quantity surface = (length * width).in(square(si::metre));
    // in the unit of the result, and exact: a component is a number, not a measurement
    const quantity from_width = uncertainty_component(surface, width);
    static_assert(std::same_as<decltype(from_width), const quantity<square(si::metre), double>>);
    CHECK_THAT(from_width.numerical_value_in(square(si::metre)), WithinRel(0.12));
  }

  SECTION("an independent value taken as a measurement is a new one")
  {
    const uncertain reading{5.0, 0.5};
    const auto taken = as_measurement(reading);
    CHECK((taken - taken).standard_uncertainty() == 0.0);
    CHECK_THAT((taken - as_measurement(reading)).standard_uncertainty(), WithinRel(0.5 * std::sqrt(2.0)));
    // and the way back forgets the sources
    CHECK(uncertain<double>(taken).standard_uncertainty() == 0.5);
  }

  SECTION("a zero uncertainty creates no source") { CHECK(measure(5.0, 0.0).components().empty()); }
}

TEST_CASE("the uncertainty budget of a tracked value", "[uncertain][tracked]")
{
  const auto base = measure(10.0, 0.1);
  const auto height = measure(5.0, 0.2);
  const auto area = base * height / 2.;

  const auto budget = area.components();
  REQUIRE(budget.size() == 2);
  CHECK(budget[0].source < budget[1].source);
  CHECK_THAT(budget[0].value, WithinRel(0.25));
  CHECK_THAT(budget[1].value, WithinRel(1.0));
  double variance = 0;
  for (const auto& part : budget) variance += part.value * part.value;
  CHECK_THAT(variance, WithinRel(area.standard_uncertainty() * area.standard_uncertainty()));

  // the budget is a copy, so it outlives the value it came from
  const auto detached = (base * height).components();
  CHECK(detached.size() == 2);
}

namespace third_party {

// the recipe of "Using your own uncertainty type" in the measurement uncertainty how-to: a type
// shaped like GNU Radio 4's `gr::UncertainValue`, with the scaling added as a hidden friend
template<typename T>
struct uncertain_value {
  using value_type = T;
  T value{};
  T uncertainty{};

  // NOLINTNEXTLINE(google-explicit-constructor) - the operators below return `{value, uncertainty}`, as in the recipe
  constexpr uncertain_value(T central = T{}, T sigma = T{}) : value(central), uncertainty(sigma) {}

  friend constexpr auto operator<=>(const uncertain_value& lhs, const uncertain_value& rhs)
  {
    return lhs.value <=> rhs.value;
  }
  friend constexpr bool operator==(const uncertain_value& lhs, const uncertain_value& rhs)
  {
    return lhs.value == rhs.value;
  }
  friend constexpr uncertain_value operator-(const uncertain_value& arg) { return {-arg.value, arg.uncertainty}; }
  friend uncertain_value operator+(const uncertain_value& lhs, const uncertain_value& rhs)
  {
    return {lhs.value + rhs.value, std::hypot(lhs.uncertainty, rhs.uncertainty)};
  }
  friend uncertain_value operator-(const uncertain_value& lhs, const uncertain_value& rhs)
  {
    return {lhs.value - rhs.value, std::hypot(lhs.uncertainty, rhs.uncertainty)};
  }
  friend uncertain_value operator*(const uncertain_value& lhs, const uncertain_value& rhs)
  {
    return {lhs.value * rhs.value, std::hypot(lhs.uncertainty * rhs.value, rhs.uncertainty * lhs.value)};
  }
  friend uncertain_value operator/(const uncertain_value& lhs, const uncertain_value& rhs)
  {
    const T ratio = lhs.value / rhs.value;
    return {ratio, std::hypot(lhs.uncertainty, ratio * rhs.uncertainty) / std::abs(rhs.value)};
  }

  // the scaling of a unit conversion, which adds the uncertainty of a factor built from measured constants
  template<UnitMagnitude M>
  friend uncertain_value operator*(const uncertain_value& lhs, M factor)
  {
    const T scaled = scale_by_magnitude<T>(factor, lhs.value);
    const T scaled_uncertainty = std::abs(scale_by_magnitude<T>(factor, lhs.uncertainty));
    return {scaled, std::hypot(scaled_uncertainty, std::abs(scaled) * relative_standard_uncertainty<T>(factor))};
  }
};

}  // namespace third_party

TEST_CASE("a representation of the user's own receives the uncertainty of a conversion", "[uncertain]")
{
  using third_party::uncertain_value;
  static_assert(RepresentationOf<uncertain_value<double>, quantity_field::real>);

  const quantity sun = (uncertain_value<double>{1.0} * iau::solar_mass).in(kg);
  const double ur_G = get_value<double>(get_relative_standard_uncertainty(iau::newtonian_constant_of_gravitation));
  CHECK_THAT(sun.numerical_value_in(kg).uncertainty, WithinRel(sun.numerical_value_in(kg).value * ur_G, 1e-9));

  // a zero reading keeps a finite uncertainty through a conversion that divides
  const quantity zero_reading = (uncertain_value<double>{0.0, 0.1} * si::metre).in(si::kilo<si::metre>);
  CHECK_THAT(zero_reading.numerical_value_in(si::kilo<si::metre>).uncertainty, WithinRel(1e-4));
}

TEST_CASE("covariance and correlation of tracked values", "[uncertain][tracked]")
{
  const auto first_reading = measure(10.0, 2.0);
  const auto second_reading = measure(3.0, 1.0);

  CHECK(covariance(first_reading, first_reading) == 4.0);
  CHECK(covariance(first_reading, second_reading) == 0.0);
  CHECK_THAT(covariance(first_reading + second_reading, first_reading - second_reading),
             WithinRel(3.0));  // u(first_reading)² - u(second_reading)²
  CHECK_THAT(correlation(first_reading, 3. * first_reading), WithinRel(1.0));
  CHECK_THAT(correlation(first_reading, -first_reading), WithinRel(-1.0));
  CHECK(correlation(first_reading, second_reading) == 0.0);

  SECTION("of quantities, in their own units")
  {
    const quantity mass = measure(2.0, 0.02) * si::kilogram;
    const quantity speed = measure(3.0, 0.1) * (si::metre / si::second);
    const quantity energy = (0.5 * mass * speed * speed).in(si::joule);
    const quantity momentum = mass * speed;
    // ∂E/∂m·∂p/∂m·u(m)² + ∂E/∂v·∂p/∂v·u(v)² = 4.5·3·4e-4 + 6·2·0.01
    CHECK_THAT(covariance(energy, momentum).numerical_value_in(si::joule * si::kilogram * si::metre / si::second),
               WithinRel(0.1254));
    CHECK_THAT(correlation(energy, momentum),
               WithinRel(correlation(energy.numerical_value_in(si::joule),
                                     momentum.numerical_value_in(si::kilogram * si::metre / si::second))));
    // a change of unit scales both the covariance and the uncertainties, so the correlation stays
    CHECK_THAT(correlation(energy.in(si::milli<si::joule>), momentum), WithinRel(correlation(energy, momentum)));
  }
}

TEST_CASE("tracked measurements with a known covariance", "[uncertain][tracked]")
{
  SECTION("from a covariance matrix")
  {
    // σ = 2 and 3, ρ = 0.5
    const auto [lhs, rhs] =
      measure_correlated(std::array{10., 20.}, std::array{std::array{4., 3.}, std::array{3., 9.}});
    CHECK_THAT(lhs.standard_uncertainty(), WithinRel(2.0));
    CHECK_THAT(rhs.standard_uncertainty(), WithinRel(3.0));
    CHECK_THAT(covariance(lhs, rhs), WithinRel(3.0));
    CHECK_THAT((lhs + rhs).standard_uncertainty(), WithinRel(std::sqrt(4. + 9. + 2. * 3.)));
  }

  SECTION("from uncertainties and a correlation matrix")
  {
    const auto [lhs, rhs] = measure_correlated(std::array{10., 20.}, std::array{2., 3.},
                                               std::array{std::array{1., -0.5}, std::array{-0.5, 1.}});
    CHECK_THAT(correlation(lhs, rhs), WithinRel(-0.5));
    CHECK_THAT((lhs + rhs).standard_uncertainty(), WithinRel(std::sqrt(4. + 9. - 2. * 3.)));
  }

  SECTION("fully correlated inputs cancel")
  {
    const auto [lhs, rhs] = measure_correlated(std::array{1., 1.}, std::array{std::array{1., 1.}, std::array{1., 1.}});
    CHECK((lhs - rhs).standard_uncertainty() == 0.0);
  }
}

TEST_CASE("tracked values agree within their correlated uncertainties", "[uncertain][tracked]")
{
  // two results derived from one measurement: 100.1 and 99.9 differ by 0.2, and the uncertainty of
  // that difference is 0.02, not the 14 the independent model computes
  const auto first_reading = measure(100.0, 10.0);
  CHECK_FALSE(metrologically_compatible(first_reading * 1.001, first_reading * 0.999));

  const uncertain lhs{100.1, 10.01};
  const uncertain rhs{99.9, 9.99};
  CHECK(metrologically_compatible(lhs, rhs));
}

TEST_CASE("a measured constant is one source across conversions", "[uncertain][tracked]")
{
  using UT = uncertain<double, tracked<>>;
  const double ur_G = get_value<double>(get_relative_standard_uncertainty(iau::newtonian_constant_of_gravitation));

  // M_☉ = (GM)☉ / G and M_⊕ = (GM)⊕ / G: converting either to kg brings in G
  const quantity sun = (UT{1.} * iau::solar_mass).in(kg);
  const quantity earth = (UT{1.} * iau::terrestrial_mass).in(kg);
  CHECK_THAT(sun.numerical_value_in(kg).relative_standard_uncertainty(), WithinRel(ur_G, 1e-9));
  REQUIRE(sun.numerical_value_in(kg).components().size() == 1);

  // in their ratio G cancels, as it does in the exact ratio of the two units
  CHECK((sun / earth).numerical_value_in(one).relative_standard_uncertainty() < 1e-15);

  // the independent model counts G twice
  const quantity sun_ind = (uncertain{1.} * iau::solar_mass).in(kg);
  const quantity earth_ind = (uncertain{1.} * iau::terrestrial_mass).in(kg);
  CHECK_THAT((sun_ind / earth_ind).numerical_value_in(one).relative_standard_uncertainty(),
             WithinRel(std::sqrt(2.) * ur_G, 1e-9));

  // the tracked model, one of the constant times its unit
  const quantity G = (tracked_uncertain<>{1.0} * iau::newtonian_constant_of_gravitation).in(m3 / kg / s2);
  CHECK_THAT(G.numerical_value_in(m3 / kg / s2).relative_standard_uncertainty(), WithinRel(ur_G, 1e-9));
}

TEST_CASE("correlated CODATA constants share their sources", "[uncertain][tracked]")
{
  using UT = uncertain<double, tracked<>>;
  const double ur_alpha = get_value<double>(get_relative_standard_uncertainty(codata::fine_structure_constant));
  const double ur_re = get_value<double>(get_relative_standard_uncertainty(codata::classical_electron_radius));
  const double ur_a0 = get_value<double>(get_relative_standard_uncertainty(codata::bohr_radius));
  const double ur_lc = get_value<double>(get_relative_standard_uncertainty(codata::electron_compton_wavelength));

  // CODATA 2022 derives r_e, a₀ and λ_C from α and R_∞: a₀ = α / (4π R_∞), r_e = α² a₀ and
  // λ_C = α² / (2 R_∞), where u_r(R_∞) is a hundred times below u_r(α)
  const quantity r_e = (tracked_uncertain<>{1.0} * codata::classical_electron_radius).in(m);
  const quantity a_0 = (tracked_uncertain<>{1.0} * codata::bohr_radius).in(m);
  const quantity lambda_C = (tracked_uncertain<>{1.0} * codata::electron_compton_wavelength).in(m);
  const quantity alpha = (tracked_uncertain<>{1.0} * codata::fine_structure_constant).in(one);

  SECTION("each constant keeps its own uncertainty")
  {
    CHECK_THAT(relative_standard_uncertainty(r_e), WithinRel(ur_re, 1e-9));
    CHECK_THAT(relative_standard_uncertainty(a_0), WithinRel(ur_a0, 1e-9));
    // in its own unit a constant is exactly 1: the uncertainty comes with the conversion
    CHECK(relative_standard_uncertainty(tracked_uncertain<>{1.0} * codata::classical_electron_radius) == 0.0);
  }

  SECTION("the correlation is the published one")
  {
    // NIST: r(r_e, a₀) = 0.99999; the decomposition keeps the correlations within 0.001
    CHECK_THAT(correlation(r_e, a_0), WithinAbs(0.99999, 0.001));
    // NIST: r(mₑ, α) = -0.99999
    const quantity m_e = (tracked_uncertain<>{1.0} * codata::electron_mass).in(kg);
    CHECK_THAT(correlation(m_e, alpha), WithinAbs(-0.99999, 0.001));
  }

  SECTION("the ratio of two of them carries the uncertainty of the constant they share")
  {
    // r_e / a₀ = α²: 2 u_r(α), within the rounding of the published uncertainties
    CHECK_THAT(relative_standard_uncertainty(r_e / a_0), WithinRel(2 * ur_alpha, 0.02));
    // in λ_C / α², α cancels, and what is left is far below u_r(λ_C)
    CHECK(relative_standard_uncertainty(lambda_C / (alpha * alpha)) < 0.1 * ur_lc);
  }

  SECTION("a ratio of units converts with the same uncertainty in both models")
  {
    const quantity tracked_ratio = (UT{1.} * (codata::classical_electron_radius / codata::bohr_radius)).in(one);
    const quantity plain_ratio = (uncertain{1.} * (codata::classical_electron_radius / codata::bohr_radius)).in(one);
    CHECK_THAT(relative_standard_uncertainty(plain_ratio), WithinRel(2 * ur_alpha, 0.02));
    CHECK_THAT(relative_standard_uncertainty(plain_ratio),
               WithinRel(relative_standard_uncertainty(tracked_ratio), 1e-12));
    // and not as if the two were independent
    CHECK(relative_standard_uncertainty(plain_ratio) < 0.7 * std::hypot(ur_re, ur_a0));
  }

  SECTION("`hep` and `codata` share the sources of one adjustment")
  {
    const quantity hep_alpha = (tracked_uncertain<>{1.0} * hep::codata2022::fine_structure_constant).in(one);
    CHECK_THAT(correlation(hep_alpha, alpha), WithinAbs(1.0, 1e-12));
    CHECK(relative_standard_uncertainty(hep_alpha / alpha) < 1e-15);
  }

  SECTION("the library has no correlation data for CODATA 2014")
  {
    const quantity r_e_2014 = (tracked_uncertain<>{1.0} * codata::codata2014::classical_electron_radius).in(m);
    const quantity a_0_2014 = (tracked_uncertain<>{1.0} * codata::codata2014::bohr_radius).in(m);
    CHECK(correlation(r_e_2014, a_0_2014) == 0.0);
  }
}

TEST_CASE("correlated measured constants do not lose a NaN", "[uncertain][tracked][nan]")
{
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const quantity tracked_ratio =
    (uncertain<double, tracked<>>{nan} * (codata::classical_electron_radius / codata::bohr_radius)).in(one);
  CHECK(std::isnan(tracked_ratio.numerical_value_in(one).standard_uncertainty()));
  const quantity plain_ratio = (uncertain{nan} * (codata::classical_electron_radius / codata::bohr_radius)).in(one);
  CHECK(std::isnan(plain_ratio.numerical_value_in(one).standard_uncertainty()));
}

TEST_CASE("tracked uncertain as a quantity representation", "[uncertain][tracked]")
{
  using UT = uncertain<double, tracked<>>;
  const quantity<si::metre, UT> height = measure(1200., 15.) * m;
  const quantity dist = measure(30000., 10.) * m;
  const quantity speed = measure(36., 0.5) * (m / s);
  const quantity wind = measure(4.17, 1.5) * (m / s);
  const UT factor = measure(1.0, 0.05) * (1. + measure(0.10, 0.05));
  const quantity sink = UT(polar_a) * (s / m) * (speed * speed) + UT(polar_b) * speed + UT(polar_c) * (m / s);
  const quantity<si::metre, UT> res = height - factor * sink * dist / (speed - wind);

  CHECK_THAT(res.numerical_value_in(m).standard_uncertainty(),
             WithinRel(glide<tracked<>>(0).standard_uncertainty(), 1e-12));
  CHECK(MP_UNITS_STD_FMT::format("{::N[.1f]}", res) == "163.2 ± 87.9 m");
  CHECK(MP_UNITS_STD_FMT::format("{::N[~]}", res.in(km)) == "0.163(88) km");
}

// The tracked root sum of squares scales its components by the largest one. A NaN has to come out
// as a NaN, not be skipped by the search for the largest and reported as zero, and an infinity as
// an infinity rather than as inf / inf.
TEST_CASE("tracked uncertain does not lose a NaN or an infinity", "[uncertain][tracked][nan]")
{
  const double nan = std::numeric_limits<double>::quiet_NaN();
  const double inf = std::numeric_limits<double>::infinity();

  CHECK(std::isnan(measure(1.0, nan).standard_uncertainty()));
  CHECK(std::isnan((measure(1.0, nan) + measure(1.0, nan)).standard_uncertainty()));
  CHECK(std::isnan((measure(1.0, nan) + measure(1.0, 1.0)).standard_uncertainty()));
  CHECK(std::isinf((measure(1.0, inf) + measure(1.0, 1.0)).standard_uncertainty()));
  // and through the dropping of negligible components on an overflow, whose threshold an
  // infinite component would make infinite
  CHECK(std::isinf((measure<folding<2>>(1.0, inf) + measure<folding<2>>(1.0, 1e-30) + measure<folding<2>>(1.0, 1.0))
                     .standard_uncertainty()));
  // and through a fold
  const auto folded = measure<folding<1>>(1.0, nan) + measure<folding<1>>(1.0, 1.0);
  CHECK(std::isnan(folded.standard_uncertainty()));
}

TEST_CASE("tracked values of different capacities meet in the larger one", "[uncertain][tracked]")
{
  const auto narrow = measure<tracked<3>>(3.0, 0.3);
  const auto wide = measure<tracked<6>>(4.0, 0.4);
  const auto sum = narrow + wide;
  STATIC_REQUIRE(std::is_same_v<std::remove_cvref_t<decltype(sum)>, uncertain<double, tracked<6>>>);
  CHECK_THAT((sum - narrow).standard_uncertainty(), WithinRel(0.4));

  const quantity narrow_length = narrow * m;
  const quantity wide_length = wide * m;
  const quantity total = narrow_length + wide_length;
  STATIC_REQUIRE(std::is_same_v<std::remove_cvref_t<decltype(total)>::rep, uncertain<double, tracked<6>>>);
  CHECK_THAT((total - narrow_length).numerical_value_in(m).standard_uncertainty(), WithinRel(0.4));
}

TEST_CASE("a negligible component doesn't count against the capacity", "[uncertain][tracked]")
{
  // With the default `contract` policy a third source in `tracked<2>` would be a violation. A
  // component below the machine epsilon times the largest one is dropped before that is decided.
  const auto first_reading = measure<tracked<2>>(5.0, 1.0);
  const auto second_reading = measure<tracked<2>>(2.0, 0.3);
  const auto negligible = measure<tracked<2>>(1.0, 0.1) * 1e-20;
  const auto sum = first_reading + negligible + second_reading;
  CHECK(sum.components().size() == 2);
  CHECK_THAT(sum.standard_uncertainty(), WithinRel(std::hypot(1.0, 0.3)));
}
