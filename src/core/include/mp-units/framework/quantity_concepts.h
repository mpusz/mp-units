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
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/reference_concepts.h>
#include <mp-units/framework/representation_concepts.h>

namespace mp_units {

MP_UNITS_EXPORT template<Reference auto R, RepresentationOf<get_quantity_spec(R)> Rep>
class quantity;

// Matched by pattern, so that a quantity meeting a `Value` parameter of an operator is rejected without
// instantiating the primary template's search for an element type, and without evaluating any
// constraint for the many other types that ask this.
/**
 * A quantity is not the representation of another quantity
 */
template<auto R, typename Rep>
inline constexpr bool disable_representation<quantity<R, Rep>> = true;

namespace detail {

template<auto R, typename Rep>
void to_base_specialization_of_quantity(const volatile quantity<R, Rep>*);

template<typename T>
constexpr bool is_derived_from_specialization_of_quantity =
  requires(T* type) { to_base_specialization_of_quantity(type); };

}  // namespace detail

/**
 * A concept matching every quantity
 *
 * Satisfied by every specialization of @ref quantity and every type derived from one. Its
 * counterpart for points is @ref QuantityPoint, and the two tell apart overloads that a delta and
 * a point need to handle differently:
 *
 * @code{.cpp}
 * // one name for printing a temperature and a temperature difference
 * void print_temp(std::string_view title, QuantityPoint auto temp)
 * {
 *   std::cout << title << ": " << temp << " (" << temp.delta_from(si::absolute_zero).in(K)
 *             << " above absolute zero)\n";
 * }
 *
 * void print_temp(std::string_view title, Quantity auto temp)
 * {
 *   std::cout << title << ": " << temp << " (" << temp.in(K) << ")\n";
 * }
 *
 * void report()
 * {
 *   quantity_point today = point<deg_C>(19.);
 *   quantity_point tomorrow = point<deg_C>(21.);
 *   print_temp("tomorrow", tomorrow);        // tomorrow: 21 °C (294.15 K above absolute zero)
 *   print_temp("change", tomorrow - today);  // change: 2 °C (2 K)
 * }
 * @endcode
 *
 * @see [Concepts](docs:users_guide/advanced_topics/concepts#Quantity) in the User's Guide
 */
MP_UNITS_EXPORT template<typename T>
concept Quantity = detail::is_derived_from_specialization_of_quantity<T>;

namespace detail {

// `rep` is checked before it names a parameter type, so that GCC reports an unspecialized (incomplete)
// `Traits<T>` as a failed requirement rather than as an error in the parameter list.
template<typename T, template<typename> typename Traits>
concept QuantityLikeImpl = requires { typename Traits<T>::rep; } && requires(const T& qty, const Traits<T>::rep& num) {
  { Traits<T>::to_numerical_value(qty) } -> std::same_as<typename Traits<T>::rep>;
  { Traits<T>::from_numerical_value(num) } -> std::same_as<T>;
  requires std::same_as<decltype(Traits<T>::explicit_import), const bool>;
  requires std::same_as<decltype(Traits<T>::explicit_export), const bool>;
  typename std::bool_constant<Traits<T>::explicit_import>;
  typename std::bool_constant<Traits<T>::explicit_export>;
};

}  // namespace detail

/**
 * A concept matching all quantities of the provided property
 *
 * `V` may be a quantity specification, in which case this is satisfied by all quantities with the
 * reference satisfying @c ReferenceOf<V>, or a character (a bare `quantity_tensor_order`, a bare
 * `quantity_field`, or a full `quantity_character`), in which case it is satisfied by all quantities
 * whose specification admits that character and whose representation can fill it.
 *
 * A scalar representation fills a vector or a tensor slot, a library rule generalizing clause 18 of
 * ISO 80000-2:2019 (a scalar is a tensor of order zero, a vector one of order one). So a 1D velocity
 * stored in a `double` is a vector quantity, and a quantity kind stored in a `double` matches every
 * order. The specification side stays exact, so an `isq::speed` is never a vector quantity.
 *
 * A quantity of a kind matches every order its representation fills: one stored in a vector
 * representation matches vector and tensor. Overloads constrained on different orders are
 * therefore ambiguous for a quantity of a kind. The field has no such ordering. A quantity is
 * either real or complex.
 *
 * The type of `V` selects the reading: a specification asks only the quantity-tree question, and a
 * character only the character question.
 *
 * @code{.cpp}
 * // the library's own signature example: an interface that names the quantities it takes
 * constexpr QuantityOf<isq::speed> auto avg_speed(QuantityOf<isq::length> auto distance,
 *                                                 QuantityOf<isq::duration> auto duration)
 * {
 *   return distance / duration;
 * }
 *
 * constexpr quantity speed = avg_speed(220. * km, 2. * h);  // 110 km/h
 * // auto bad = avg_speed(2. * h, 220. * km);               // ❌ the arguments are swapped
 * @endcode
 *
 * @tparam Q the type being checked
 * @tparam V a quantity specification that the reference of `Q` satisfies @ref ReferenceOf with,
 * or a character that `Q` has
 *
 * @see [Concepts](docs:users_guide/advanced_topics/concepts#QuantityOf) in the User's Guide
 */
MP_UNITS_EXPORT template<typename Q, auto V>
concept QuantityOf =
  Quantity<Q> && ((QuantitySpec<MP_UNITS_NTTP_HACK(decltype(V))> && ReferenceOf<decltype(Q::reference), V>) ||
                  // The `QuantitySpecOf` and `RepresentationOf` part of the character branch is
                  // wrapped in a requires-expression so that it forms one atomic constraint. As plain
                  // concept-ids they normalize through every disjunction under `RepresentationOf`.
                  // Comparing two candidates by their constraints, as `a <=> b` does with its reversed
                  // candidate, then exhausts the heap of MSVC 19.51. Satisfaction is the same either way.
                  (detail::CharacterValue<V> && requires {
                    requires QuantitySpecOf<decltype(Q::quantity_spec), V> && RepresentationOf<typename Q::rep, V>;
                  }));

namespace detail {

// An external type that a `quantity_like_traits` specialization describes as a quantity. Exposition-only,
// as in P3045: users specialize the traits and never need to name the concept.
template<typename T>
concept QuantityLike = !Quantity<T> && QuantityLikeImpl<T, quantity_like_traits> && requires {
  typename quantity<quantity_like_traits<T>::reference, typename quantity_like_traits<T>::rep>;
};

template<typename T>
  requires Quantity<T> || QuantityLike<T>
constexpr bool is_quantity_abstraction<T> = true;

}  // namespace detail

}  // namespace mp_units
