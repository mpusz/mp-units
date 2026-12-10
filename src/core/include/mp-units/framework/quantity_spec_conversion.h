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

/**
 * Tests whether a quantity of one specification converts implicitly to another
 *
 * A named quantity converts implicitly to a more general one, such as its parent, and to the
 * equation that defines it, unless the conversion drops or gains a strict kind (a quantity
 * declared with `strict_kind`, carried through parents and equations). So `isq::angular_measure`
 * converts to `dimensionless` only explicitly. `kind_of<Q>` converts implicitly to most quantities
 * of that kind. The complete rules are on the page linked below. An implicit conversion happens on
 * copy-initialization and when passing an argument. A project checks its own quantities with it
 * where it defines them:
 *
 * @code{.cpp}
 * inline constexpr struct horizontal_length final : quantity_spec<isq::length> {} horizontal_length;
 *
 * static_assert(utility::implicitly_convertible(horizontal_length, isq::length));
 * static_assert(!utility::implicitly_convertible(isq::length, horizontal_length));
 * @endcode
 *
 * @param from the source quantity specification
 * @param to the target quantity specification
 * @return `true` if a quantity of `from` converts implicitly to a quantity of `to`
 *
 * @tparam From the type of the source quantity specification
 * @tparam To the type of the target quantity specification
 *
 * @see @ref utility::explicitly_convertible for a conversion that has to be written explicitly
 * @see @ref utility::castable for a conversion that needs @ref quantity_cast
 * @see [Quantity Specification Conversions](docs:users_guide/advanced_topics/quantity_spec_conversions)
 */
MP_UNITS_EXPORT template<QuantitySpec From, QuantitySpec To>
[[nodiscard]] consteval bool implicitly_convertible(From from, To to)
{
  return mp_units::detail::convertible(from, to) == mp_units::detail::conversion_rank::implicit;
}

/**
 * Tests whether a quantity of one specification converts to another when the conversion is
 * written explicitly
 *
 * This covers every implicit conversion and others, such as the one from a quantity to a more
 * specific one, such as a child. The conversion to a more specific quantity is written by calling
 * the target quantity specification, as in `isq::width(length)`, or by direct-initialization. A
 * project checks its own quantities with it where it defines them:
 *
 * @code{.cpp}
 * inline constexpr struct horizontal_length final : quantity_spec<isq::length> {} horizontal_length;
 *
 * static_assert(utility::explicitly_convertible(isq::length, horizontal_length));
 * static_assert(!utility::explicitly_convertible(isq::width, horizontal_length));  // siblings need a cast
 * @endcode
 *
 * @param from the source quantity specification
 * @param to the target quantity specification
 * @return `true` if a quantity of `from` converts to a quantity of `to`, implicitly or
 *         explicitly
 *
 * @tparam From the type of the source quantity specification
 * @tparam To the type of the target quantity specification
 *
 * @see @ref utility::implicitly_convertible for a conversion that happens implicitly
 * @see @ref utility::castable for a conversion that needs @ref quantity_cast
 * @see [Quantity Specification Conversions](docs:users_guide/advanced_topics/quantity_spec_conversions)
 */
MP_UNITS_EXPORT template<QuantitySpec From, QuantitySpec To>
[[nodiscard]] consteval bool explicitly_convertible(From from, To to)
{
  return mp_units::detail::convertible(from, to) >= mp_units::detail::conversion_rank::explicit_only;
}

/**
 * Tests whether a quantity of one specification can be cast to another
 *
 * This covers every explicit conversion and, in addition, the one between two quantities of
 * the same kind that are not each other's ancestors, such as siblings. Such a conversion needs
 * @ref quantity_cast. A project checks its own quantities with it where it defines them:
 *
 * @code{.cpp}
 * inline constexpr struct horizontal_length final : quantity_spec<isq::length> {} horizontal_length;
 *
 * static_assert(utility::castable(isq::width, horizontal_length));
 * static_assert(!utility::castable(isq::duration, horizontal_length));
 * @endcode
 *
 * @param from the source quantity specification
 * @param to the target quantity specification
 * @return `true` if a quantity of `from` converts to a quantity of `to` implicitly, explicitly,
 *         or with a cast
 *
 * @tparam From the type of the source quantity specification
 * @tparam To the type of the target quantity specification
 *
 * @see @ref utility::implicitly_convertible for a conversion that happens implicitly
 * @see @ref utility::explicitly_convertible for a conversion written without a cast
 * @see [Quantity Specification Conversions](docs:users_guide/advanced_topics/quantity_spec_conversions)
 */
MP_UNITS_EXPORT template<QuantitySpec From, QuantitySpec To>
[[nodiscard]] consteval bool castable(From from, To to)
{
  return mp_units::detail::convertible(from, to) >= mp_units::detail::conversion_rank::cast;
}

/**
 * Tests whether two quantity specifications convert implicitly to each other
 *
 * This holds for two spellings of the same quantity, such as a named quantity and the equation
 * that defines it. A quantity and its parent convert in one direction only. A project checks its
 * own quantities with it where it defines them:
 *
 * @code{.cpp}
 * inline constexpr struct horizontal_length final : quantity_spec<isq::length> {} horizontal_length;
 * inline constexpr struct horizontal_area final :
 *   quantity_spec<isq::area, horizontal_length * isq::width> {} horizontal_area;
 *
 * static_assert(utility::interconvertible(horizontal_area, horizontal_length * isq::width));
 * static_assert(!utility::interconvertible(horizontal_area, isq::area));
 * @endcode
 *
 * @param qs1 the first quantity specification
 * @param qs2 the second quantity specification
 * @return `true` if each of the two converts implicitly to the other
 *
 * @tparam QS1 the type of the first quantity specification
 * @tparam QS2 the type of the second quantity specification
 *
 * @see @ref utility::implicitly_convertible for the test in one direction
 */
MP_UNITS_EXPORT template<QuantitySpec QS1, QuantitySpec QS2>
[[nodiscard]] consteval bool interconvertible(QS1 qs1, QS2 qs2)
{
  return mp_units::utility::implicitly_convertible(qs1, qs2) && mp_units::utility::implicitly_convertible(qs2, qs1);
}

/**
 * Tests whether a quantity specification is another one or descends from it
 *
 * The test follows the parents of `spec` up its hierarchy tree, across the boundary of a quantity
 * declared with `strict_kind` too. A kind, such as the one of `deg`, stands for the quantity it is a
 * kind of. A derived quantity specification written as an expression, such as
 * `isq::arc_length / isq::radius`, has no parent, so it descends from nothing. An operation that is
 * defined for every quantity of a branch, the way a trigonometric function is for every angle,
 * constrains on it:
 *
 * @code{.cpp}
 * inline constexpr struct bearing final : quantity_spec<isq::angular_measure, strict_kind> {} bearing;
 *
 * static_assert(utility::is_derived_from(bearing, isq::angular_measure));
 * static_assert(!utility::implicitly_convertible(bearing, isq::angular_measure));
 * static_assert(!utility::is_derived_from(isq::angular_measure, bearing));
 * @endcode
 *
 * @param spec the quantity specification tested
 * @param root the quantity specification it may descend from
 * @return `true` if `spec` is `root` or one of its descendants
 *
 * @tparam QS the type of the quantity specification tested
 * @tparam Root the type of the quantity specification it may descend from
 *
 * @see @ref utility::implicitly_convertible, which stops at a strict kind
 */
MP_UNITS_EXPORT template<QuantitySpec QS, mp_units::detail::NamedQuantitySpec Root>
[[nodiscard]] consteval bool is_derived_from([[maybe_unused]] QS spec, [[maybe_unused]] Root root)
{
  using plain = MP_UNITS_NONCONST_TYPE(mp_units::detail::strip_sign(QS{}));
  if constexpr (mp_units::detail::QuantityKindSpec<plain>)
    return mp_units::detail::is_ancestor_or_self<Root, MP_UNITS_NONCONST_TYPE(plain::_quantity_spec_)>();
  else
    return mp_units::detail::is_ancestor_or_self<Root, plain>();
}

}  // namespace utility

namespace detail {

// Whether a unit whose quantity specification is `from` may measure a quantity of `to`. The kind of
// a unit reaches through a strict kind under its own kind, although a quantity of that kind doesn't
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

/**
 * The former name of @ref utility::implicitly_convertible
 */
template<QuantitySpec From, QuantitySpec To>
[[deprecated("2.6.0: Use `utility::implicitly_convertible` instead")]] [[nodiscard]] consteval bool
implicitly_convertible(From from, To to)
{
  return mp_units::utility::implicitly_convertible(from, to);
}

/**
 * The former name of @ref utility::explicitly_convertible
 */
template<QuantitySpec From, QuantitySpec To>
[[deprecated("2.6.0: Use `utility::explicitly_convertible` instead")]] [[nodiscard]] consteval bool
explicitly_convertible(From from, To to)
{
  return mp_units::utility::explicitly_convertible(from, to);
}

/**
 * The former name of @ref utility::castable
 */
template<QuantitySpec From, QuantitySpec To>
[[deprecated("2.6.0: Use `utility::castable` instead")]] [[nodiscard]] consteval bool castable(From from, To to)
{
  return mp_units::utility::castable(from, to);
}

/**
 * The former name of @ref utility::interconvertible
 */
template<QuantitySpec QS1, QuantitySpec QS2>
[[deprecated("2.6.0: Use `utility::interconvertible` instead")]] [[nodiscard]] consteval bool interconvertible(QS1 qs1,
                                                                                                               QS2 qs2)
{
  return mp_units::utility::interconvertible(qs1, qs2);
}

/**
 * Returns the kind of a quantity specification
 *
 * The result is @ref kind_of the quantity at the root of the kind that `Q` belongs to.
 * Quantities of the same dimension can't always be added or compared because they may be of
 * different kinds:
 *
 * @code{.cpp}
 * constexpr bool for_lengths = get_kind(isq::height) == get_kind(isq::width);      // true
 * constexpr bool for_rates = get_kind(isq::frequency) == get_kind(isq::activity);  // false, although both are T⁻¹
 * @endcode
 *
 * Code that keeps a setting per kind looks it up with the kind of the quantity it gets:
 *
 * @code{.cpp}
 * // snippet-setup: void draw_axis(std::string_view title);
 * // a plot puts heights and widths on one axis, because they are of one kind
 * template<QuantitySpec auto Kind>
 * inline constexpr std::string_view axis_title = "";
 *
 * template<>
 * inline constexpr std::string_view axis_title<get_kind(isq::length)> = "length";
 *
 * template<Quantity Q>
 * void plot(std::span<const Q> samples)
 * {
 *   draw_axis(axis_title<get_kind(Q::quantity_spec)>);
 *   // ...
 * }
 * @endcode
 *
 * @tparam Q the type of the quantity specification
 *
 * @see @ref kind_of for a quantity specification that stands for a whole kind
 * @see [Systems of Quantities](docs:users_guide/framework_basics/systems_of_quantities#quantities-of-the-same-kind)
 * in the User's Guide
 */
template<QuantitySpec Q>
[[nodiscard]] consteval detail::QuantityKindSpec auto get_kind(Q)
{
  return kind_of<detail::get_kind_tree_root(detail::strip_sign(Q{}))>;
}

/**
 * Tests whether the values of a quantity can't be negative
 *
 * It is `true` for a quantity defined with @ref non_negative, and for a child that inherits
 * the property from such a parent:
 *
 * @code{.cpp}
 * constexpr bool for_mass = is_non_negative(isq::mass);                  // true
 * constexpr bool for_displacement = is_non_negative(isq::displacement);  // false, a vector
 * @endcode
 *
 * Generic code asks it to choose a representation type that can't hold a negative value:
 *
 * @code{.cpp}
 * // a binary telemetry frame stores every field in 16 bits, and a field that can't be
 * // negative doubles its range by dropping the sign
 * template<Reference auto R>
 * using frame_field =
 *   quantity<R, std::conditional_t<is_non_negative(get_quantity_spec(R)), std::uint16_t, std::int16_t>>;
 *
 * frame_field<isq::mass[g]> payload{};         // up to 65535 g
 * frame_field<isq::voltage[mV]> bus_offset{};  // from -32768 mV to 32767 mV
 * @endcode
 *
 * @return `true` if the quantity is non-negative
 *
 * @tparam Q the type of the quantity specification
 *
 * @see @ref non_negative for defining such a quantity
 * @see [Systems of Quantities](docs:users_guide/framework_basics/systems_of_quantities#non-negative-quantities) in
 * the User's Guide
 */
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

template<QuantitySpec Q1, QuantitySpec Q2, QuantitySpec Q3, QuantitySpec... Rest>
constexpr auto folded_common_quantity_spec = detail::fold_common_quantity_spec(Q1{}, Q2{}, Q3{}, Rest{}...);

template<QuantitySpec Q1, QuantitySpec Q2, QuantitySpec Q3, QuantitySpec... Rest>
  requires QuantitySpec<std::remove_const_t<decltype(folded_common_quantity_spec<Q1, Q2, Q3, Rest...>)>>
[[nodiscard]] consteval QuantitySpec auto find_common_quantity_spec(Q1, Q2, Q3, Rest...)
{
  return folded_common_quantity_spec<Q1, Q2, Q3, Rest...>;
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
