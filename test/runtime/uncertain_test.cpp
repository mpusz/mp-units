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
#include <mp-units/systems/codata.h>
#include <mp-units/systems/iau.h>
#include <mp-units/systems/si.h>
#include <mp-units/utility/uncertain.h>
#endif

using namespace mp_units;
using namespace mp_units::si::unit_symbols;
using namespace Catch::Matchers;
using mp_units::utility::measurement_of;
using mp_units::utility::uncertain;

TEST_CASE("uncertain observers", "[uncertain]")
{
  const uncertain val{10.0, 0.1};
  CHECK(val.value() == 10.0);
  CHECK(val.uncertainty() == 0.1);
  CHECK_THAT(val.relative_uncertainty(), WithinRel(0.01));
  CHECK_THAT(val.lower_bound(), WithinRel(9.9));
  CHECK_THAT(val.upper_bound(), WithinRel(10.1));

  const uncertain<double> exact = 5.0;
  CHECK(exact.value() == 5.0);
  CHECK(exact.uncertainty() == 0.0);

  // GUM and the VIM define the relative standard uncertainty as u(x)/|x|, so it is a magnitude
  // and never negative, even though the central value may be (CODATA publishes negative magnetic
  // moments and g-factors).
  const uncertain negative{-2.00231930436092, 3.6e-13};
  CHECK(negative.value() < 0.0);
  CHECK(negative.relative_uncertainty() > 0.0);
  CHECK_THAT(negative.relative_uncertainty(), WithinRel(3.6e-13 / 2.00231930436092));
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
    CHECK(res.value() == 7.0);
    CHECK_THAT(res.uncertainty(), WithinRel(0.5));
  }

  SECTION("subtraction adds uncertainties in quadrature")
  {
    const auto res = rhs - lhs;
    CHECK(res.value() == 1.0);
    CHECK_THAT(res.uncertainty(), WithinRel(0.5));
  }

  SECTION("multiplication combines the partial derivatives in quadrature")
  {
    const auto res = lhs * rhs;
    CHECK(res.value() == 12.0);
    CHECK_THAT(res.uncertainty(), WithinRel(12.0 * std::hypot(0.1, 0.1)));
  }

  SECTION("division combines the partial derivatives in quadrature")
  {
    const auto res = lhs / rhs;
    CHECK(res.value() == 0.75);
    CHECK_THAT(res.uncertainty(), WithinRel(0.75 * std::hypot(0.1, 0.1)));
  }

  SECTION("a zero central value is handled without NaN")
  {
    // a measurement consistent with zero is ordinary; the relative-uncertainty form would divide
    // by zero here, so the absolute form must be used
    const uncertain about_zero{0.0, 0.1};
    const auto product = about_zero * rhs;
    CHECK(product.value() == 0.0);
    CHECK_THAT(product.uncertainty(), WithinRel(4.0 * 0.1));

    const auto quotient = about_zero / rhs;
    CHECK(quotient.value() == 0.0);
    CHECK_THAT(quotient.uncertainty(), WithinRel(0.1 / 4.0));
  }

  SECTION("an exact scalar scales the uncertainty")
  {
    CHECK((lhs * 2.0).value() == 6.0);
    CHECK_THAT((lhs * 2.0).uncertainty(), WithinRel(0.6));
    CHECK_THAT((2.0 * lhs).uncertainty(), WithinRel(0.6));
    CHECK_THAT((lhs / 2.0).uncertainty(), WithinRel(0.15));
    CHECK_THAT((12.0 / rhs).uncertainty(), WithinRel(3.0 * 0.1));
  }
}

TEST_CASE("uncertain math functions", "[uncertain]")
{
  SECTION("sqrt")
  {
    const auto res = sqrt(uncertain{4.0, 0.4});
    CHECK(res.value() == 2.0);
    CHECK_THAT(res.uncertainty(), WithinRel(0.1));
  }

  SECTION("pow")
  {
    const auto res = pow(uncertain{2.0, 0.1}, 3.0);
    CHECK(res.value() == 8.0);
    CHECK_THAT(res.uncertainty(), WithinRel(3.0 * 8.0 / 2.0 * 0.1));
  }

  SECTION("exp and log are inverse-consistent")
  {
    const uncertain arg{2.0, 0.02};
    const auto exp_result = exp(arg);
    CHECK_THAT(exp_result.value(), WithinRel(std::exp(2.0)));
    CHECK_THAT(exp_result.uncertainty(), WithinRel(std::exp(2.0) * 0.02));
    const auto log_result = log(exp_result);
    CHECK_THAT(log_result.value(), WithinRel(2.0));
    CHECK_THAT(log_result.uncertainty(), WithinRel(0.02));
  }

  SECTION("abs preserves the uncertainty")
  {
    const auto res = abs(-uncertain{3.0, 0.3});
    CHECK(res.value() == 3.0);
    CHECK(res.uncertainty() == 0.3);
  }

  SECTION("cbrt")
  {
    const auto res = cbrt(uncertain{8.0, 0.6});
    CHECK_THAT(res.value(), WithinRel(2.0));
    CHECK_THAT(res.uncertainty(), WithinRel(0.6 / (3.0 * 4.0)));
  }

  SECTION("log10 and log2")
  {
    const auto res10 = log10(uncertain{100.0, 1.0});
    CHECK_THAT(res10.value(), WithinRel(2.0));
    CHECK_THAT(res10.uncertainty(), WithinRel(1.0 / (100.0 * std::log(10.0))));

    const auto res2 = log2(uncertain{8.0, 0.1});
    CHECK_THAT(res2.value(), WithinRel(3.0));
    CHECK_THAT(res2.uncertainty(), WithinRel(0.1 / (8.0 * std::log(2.0))));
  }
}

TEST_CASE("uncertain trigonometric functions", "[uncertain]")
{
  SECTION("sin and cos propagate through the derivative")
  {
    const uncertain arg{0.5, 0.01};
    const auto sin_result = sin(arg);
    CHECK_THAT(sin_result.value(), WithinRel(std::sin(0.5)));
    CHECK_THAT(sin_result.uncertainty(), WithinRel(std::abs(std::cos(0.5)) * 0.01));

    const auto cos_result = cos(arg);
    CHECK_THAT(cos_result.value(), WithinRel(std::cos(0.5)));
    CHECK_THAT(cos_result.uncertainty(), WithinRel(std::abs(std::sin(0.5)) * 0.01));
  }

  SECTION("sin has zero sensitivity at its extremum")
  {
    // at x = π/2 the derivative of sin vanishes, so the first-order uncertainty does too
    const auto res = sin(uncertain{std::numbers::pi / 2, 0.01});
    CHECK_THAT(res.value(), WithinRel(1.0));
    CHECK_THAT(res.uncertainty(), WithinAbs(0.0, 1e-15));
  }

  SECTION("tan")
  {
    const auto res = tan(uncertain{0.5, 0.01});
    CHECK_THAT(res.value(), WithinRel(std::tan(0.5)));
    CHECK_THAT(res.uncertainty(), WithinRel(0.01 / (std::cos(0.5) * std::cos(0.5))));
  }

  SECTION("inverse trigonometric functions")
  {
    const auto asin_result = asin(uncertain{0.5, 0.01});
    CHECK_THAT(asin_result.value(), WithinRel(std::asin(0.5)));
    CHECK_THAT(asin_result.uncertainty(), WithinRel(0.01 / std::sqrt(1.0 - 0.25)));

    const auto acos_result = acos(uncertain{0.5, 0.01});
    CHECK_THAT(acos_result.value(), WithinRel(std::acos(0.5)));
    CHECK_THAT(acos_result.uncertainty(), WithinRel(0.01 / std::sqrt(1.0 - 0.25)));

    const auto atan_result = atan(uncertain{0.5, 0.01});
    CHECK_THAT(atan_result.value(), WithinRel(std::atan(0.5)));
    CHECK_THAT(atan_result.uncertainty(), WithinRel(0.01 / 1.25));
  }

  SECTION("atan2 combines both uncertainties")
  {
    const uncertain y{3.0, 0.03};
    const uncertain x{4.0, 0.04};
    const auto res = atan2(y, x);
    CHECK_THAT(res.value(), WithinRel(std::atan2(3.0, 4.0)));
    CHECK_THAT(res.uncertainty(), WithinRel(std::hypot(4.0 * 0.03, 3.0 * 0.04) / 25.0));
  }

  SECTION("sin round-trips through asin")
  {
    const uncertain arg{0.3, 0.005};
    const auto round_tripped = asin(sin(arg));
    CHECK_THAT(round_tripped.value(), WithinRel(0.3));
    CHECK_THAT(round_tripped.uncertainty(), WithinRel(0.005));
  }
}

TEST_CASE("uncertain as a quantity representation type", "[uncertain]")
{
  const quantity length = uncertain{10.0, 0.1} * m;
  const quantity width = uncertain{5.0, 0.05} * m;

  SECTION("arithmetic propagates through quantities")
  {
    const quantity area = length * width;
    CHECK(area.numerical_value_in(m2).value() == 50.0);
    CHECK_THAT(area.numerical_value_in(m2).uncertainty(), WithinRel(50.0 * std::hypot(0.01, 0.01)));
  }

  SECTION("unit conversion scales the value and the uncertainty together")
  {
    const quantity in_mm = length.in(mm);
    CHECK(in_mm.numerical_value_in(mm).value() == 10'000.0);
    CHECK_THAT(in_mm.numerical_value_in(mm).uncertainty(), WithinRel(100.0));
    CHECK_THAT(in_mm.numerical_value_in(mm).relative_uncertainty(),
               WithinRel(length.numerical_value_in(m).relative_uncertainty()));
  }

  SECTION("an exact quantity joins propagation as value ± 0")
  {
    const quantity total = length + 5.0 * m;
    CHECK(total.numerical_value_in(m).value() == 15.0);
    CHECK_THAT(total.numerical_value_in(m).uncertainty(), WithinRel(0.1));
  }
}

TEST_CASE("measurement_of a measured constant", "[uncertain]")
{
  const quantity G_measured = measurement_of(iau::newtonian_constant_of_gravitation);

  SECTION("in its own unit the constant is exactly 1")
  {
    // the uncertainty is relational: it belongs to the conversion factor between units, not to
    // the count of the constant's own unit
    const auto& val = G_measured.numerical_value_ref_in(G_measured.unit);
    CHECK(val.value() == 1.0);
    CHECK(val.uncertainty() == 0.0);
  }

  SECTION("conversion to SI materializes the relative uncertainty")
  {
    // CODATA 2018: G = 6.674 30(15) x 10^-11, so u_r derives as the exact ratio of the two
    const quantity in_si = G_measured.in(m3 / kg / s2);
    CHECK_THAT(in_si.numerical_value_in(m3 / kg / s2).value(), WithinRel(6.6743e-11));
    CHECK_THAT(in_si.numerical_value_in(m3 / kg / s2).relative_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("cancellation against the constant unit stays symbolic and exact")
  {
    const quantity ratio = G_measured / (1.0 * iau::newtonian_constant_of_gravitation);
    // parenthesized: Catch2's decomposer would otherwise call the consteval unit `operator==` at runtime
    CHECK((ratio.unit == one));
    CHECK(ratio.numerical_value_in(one).value() == 1.0);
    CHECK(ratio.numerical_value_in(one).uncertainty() == 0.0);
  }

  SECTION("solar mass derived at the quantity level propagates G's uncertainty")
  {
    const quantity solar_mass = (1.0 * iau::nominal_solar_mass_parameter) / G_measured;
    CHECK_THAT(solar_mass.numerical_value_in(kg).value(), WithinRel(1.98841e30, 1e-4));
    CHECK_THAT(solar_mass.numerical_value_in(kg).relative_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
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
    CHECK_THAT(in_kg.numerical_value_in(kg).value(), WithinRel(3.97682e30, 1e-4));
    // solar mass = (GM)_sun/G, so the kg conversion inherits exactly G's relative uncertainty
    CHECK_THAT(in_kg.numerical_value_in(kg).relative_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("in<Rep>(unit) spells the same opt-in")
  {
    const quantity in_kg = mass.in<uncertain<double>>(kg);
    CHECK_THAT(in_kg.numerical_value_in(kg).value(), WithinRel(3.97682e30, 1e-4));
    CHECK_THAT(in_kg.numerical_value_in(kg).relative_uncertainty(), WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("an uncertain representation folds the factor in on a plain in(unit)")
  {
    const quantity counted = uncertain{2.0, 0.1} * iau::solar_mass;
    const quantity in_kg = counted.in(kg);
    // the value's own 5% and the factor's u_r(G) combine in quadrature
    CHECK_THAT(in_kg.numerical_value_in(kg).relative_uncertainty(), WithinRel(std::hypot(0.05, 1.5e-15 / 6.6743e-11)));
  }

  SECTION("a shared measured constant cancels, exactly as its central value does")
  {
    // both solar and terrestrial masses are defined as (GM)ᴺ/G, so their ratio is exact by
    // definition and no uncertainty may be reported for the conversion
    const quantity counted = uncertain<double>{2.0} * iau::solar_mass;
    const quantity in_earth_masses = counted.in(iau::terrestrial_mass);
    CHECK(in_earth_masses.numerical_value_in(iau::terrestrial_mass).uncertainty() == 0.0);
    CHECK_THAT(in_earth_masses.numerical_value_in(iau::terrestrial_mass).value(),
               WithinRel(2.0 * 1.3271244e20 / 3.986004e14));
  }

  SECTION("the direction of the conversion does not matter")
  {
    const quantity in_kg = uncertain<double>{3.97682e30} * kg;
    const quantity in_solar_masses = in_kg.in(iau::solar_mass);
    CHECK_THAT(in_solar_masses.numerical_value_in(iau::solar_mass).relative_uncertainty(),
               WithinRel(1.5e-15 / 6.6743e-11));
  }

  SECTION("a fractional power of a measured constant scales its uncertainty contribution")
  {
    const quantity q = uncertain<double>{1.0} * sqrt(iau::newtonian_constant_of_gravitation);
    const quantity converted = q.in(sqrt(m3 / kg / s2));
    CHECK_THAT(converted.numerical_value_in(sqrt(m3 / kg / s2)).relative_uncertainty(),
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
    CHECK_THAT(sum.numerical_value_in(kg).value(), WithinRel(2.98841e30, 1e-4));
    CHECK_THAT(sum.numerical_value_in(kg).uncertainty(), WithinRel(expected_sigma, 1e-3));
  }
}

TEST_CASE("SI CODATA constants carry their adjustment's uncertainty", "[uncertain]")
{
  // Until the 2019 SI the ampere was defined through mu_0, making it exactly 4*pi*1e-7 H/m.
  // Since the redefinition it is measured and departs from that in the tenth digit.
  const quantity mu = measurement_of(codata::magnetic_constant).in(H / m);
  CHECK_THAT(mu.numerical_value_in(H / m).value(), WithinRel(1.25663706127e-6));
  // CODATA 2022 publishes 1.256 637 061 27(20) x 10^-6, and the sigma folded into the value is
  // exactly the published one, so u_r comes out as their ratio
  CHECK_THAT(mu.numerical_value_in(H / m).relative_uncertainty(), WithinRel(2.0e-16 / 1.25663706127e-6));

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
    const quantity G = measurement_of(iau::newtonian_constant_of_gravitation).in(m3 / kg / s2);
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
    REQUIRE(std::isnan(value.uncertainty()));
  }

  SECTION("a NaN value propagates through multiplication")
  {
    REQUIRE(std::isnan((uncertain{nan, 1.0} * uncertain{2.0, 0.5}).value()));
  }

  SECTION("a NaN value propagates through addition")
  {
    REQUIRE(std::isnan((uncertain{nan, 1.0} + uncertain{2.0, 0.5}).value()));
  }

  SECTION("ordinary values are unaffected") { REQUIRE(uncertain{2.0, 0.5}.uncertainty() == 0.5); }

  // `relative_uncertainty` divides by the central value. That is undefined for an integral
  // representation and merely an infinity for a floating-point one, so the precondition is a
  // disjunction rather than an unconditional check.
  SECTION("a zero central value is an infinity, not a violation, for a floating-point rep")
  {
    // The zero comes through a variable rather than a literal on purpose: with a literal, MSVC
    // constant-propagates it into the division inside the header and reports C4723, which that
    // build treats as an error.
    const double zero_value = std::stod("0.0");
    REQUIRE(std::isinf(uncertain{zero_value, 0.5}.relative_uncertainty()));
  }
}
