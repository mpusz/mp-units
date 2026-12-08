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
#include <mp-units/bits/text_tools.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <stdexcept>
#endif

TEST_CASE("UTF-8 is transcoded to UTF-16 and UTF-32 code units", "[utf8]")
{
  SECTION("a character outside the Basic Multilingual Plane becomes a surrogate pair in UTF-16")
  {
    constexpr char8_t txt[] = u8"\U0001F642";  // U+1F642 SLIGHTLY SMILING FACE, 4 UTF-8 code units
    std::array<char16_t, 2> out{};
    const auto end = mp_units::detail::transcode_utf8<char16_t>(txt, txt + 4, out.data());
    REQUIRE(end == out.data() + 2);
    REQUIRE(out[0] == 0xD83D);
    REQUIRE(out[1] == 0xDE42);
  }

  SECTION("a character outside the Basic Multilingual Plane is one code unit in UTF-32")
  {
    constexpr char8_t txt[] = u8"\U0001F642";
    std::array<char32_t, 1> out{};
    const auto end = mp_units::detail::transcode_utf8<char32_t>(txt, txt + 4, out.data());
    REQUIRE(end == out.data() + 1);
    REQUIRE(out[0] == U'\U0001F642');
  }
}

TEST_CASE("an invalid UTF-8 sequence is rejected", "[utf8]")
{
  std::array<char32_t, 4> out{};
  SECTION("a byte that can't start a sequence")
  {
    constexpr char8_t txt[] = {static_cast<char8_t>(0xFF)};
    REQUIRE_THROWS_AS(mp_units::detail::transcode_utf8<char32_t>(txt, txt + 1, out.data()), std::invalid_argument);
  }
  SECTION("a truncated sequence")
  {
    constexpr char8_t txt[] = {static_cast<char8_t>(0xCE)};
    REQUIRE_THROWS_AS(mp_units::detail::transcode_utf8<char32_t>(txt, txt + 1, out.data()), std::invalid_argument);
  }
  SECTION("an overlong encoding")
  {
    constexpr char8_t txt[] = {static_cast<char8_t>(0xC0), static_cast<char8_t>(0xAF)};
    REQUIRE_THROWS_AS(mp_units::detail::transcode_utf8<char32_t>(txt, txt + 2, out.data()), std::invalid_argument);
  }
}
