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

#include <mp-units/ext/fixed_string.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <iterator>
#include <string>
#include <utility>
#endif
#endif

namespace mp_units::detail {

// Formats text at compile time: with `std::format`, which is `constexpr` since C++26 (P3391),
// or with {fmt} when the library is configured to use it.
template<basic_fixed_string Fmt, typename... Args>
[[nodiscard]] consteval std::string constexpr_format(Args&&... args)
{
#if !MP_UNITS_USE_FMTLIB
  return std::format(Fmt.c_str(), std::forward<Args>(args)...);
#else
  std::string text;
  fmt::format_to(std::back_inserter(text), FMT_COMPILE(Fmt.c_str()), std::forward<Args>(args)...);
  return text;
#endif
}

}  // namespace mp_units::detail
