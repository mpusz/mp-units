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

#include <mp-units/bits/config.h>  // IWYU pragma: keep
#include <mp-units/compat_macros.h>
#include <mp-units/ext/fixed_string.h>

// A concept that carries a message explaining why it is not satisfied:
//
//   template<auto From, auto To>
//   consteval std::string convertible_units_message() { return ...; }
//
//   template<auto From, auto To>
//   concept ConvertibleUnits MP_UNITS_EXPLAIN(convertible_units_message) = ...;
//
// The message function takes the template parameters of the concept. A compiler that supports
// diagnostic annotations (an experimental extension of GCC and Clang) calls it only when it
// reports the concept as unsatisfied, so it isn't evaluated elsewhere. On every other compiler the
// macro expands to nothing, and the concept means the same everywhere. A compiler that calls a
// message function that fails reports an error. As it calls one only for an unsatisfied concept,
// the static tests call each function with sample arguments.
// The messages are formatted at compile time with a `constexpr` `std::format`, or with {fmt} when
// the library is configured to use it, so a freestanding build has no messages.
#if MP_UNITS_HOSTED && defined(__cpp_diagnostic_annotations) && \
  ((defined(__cpp_lib_constexpr_format) && __cpp_lib_constexpr_format >= 202511L) || MP_UNITS_USE_FMTLIB)
#define MP_UNITS_DIAGNOSTIC_ANNOTATIONS 1
// Spelled through a second macro, as `[[=` makes clang-format take the header for Objective-C.
#define MP_UNITS_ATTRIBUTE_IMPL(...) [[__VA_ARGS__]]
#define MP_UNITS_EXPLAIN(...) MP_UNITS_ATTRIBUTE_IMPL(= std::meta::explain{^^__VA_ARGS__})
// A class spelled in diagnostics by the text that the function template gives for the class type
#define MP_UNITS_DISPLAY_AS(...) MP_UNITS_ATTRIBUTE_IMPL(= std::meta::display_as{^^__VA_ARGS__})
// The same for every class derived from the annotated one, unless the function gives an empty text
#define MP_UNITS_DISPLAY_AS_INHERITED(...) MP_UNITS_ATTRIBUTE_IMPL(= std::meta::display_as{^^__VA_ARGS__, true})
#else
#define MP_UNITS_DIAGNOSTIC_ANNOTATIONS 0
#define MP_UNITS_EXPLAIN(...)
#define MP_UNITS_DISPLAY_AS(...)
#define MP_UNITS_DISPLAY_AS_INHERITED(...)
#endif

#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS
#include <mp-units/bits/constexpr_format.h>
#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <meta>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>
#endif
#endif
#endif

namespace mp_units::detail {

#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS

// The text without the `mp_units::` qualifications, which say nothing to a user of the library.
// Those of other namespaces stay, so that a user's own entity is told apart from the library's one.
[[nodiscard]] consteval std::string strip_library_namespace(std::string_view text)
{
  constexpr std::string_view library_ns = "mp_units::";
  const auto ident = [](char character) {
    return character == '_' || character == ':' || (character >= 'a' && character <= 'z') ||
           (character >= 'A' && character <= 'Z') || (character >= '0' && character <= '9');
  };
  std::string res;
  for (std::size_t pos = 0; pos < text.size();) {
    if ((pos == 0 || !ident(text[pos - 1])) && text.substr(pos).starts_with(library_ns))
      pos += library_ns.size();
    else
      res += text[pos++];
  }
  return res;
}

// The scopes that enclose an entity, like `mp_units::si::` for `si::metre`. Built from the
// reflection, as the text of `std::meta::display_string_of` is implementation-defined and need
// not name them.
[[nodiscard]] consteval std::string scope_prefix(std::meta::info entity)
{
  std::string res;
  for (std::meta::info scope = std::meta::parent_of(entity); scope != ^^::; scope = std::meta::parent_of(scope))
    if (std::meta::has_identifier(scope)) res = std::string(std::meta::identifier_of(scope)) + "::" + res;
  return res;
}

// The name that code gives a specialization of a class template `name_`, looked up in the
// namespace of the template: a variable `name` of that type, which names it whole, or else a
// variable template `name` or `name_of`, which the caller completes with the arguments, as in
// `isq::luminous_flux`, `si::kilo<si::metre>`, or `isq::luminous_flux_of<isq::scotopic_vision>`.
// The name is empty if there is none.
struct specialization_name {
  std::string name;
  bool complete = false;
};

[[nodiscard]] consteval specialization_name specialization_code_name(std::meta::info type)
{
  const std::meta::info tmpl = std::meta::template_of(type);
  const std::string_view id = std::meta::identifier_of(tmpl);
  if (!id.ends_with('_')) return {};
  const std::string base(id.substr(0, id.size() - 1));
  const std::string prefix = strip_library_namespace(scope_prefix(tmpl));
  const auto members = std::meta::members_of(std::meta::parent_of(tmpl), std::meta::access_context::unchecked());
  for (std::meta::info member : members)
    if (std::meta::is_variable(member) && std::meta::has_identifier(member) &&
        std::meta::identifier_of(member) == base && std::meta::remove_cv(std::meta::type_of(member)) == type)
      return {prefix + base, true};
  for (const std::string& name : {base, base + "_of"})
    for (std::meta::info member : members)
      if (std::meta::is_variable_template(member) && std::meta::identifier_of(member) == name) return {prefix + name};
  return {};
}

// The name of a type as code names it, without the `mp_units::` qualifications. A class, an
// enumeration, and a specialization of a class template whose arguments are all types are
// qualified with their scopes; anything else is spelled by `std::meta::display_string_of`.
// Trailing defaulted template arguments are left out, but for the first one, as in
// `utility::cartesian_vector<double>`: an argument is taken for the default when the template
// without it names the same type.
[[nodiscard]] consteval std::string type_pretty_name(std::meta::info type)
{
  type = std::meta::dealias(type);
  std::string name;
  if (std::meta::has_template_arguments(type)) {
    const std::meta::info tmpl = std::meta::template_of(type);
    std::vector<std::meta::info> args = std::meta::template_arguments_of(type);
    while (args.size() > 1) {
      const std::vector<std::meta::info> shorter(args.begin(), args.end() - 1);
      if (!std::meta::can_substitute(tmpl, shorter) || std::meta::substitute(tmpl, shorter) != type) break;
      args.pop_back();
    }
    name = scope_prefix(tmpl) + std::string(std::meta::identifier_of(tmpl));
    std::string sep = "<";
    for (std::meta::info arg : args) {
      if (!std::meta::is_type(arg)) {
        name.clear();
        break;
      }
      name += sep + type_pretty_name(arg);
      sep = ", ";
    }
    if (!name.empty()) name += ">";
  } else if ((std::meta::is_class_type(type) || std::meta::is_enum_type(type)) && std::meta::has_identifier(type))
    name = scope_prefix(type) + std::string(std::meta::identifier_of(type));
  if (name.empty()) name = std::meta::display_string_of(type);
  return strip_library_namespace(name);
}

template<typename T>
[[nodiscard]] consteval std::string type_pretty_name()
{
  return type_pretty_name(^^T);
}

// The pretty names of the entities of the library: each names an entity as a user writes it in
// code, like `si::kilo<si::metre>` or `isq::length / isq::duration`, and is empty for a type that
// is not such an entity, like a base class that only helps to define one. Each is defined in the
// header of the class whose `MP_UNITS_DISPLAY_AS` annotation names it.
struct dimension_interface;
struct quantity_spec_interface_base;
struct unit_interface;
struct reference_operators;

template<typename T>
consteval std::string dimension_pretty_name();  // `framework/dimension.h`

template<typename T>
consteval std::string quantity_spec_pretty_name();  // `framework/quantity_spec_definitions.h`

template<typename T>
consteval std::string unit_pretty_name();  // `framework/unit_definitions.h`

template<typename T>
consteval std::string reference_pretty_name();  // `framework/reference.h`

template<typename Q>
consteval std::string quantity_pretty_name();  // `framework/quantity.h`

// The pretty name of a dimension, a quantity specification, a unit, or a reference, as
// `pretty_name(km / h)` gives `si::kilo<si::metre> / non_si::hour`. Each is chosen by its base
// class, so that only the function of an entity whose header is included is called.
template<typename T>
[[nodiscard]] consteval std::string pretty_name(T)
{
  std::string name;
  if constexpr (std::is_base_of_v<unit_interface, T>)
    name = unit_pretty_name<T>();
  else if constexpr (std::is_base_of_v<quantity_spec_interface_base, T>)
    name = quantity_spec_pretty_name<T>();
  else if constexpr (std::is_base_of_v<dimension_interface, T>)
    name = dimension_pretty_name<T>();
  else if constexpr (std::is_base_of_v<reference_operators, T>)
    name = reference_pretty_name<T>();
  return name.empty() ? type_pretty_name<T>() : name;
}

// A factor of a symbolic expression as a user writes it: `pow<2>(si::metre)` for a power, and
// what `name` returns for anything else.
template<typename F, typename Name>
[[nodiscard]] consteval std::string factor_pretty_name(Name name)
{
  if constexpr (requires {
                  typename F::_factor_;
                  F::_exponent_;
                }) {
    // Not `std::to_string`, which is not `constexpr` in every standard library.
    std::string exp = constexpr_format<"{}">(F::_exponent_.num);
    if (F::_exponent_.den != 1) exp += constexpr_format<", {}">(F::_exponent_.den);
    return "pow<" + exp + ">(" + name.template operator()<typename F::_factor_>() + ")";
  } else
    return name.template operator()<F>();
}

// The numerator and the denominator of a symbolic expression as a user writes them:
// `a * b / (c * d)`, or `inverse(c)` with no numerator.
template<template<typename...> typename List, typename... Ns, typename... Ds, typename Name>
[[nodiscard]] consteval std::string fraction_pretty_name(List<Ns...>, List<Ds...>, Name name)
{
  std::string text;
  ((text += (text.empty() ? "" : " * ") + factor_pretty_name<Ns>(name)), ...);
  if constexpr (sizeof...(Ds) != 0) {
    std::string den;
    ((den += (den.empty() ? "" : " * ") + factor_pretty_name<Ds>(name)), ...);
    if constexpr (sizeof...(Ds) > 1) den = "(" + den + ")";
    text = text.empty() ? "inverse(" + den + ")" : text + " / " + den;
  }
  return text;
}

// Formats the message of an `MP_UNITS_EXPLAIN` function.
template<mp_units::basic_fixed_string Fmt, typename... Args>
[[nodiscard]] consteval std::string explain_text(Args&&... args)
{
  return strip_library_namespace(constexpr_format<Fmt>(std::forward<Args>(args)...));
}

// A message with nothing to format. It is not a template: a call that names no template parameter
// would instantiate one where the message function is defined, in every translation unit.
[[nodiscard]] consteval std::string explain_text(std::string_view text) { return std::string(text); }

#else

// Never called where `MP_UNITS_EXPLAIN` expands to nothing; it only keeps the message functions
// well-formed there.
template<mp_units::basic_fixed_string Fmt, typename... Args>
[[nodiscard]] consteval const char* explain_text(Args&&...)
{
  return Fmt.c_str();
}

[[nodiscard]] consteval const char* explain_text(const char* text) { return text; }

template<typename T>
[[nodiscard]] consteval const char* pretty_name(T)
{
  return "";
}

template<typename T>
[[nodiscard]] consteval const char* type_pretty_name()
{
  return "";
}

template<typename Q>
[[nodiscard]] consteval const char* quantity_pretty_name()
{
  return "";
}

#endif

}  // namespace mp_units::detail
