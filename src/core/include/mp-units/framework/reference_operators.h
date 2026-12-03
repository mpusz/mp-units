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

// IWYU pragma: private, include <mp-units/framework.h>
#include <mp-units/bits/config.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/framework/quantity_concepts.h>
#include <mp-units/framework/reference_concepts.h>
#include <mp-units/framework/representation_concepts.h>
#include <mp-units/framework/unit_concepts.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <type_traits>
#include <utility>
#endif
#endif

namespace mp_units::detail {

// The operators that combine a number or a quantity with a reference. Units and `reference` both
// derive from this class, so argument-dependent lookup finds the operators only when a reference is
// an operand, and they don't take part in overload resolution of any other expression.
//
// `representation_enabled` repeats the first atom of `RepresentationOf` on purpose: it is false for a
// unit or a reference, so in `unit * unit` and `unit / unit` these candidates fail before
// `get_quantity_spec(R{})` is computed (68 of the 172 instantiations of a five-factor unit product,
// clang 23).
struct reference_operators {
  template<typename FwdRep, Reference R, typename Rep = std::remove_cvref_t<FwdRep>>
    requires detail::representation_enabled<Rep> && RepresentationOf<Rep, get_quantity_spec(R{})> &&
             (!OffsetUnit<decltype(get_unit(R{}))>)
  [[nodiscard]] friend constexpr quantity<R{}, Rep> operator*(FwdRep && lhs, R r)
  {
    return quantity{std::forward<FwdRep>(lhs), r};
  }

  template<typename FwdRep, Reference R, typename Rep = std::remove_cvref_t<FwdRep>>
    requires detail::representation_enabled<Rep> && RepresentationOf<Rep, get_quantity_spec(R{})> &&
             (!OffsetUnit<decltype(get_unit(R{}))>)
  [[nodiscard]] friend constexpr Quantity auto operator/(FwdRep && lhs, R)
  {
    return quantity{std::forward<FwdRep>(lhs), inverse(R{})};
  }

  template<typename FwdRep, Reference R, typename Rep = std::remove_cvref_t<FwdRep>>
    requires detail::representation_enabled<Rep> && RepresentationOf<Rep, get_quantity_spec(R{})> &&
             OffsetUnit<decltype(get_unit(R{}))>
  [[deprecated(
    "2.3.0: References using offset units (e.g., temperatures) should be constructed with the `delta` or `point` "
    "helpers")]] friend constexpr auto operator*(FwdRep && lhs, R r)
  {
    return quantity{std::forward<FwdRep>(lhs), r};
  }

  template<typename FwdRep, Reference R, typename Rep = std::remove_cvref_t<FwdRep>>
    requires detail::representation_enabled<Rep> && RepresentationOf<Rep, get_quantity_spec(R{})> &&
             OffsetUnit<decltype(get_unit(R{}))>
  [[deprecated(
    "2.3.0: References using offset units (e.g., temperatures) should be constructed with the `delta` or `point` "
    "helpers")]] friend constexpr auto operator/(FwdRep && lhs, R)
  {
    return quantity{std::forward<FwdRep>(lhs), inverse(R{})};
  }

  template<Reference R, typename Rep>
    requires detail::representation_enabled<std::remove_cvref_t<Rep>> &&
               RepresentationOf<std::remove_cvref_t<Rep>, get_quantity_spec(R{})>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  friend constexpr auto operator*(R, Rep&&)
#if MP_UNITS_HAS_DELETED_FUNCTION_MESSAGE
    = delete ("To create a `quantity` use `Rep * R`");
#else
    = delete;
#endif

  template<Reference R, typename Rep>
    requires detail::representation_enabled<std::remove_cvref_t<Rep>> &&
               RepresentationOf<std::remove_cvref_t<Rep>, get_quantity_spec(R{})>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  friend constexpr auto operator/(R, Rep&&)
#if MP_UNITS_HAS_DELETED_FUNCTION_MESSAGE
    = delete ("To create a `quantity` use `Rep / R`");
#else
    = delete;
#endif

  template<typename FwdQ, Reference R, Quantity Q = std::remove_cvref_t<FwdQ>>
  [[nodiscard]] friend constexpr Quantity auto operator*(FwdQ&& q, R)
  {
    return quantity{std::forward<FwdQ>(q).numerical_value_is_an_implementation_detail_, Q::reference * R{}};
  }

  template<typename FwdQ, Reference R, Quantity Q = std::remove_cvref_t<FwdQ>>
  [[nodiscard]] friend constexpr Quantity auto operator/(FwdQ&& q, R)
  {
    return quantity{std::forward<FwdQ>(q).numerical_value_is_an_implementation_detail_, Q::reference / R{}};
  }

  template<Reference R, typename Q>
    requires Quantity<std::remove_cvref_t<Q>>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  friend constexpr auto operator*(R, Q&& q)
#if MP_UNITS_HAS_DELETED_FUNCTION_MESSAGE
    = delete ("To multiply a `quantity` by a unit use `Q * R`");
#else
    = delete;
#endif

  template<Reference R, typename Q>
    requires Quantity<std::remove_cvref_t<Q>>
  // NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
  friend constexpr auto operator/(R, Q&& q)
#if MP_UNITS_HAS_DELETED_FUNCTION_MESSAGE
    = delete ("Create a `quantity` from the unit before dividing it by another `quantity`");
#else
    = delete;
#endif
};

}  // namespace mp_units::detail
