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
#include <mp-units/framework/quantity_spec.h>
#include <mp-units/framework/symbolic_expression.h>
#include <mp-units/framework/unit_concepts.h>

namespace mp_units {

template<Unit U1, Unit U2, Unit... Rest>
  requires detail::SymbolicArg<U1> && detail::SymbolicArg<U2> && (... && detail::SymbolicArg<Rest>)
struct common_unit;

namespace detail {

template<Unit U>
[[nodiscard]] consteval auto get_associated_quantity(U u);

// The quantity of a common unit: the common quantity specification of the members if there is one,
// else the member whose quantity the other member's kind measures. A number and an angle have no
// common one, but `one` measures an angle, so the common unit of `percent` and `degree` measures
// `isq::angular_measure`.
// The conditions name `Q1{}` and `Q2{}`, not the parameters: MSVC 14.52 refuses a parameter in a
// constant expression even when its type is empty.
template<QuantitySpec Q1, QuantitySpec Q2>
[[nodiscard]] consteval QuantitySpec auto common_unit_quantity(Q1 lhs, Q2 rhs)
{
  if constexpr (mp_units::detail::have_common_quantity_spec(Q1{}, Q2{}))
    return mp_units::detail::find_common_quantity_spec(lhs, rhs);
  else if constexpr (mp_units::detail::unit_kind_convertible(mp_units::get_kind(Q2{}), Q1{}))
    return lhs;
  else if constexpr (mp_units::detail::unit_kind_convertible(mp_units::get_kind(Q1{}), Q2{}))
    return rhs;
  else
    return mp_units::detail::find_common_quantity_spec(lhs, rhs);
}

template<QuantitySpec Q1, QuantitySpec Q2, QuantitySpec Q3, QuantitySpec... Rest>
[[nodiscard]] consteval QuantitySpec auto common_unit_quantity(Q1 lhs, Q2 rhs, Q3 next, Rest... rest)
{
  return mp_units::detail::common_unit_quantity(mp_units::detail::common_unit_quantity(lhs, rhs), next, rest...);
}

template<typename... Us>
[[nodiscard]] consteval auto get_associated_quantity_impl(common_unit<Us...>)
{
  return mp_units::detail::common_unit_quantity(get_associated_quantity(Us{})...);
}

template<Unit U>
using to_quantity_spec = decltype(get_associated_quantity(U{}));

template<Unit U>
[[nodiscard]] consteval auto get_associated_quantity_impl(U u)
{
  if constexpr (requires { U::_quantity_spec_; })
    return remove_kind(U::_quantity_spec_);
  else if constexpr (requires { U::_reference_unit_; })
    return get_associated_quantity(U::_reference_unit_);
  else if constexpr (requires { typename U::_num_; })
    // type_list_of_quantity_spec_less is the sort order used by operator* on quantity specs;
    // passing it explicitly keeps the output type consistent with the fold-based original.
    return expr_map<to_quantity_spec, derived_quantity_spec, struct dimensionless,
                    detail::type_list_of_quantity_spec_less>(u);
}

template<Unit U>
constexpr auto get_associated_quantity_result = get_associated_quantity_impl(U{});

template<Unit U>
[[nodiscard]] consteval auto get_associated_quantity(U)
{
  return get_associated_quantity_result<U>;
}

}  // namespace detail

}  // namespace mp_units
