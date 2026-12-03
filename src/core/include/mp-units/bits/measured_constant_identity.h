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

#include <mp-units/ext/type_name.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <string_view>
#if defined(__cpp_impl_reflection)
#include <meta>
#include <string>
#endif
#endif
#endif

namespace mp_units::detail {

#if defined(__cpp_impl_reflection) && !defined(MP_UNITS_IMPORT_STD)

// The qualified name of an entity, which is the same with every compiler that supports reflection,
// or `nullptr` when the entity or one of its enclosing scopes has no name (a template
// specialization or an unnamed namespace) or is a function (a local class, whose name would not
// tell the overloads of the function apart)
consteval const char* portable_qualified_name(std::meta::info entity)
{
  std::string name;
  for (; entity != ^^::; entity = std::meta::parent_of(entity)) {
    if (std::meta::is_function(entity) || !std::meta::has_identifier(entity)) return nullptr;
    name = name.empty() ? std::string{std::meta::identifier_of(entity)}
                        : std::string{std::meta::identifier_of(entity)} + "::" + name;
  }
  return std::define_static_string(name);
}

#endif

// The identity of a measured constant: its qualified name where `portable_qualified_name` provides
// one, and otherwise the implementation-defined name of its type, which differs between compilers
template<typename T>
[[nodiscard]] consteval std::string_view measured_constant_identity()
{
#if defined(__cpp_impl_reflection) && !defined(MP_UNITS_IMPORT_STD)
  if (const char* name = portable_qualified_name(^^T)) return name;
#endif
  return mp_units::detail::type_name<T>();
}

}  // namespace mp_units::detail
