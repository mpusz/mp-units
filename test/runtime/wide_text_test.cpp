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
#include <catch2/matchers/catch_matchers_exception.hpp>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#if MP_UNITS_USE_FMTLIB
#include <fmt/xchar.h>
#endif
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <string>
#include <string_view>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/isq/mechanics.h>
#include <mp-units/systems/isq/space_and_time.h>
#include <mp-units/systems/si.h>
#endif

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

// Apart from `fmt_test.cpp`, because {fmt} formats `wchar_t` only through <fmt/xchar.h>. That header brings
// the tuple formatter of <fmt/ranges.h>, which is ambiguous with ours for the vector quantities tested there.

// The non-ASCII characters are spelled as universal character names, so that the tests don't depend on
// the encoding the compiler reads this file in. The wide literal encoding is UTF-16 or UTF-32 with every
// supported compiler.

namespace {

template<typename T>
[[nodiscard]] std::wstring to_wide_stream(const T& value)
{
  std::wostringstream os;
  os << value;
  return os.str();
}

template<typename... Args>
[[nodiscard]] std::wstring wide_vformat(std::wstring_view txt, const Args&... args)
{
#if MP_UNITS_USE_FMTLIB
  return fmt::vformat(fmt::wstring_view(txt), fmt::make_wformat_args(args...));
#else
  return std::vformat(txt, std::make_wformat_args(args...));
#endif
}

}  // namespace

TEST_CASE("wide stream output", "[wchar_t][ostream]")
{
  SECTION("quantity")
  {
    CHECK(to_wide_stream(1 * m) == L"1 m");
    CHECK(to_wide_stream(1.5 * (km / h)) == L"1.5 km/h");
    CHECK(to_wide_stream(5 * si::ohm) == L"5 Ω");
    CHECK(to_wide_stream(27 * deg) == L"27°");
    CHECK(to_wide_stream(std::int8_t{5} * m) == L"5 m");
  }

  SECTION("quantity point") { CHECK(to_wide_stream(point<deg_C>(20.)) == L"20 °C"); }

  SECTION("unit")
  {
    CHECK(to_wide_stream(m / s2) == L"m/s²");
    CHECK(to_wide_stream(si::micro<si::metre>) == L"µm");
    CHECK(to_wide_stream(mag<60> * m) == L"(60 m)");
    CHECK(to_wide_stream(mag_power<10, 6> * m) == L"(10⁶ m)");
  }

  SECTION("dimension") { CHECK(to_wide_stream(get_dimension(isq::power)) == L"L²MT⁻³"); }

  SECTION("width")
  {
    std::wostringstream os;
    os << std::setw(8) << std::setfill(L'*') << 5 * si::ohm;
    CHECK(os.str() == L"*****5 Ω");
  }
}

TEST_CASE("wide formatting", "[wchar_t][fmt]")
{
  SECTION("unit")
  {
    CHECK(MP_UNITS_STD_FMT::format(L"{}", m / s2) == L"m/s²");
    CHECK(MP_UNITS_STD_FMT::format(L"{:P}", m / s2) == L"m/s^2");
    CHECK(MP_UNITS_STD_FMT::format(L"{}", si::ohm) == L"Ω");
    CHECK(MP_UNITS_STD_FMT::format(L"{:P}", si::ohm) == L"ohm");
    CHECK(MP_UNITS_STD_FMT::format(L"{}", si::micro<si::metre>) == L"µm");
    CHECK(MP_UNITS_STD_FMT::format(L"{:P}", si::micro<si::metre>) == L"um");
    CHECK(MP_UNITS_STD_FMT::format(L"{}", si::degree_Celsius) == L"°C");
    CHECK(MP_UNITS_STD_FMT::format(L"{:P}", si::degree_Celsius) == L"`C");
    CHECK(MP_UNITS_STD_FMT::format(L"{:nd}", m / s2) == L"m⋅s⁻²");
    CHECK(MP_UNITS_STD_FMT::format(L"{:P}", mag_power<10, 6> * m) == L"(10^6 m)");
    CHECK(MP_UNITS_STD_FMT::format(L"|{:*^6}|", si::kilo<si::ohm>) == L"|**kΩ**|");
  }

  SECTION("dimension")
  {
    CHECK(MP_UNITS_STD_FMT::format(L"{}", get_dimension(isq::power)) == L"L²MT⁻³");
    CHECK(MP_UNITS_STD_FMT::format(L"{:P}", get_dimension(isq::power)) == L"L^2MT^-3");
    CHECK(MP_UNITS_STD_FMT::format(L"|{:>6}|", get_dimension(isq::speed)) == L"|  LT⁻¹|");
  }

  SECTION("quantity")
  {
    CHECK(MP_UNITS_STD_FMT::format(L"{}", 1 * si::metre) == L"1 m");
    CHECK(MP_UNITS_STD_FMT::format(L"{}", 5 * si::ohm) == L"5 Ω");
    CHECK(MP_UNITS_STD_FMT::format(L"{::N[.2f]U[P]}", 5. * si::ohm) == L"5.00 ohm");
    CHECK(MP_UNITS_STD_FMT::format(L"{:%N→%U %D%%}", 5 * m) == L"5→m L%");
  }

#if MP_UNITS_USE_FMTLIB
  SECTION("nested replacement field") { CHECK(wide_vformat(L"{0::N[.{1}f]}", 3.14159 * m, 2) == L"3.14 m"); }

  // {fmt} 12.2 gives no access to the arguments of a `wchar_t` context, so the buffer the width path
  // formats into has none (`rebind_format_context`); the `char` counterpart is in `fmt_test.cpp`
  SECTION("nested replacement field together with a quantity width")
  {
    CHECK_THROWS_MATCHES(wide_vformat(L"{1:>14:N[.{0}f]}", 2, 3.14159 * isq::length[m]), MP_UNITS_STD_FMT::format_error,
                         Catch::Matchers::Message("argument not found"));
  }
#endif

  SECTION("quantity with a fill and a width")
  {
    CHECK(MP_UNITS_STD_FMT::format(L"|{:10}|", 5 * si::ohm) == L"|       5 Ω|");
    CHECK(MP_UNITS_STD_FMT::format(L"|{:*^10}|", 27 * deg) == L"|***27°****|");
    CHECK(MP_UNITS_STD_FMT::format(L"|{:→<6}|", 5 * m) == L"|5 m→→→|");
    CHECK(MP_UNITS_STD_FMT::format(L"|{:*>{}}|", 5 * m, 6) == L"|***5 m|");
    CHECK(MP_UNITS_STD_FMT::format(L"|{:*>14%N %U %D:N[.1f]U[P]D[P]}|", 5. * (m / s)) == L"|*5.0 m/s LT^-1|");
  }

  SECTION("quantity point")
  {
    CHECK(MP_UNITS_STD_FMT::format(L"{}", quantity_point{5 * m}) == L"5 m");
    CHECK(MP_UNITS_STD_FMT::format(L"{:>6}", quantity_point{5 * m}) == L"   5 m");
  }

  SECTION("format_to")
  {
    std::wstring text;
    MP_UNITS_STD_FMT::format_to(std::back_inserter(text), L"{} {}", 5 * si::ohm, m / s2);
    CHECK(text == L"5 Ω m/s²");
  }
}

TEST_CASE("wide formatting error handling", "[wchar_t][fmt][exception]")
{
  const auto length = 5 * m;

  // the low byte of U+0155 is 'U', and that of U+014E is 'N'
  CHECK_THROWS_AS(wide_vformat(L"{:ŕ}", m), MP_UNITS_STD_FMT::format_error);
  CHECK_THROWS_AS(wide_vformat(L"{:ŕ}", get_dimension(isq::speed)), MP_UNITS_STD_FMT::format_error);
  CHECK_THROWS_MATCHES(wide_vformat(L"{:%Ŏ}", length), MP_UNITS_STD_FMT::format_error,
                       Catch::Matchers::Message("unknown `placement-type` token '?'"));
  CHECK_THROWS_MATCHES(wide_vformat(L"{:%x}", length), MP_UNITS_STD_FMT::format_error,
                       Catch::Matchers::Message("unknown `placement-type` token 'x'"));
  CHECK_THROWS_MATCHES(wide_vformat(L"{::N[d]N[d]}", length), MP_UNITS_STD_FMT::format_error,
                       Catch::Matchers::Message("repeated `subentity-id` token 'N'"));
}
