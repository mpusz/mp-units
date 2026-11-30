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

// IWYU pragma: private, include <mp-units/framework/quantity_spec.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/quantity_spec_conversion_impl.h>  // IWYU pragma: keep
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/quantity_spec_definitions.h>

namespace mp_units {

namespace utility {

// The framework's constraints are specified in terms of these conversion relations. They are not
// meant for `std`, but they let users check how their own quantity hierarchies convert, hence they
// live in the `mp_units::utility` namespace.

MP_UNITS_EXPORT template<QuantitySpec From, QuantitySpec To>
[[nodiscard]] consteval bool implicitly_convertible(From from, To to)
{
  return mp_units::detail::convertible(from, to) == mp_units::detail::conversion_rank::implicit;
}

MP_UNITS_EXPORT template<QuantitySpec From, QuantitySpec To>
[[nodiscard]] consteval bool explicitly_convertible(From from, To to)
{
  return mp_units::detail::convertible(from, to) >= mp_units::detail::conversion_rank::explicit_only;
}

MP_UNITS_EXPORT template<QuantitySpec From, QuantitySpec To>
[[nodiscard]] consteval bool castable(From from, To to)
{
  return mp_units::detail::convertible(from, to) >= mp_units::detail::conversion_rank::cast;
}

MP_UNITS_EXPORT template<QuantitySpec QS1, QuantitySpec QS2>
[[nodiscard]] consteval bool interconvertible(QS1 qs1, QS2 qs2)
{
  return mp_units::utility::implicitly_convertible(qs1, qs2) && mp_units::utility::implicitly_convertible(qs2, qs1);
}

}  // namespace utility

namespace detail {

// Whether a unit whose quantity specification is `from` may measure a quantity of `to`. The kind of
// a unit reaches through a `subkind` of its own kind, although a quantity of that kind doesn't
// convert to it implicitly. `isq::angular_measure[one]` is valid, while `1 * one` converts to it
// only explicitly. The kind of a unit never ranks below the kind of a quantity, so the conversion of a
// quantity's kind is asked first: it is the instantiation the quantity built from that unit uses as
// well, and the unit's own conversion is instantiated only where that one is not implicit.
template<QuantitySpec From, QuantitySpec To>
[[nodiscard]] consteval bool unit_kind_convertible(From, To)
{
  if constexpr (mp_units::detail::convertible(From{}, To{}) == conversion_rank::implicit)
    return true;
  else
    return mp_units::detail::convertible<From, To, unit_kind>(From{}, To{}) == conversion_rank::implicit;
}

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

template<QuantitySpec From, QuantitySpec To>
[[deprecated("2.6.0: Use `utility::implicitly_convertible` instead")]] [[nodiscard]] consteval bool
implicitly_convertible(From from, To to)
{
  return mp_units::utility::implicitly_convertible(from, to);
}

template<QuantitySpec From, QuantitySpec To>
[[deprecated("2.6.0: Use `utility::explicitly_convertible` instead")]] [[nodiscard]] consteval bool
explicitly_convertible(From from, To to)
{
  return mp_units::utility::explicitly_convertible(from, to);
}

template<QuantitySpec From, QuantitySpec To>
[[deprecated("2.6.0: Use `utility::castable` instead")]] [[nodiscard]] consteval bool castable(From from, To to)
{
  return mp_units::utility::castable(from, to);
}

template<QuantitySpec QS1, QuantitySpec QS2>
[[deprecated("2.6.0: Use `utility::interconvertible` instead")]] [[nodiscard]] consteval bool interconvertible(QS1 qs1,
                                                                                                               QS2 qs2)
{
  return mp_units::utility::interconvertible(qs1, qs2);
}

template<QuantitySpec Q>
[[nodiscard]] consteval detail::QuantityKindSpec auto get_kind(Q)
{
  return kind_of<detail::get_kind_tree_root(Q{})>;
}

template<QuantitySpec Q>
[[nodiscard]] consteval bool is_non_negative(Q)
{
  return Q::_is_non_negative_;
}

MP_UNITS_EXPORT_END

namespace detail {

// The common quantity specification of a set of quantity specifications. Users reach it through
// `std::common_type_t` on two quantities. The name differs from the deprecated
// `mp_units::get_common_quantity_spec` because every quantity specification derives from
// `detail::quantity_spec_interface_base`, so `detail` is an associated namespace. A same-named
// overload here would be a better match for an unqualified call, which would then never warn.
[[nodiscard]] consteval QuantitySpec auto find_common_quantity_spec(QuantitySpec auto q) { return q; }

template<QuantitySpec Q1, QuantitySpec Q2>
  requires(have_common_quantity_spec(Q1{}, Q2{}))
[[nodiscard]] consteval QuantitySpec auto find_common_quantity_spec(Q1, Q2)
{
  return get_common_quantity_spec_result<Q1, Q2>;
}

[[nodiscard]] consteval QuantitySpec auto find_common_quantity_spec(QuantitySpec auto q1, QuantitySpec auto q2,
                                                                    QuantitySpec auto q3, QuantitySpec auto... rest)
  requires requires {
    mp_units::detail::find_common_quantity_spec(mp_units::detail::find_common_quantity_spec(q1, q2), q3, rest...);
  }
{
  return mp_units::detail::find_common_quantity_spec(mp_units::detail::find_common_quantity_spec(q1, q2), q3, rest...);
}

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

/**
 * The common quantity specification of the arguments. Use `std::common_type_t` on two quantities instead.
 */
[[deprecated("2.6.0: Use `std::common_type_t` on two quantities instead")]] [[nodiscard]] consteval QuantitySpec auto
get_common_quantity_spec(QuantitySpec auto q, QuantitySpec auto... rest)
  requires requires { mp_units::detail::find_common_quantity_spec(q, rest...); }
{
  return mp_units::detail::find_common_quantity_spec(q, rest...);
}

MP_UNITS_EXPORT_END

}  // namespace mp_units
