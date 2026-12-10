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
#include <mp-units/bits/diagnostics.h>
#include <mp-units/bits/fixed_point.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/quantity_character.h>
#include <mp-units/framework/quantity_spec_concepts.h>
#include <mp-units/framework/unit_magnitude.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#if MP_UNITS_HOSTED
#include <complex>
#endif
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#endif  // MP_UNITS_IMPORT_STD
#endif  // MP_UNITS_IN_MODULE_INTERFACE

namespace mp_units {

/////////////// ALGEBRA PRIMITIVES ///////////////

namespace detail {

// Extends std::integral to cover int128_t and uint128_t.
// On GCC in strict mode (-std=c++20), std::integral<__int128> = false because the
// standard traits (std::is_integral, std::is_arithmetic) are not specialized for
// __int128 outside of GNU extensions (-std=gnu++20).  When __SIZEOF_INT128__ is
// absent, int128_t / uint128_t are double_width_int<> emulations which also do not
// satisfy std::integral.  This concept patches both gaps so the scaling engine can
// treat all supported 128-bit integer types uniformly.
template<typename T>
concept integral =
  std::integral<T> || std::same_as<std::remove_cv_t<T>, int128_t> || std::same_as<std::remove_cv_t<T>, uint128_t>;

// The wider integer type used for magnitude constants to prevent overflow when
// scaling by a rational magnitude (v * num / den).  For elements up to 32 bits
// we widen to (u)int64_t; for 64-bit elements we widen to (u)int128_t; otherwise the
// element type itself is wide enough. Signedness is preserved so that safe_int<unsigned>
// can multiply by a wider factor without crossing the mixed-signedness boundary.
template<typename element_t>
using wider_int_for =
  std::conditional_t<std::is_signed_v<element_t>,
                     std::conditional_t<(sizeof(element_t) <= sizeof(std::int32_t)), std::int64_t,
                                        conditional<(sizeof(element_t) < sizeof(int128_t)), int128_t, element_t>>,
                     std::conditional_t<(sizeof(element_t) <= sizeof(std::uint32_t)), std::uint64_t,
                                        conditional<(sizeof(element_t) < sizeof(uint128_t)), uint128_t, element_t>>>;

// `ScalableWith` and `Addable` describe the representation type's *public algebra*, so each
// operation's result is required to be `common_with<T>`. `common_with` is the right relation here
// precisely because it is *symmetric*: it asserts the result and `T` share a common type without
// privileging a lossy direction.
//
//  - `constructible_from<T, result>` (or `convertible_to<result, T>`) would instead bless
//    truncation: for a widening operation (`int16_t + int16_t -> int`, or a fixed-point type that
//    widens) it "validates" by checking the wide result narrows back into the narrow `T`.
//  - the non-narrowing directional check `convertible_to<T, result>` ("T widens into the result")
//    rejects expression-template results - e.g. `Eigen::Vector3d` is not convertible to its own
//    `CwiseBinaryOp` sum.
//
// `common_with` accepts both promotion (common type = the wider type) and expression templates
// (common type = the evaluated vector) while rejecting `void` / unrelated junk, and without
// asserting any narrowing. It is deliberately a bit stronger than the bare mechanics of a single
// operation (much as `std::totally_ordered` requires `equality_comparable`, and as mp-units requires
// every representation to be `WeaklyRegular`): a promoting type satisfies it by providing the
// matching `std::common_type` specialization - the type author's part of the contract.
//
// This is a representation-validity gate only; the quantity operators do NOT consume it. `operator+`
// materializes results via `common_quantity_for` (`find_common_reference` +
// `representation_canonical_type_t<invoke_result_t<...>>`), and the comparison operators enforce
// their own `std::common_type<Rep1, Rep2>` requirement (`CommonlyComparableQuantities`).
//
// It is also distinct from the *internal* scaling concepts (`UsesFloatingPointScaling` /
// `UsesIntegerScaling`): those use `constructible_from` because the integer path *deliberately*
// widens to a transient and `static_cast`s back to `To` - there the narrowing is the intended
// operation, not a silent truncation. See the note on those concepts.
template<typename T, typename S>
concept ScalableWith = requires(const T v, const S s) {
  { v * s / s } -> std::common_with<T>;
  { s * v / s } -> std::common_with<T>;
  { v / s * s } -> std::common_with<T>;
};

template<typename T>
concept Addable = requires(const T a, const T b) {
  { -a } -> std::common_with<T>;
  { a + b } -> std::common_with<T>;
  { a - b } -> std::common_with<T>;
};

template<typename T>
concept WeaklyRegular = std::copyable<T> && std::equality_comparable<T>;

template<typename T>
concept RegularAddable = Addable<T>
#if !defined(MP_UNITS_XCODE15_HACKS)
                         && WeaklyRegular<T>
#endif
  ;

template<typename T>
concept BaseScalar = RegularAddable<T> && ScalableWith<T, T>;

}  // namespace detail


/////////////// SCALAR ///////////////

namespace detail {

// The field axis as character concepts, derived from the `numeric_field` trait so they honor adapter
// declarations (a real Eigen vector exposes `real()`/`imag()` yet its adapter declares its field
// real). They are order-agnostic: `Real` / `Complex` classify scalars, vectors, and tensors alike.
template<typename T>
concept Real = (numeric_field<T> == quantity_field::real);

template<typename T>
concept Complex = (numeric_field<T> == quantity_field::complex);

// The algebra of a real scalar. Its field is real (no `real()`/`imag()` API), and it is totally
// ordered, since the framework and its users rely on `<`/`==` to compare, clamp, and sort scalar
// quantities. Both clauses exclude `std::complex`.
//
// `representable_character` is computed from this and the other `Detected*` concepts below, and the
// character concepts (`Scalar`, `RealScalar`, ...) read that value. This one does not ask for order 0.
// `RealScalar` adds it by refining `Scalar`.
template<typename T>
concept DetectedRealScalar = Real<T> && BaseScalar<T> && std::totally_ordered<T>;

}  // namespace detail


/////////////// real / imag / modulus CUSTOMIZATION POINTS ///////////////

namespace detail {

// The real and imaginary parts of a representation are real and keep its tensor order. A complex
// scalar yields a real scalar, and a complex vector or tensor yields a real one of the same order.
// `R` is decayed because the CPOs return by value whatever the customization returns.
//
// These result checks use the detection predicate. The CPOs come before the character concepts,
// whose values are computed through them for a complex type.
template<typename R, typename T>
concept RealCounterpartOf = Real<std::remove_cvref_t<R>> && (tensor_order<std::remove_cvref_t<R>> == tensor_order<T>) &&
                            (tensor_order<T> != 0 || DetectedRealScalar<std::remove_cvref_t<R>>);

// The modulus |z| of a scalar is a real scalar. The length of a vector comes from `magnitude`.
template<typename R>
concept ModulusResult = DetectedRealScalar<std::remove_cvref_t<R>>;

}  // namespace detail

// The return-type constraint is repeated in each `requires`-clause, branch by branch in the order of
// the `if constexpr` chain. A constrained placeholder alone is checked only while deducing the return
// type, so a customization returning the wrong type would be a hard error instead of an unsatisfied
// constraint. Following the chain also keeps a member returning the wrong type from falling through
// to the free function.

namespace detail::real_impl {

struct real_t {
  template<typename T>
  [[nodiscard]] constexpr RealCounterpartOf<T> auto operator()(const T& clx) const
    requires requires { { clx.real() } -> RealCounterpartOf<T>; } ||
             (!requires { clx.real(); } && requires { { real(clx) } -> RealCounterpartOf<T>; })
  {
    if constexpr (requires { clx.real(); })
      return clx.real();
    else if constexpr (requires { real(clx); })
      return real(clx);
  }
};

}  // namespace detail::real_impl

inline namespace cpo {

/**
 * Customization point object: the real part of a complex value
 *
 * Calls `clx.real()`, or `real(clx)` found by ADL, and accepts only a result that is real and has
 * the order of `clx`, a real scalar for a complex scalar and a real vector for a complex vector.
 * Code written for any complex scalar calls it, whichever form the type provides:
 *
 * @code{.cpp}
 * // the complex conjugate, for `std::complex` and for a type with free `real()` and `imag()`
 * template<typename Complex>
 * constexpr Complex conjugate(const Complex& value)
 * {
 *   return Complex(mp_units::real(value), -mp_units::imag(value));
 * }
 * @endcode
 *
 * When the member function exists and returns anything else, the free function isn't tried.
 *
 * @param clx a complex value
 * @return the real part of `clx`
 *
 * @see @ref imag for the imaginary part
 * @see @ref modulus for the modulus
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#customization-point-objects-cpos)
 * in the User's Guide
 */
MP_UNITS_EXPORT inline constexpr ::mp_units::detail::real_impl::real_t real;

}  // namespace cpo

namespace detail::imag_impl {

struct imag_t {
  template<typename T>
  [[nodiscard]] constexpr RealCounterpartOf<T> auto operator()(const T& clx) const
    requires requires { { clx.imag() } -> RealCounterpartOf<T>; } ||
             (!requires { clx.imag(); } && requires { { imag(clx) } -> RealCounterpartOf<T>; })
  {
    if constexpr (requires { clx.imag(); })
      return clx.imag();
    else if constexpr (requires { imag(clx); })
      return imag(clx);
  }
};

}  // namespace detail::imag_impl

inline namespace cpo {

/**
 * Customization point object: the imaginary part of a complex value
 *
 * Calls `clx.imag()`, or `imag(clx)` found by ADL, and accepts only a result that is real and has
 * the order of `clx`, a real scalar for a complex scalar and a real vector for a complex vector.
 * Code written for any complex scalar calls it, whichever form the type provides:
 *
 * @code{.cpp}
 * // the phase angle of an impedance stored in any complex scalar type
 * template<typename Complex>
 * double phase(const Complex& impedance)
 * {
 *   return std::atan2(mp_units::imag(impedance), mp_units::real(impedance));
 * }
 * @endcode
 *
 * When the member function exists and returns anything else, the free function isn't tried.
 *
 * @param clx a complex value
 * @return the imaginary part of `clx`
 *
 * @see @ref real for the real part
 * @see @ref modulus for the modulus
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#customization-point-objects-cpos)
 * in the User's Guide
 */
MP_UNITS_EXPORT inline constexpr ::mp_units::detail::imag_impl::imag_t imag;

}  // namespace cpo

namespace detail::modulus_impl {

void modulus() = delete;  // poison pill
void abs() = delete;      // poison pill

struct modulus_t {
  template<typename T>
  [[nodiscard]] constexpr ModulusResult auto operator()(const T& clx) const
    requires requires { { clx.modulus() } -> ModulusResult; } ||
             (!requires { clx.modulus(); } && requires { { modulus(clx) } -> ModulusResult; }) ||
             (!requires { clx.modulus(); } && !requires { modulus(clx); } &&
              requires { { clx.abs() } -> ModulusResult; }) ||
             (!requires { clx.modulus(); } && !requires { modulus(clx); } && !requires { clx.abs(); } &&
              requires { { abs(clx) } -> ModulusResult; })
  {
    if constexpr (requires { clx.modulus(); })
      return clx.modulus();
    else if constexpr (requires { modulus(clx); })
      return modulus(clx);
    // `std` made a precedence of using `abs` for modulus on `std::complex`
    else if constexpr (requires { clx.abs(); })
      return clx.abs();
    else if constexpr (requires { abs(clx); })
      return abs(clx);
  }
};

}  // namespace detail::modulus_impl

inline namespace cpo {

/**
 * Customization point object: the modulus of a complex scalar
 *
 * Calls the first of `clx.modulus()`, `modulus(clx)`, `clx.abs()` and `abs(clx)` that exists, with the
 * free functions found by ADL, and accepts only a real scalar result. So `std::complex` works through
 * its `abs`, and a type that names the operation `modulus` works too:
 *
 * @code{.cpp}
 * // the length of a vector of complex components, such as a Jones vector in optics
 * template<typename Complex, std::size_t N>
 * auto hermitian_norm(const std::array<Complex, N>& components)
 * {
 *   auto sum = mp_units::modulus(components[0]) * mp_units::modulus(components[0]);
 *   for (std::size_t index = 1; index < N; ++index)
 *     sum += mp_units::modulus(components[index]) * mp_units::modulus(components[index]);
 *   return std::sqrt(sum);
 * }
 * @endcode
 *
 * When the first function that exists returns anything else, the next one isn't tried.
 *
 * @param clx a complex scalar
 * @return the modulus of `clx`, a real scalar
 *
 * @see @ref real for the real part
 * @see @ref imag for the imaginary part
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#customization-point-objects-cpos)
 * in the User's Guide
 */
MP_UNITS_EXPORT inline constexpr ::mp_units::detail::modulus_impl::modulus_t modulus;

}  // namespace cpo

namespace detail {

// The algebra of a complex scalar: it is `Complex` (so `real`/`imag` work) and, on top of the shared
// scalar algebra, supports `modulus` and reconstruction from its parts. Construction from
// `(real, imag)` is what lets users (and the framework's complex paths) build and round-trip a value
// efficiently.
template<typename T>
concept DetectedComplexScalar = Complex<T> && BaseScalar<T> && requires(const T v, const T& ref) {
  requires std::constructible_from<T, decltype(::mp_units::real(ref)), decltype(::mp_units::imag(ref))>;
  ::mp_units::modulus(v);
  requires ScalableWith<T, decltype(::mp_units::modulus(v))>;
};

// A scalar is an order-0 representation of either field. The `tensor_order == 0` gate keeps a type
// that has scalar algebra but also exposes indexing out of the scalar slot, so the order axis
// partitions cleanly (`DetectedVector` / `DetectedTensor` below state their own order).
template<typename T>
concept DetectedScalar = (DetectedRealScalar<T> || DetectedComplexScalar<T>) && tensor_order<T> == 0;

}  // namespace detail


namespace detail {

// The zero a value's sign is read against: the `zero()` of a quantity, which compares by value in
// a unit with a negative magnitude, then the one of `representation_values` for a scalar made from
// an `int`, and `value - value` for any other type. `value - value` is a NaN for an infinity, which
// would pass both predicates below. It can't call `get_zero`, whose header includes this one.
template<typename T>
[[nodiscard]] constexpr T sign_zero(const T& value)
{
  if constexpr (requires {
                  { T::zero() } -> std::convertible_to<T>;
                })
    return T::zero();
  else if constexpr (scalar_values<T>)
    return representation_values<T>::zero();
  else
    return value - value;
}

// A total predicate, for a contract that has to appear on a declaration. A declaration contract
// cannot be wrapped in `if constexpr`, and an unconditional predicate would narrow the set of
// representations a function accepts: `abs` supports a complex `quantity`, and an unguarded
// `!(v < 0)` postcondition on it is a hard error for exactly the types that have no ordering.
// Answering `true` where the comparison cannot be spelled keeps the contract well-formed for every
// `T` and simply says nothing where it cannot speak.
template<typename T>
[[nodiscard]] constexpr bool value_is_non_negative(const T& value)
{
  // `!(v < 0)` and not `v >= 0`: every comparison with a NaN is false, so the positive form reports
  // a NaN as negative, and on a `quantity` it is worse than it looks - `>=` rewrites to
  // `(lhs <=> rhs) >= 0`, and `partial_ordering::unordered >= 0` is false too. `abs` of a NaN is a
  // NaN and has to pass.
  if constexpr (requires {
                  { value < sign_zero(value) } -> std::convertible_to<bool>;
                })
    return !(value < sign_zero(value));
  else
    return true;
}

// The same test for a value that isn't positive: `!(0 < v)`, so that a NaN passes.
template<typename T>
[[nodiscard]] constexpr bool value_is_non_positive(const T& value)
{
  if constexpr (requires {
                  { sign_zero(value) < value } -> std::convertible_to<bool>;
                })
    return !(sign_zero(value) < value);
  else
    return true;
}

}  // namespace detail


/////////////// MAGNITUDE ///////////////

namespace detail::magnitude_impl {

void magnitude() = delete;  // poison pill
void norm() = delete;       // poison pill
void abs() = delete;        // poison pill

struct magnitude_t {
  // Split out only so the body can name the result. The GSL backends have no declaration contract,
  // so `MP_UNITS_POST_COMPAT` has to check a named value; the native backend does not need it, as
  // `MP_UNITS_POST` on `operator()` below is the real contract.
  //
  // The CPO uses the detection predicates. `representable_character<T>` asks `HasMagnitude<T>`,
  // which calls this CPO, so a constraint here that read the character of `T` would be a
  // satisfaction cycle.
  template<typename T>
  [[nodiscard]] static constexpr DetectedScalar auto dispatch(const T& vec)
  {
    if constexpr (requires { vec.magnitude(); })
      return vec.magnitude();
    else if constexpr (requires { magnitude(vec); })
      return magnitude(vec);
    // fallback: linear algebra libraries use norm() for the L2 magnitude;
    // guarded by !DetectedScalar to exclude both real and complex types (std::norm(complex) returns
    // |z|² not |z|)
    else if constexpr (!DetectedScalar<T> && requires { vec.norm(); })
      return vec.norm();
    else if constexpr (!DetectedScalar<T> && requires { norm(vec); })
      return norm(vec);
    // the magnitude of an unsigned value is the value itself, and `std::abs` has no unsigned overload
    else if constexpr (std::unsigned_integral<T> || std::same_as<std::remove_cv_t<T>, uint128_t>)
      return vec;
    // a 128-bit integer is not arithmetic and its `std::abs` call is ambiguous with GCC in a strict
    // mode (-std=c++NN), and with libc++ the call is ambiguous in every mode
    else if constexpr (std::same_as<std::remove_cv_t<T>, int128_t>)
      return vec < T{} ? -vec : vec;
    // allow real types to represent one dimensional vector quantities
    else if constexpr (std::is_arithmetic_v<T>)
#if MP_UNITS_HOSTED || __cpp_lib_freestanding_cstdlib >= 202306L
      return std::abs(vec);
#else
      return vec >= 0 ? vec : -vec;
#endif
    // allow complex scalars to represent one dimensional complex vector quantities: the L2 magnitude
    // of a 1D complex vector is the modulus |z| of its single component
    else if constexpr (DetectedComplexScalar<T>)
      return ::mp_units::modulus(vec);
    else if constexpr (requires { vec.abs(); })
      return vec.abs();
    else if constexpr (requires { abs(vec); })
      return abs(vec);
  }

  // Every branch above reaches code the library does not own: `vec.magnitude()` and an ADL `norm()`
  // are the documented customization points, and GLM arrives through the `magnitude()` overload the
  // integration header wraps around `glm::length()`. A norm is non-negative by definition, nothing
  // in the concept can say so, and a negative one propagates silently into whatever consumes it.
  template<typename T>
  [[nodiscard]] constexpr DetectedScalar auto operator()(const T& vec) const
    requires requires { vec.magnitude(); } || requires { magnitude(vec); } ||
             (!DetectedScalar<T> && (requires { vec.norm(); } || requires { norm(vec); })) ||
             (DetectedRealScalar<T> && (std::is_arithmetic_v<T> || requires { vec.abs(); } ||
                                          requires { abs(vec); } || integral<T>)) ||
             DetectedComplexScalar<T>
    MP_UNITS_POST(r: detail::value_is_non_negative(r))
  {
    const DetectedScalar auto result = dispatch(vec);
    MP_UNITS_POST_COMPAT(detail::value_is_non_negative(result));
    return result;
  }
};

}  // namespace detail::magnitude_impl

inline namespace cpo {

/**
 * Customization point object: the magnitude of a vector or tensor, as a non-negative scalar
 *
 * Calls `vec.magnitude()` or `magnitude(vec)` when the type provides one. Otherwise a vector or
 * tensor uses its `norm()`, as linear algebra libraries name it, a real scalar its absolute
 * value, and a complex scalar its modulus. So a scalar is treated as a one-dimensional vector,
 * and one call covers every representation of a vector quantity:
 *
 * @code{.cpp}
 * #include <mp-units/utility/cartesian_vector.h>
 *
 * double from_vector = mp_units::magnitude(utility::cartesian_vector{3., 4., 0.});  // 5
 * double from_real = mp_units::magnitude(-5.);                                      // 5
 * double from_complex = mp_units::magnitude(std::complex{3., 4.});                  // 5
 * @endcode
 *
 * The CPO tries these in order, with the free functions found by ADL, and uses the first that exists:
 *
 * - `vec.magnitude()`, then `magnitude(vec)`
 * - `vec.norm()`, then `norm(vec)`, for a type that isn't a scalar
 * - the absolute value, for an arithmetic type
 * - `modulus(vec)` for a complex scalar
 * - `vec.abs()`, then `abs(vec)`, for a real scalar
 *
 * `norm()` isn't used for a scalar, because `std::norm` returns the square of the absolute value.
 *
 * Generic code calls it to handle whichever vector type its caller uses, as
 * @ref utility::spherical_vector does when it is built from a Cartesian vector:
 *
 * @code{.cpp}
 * // the unit vector of a direction of travel, for a vector type from any library
 * template<typename Vector>
 * Vector direction(const Vector& travel)
 * {
 *   return travel / mp_units::magnitude(travel);
 * }
 * @endcode
 *
 * The `magnitude()` member function of a vector quantity calls it on the quantity's value.
 *
 * @param vec a vector, a tensor, or a scalar
 * @return the magnitude of `vec`, a non-negative scalar
 *
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types#customization-point-objects-cpos)
 * in the User's Guide
 */
MP_UNITS_EXPORT inline constexpr ::mp_units::detail::magnitude_impl::magnitude_t magnitude;

}  // namespace cpo


/////////////// REPRESENTATION ///////////////

namespace detail {

// treat_as_floating_point (not std::floating_point) is intentional: it is the library's
// extensibility point for user-defined floating-point-like types (e.g. a fixed-size float
// wrapper).  scale_fp() computes the magnitude constant via get_value<long double> and
// then silent_cast<element_t>()s it, so element_t must be explicitly convertible from long double.
// The concept also covers container types whose element type is floating-point (e.g.
// cartesian_vector<double>): treat_as_floating_point<value_type_t<T>> is checked so that
// the FP scaling path is taken even when T itself is not floating-point.
//
// The scaled result need not be `T` itself, nor even weakly-regular: expression-template
// linear algebra libraries (e.g. Eigen, Blaze) return lazy proxy types from `operator*` /
// `operator/` rather than a materialized vector/matrix.  `scale_by_magnitude()` always materializes the
// result via `static_cast<To>` (direct-initialization), so it is sufficient that `T` be
// constructible from the scaled result.
//
// `constructible_from` (rather than the `common_with` used by `Addable` / `ScalableWith`) is
// deliberate: it is the exact precondition of `static_cast<To>` and nothing more. In particular it
// admits explicit-only conversions - e.g. the rational integer path widens `safe_int<int>` to
// `safe_int<int64_t>` and narrows back, which is `constructible_from` but neither `convertible_to`
// nor required to be `common_with`. `Addable` uses `common_with` because its results instead feed
// the `common_type`-based quantity machinery, where a common-reference relationship is what matters.
//
// The leading `std::is_object_v` makes the answer `false` for a reference: `treat_as_floating_point`
// names `value_type_t<T>`, which is constrained to object types, in its initializer, so asking it
// about `T&` is a hard error rather than an unsatisfied constraint.
template<typename T>
concept UsesFloatingPointScaling =
  std::is_object_v<T> && (treat_as_floating_point<T> || treat_as_floating_point<value_type_t<T>>) &&
  requires(long double ld) { static_cast<value_type_t<T>>(ld); } && requires(T value, value_type_t<T> f) {
    requires std::constructible_from<T, decltype(value * f)>;
    requires std::constructible_from<T, decltype(value / f)>;
  };

// detail::integral (not std::integral) is required so that int128_t / uint128_t are
// accepted as element types.  On GCC in strict mode (-std=c++20), std::integral<__int128>
// = false because the standard traits are not specialized for __int128 outside of GNU
// extensions; when __SIZEOF_INT128__ is absent, int128_t / uint128_t are double_width_int<>
// emulations that also do not satisfy std::integral.  detail::integral patches both gaps.
// The scaling engine internals (get_value<element_t>, wider_int_for<element_t>,
// fixed_point<element_t>) are all specialized for int128_t / uint128_t, so the full
// scaling pipeline works correctly once the concept admits those types.
//
// The concept covers both plain arithmetic types (int, long, int128_t) and
// wrappers/containers whose element type is a supported integer (safe_int<int>,
// cartesian_vector<int>): the scaling engine uses the type's own operator* / operator/
// so that wrappers can check for overflow, containers can scale element-wise, etc.
//
// The rational-magnitude path in detail::scale_int multiplies by a factor of type
// wider_int_for<element_t> (e.g. int64_t for signed int16_t, uint64_t for uint16_t) to
// avoid overflowing the intermediate. The concept therefore requires `value * WF` and
// `value / WF` for the wider factor.
//
// As in UsesFloatingPointScaling, the result is materialized via `static_cast<To>`, so we require
// `T` to be constructible from it rather than (implicitly) convertible.  This matters because the
// integer path deliberately produces a *wider* result (e.g. safe_int<int> * int64_t yields
// safe_int<int64_t>) that narrows back to `T` only explicitly.
template<typename T>
concept UsesIntegerScaling = integral<value_type_t<T>> && requires(T value, wider_int_for<value_type_t<T>> wf) {
  requires std::constructible_from<T, decltype(value * wf)>;
  requires std::constructible_from<T, decltype(value / wf)>;
};

// A type that provides its own magnitude-aware operator*(T, UnitMagnitude) customization
// point.  scale_by_magnitude() will prefer this path when available, and the return type may differ
// from the input (e.g. a wrapper with scaled bounds).
template<typename T>
concept UsesUnitMagnitudeAwareScaling = requires(const T& v) { v * mag<1>; };

/**
 * UnitMagnitudeScalable
 *
 * A type is `UnitMagnitudeScalable` if the library's `scale_by_magnitude()` can apply a unit
 * magnitude ratio to it.  The three sub-concepts map to the scaling paths:
 *
 *  - `UsesUnitMagnitudeAwareScaling<T>` — type provides `operator*(T, UnitMagnitude)` (preferred)
 *  - `UsesFloatingPointScaling<T>`  — floating-point type or container thereof
 *  - `UsesIntegerScaling<T>`        — integer type, wrapper, or container thereof
 */
template<typename T>
concept UnitMagnitudeScalable =
  WeaklyRegular<T> && (UsesUnitMagnitudeAwareScaling<T> || UsesFloatingPointScaling<T> || UsesIntegerScaling<T>);

// A type that exposes an L2 magnitude (the `magnitude` CPO) and is scalable by it. This is the
// container algebra a vector or tensor needs on top of being regularly addable; for an order-0
// scalar the analogous contracts live in `RealScalar` / `ComplexScalar`.
//
// A representation stores numbers and the unit lives in the `quantity` wrapping it, so a magnitude
// that is itself a quantity means the type is a container *of quantities*, which is never a valid
// representation (`disable_representation` rejects one outright whenever its element type is
// visible). That check has to come first, and not merely for a better diagnostic: `ScalableWith<T, Q>`
// probes `v * q`, which makes `quantity`'s own `operator*(const Value&, const quantity&)` a candidate,
// and that operator's constraint asks whether the product is a valid representation of the spec - the
// very question being answered here. Evaluating it is a satisfaction cycle rather than a `false`.
// Requirements are checked in lexical order and stop at the first failure, so this guard keeps
// `ScalableWith` from ever being formed for such a type. It stays message-free deliberately, since
// this concept is also a query: `DetectedVector` / `DetectedTensor` classify arbitrary types and
// have to be able to answer "no".
template<typename T>
concept HasMagnitude = requires(const T& v) {
  ::mp_units::magnitude(v);
  requires !is_quantity_abstraction<decltype(::mp_units::magnitude(v))>;
  requires ScalableWith<T, decltype(::mp_units::magnitude(v))>;
};

// The order axis, read off the type: a scalar is also a degenerate vector and tensor, and a vector a
// degenerate tensor (clause 18 of ISO 80000-2:2019). The scalar carries the per-field element algebra;
// an order >= 1 representation adds regular addition and an L2 magnitude (its element contracts are
// then enforced by the container type itself, e.g. `cartesian_vector<utility::Scalar T>`). These
// deliberately omit the representation-validity checks (`disable_representation`,
// `UnitMagnitudeScalable`) so that they can also classify a quantity by its character.
template<typename T>
concept DetectedVector =
  DetectedScalar<T> || (requires { requires tensor_order<T> == 1; } && RegularAddable<T> && HasMagnitude<T>);

template<typename T>
concept DetectedTensor =
  DetectedVector<T> || (requires { requires tensor_order<T> == 2; } && RegularAddable<T> && HasMagnitude<T>);

// The characters a representation can fill, read off the detection concepts above. On the order axis
// a scalar fills every slot, a vector fills vector and tensor, a tensor only tensor. The library
// applies no such degeneracy on the field axis, so a representation names a single field flag (or
// none, for a type whose field is unspecified).
//
// The work is done by a function and the result is held in a variable template, so the mask is
// computed once per type however many axes ask for it. The computation is not a `consteval` lambda
// in the initializer, because Clang 16 rejects the flag operators inside one.
template<typename T>
[[nodiscard]] consteval character_mask compute_representable_character()
{
  character_mask result{order_flags{}, field_flags{}};
  if constexpr (DetectedScalar<T>) result.order = result.order | to_flags(quantity_tensor_order::scalar);
  if constexpr (DetectedVector<T>) result.order = result.order | to_flags(quantity_tensor_order::vector);
  if constexpr (DetectedTensor<T>) result.order = result.order | to_flags(quantity_tensor_order::tensor);
  if constexpr (utility::specified<decltype(numeric_field<T>)>) result.field = to_flags(numeric_field<T>);
  return result;
}

template<typename T>
constexpr character_mask representable_character = compute_representable_character<T>();

// A value alone would make a diagnostic say only that it is `false`. So each value that can be
// `false` in a user's diagnostic is followed by its detection concept as one more atom, evaluated
// only when the value is `false`, under which the compiler prints the real cause. The detection
// concept is the type-constraint of a compound requirement over `std::type_identity<T>`, which works
// for any `T`, so the whole requires-expression is one atom for subsumption. A nested requirement
// (`requires { requires DetectedTensor<T>; }`) would do as well for subsumption, but with it clang 23
// printed the same cause several times in a diagnostic on these concepts.
template<typename Identity>
concept ExplainTensor = DetectedTensor<typename Identity::type>;

template<typename Identity>
concept ExplainVector = DetectedVector<typename Identity::type>;

template<typename Identity>
concept ExplainScalar = DetectedScalar<typename Identity::type>;

// The order axis as a refinement chain over the slots of `representable_character`. A `Scalar`
// subsumes a `Vector`, which subsumes a `Tensor`, so an overload for the lowest order a type fills is
// preferred. Each link is one slot value or'd with one explanation atom, so the normal form has a few
// atoms and is cheap to rank. On the nested disjunctions of the detection concepts, clang 21 took more
// than 25 minutes to rank three overloads (llvm/llvm-project#248700).
template<typename T>
concept Tensor = detail::admits(detail::representable_character<T>.order, quantity_tensor_order::tensor) || requires {
  { std::type_identity<T>{} } -> ExplainTensor;
};

template<typename T>
concept Vector =
  Tensor<T> && (detail::admits(detail::representable_character<T>.order, quantity_tensor_order::vector) || requires {
    { std::type_identity<T>{} } -> ExplainVector;
  });

template<typename T>
concept Scalar =
  Vector<T> && (detail::admits(detail::representable_character<T>.order, quantity_tensor_order::scalar) || requires {
    { std::type_identity<T>{} } -> ExplainScalar;
  });

// A real scalar is a `Scalar` whose field is real. The scalar slot already holds the algebra of
// `DetectedRealScalar` for a real field, the total order included, so the field atom is all that is
// left to ask, and a `RealScalar` subsumes a `Scalar`. `Real` comes first so that a complex type never
// asks for its own character here.
template<typename T>
concept RealScalar = Real<T> && Scalar<T>;

// Likewise for a complex field and `DetectedComplexScalar`.
template<typename T>
concept ComplexScalar = Complex<T> && Scalar<T>;

// A representation is a cv-unqualified object type. A `const` one cannot be assigned, a `volatile` one
// would put every arithmetic operation of the quantity on a volatile object, where C++20 deprecates
// `+=`, `++` and `--`, and a reference would make the quantity a view of a value stored elsewhere. A
// hardware register is read into a plain value, and that value is converted. The partial
// specializations of `representation_enabled` reject those types without instantiating
// `disable_representation`, which is ill-formed for a reference.
template<typename T>
constexpr bool representation_enabled = !disable_representation<T>;
template<typename T>
constexpr bool representation_enabled<const T> = false;
template<typename T>
constexpr bool representation_enabled<volatile T> = false;
template<typename T>
constexpr bool representation_enabled<const volatile T> = false;
template<typename T>
constexpr bool representation_enabled<T&> = false;
template<typename T>
constexpr bool representation_enabled<T&&> = false;

// A representation is a character that is also valid `quantity` storage: it is not opted out of
// being a representation (`disable_representation`) and the library can scale it by a unit magnitude.
// The order axis is rank-ordered through the character concepts above, so a lower-order
// representation fills a higher-order slot, and every representation fills at least the tensor slot.
//
// The validity guards lead the conjunction deliberately. The detection concepts carry no
// validity guard (so that in V3 they can also classify a *quantity* by its character), so for a
// `quantity` argument they would instantiate the quantity's own `operator+` / `operator==` whose
// constraints recurse back into `RepresentationOf` - a satisfaction cycle. `disable_representation`
// is `true` for a quantity, so the leading guard rejects it before any character (and thus any
// operator) is evaluated.
//
// It takes the type as `Identity::type`, a `std::type_identity`, because it is the explanation of
// `SomeRepresentation` below, in the compound requirement described above the character concepts.
// The guards and the body of `DetectedTensor` are spelled out rather than named, so that a
// diagnostic under `RepresentationOf` is no deeper than the cause needs.
template<typename Identity>
concept ExplainRepresentation =
  representation_enabled<typename Identity::type> && UnitMagnitudeScalable<typename Identity::type> &&
  (DetectedVector<typename Identity::type> || (requires {
     requires tensor_order<typename Identity::type> == 2;
   } && RegularAddable<typename Identity::type> && HasMagnitude<typename Identity::type>));

// `is_representation` holds validity as one value per type. The detection tree is evaluated once,
// for the value, and each constraint that names `SomeRepresentation` then checks one atom. As with the
// character concepts, the detection concept follows as one atom, evaluated only when the value is
// `false`, to print the cause.
//
// The value reads the same predicate on `T` itself, so that a valid type does not instantiate
// `std::type_identity<T>`. It has to be a concept and not a `&&` of concept-ids in the initializer:
// every concept-id there is checked, and for a quantity `DetectedTensor` would then instantiate the
// quantity's own operators, which the leading `representation_enabled` exists to prevent.
template<typename T>
concept ValidRepresentation = representation_enabled<T> && UnitMagnitudeScalable<T> && DetectedTensor<T>;

template<typename T>
constexpr bool is_representation = ValidRepresentation<T>;

// The constraint is kept on one line, so that GCC quotes it whole in a diagnostic.
// clang-format off
template<typename T>
concept SomeRepresentation =
  is_representation<T> || requires { { std::type_identity<T>{} } -> ExplainRepresentation; };
// clang-format on

// Each `XxxRepresentation` is a valid representation filling the slot of its order. They refine one
// another as the character concepts do, so an overload for `ScalarRepresentation` is preferred over
// one for `VectorRepresentation`, and that over one for `TensorRepresentation`. The character comes
// second, so that an invalid type, a quantity among them, never asks for its character.
template<typename T>
concept TensorRepresentation = SomeRepresentation<T> && Tensor<T>;

template<typename T>
concept VectorRepresentation = SomeRepresentation<T> && Vector<T>;

template<typename T>
concept ScalarRepresentation = SomeRepresentation<T> && Scalar<T>;

// What a `RepresentationOf` argument may be: a quantity specification or a character value.
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
template<auto V>
concept CharacterConstraint = QuantitySpec<MP_UNITS_NTTP_HACK(decltype(V))> || CharacterValue<V>;

// A representation has no quantity tree, so a specification stands only for the character it admits.
// A quantity kind admits every character, so it needs no special case.
template<auto V>
  requires CharacterConstraint<V>
[[nodiscard]] consteval character_mask character_constraint()
{
  if constexpr (QuantitySpec<MP_UNITS_NTTP_HACK(decltype(V))>)
    return V._character_;
  else
    return axis_mask<V>();
}
// The character of the representation is admitted by the constraint when the slots the representation
// can fill meet the orders the constraint admits, and likewise for the field. Named so that a vector
// representation given to a scalar quantity is reported in these terms.
template<typename T, auto V>
concept CharacterAdmitted =
  detail::overlaps(detail::representable_character<T>.order, detail::character_constraint<V>().order) &&
  detail::overlaps(detail::representable_character<T>.field, detail::character_constraint<V>().field);
MP_UNITS_DIAGNOSTIC_POP

}  // namespace detail

// `detail::representation_enabled<T>` comes first on its own, although `SomeRepresentation` asks it
// again. It rejects a reference, a cv-qualified type and an opted-out type in one atom, because the
// compiler evaluates every atom as a separate constant expression for each new `T`, and a second atom
// here means about 2% more constant evaluations in a translation unit that uses many units.
// A quantity or a point meets every `Value` parameter of an operator, and the one atom is what a
// diagnostic then shows for it, instead of the detection concepts that explain a `false`
// `SomeRepresentation`.
// `SomeRepresentation<T>` follows, so that a non-representation never reaches the character machinery,
// and the `CharacterConstraint<V>` guard, so a non-character fails early. The character match sits
// inside a requires-expression so that it is one atom whose operands are substituted only when the
// guards hold. Written as plain atoms, their mapping would be substituted whenever the concept is
// checked, and that instantiates `representable_character<T>` for every `T` that reaches a
// `RepresentationOf` constraint. Computing it means evaluating the detection concepts on `T`.
/**
 * A concept matching the types that can store the numerical value of a given quantity
 *
 * Satisfied by a representation type whose character the quantity specification or character
 * `V` admits. The field has to match exactly, and a lower order may stand in for a higher one:
 * `double` represents both _speed_ and _velocity_, while `std::complex<double>` represents
 * neither.
 *
 * @code{.cpp}
 * // a weather record whose fields all use the numeric type the station reports in
 * template<RepresentationOf<quantity_field::real> Rep>
 * struct weather_record {
 *   quantity<isq::thermodynamic_temperature[K], Rep> temperature;
 *   quantity<isq::pressure[Pa], Rep> pressure;
 *   quantity<isq::speed[m / s], Rep> wind_speed;
 * };
 *
 * weather_record<float> compact;
 * weather_record<double> precise;
 * // weather_record<std::complex<double>> bad;  // ❌ the fields are real quantities
 * @endcode
 *
 * @tparam T the type being checked
 * @tparam V a character that `T` admits, or a quantity specification whose character `T` admits
 *
 * @see [Concepts](docs:users_guide/advanced_topics/concepts#RepresentationOf) in the User's Guide
 * @see [Representation Types](docs:users_guide/advanced_topics/representation_types) for the requirements and
 * customization points
 */
MP_UNITS_EXPORT template<typename T, auto V>
concept RepresentationOf = detail::representation_enabled<T> && detail::SomeRepresentation<T> &&
                           detail::CharacterConstraint<V> && requires { requires detail::CharacterAdmitted<T, V>; };

}  // namespace mp_units
