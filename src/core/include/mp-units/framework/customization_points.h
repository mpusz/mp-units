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
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/quantity_character.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/utility/unspecified.h>  // utility::unspecified / utility::specified

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string_view>
#include <type_traits>
#include <utility>
#if MP_UNITS_HOSTED
#include <chrono>
#endif
#endif
#endif

// Public customization points in this file:
//   - treat_as_floating_point<Rep>
//   - representation_values<Rep>
//   - constraint_violation_handler<Rep>
//   - quantity_like_traits<T>
//   - quantity_point_like_traits<T>
// Additional customization points defined in other headers:
//   - implicitly_scalable<FromUnit, FromRep, ToUnit, ToRep>  <mp-units/framework/value_cast.h>
//   - frame_projection<From, To>                             <mp-units/framework/quantity_point_concepts.h>

namespace mp_units {

namespace detail {

template<typename>
struct cond_underlying_type {};

template<typename T>
  requires std::is_object_v<T>
struct cond_underlying_type<T> {
  using type = std::remove_cv_t<T>;
};

template<typename T>
concept has_value_type_member = requires { typename T::value_type; };

template<typename T>
concept has_element_type_member = requires { typename T::element_type; };

}  // namespace detail

/**
 * Customization point: names the type that a representation type wraps
 *
 * The library reads it to tell whether the values of a representation scale like floating-point
 * or like integral numbers, and with what precision. Without a specialization it names the
 * `value_type` or the `element_type` member of `T`, without cv-qualifiers, and the underlying
 * type of a scoped enumeration. It names nothing for a type that has neither member, or both
 * with different types. Specialize it for such a type when the type can't be changed:
 *
 * @code{.cpp}
 * class big_float;  // from another library, wraps a long double and has no value_type
 *
 * template<>
 * struct mp_units::representation_underlying_type<big_float> {
 *   using type = long double;
 * };
 *
 * constexpr bool is_known = std::same_as<representation_underlying_type_t<big_float>, long double>;  // true
 * @endcode
 *
 * A specialization for `T` serves `const T` as well.
 *
 * @tparam T the representation type
 *
 * @see @ref representation_underlying_type_t for the type it names
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#representation_underlying_type) in
 * the User's Guide
 */
MP_UNITS_EXPORT template<typename T>
struct representation_underlying_type {};

template<typename T>
struct representation_underlying_type<const T> : representation_underlying_type<T> {};

template<typename T>
  requires is_scoped_enum_v<T>
struct representation_underlying_type<T> {
  using type = std::underlying_type_t<T>;
};

template<detail::has_value_type_member T>
struct representation_underlying_type<T> : detail::cond_underlying_type<typename T::value_type> {};

template<detail::has_element_type_member T>
struct representation_underlying_type<T> : detail::cond_underlying_type<typename T::element_type> {};

template<detail::has_value_type_member T>
  requires detail::has_element_type_member<T>
struct representation_underlying_type<T> {};

template<detail::has_value_type_member T>
  requires detail::has_element_type_member<T> &&
           std::same_as<std::remove_cv_t<typename T::value_type>, std::remove_cv_t<typename T::element_type>>
struct representation_underlying_type<T> : detail::cond_underlying_type<typename T::value_type> {};

/**
 * The type a representation type wraps, such as `double` for `cartesian_vector<double>`
 *
 * The library reads it to tell whether the values of a representation scale like floating-point
 * or like integral numbers, and with what precision. A type that has a `value_type` or an
 * `element_type` member needs nothing more. For a type that has neither, or both with different
 * types, and can't be changed, @ref representation_underlying_type is specialized:
 *
 * @code{.cpp}
 * class big_float;  // from another library, wraps a long double and has no value_type
 *
 * template<>
 * struct mp_units::representation_underlying_type<big_float> {
 *   using type = long double;
 * };
 *
 * constexpr bool is_known = std::same_as<representation_underlying_type_t<big_float>, long double>;  // true
 * @endcode
 *
 * A type that wraps nothing has no underlying type, so `representation_underlying_type_t<double>`
 * is ill-formed.
 *
 * @tparam T a representation type
 *
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#representation_underlying_type) in
 * the User's Guide
 * @see [Using Custom Representation Types](docs:how_to_guides/integration/using_custom_representation_types)
 */
MP_UNITS_EXPORT template<typename T>
  requires requires { typename representation_underlying_type<T>::type; }
using representation_underlying_type_t = typename representation_underlying_type<T>::type;

/**
 * Customization point: names the type a quantity stores for a value of type `T`
 *
 * Without a specialization it names `T` itself. A library of expression templates needs
 * another answer, because its operators return lazy expressions that refer to their operands,
 * and a quantity must not store one. This is how the Eigen integration maps every Eigen
 * expression to the matrix it evaluates to:
 *
 * @code{.cpp}
 * // snippet-template: none (third-party: specializes for Eigen types, which the check does not have)
 * template<typename T>
 *   requires requires { typename T::PlainObject; } && std::derived_from<T, Eigen::EigenBase<T>>
 * struct mp_units::representation_canonical_type<T> {
 *   using type = std::remove_cvref_t<typename T::PlainObject>;
 * };
 * @endcode
 *
 * With it, arithmetic on quantities of Eigen vectors gives a quantity of a vector:
 *
 * @code{.cpp}
 * // snippet-template: none (third-party: needs Eigen, which the check does not have)
 * quantity start = isq::displacement(Eigen::Vector3d{1., 2., 3.} * m);
 * quantity offset = isq::displacement(Eigen::Vector3d{4., 5., 6.} * m);
 * quantity end = start + offset;  // stores an Eigen::Vector3d, where Eigen's own sum is a lazy expression
 * @endcode
 *
 * A specialization for `T` serves `const T` and a reference to `T` as well.
 *
 * @tparam T a value type, possibly an expression-template proxy
 *
 * @see @ref representation_canonical_type_t for the type it names
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#representation_canonical_type) in
 * the User's Guide
 */
MP_UNITS_EXPORT template<typename T>
struct representation_canonical_type {
  using type = T;
};

// A top-level `const` (mirroring `representation_underlying_type` above) and a reference are forwarded
// to the unqualified type, so that a specialization only needs to handle the unqualified type.
// Expression-template libraries return their proxies by `const` value (e.g.
// `decltype(Eigen::Vector3d{} * 2.0)` is a `const Eigen::CwiseBinaryOp<...>`), and a result type of an
// operator that is a reference to a proxy must not bypass the specialization either.
template<typename T>
struct representation_canonical_type<const T> : representation_canonical_type<T> {};

template<typename T>
struct representation_canonical_type<T&> : representation_canonical_type<T> {};

template<typename T>
struct representation_canonical_type<T&&> : representation_canonical_type<T> {};

/**
 * The type a quantity stores for a value of type `T`
 *
 * It is `T` without `const` or a reference, unless @ref representation_canonical_type is
 * specialized for `T`. A library of expression templates needs that, because its operators
 * return lazy expressions that refer to their operands, and a quantity must not store one. This
 * is how the Eigen integration maps every Eigen expression to the matrix it evaluates to:
 *
 * @code{.cpp}
 * // snippet-template: none (third-party: specializes for Eigen types, which the check does not have)
 * template<typename T>
 *   requires requires { typename T::PlainObject; } && std::derived_from<T, Eigen::EigenBase<T>>
 * struct mp_units::representation_canonical_type<T> {
 *   using type = std::remove_cvref_t<typename T::PlainObject>;
 * };
 * @endcode
 *
 * With it, arithmetic on quantities of Eigen vectors gives a quantity of a vector:
 *
 * @code{.cpp}
 * // snippet-template: none (third-party: needs Eigen, which the check does not have)
 * quantity start = isq::displacement(Eigen::Vector3d{1., 2., 3.} * m);
 * quantity offset = isq::displacement(Eigen::Vector3d{4., 5., 6.} * m);
 * quantity end = start + offset;  // stores an Eigen::Vector3d, where Eigen's own sum is a lazy expression
 * @endcode
 *
 * @tparam T a value type, possibly an expression-template proxy
 *
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#representation_canonical_type) in
 * the User's Guide
 */
MP_UNITS_EXPORT template<typename T>
using representation_canonical_type_t = typename representation_canonical_type<T>::type;

namespace detail {

template<typename T>
struct value_type_impl {
  using type = T;
};

template<typename T>
  requires requires { typename representation_underlying_type_t<T>; }
struct value_type_impl<T> {
  using type = value_type_impl<representation_underlying_type_t<T>>::type;
};

template<typename T>
  requires std::is_object_v<T>
using value_type_t = value_type_impl<T>::type;

}  // namespace detail


/////////////// real / imag / modulus CUSTOMIZATION POINTS ///////////////

// `real`, `imag`, and `modulus` are general numeric customization points: a representation type
// exposes them either as members or as ADL free functions. The CPO objects are defined in
// `representation_concepts.h`, because their return types are constrained with `Real` and
// `RealScalar`, which are built on the `numeric_field` detection below. That detection therefore
// reads the raw `real()`/`imag()` surface declared here rather than the CPOs, so it doesn't depend
// on them.

namespace detail::real_impl {

void real() = delete;  // poison pill

template<typename T>
concept has_real = requires(const T& value) { value.real(); } || requires(const T& value) { real(value); };

}  // namespace detail::real_impl

namespace detail::imag_impl {

void imag() = delete;  // poison pill

template<typename T>
concept has_imag = requires(const T& value) { value.imag(); } || requires(const T& value) { imag(value); };

}  // namespace detail::imag_impl


/////////////// tensor_order ///////////////

namespace detail {

template<typename T>
concept has_vector_indexing = requires(const T& t) { t[std::size_t{}]; };

template<typename T>
concept has_matrix_indexing = requires(const T& t) { t(std::size_t{}, std::size_t{}); }
#if MP_UNITS_HAS_MULTIDIM_SUBSCRIPT
                              || requires(const T& t) { t[std::size_t{}, std::size_t{}]; }
#endif
;

// A type is structurally ambiguous about its order when it exposes *both* indexing shapes (an N x 1
// matrix modeling a vector, as Eigen does): the same accessors fit a vector and a matrix, and only
// the type's compile-time extents can tell them apart.
template<typename T>
concept has_ambiguous_order = has_vector_indexing<T> && has_matrix_indexing<T>;

}  // namespace detail

// The intrinsic tensor order of a representation: 0 scalar, 1 vector, 2 tensor. The primary template
// is left *undefined* (`utility::unspecified_t`); a partial specialization detects the order structurally
// for a type that exposes exactly one indexing shape (single-index `t[i]` -> 1, two-index `t(i, j)` ->
// 2, neither -> 0), and a third-party representation may specialize it (e.g. an Eigen adapter reading
// `RowsAtCompileTime` / `ColsAtCompileTime`). A type that exposes *both* shapes is ambiguous - only
// its extents can decide - so it matches neither and stays `undefined` unless specialized: guessing
// would disagree with an adapter, an ODR hazard across translation units.
/**
 * Customization point: the tensor order of a representation type, 0 for a scalar, 1 for a vector, and 2 for a tensor
 *
 * The order is detected from the element access a type provides. `t(i, j)` or `t[i, j]` is order
 * 2, `t[i]` is order 1, and neither is order 0. A type that provides both, as an N×1 matrix does,
 * has no order, and isn't a representation, until it is specialized. Only its compile-time extents
 * tell a vector from a matrix, so a specialization for such a type reads them:
 *
 * @code{.cpp}
 * // snippet-template: none (third-party: specializes for Eigen types, which the check does not have)
 * // an Eigen column vector is an N×1 matrix, which provides both `v[i]` and `v(i, j)`
 * template<typename T>
 *   requires requires { typename T::PlainObject; } && std::derived_from<T, Eigen::EigenBase<T>>
 * constexpr std::size_t mp_units::tensor_order<T> =
 *   (T::RowsAtCompileTime == 1 || T::ColsAtCompileTime == 1) ? 1 : 2;
 * @endcode
 *
 * A scalar class that provides `operator[]`, as one giving access to its digits might, is
 * specialized to 0 the same way.
 *
 * Generic code reads it to handle a vector's components:
 *
 * @code{.cpp}
 * template<Quantity Q>
 *   requires(tensor_order<typename Q::rep> == 1)
 * void print(std::string_view name, const Q& q)
 * {
 *   const auto& components = q.numerical_value_in(q.unit);
 *   std::cout << name << " = [" << components[0] << ", " << components[1] << ", "
 *             << components[2] << "] " << unit_symbol(Q::unit) << "\n";
 * }
 * @endcode
 *
 * @tparam T a representation type
 *
 * @see @ref numeric_field for whether it is real or complex
 * @see @ref quantity_tensor_order for the order of a quantity
 * @see @ref RepresentationOf for how the order of a representation type is matched against a quantity
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#tensor_order) in the
 * User's Guide
 */
MP_UNITS_EXPORT template<typename T>
constexpr utility::unspecified_t tensor_order;

/**
 * The order detected from the element access of a type that provides at most one indexing shape
 */
template<typename T>
  requires(!detail::has_ambiguous_order<T>)
constexpr std::size_t tensor_order<T> = detail::has_matrix_indexing<T>   ? std::size_t{2}
                                        : detail::has_vector_indexing<T> ? std::size_t{1}
                                                                         : std::size_t{0};


/////////////// numeric_field ///////////////

namespace detail {

template<typename T>
  requires has_vector_indexing<T>
using vector_element_t = std::remove_cvref_t<decltype(std::declval<const T&>()[std::size_t{}])>;

template<typename T>
  requires has_matrix_indexing<T>
[[nodiscard]] consteval auto matrix_element()
{
#if MP_UNITS_HAS_MULTIDIM_SUBSCRIPT
  if constexpr (requires(const T& t) { t[std::size_t{}, std::size_t{}]; })
    return std::type_identity<std::remove_cvref_t<decltype(std::declval<const T&>()[std::size_t{}, std::size_t{}])>>{};
  else
#endif
    return std::type_identity<std::remove_cvref_t<decltype(std::declval<const T&>()(std::size_t{}, std::size_t{}))>>{};
}

template<typename T>
  requires has_matrix_indexing<T>
using matrix_element_t = typename decltype(matrix_element<T>())::type;

template<typename T>
concept field_reachable = utility::specified<decltype(tensor_order<T>)> &&
                          (tensor_order<T> == 0 || (tensor_order<T> == 1 && has_vector_indexing<T>) ||
                           (tensor_order<T> == 2 && has_matrix_indexing<T>));

// The complex read API (`real()`/`imag()`) on a type's *own* surface (members or ADL free
// functions). A type that exposes the API is classified complex whatever the API returns. If its
// `real()` returns something that isn't real, the type then fails `ComplexScalar` instead of being
// accepted as a real scalar.
template<typename T>
concept has_complex_api = real_impl::has_real<T> && imag_impl::has_imag<T>;

template<typename T>
  requires field_reachable<T>
[[nodiscard]] consteval quantity_field detect_numeric_field()
{
  // The field is the field of the scalar element (recursively for a vector or tensor); at order 0 the
  // element itself is complex when it exposes the `real()`/`imag()` API. A real container that merely
  // exposes element-wise `real()`/`imag()` (as linear-algebra libraries do) stays real because its
  // element is real. The extra requirement that a *complex* container also carry the API lives in
  // `field_consistent`, so this function is only ever evaluated on a consistent type.
  if constexpr (tensor_order<T> == 1)
    return detect_numeric_field<vector_element_t<T>>();
  else if constexpr (tensor_order<T> == 2)
    return detect_numeric_field<matrix_element_t<T>>();
  else if constexpr (has_complex_api<T>)
    return quantity_field::complex;
  else
    return quantity_field::real;
}

// A vector or tensor whose scalar element is complex must also expose the `real()`/`imag()`
// decomposition API on its own surface to be classifiable. If it does not, it cannot be used as a
// complex representation, and rather than silently classify it real (which would pick a Euclidean
// instead of a Hermitian magnitude) its `numeric_field` is left *unspecified* - exactly like an
// ambiguous `tensor_order`. The author must then expose `real()`/`imag()` or specialize
// `numeric_field` explicitly. A scalar (order 0) and any real-element container are always consistent.
//
// The branch selection uses `if constexpr` (rather than a concept disjunction) so that the element
// aliases and the recursive `detect_numeric_field` call are only instantiated for the matching order;
// substituting `vector_element_t<T>` for an order-0 type is ill-formed and some compilers do not
// short-circuit it out of a concept's atomic constraints.
template<typename T>
  requires field_reachable<T>
[[nodiscard]] consteval bool field_is_consistent()
{
  if constexpr (tensor_order<T> == 1) {
    if constexpr (field_reachable<vector_element_t<T>>)
      return has_complex_api<T> || detect_numeric_field<vector_element_t<T>>() == quantity_field::real;
    else
      return has_complex_api<T>;
  } else if constexpr (tensor_order<T> == 2) {
    if constexpr (field_reachable<matrix_element_t<T>>)
      return has_complex_api<T> || detect_numeric_field<matrix_element_t<T>>() == quantity_field::real;
    else
      return has_complex_api<T>;
  } else {
    return true;  // a scalar (order 0) is always field-consistent
  }
}

template<typename T>
concept field_consistent = field_reachable<T> && (field_is_consistent<T>());

}  // namespace detail

// The numeric field of a type: real or complex. The primary is left *undefined*; a specialization
// defines it for a type whose order is known and whose field is consistent (see `field_consistent`).
// A scalar is complex when it exposes the `real()`/`imag()` API. A vector or tensor takes the field of
// its scalar element, so a real linear-algebra matrix that merely exposes element-wise `real()`/
// `imag()` stays real. A container with a complex element but no such API is left *unspecified* here
// (not a representation until the author exposes the API or specializes this trait), rather than
// silently misclassified.
/**
 * Customization point: whether a representation type is real or complex
 *
 * A scalar is complex when `real()` and `imag()` can be called on it, as members or as free
 * functions found by ADL. A vector or tensor takes the field of its element, so a real matrix
 * that provides element-wise `real()` and `imag()`, as Eigen's and Blaze's do, stays real. A
 * vector or tensor of complex elements is complex only when its own type provides `real()` and
 * `imag()` too. Otherwise it has no field, and isn't a representation, until it is specialized.
 *
 * A real scalar that provides `real()` and `imag()`, so that code written for complex numbers
 * accepts it, is specialized back to real:
 *
 * @code{.cpp}
 * class measured_value;  // a real number with `real()` and `imag()`, for generic complex code
 *
 * template<>
 * inline constexpr quantity_field mp_units::numeric_field<measured_value> = quantity_field::real;
 * @endcode
 *
 * @tparam T a representation type
 *
 * @see @ref tensor_order for whether it is a scalar, a vector, or a tensor
 * @see @ref quantity_field for the field of a quantity
 * @see @ref RepresentationOf for how the field of a representation type is matched against a quantity
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#numeric_field) in the
 * User's Guide
 */
MP_UNITS_EXPORT template<typename T>
constexpr utility::unspecified_t numeric_field;

/**
 * The field detected from the elements of a type whose order is known
 */
template<typename T>
  requires detail::field_consistent<T>
constexpr quantity_field numeric_field<T> = detail::detect_numeric_field<T>();


/////////////// disable_representation ///////////////

namespace detail {

// True when `T` is itself a quantity or a quantity-like external type (e.g. a `std::chrono`
// duration). Forward-declared here and specialized in `quantity_concepts.h`, because the `Quantity`
// and `QuantityLike` concepts are not yet available at this point.
template<typename T>
constexpr bool is_quantity_abstraction = false;

}  // namespace detail

// A specializable opt-out: when `true`, `T` is not accepted as a quantity representation by any
// character. The default rejects a type that is, or whose elements are, a quantity abstraction (so a
// bare quantity and a container of quantities are both excluded), and `bool` and the character types
// are opted out as well. A custom type bars itself from ever being a representation with a one-line
// specialization.
/**
 * Customization point: bars a type from being the representation of any quantity
 *
 * `true` for a type that is, or whose elements are, a quantity or a quantity-like type, so that
 * a quantity is never stored inside another one under a second unit. `bool`, `char`, `wchar_t`,
 * `char8_t`, `char16_t`, and `char32_t` are barred too. They support arithmetic, but hold a truth
 * value or a character rather than a number.
 *
 * A type that has the operations of a number without being an amount of anything is barred
 * with a specialization:
 *
 * @code{.cpp}
 * class order_id;  // ordered, and stepped with `+`, but not an amount
 *
 * template<>
 * inline constexpr bool mp_units::disable_representation<order_id> = true;
 * @endcode
 *
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#disable_representation)
 * in the User's Guide
 */
MP_UNITS_EXPORT template<typename T>
constexpr bool disable_representation = detail::is_quantity_abstraction<detail::value_type_t<T>>;

/**
 * `bool` holds a truth value rather than a number, so it isn't a representation
 */
template<>
inline constexpr bool disable_representation<bool> = true;

/**
 * `char` holds a character rather than a number, so it isn't a representation
 *
 * `signed char` and `unsigned char` stay representations, as `std::int8_t` and `std::uint8_t`
 * name them.
 */
template<>
inline constexpr bool disable_representation<char> = true;

/**
 * `wchar_t` holds a character rather than a number, so it isn't a representation
 */
template<>
inline constexpr bool disable_representation<wchar_t> = true;

/**
 * `char8_t` holds a character rather than a number, so it isn't a representation
 */
template<>
inline constexpr bool disable_representation<char8_t> = true;

/**
 * `char16_t` holds a character rather than a number, so it isn't a representation
 */
template<>
inline constexpr bool disable_representation<char16_t> = true;

/**
 * `char32_t` holds a character rather than a number, so it isn't a representation
 */
template<>
inline constexpr bool disable_representation<char32_t> = true;

// A representation carries a runtime value, which a stateless type cannot do. Rejecting empty tag
// types here also short-circuits the whole representation-concept chain (`WeaklyRegular`, scaling,
// and character detection) that overload resolution of symbolic expressions like `mag * unit` would
// otherwise evaluate on every unit, magnitude, dimension, or quantity specification for each
// candidate. An exotic stateless representation can still opt back in with an explicit
// specialization, which takes precedence over this constrained one.
/**
 * An empty, trivially constructible and destructible type carries no value, so it isn't a
 * representation
 */
template<detail::SymbolicConstant T>
inline constexpr bool disable_representation<T> = true;

MP_UNITS_EXPORT_BEGIN

/**
 * Customization point: whether a representation type is treated as floating-point
 *
 * A conversion to a floating-point representation is implicit whatever the ratio of the units,
 * as from millimetres to metres, while one to an integral type with a fractional ratio needs a
 * cast. The default asks `std::chrono::treat_as_floating_point_v` (`std::is_floating_point_v` in a
 * freestanding build) about the type, or about the type it wraps when
 * @ref representation_underlying_type names one.
 *
 * A floating-point class type that wraps no fundamental type needs a specialization:
 *
 * @code{.cpp}
 * class soft_float;  // floating-point arithmetic in software, for a CPU with no FPU
 *
 * template<>
 * inline constexpr bool mp_units::treat_as_floating_point<soft_float> = true;
 * @endcode
 *
 * @tparam Rep a representation type
 *
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#treat_as_floating_point)
 * in the User's Guide
 */
template<typename Rep>
constexpr bool treat_as_floating_point =
#if MP_UNITS_HOSTED
  std::chrono::treat_as_floating_point_v<detail::value_type_t<Rep>>;
#else
  std::is_floating_point_v<detail::value_type_t<Rep>>;
#endif

/**
 * The former name of @ref implicitly_scalable
 */
template<typename From, typename To>
[[deprecated("2.6.0: Use `mp_units::implicitly_scalable` instead")]]
constexpr bool is_value_preserving = treat_as_floating_point<To> || !treat_as_floating_point<From>;

/**
 * No longer used, as the character of a representation type is detected
 */
template<typename Rep>
[[deprecated("2.5.0: `is_scalar` is no longer necessary and can simply be removed")]]
constexpr bool is_scalar = false;

/**
 * No longer used, as the character of a representation type is detected
 */
template<typename Rep>
[[deprecated("2.5.0: `is_complex` is no longer necessary and can simply be removed")]]
constexpr bool is_complex = false;

/**
 * No longer used, as the character of a representation type is detected
 */
template<typename Rep>
[[deprecated("2.5.0: `is_vector` is no longer necessary and can simply be removed")]]
constexpr bool is_vector = false;

/**
 * No longer used, as the character of a representation type is detected
 */
template<typename Rep>
[[deprecated("2.5.0: `is_tensor` is no longer necessary and can simply be removed")]]
constexpr bool is_tensor = false;

namespace detail {

// A scalar gets a default zero and one, while a vector or a tensor doesn't: for Eigen, `Rep(0)` is
// an empty vector of a dynamic size, and an uninitialized one of a fixed size (or an assertion
// failure in a debug build), and `Rep(1)` is `(1, 0, 0)` for a `cartesian_vector`. A vector or
// tensor type that has a zero specializes `representation_values` to provide it.
template<typename Rep>
concept scalar_order = utility::specified<decltype(tensor_order<Rep>)> && (tensor_order<Rep> == 0);

// A scalar whose zero and one are `Rep(0)` and `Rep(1)`
template<typename Rep>
concept scalar_values = std::constructible_from<Rep, int> && scalar_order<Rep>;

}  // namespace detail

/**
 * A type trait that defines zero, one, min, and max for a representation type
 *
 * The zero, one, min, and max member functions in mp_units::quantity forward their work to
 * these methods. This type can be specialized if the representation Rep requires a specific
 * implementation to return these quantity objects.
 *
 * The primary template provides `zero()` and `one()` only for a scalar type constructible from
 * `int`. A vector or a tensor type specializes it to provide `zero()`, which is what a quantity
 * of it, and @ref zero, compare against.
 *
 * @tparam Rep a representation type for which a type trait is defined
 */
template<typename Rep>
#if MP_UNITS_HOSTED
struct representation_values : std::chrono::duration_values<Rep> {
#else
struct representation_values {
  static constexpr Rep min() noexcept
    requires std::numeric_limits<Rep>::is_specialized && requires {
      { std::numeric_limits<Rep>::lowest() } -> std::same_as<Rep>;
    }
  {
    return std::numeric_limits<Rep>::lowest();
  }

  static constexpr Rep max() noexcept
    requires std::numeric_limits<Rep>::is_specialized && requires {
      { std::numeric_limits<Rep>::max() } -> std::same_as<Rep>;
    }
  {
    return std::numeric_limits<Rep>::max();
  }
#endif

  // Hides the unconstrained `zero()` of `std::chrono::duration_values` in a hosted build for a
  // vector or a tensor, but returns its value for any scalar, so a scalar type customized for
  // `std::chrono` keeps its zero.
  static constexpr Rep zero() noexcept
#if MP_UNITS_HOSTED
    requires detail::scalar_order<Rep>
#else
    requires detail::scalar_values<Rep>
#endif
  {
#if MP_UNITS_HOSTED
    return std::chrono::duration_values<Rep>::zero();
#else
    return Rep(0);
#endif
  }

  static constexpr Rep one() noexcept
    requires detail::scalar_values<Rep>
  {
    return Rep(1);
  }
};

/**
 * The former name of @ref representation_values
 */
template<typename Rep>
using quantity_values [[deprecated("2.5.0: Use `representation_values` instead")]] = representation_values<Rep>;

/**
 * Customization point for handling domain constraint violations.
 *
 * The library calls `constraint_violation_handler<Rep>::on_violation(msg)` when
 * a domain constraint is violated (e.g., out-of-bounds value, non-negativity).
 *
 * No default implementation is provided. When no specialization exists for a given
 * Rep, the library uses MP_UNITS_PRECONDITION directly (which may compile to nothing in
 * release builds). Specializing this trait opts the type into guaranteed enforcement.
 *
 * @tparam Rep the representation type
 */
template<typename Rep>
struct constraint_violation_handler;

MP_UNITS_EXPORT_END

namespace detail {

template<typename Rep>
concept HasConstraintViolationHandler =
  requires(std::string_view msg) { constraint_violation_handler<Rep>::on_violation(msg); };

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

/**
 * Provides support for external quantity-like types
 *
 * The type trait should provide the @c reference object, a type alias @c rep,
 * and static member functions @c to_numerical_value(T) that returns the raw value
 * of the quantity and @c from_numerical_value(rep) that returns @c T from @c rep.
 *
 * If the following expression is @c true, the specified conversion will be explicit:
 * - @c explicit_import for the conversion from @c T to a @c quantity type,
 * - @c explicit_export for the conversion from a @c quantity type to @c T.
 *
 * Usage example can be found in @c mp-units/systems/si/chrono.h header file.
 *
 * @tparam T the type to provide support for
 */
template<typename T>
struct quantity_like_traits;

/**
 * Provides support for external quantity point-like types
 *
 * The type trait should provide nested @c reference and @c origin objects,
 * a type alias @c rep, and static member functions @c to_numerical_value(T) that
 * returns the raw value of the the quantity being the offset of the point from the
 * origin and @c from_numerical_value(rep) that returns @c T formed this raw value.
 *
 * If the following expression is @c true, the specified conversion will be explicit:
 * - @c explicit_import for the conversion from @c T to a @c quantity_point type,
 * - @c explicit_export for the conversion from a @c quantity_point type to @c T.
 *
 * Usage example can be found in @c mp-units/systems/si/chrono.h header file.
 *
 * @tparam T the type to provide support for
 */
template<typename T>
struct quantity_point_like_traits;

/**
 * Opts a vector quantity into decomposition into named component vectors
 *
 * Specialize for a vector @c quantity_spec and inherit from @c vector_axes, listing the per-axis
 * quantity specs in coordinate order (see @c mp-units/framework/vector_components.h):
 *
 * @code
 * // snippet-after: docs/how_to_guides/advanced_usage/decompose_vector_quantity.md#axes
 * template<>
 * struct mp_units::component_vectors<flight_velocity> :
 *     mp_units::vector_axes<forward_velocity, lateral_velocity, vertical_velocity> {};
 * @endcode
 *
 * The name follows ISO 80000-2, which calls the vectors a1e1, a2e2, and a3e3 the component vectors
 * of a vector a = a1e1 + a2e2 + a3e3, and a1, a2, and a3 its coordinates.
 *
 * Left undefined (the quantity is not decomposable) unless specialized. Only a concrete vector
 * quantity spec may be decomposed, so a specialization for a non-vector spec or for a `kind_of<>`
 * quantity kind is ill-formed.
 *
 * @tparam QS the vector quantity spec being decomposed
 */
// TODO Once point and delta quantity specs are introduced, exclude those here as well: an absolute
// point or a delta is not decomposable into plain vector components.
template<QuantitySpec auto QS>
  requires(detail::admits(QS._character_.order, quantity_tensor_order::vector)) &&
          (!detail::QuantityKindSpec<MP_UNITS_NTTP_HACK(decltype(QS))>)
struct component_vectors;

/**
 * The former name of @c component_vectors
 *
 * A specialization of it still declares the axes, and @c component_vectors takes precedence when
 * both are specialized.
 */
template<QuantitySpec auto QS>
  requires(detail::admits(QS._character_.order, quantity_tensor_order::vector)) &&
          (!detail::QuantityKindSpec<MP_UNITS_NTTP_HACK(decltype(QS))>)
struct [[deprecated("2.6.0: Use `component_vectors` instead")]] vector_components;

MP_UNITS_EXPORT_END


/////////////// fold_conversion_uncertainty ///////////////

// A representation that stores an uncertainty opts in by providing one of two overloads of
// `fold_conversion_uncertainty` findable by ADL, and is then handed the uncertainty of a unit
// conversion factor built from measured constants:
//
// - `fold_conversion_uncertainty(value, relative_uncertainty)` receives the relative standard
//   uncertainty of the whole factor, the constants combined in quadrature. The value passed is
//   non-negative and dimensionless.
// - `fold_conversion_uncertainty(value, terms)` receives a `std::array` of `measured_constant_term`,
//   one per constant. A representation that tracks the sources of its uncertainty needs this
//   form: a constant met in two conversions is one source, and its terms must cancel where the
//   constant cancels. The engine prefers this form when a representation provides both.
//
// Either way the constants of both units are already reduced, so one appearing in both cancels,
// and the engine skips the call when nothing is left. An implementation combines the factor's
// uncertainty with the one the value already carries rather than replacing it.

/**
 * A measured constant in the conversion factor between two units
 *
 * The factor is a product of measured constants raised to rational powers. A representation that
 * tracks the sources of its uncertainty receives one term per constant from the conversion engine,
 * through `fold_conversion_uncertainty(value, terms)`. A value scaled by the factor then depends on
 * the constant with the relative sensitivity `exponent * relative_uncertainty`.
 *
 * @see @ref utility::uncertain, the library's representation that uses it
 */
MP_UNITS_EXPORT struct measured_constant_term {
  /// Identifies the constant. With reflection and without `import std` it is the constant's qualified name,
  /// unless the constant or an enclosing scope is unnamed or local to a function. Otherwise it is the name
  /// of its type, which differs between compilers.
  std::string_view constant_id;
  /// Numerator of the constant's net exponent in the factor
  std::intmax_t exponent_num;
  /// Denominator of the constant's net exponent in the factor, always positive
  std::intmax_t exponent_den;
  /// The relative standard uncertainty of the constant itself
  long double relative_uncertainty;
};

namespace detail {

// Poison pill, so that only an overload found by ADL on the representation type takes part. A
// representation that does not opt in is left alone rather than matching some unrelated name.
void fold_conversion_uncertainty() = delete;

template<typename T>
concept FoldsConversionUncertainty = requires(const T& value, long double factor_uncertainty) {
  { fold_conversion_uncertainty(value, factor_uncertainty) } -> std::convertible_to<T>;
};

// probed with a single term. An implementation accepts an array of any size
template<typename T>
concept FoldsMeasuredConstantTerms = requires(const T& value, const std::array<measured_constant_term, 1>& terms) {
  { fold_conversion_uncertainty(value, terms) } -> std::convertible_to<T>;
};

}  // namespace detail

}  // namespace mp_units
