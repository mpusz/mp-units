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

#include <mp-units/bits/config.h>
#include <mp-units/bits/requires_hosted.h>
//
#include <mp-units/bits/module_macros.h>
#include <mp-units/ext/contracts.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/customization_points.h>
#include <mp-units/framework/representation_concepts.h>
#include <mp-units/framework/value_cast.h>  // implicitly_scalable (+ `one` via unit.h)
#include <mp-units/utility/representation.h>
#if MP_UNITS_HOSTED
#include <mp-units/ext/format.h>
#endif
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cmath>
#include <cstddef>
#include <tuple>
#include <type_traits>
#include <utility>
#if MP_UNITS_HOSTED
#include <iosfwd>
#endif
#endif
#endif

namespace mp_units::utility {

MP_UNITS_EXPORT template<Scalar T, std::size_t N>
  requires(N == 2 || N == 3)
class cartesian_vector;

namespace detail {

// Complex conjugate of a scalar element, derived from the `real`/`imag` CPOs. For a real scalar
// this is the identity, so the generic vector/tensor code can use one Hermitian formula for both
// real and complex representations without a partial specialization.
template<typename T>
[[nodiscard]] constexpr T conjugate(const T& v)
{
  if constexpr (ComplexScalar<T>)
    return T(::mp_units::real(v), -::mp_units::imag(v));
  else
    return v;
}

// A scalar element conversion `From` -> `To` is implicit only when it is also non-truncating. That
// decision is deferred to `implicitly_scalable` - the very customization point a quantity's rep
// conversion uses - so a user who specializes it gets consistent behavior here rather than a
// hardcoded copy of its default. Identical (`one`) units degenerate it to the rep-only decision (a
// bare vector has no unit scaling). `std::convertible_to` is retained because an element type need
// not be fundamental and may define its own implicit-conversion rules.
template<typename From, typename To>
concept ImplicitlyConvertibleScalar =
  std::convertible_to<From, To> && implicitly_scalable<one, std::remove_cvref_t<From>, one, To>;

// Build a `cartesian_vector` by evaluating `f(i)` for each i in [0, N); the element type and the
// dimension N are deduced from the produced components via the deduction guide.
template<typename F, std::size_t... Is>
// NOLINTNEXTLINE(cppcoreguidelines-missing-std-forward)
[[nodiscard]] constexpr auto cartesian_vector_from(std::index_sequence<Is...>, F&& f)
{
  return cartesian_vector{f(Is)...};
}

struct cartesian_vector_iface {
  template<typename T, std::size_t N, typename U>
    requires requires(const T& t, const U& u) { t + u; }
  [[nodiscard]] friend constexpr auto operator+(const cartesian_vector<T, N>& lhs, const cartesian_vector<U, N>& rhs)
  {
    return ::mp_units::utility::detail::cartesian_vector_from(std::make_index_sequence<N>{},
                                                              [&](std::size_t i) { return lhs[i] + rhs[i]; });
  }

  template<typename T, std::size_t N, typename U>
    requires requires(const T& t, const U& u) { t - u; }
  [[nodiscard]] friend constexpr auto operator-(const cartesian_vector<T, N>& lhs, const cartesian_vector<U, N>& rhs)
  {
    return ::mp_units::utility::detail::cartesian_vector_from(std::make_index_sequence<N>{},
                                                              [&](std::size_t i) { return lhs[i] - rhs[i]; });
  }

  // A `Reference` (unit) or `Quantity` right-hand operand is deliberately excluded from these
  // element-wise scaling operators so they do not compete with the framework's `Rep * Reference` /
  // `quantity * Value` operators. Multiplying a plain-number vector by a unit or a scalar quantity must
  // yield a *vector quantity* (`quantity<unit, cartesian_vector>`), not a *vector of quantities*
  // (`cartesian_vector<quantity>`); without this guard the result depended on the vector's value
  // category and `quantity * vector` was ambiguous. Same discipline `quantity`'s own scalar operators
  // use.
  template<typename T, std::size_t N, typename U>
    requires(!Reference<U>) && (!Quantity<U>) && requires(const T& t, const U& u) { t * u; }
  [[nodiscard]] friend constexpr auto operator*(const cartesian_vector<T, N>& lhs, const U& rhs)
  {
    return ::mp_units::utility::detail::cartesian_vector_from(std::make_index_sequence<N>{},
                                                              [&](std::size_t i) { return lhs[i] * rhs; });
  }

  template<typename T, std::size_t N, typename U>
    requires(!Reference<T>) && (!Quantity<T>) && requires(const T& t, const U& u) { t * u; }
  [[nodiscard]] friend constexpr auto operator*(const T& lhs, const cartesian_vector<U, N>& rhs)
  {
    return rhs * lhs;
  }

  template<typename T, std::size_t N, typename U>
    requires(!Reference<U>) && (!Quantity<U>) && requires(const T& t, const U& u) { t / u; }
  [[nodiscard]] friend constexpr auto operator/(const cartesian_vector<T, N>& lhs, const U& rhs)
  {
    return ::mp_units::utility::detail::cartesian_vector_from(std::make_index_sequence<N>{},
                                                              [&](std::size_t i) { return lhs[i] / rhs; });
  }

  template<typename T, std::size_t N, std::equality_comparable_with<T> U>
  [[nodiscard]] friend constexpr bool operator==(const cartesian_vector<T, N>& lhs, const cartesian_vector<U, N>& rhs)
  {
    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
      return (... && (lhs[Is] == rhs[Is]));
    }(std::make_index_sequence<N>{});
  }

  /**
   * Computes the scalar (dot) product of two vectors
   *
   * Vector quantities have no such function. Call it on their numerical values and multiply what it
   * returns by the reference of the result, here `isq::work[J]`:
   *
   * @code{.cpp}
   * // snippet-template: utility
   * quantity force = isq::force(utility::cartesian_vector{30., 40., 0.} * N);
   * quantity displacement = isq::displacement(utility::cartesian_vector{2., 0., 0.} * m);
   * quantity work =
   *   scalar_product(force.numerical_value_in(N), displacement.numerical_value_in(m)) * isq::work[J];  // 60 J
   * @endcode
   *
   * For complex coordinates, the coordinates of `lhs` are conjugated, which makes the product of a
   * vector with itself the square of its length.
   *
   * @param lhs the first factor
   * @param rhs the second factor
   * @return The sum of the products of the corresponding coordinates, with the coordinates of
   *         `lhs` conjugated
   *
   * @see @ref vector_product for the vector (cross) product
   * @see @ref tensor_product for the tensor (dyadic) product
   */
  template<typename T, std::size_t N, typename U>
    requires requires(const T& t, const U& u, decltype(t * u) v) {
      t * u;
      v + v;
    }
  [[nodiscard]] friend constexpr auto scalar_product(const cartesian_vector<T, N>& lhs,
                                                     const cartesian_vector<U, N>& rhs)
  {
    // Hermitian (sesquilinear) for complex elements, conjugating the first argument (physics
    // convention). `conjugate` is the identity for real elements, so this is the ordinary dot
    // product there and reduces to a real result.
    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
      return (... + (::mp_units::utility::detail::conjugate(lhs[Is]) * rhs[Is]));
    }(std::make_index_sequence<N>{});
  }

  /**
   * Computes the vector (cross) product of two 3D vectors
   *
   * Vector quantities have no such function. Call it on their numerical values and multiply what it
   * returns by the reference of the result, here `isq::moment_of_force[N * m]`:
   *
   * @code{.cpp}
   * // snippet-template: utility
   * quantity lever_arm = isq::position_vector(utility::cartesian_vector{0.5, 0., 0.} * m);
   * quantity force = isq::force(utility::cartesian_vector{0., 20., 0.} * N);
   * quantity moment = vector_product(lever_arm.numerical_value_in(m), force.numerical_value_in(N)) *
   *                   isq::moment_of_force[N * m];  // [0, 0, 10] m N
   * @endcode
   *
   * @param lhs the first factor
   * @param rhs the second factor
   * @return The vector perpendicular to both factors, `lhs × rhs`
   *
   * @see @ref scalar_product for the scalar (dot) product
   * @see @ref embed for taking a 2D vector into 3D space first
   */
  // The cross product yields an (axial) vector only in three dimensions (ISO 80000-2:2019, 2-18.11).
  template<typename T, std::size_t N, typename U>
    requires(N == 3) && requires(const T& t, const U& u, decltype(t * u) v) {
      t * u;
      v - v;
    }
  [[nodiscard]] friend constexpr auto vector_product(const cartesian_vector<T, N>& lhs,
                                                     const cartesian_vector<U, N>& rhs)
  {
    return ::mp_units::utility::cartesian_vector{lhs[1] * rhs[2] - lhs[2] * rhs[1], lhs[2] * rhs[0] - lhs[0] * rhs[2],
                                                 lhs[0] * rhs[1] - lhs[1] * rhs[0]};
  }

  /**
   * Computes the cross product of two 2D vectors as a scalar
   *
   * The result is the z coordinate of the cross product of the two vectors taken into 3D space,
   * whose other two coordinates are zero. For a lever arm and a force in a plane, it is the
   * torque about the axis perpendicular to that plane:
   *
   * @code{.cpp}
   * // snippet-template: utility
   * quantity lever_arm = isq::position_vector(utility::cartesian_vector{0.5, 0.} * m);
   * quantity force = isq::force(utility::cartesian_vector{0., 20.} * N);
   * quantity torque =
   *   vector_product(lever_arm.numerical_value_in(m), force.numerical_value_in(N)) * isq::torque[N * m];  // 10 m N
   * @endcode
   *
   * @param lhs the first factor
   * @param rhs the second factor
   * @return `lhs[0] * rhs[1] - lhs[1] * rhs[0]`, positive when `rhs` points counterclockwise of `lhs`
   *
   * @see @ref scalar_product for the scalar (dot) product
   */
  // In two dimensions the cross product degenerates to the perp-dot product: the (pseudo)scalar
  // z-component of the cross of the vectors embedded in 3D space (the signed parallelogram area).
  template<typename T, std::size_t N, typename U>
    requires(N == 2) && requires(const T& t, const U& u, decltype(t * u) v) {
      t * u;
      v - v;
    }
  [[nodiscard]] friend constexpr auto vector_product(const cartesian_vector<T, N>& lhs,
                                                     const cartesian_vector<U, N>& rhs)
  {
    return lhs[0] * rhs[1] - lhs[1] * rhs[0];
  }

  // Explicit conversions between dimensions (no implicit cross-dimension conversion). `embed` is the
  // canonical inclusion of the plane into space, zero-filling the new coordinate; `project` is the
  // canonical projection onto the plane, dropping the last coordinate. The zero is the additive
  // identity derived from a component (`x - x`), so no value-initialization of `T` is required.

  /**
   * Returns a 3D vector with the coordinates of a 2D one and a zero z coordinate
   *
   * There is no implicit conversion from a 2D vector to a 3D one. Use this function, for example,
   * to take a velocity in the plane into a cross product with a magnetic field along
   * the z axis:
   *
   * @code{.cpp}
   * // snippet-template: utility
   * utility::cartesian_vector velocity{3., 4.};                                           // m/s
   * utility::cartesian_vector field{0., 0., 2.};                                          // T
   * utility::cartesian_vector force_per_charge = vector_product(embed(velocity), field);  // [8, -6, 0] N/C
   * @endcode
   *
   * @param v the vector in the plane
   *
   * @see @ref project for the opposite step
   */
  template<typename T>
  [[nodiscard]] friend constexpr ::mp_units::utility::cartesian_vector<T, 3> embed(const cartesian_vector<T, 2>& v)
  {
    return ::mp_units::utility::cartesian_vector<T, 3>{v[0], v[1], v[0] - v[0]};
  }

  /**
   * Returns the x and y coordinates of a 3D vector as a 2D vector
   *
   * The z coordinate is dropped. There is no implicit conversion from a 3D vector to a 2D one:
   *
   * @code{.cpp}
   * // snippet-template: utility
   * utility::cartesian_vector position{120., 50., 30.};    // east, north and up, in m
   * utility::cartesian_vector on_map = project(position);  // [120, 50]
   * @endcode
   *
   * @param v the vector in space
   *
   * @see @ref embed for the opposite step
   */
  template<typename T>
  [[nodiscard]] friend constexpr ::mp_units::utility::cartesian_vector<T, 2> project(const cartesian_vector<T, 3>& v)
  {
    return ::mp_units::utility::cartesian_vector<T, 2>{v[0], v[1]};
  }
};

}  // namespace detail

MP_UNITS_EXPORT template<Scalar T = double, std::size_t N = 3>
  requires(N == 2 || N == 3)
class cartesian_vector : public detail::cartesian_vector_iface {
public:
  // public members required to satisfy structural type requirements :-(
  T _coordinates_[N];
  using value_type = T;

  // The dimension N - the per-axis count (`std::extent`-style: count in one direction), which for a
  // vector also equals its number of coordinates. Queryable at compile time and, like
  // `basic_fixed_string::size`, usable both as `v.extent` and `v.extent()`.
  static constexpr std::integral_constant<std::size_t, N> extent{};

  template<typename... Args>
    requires(sizeof...(Args) <= N) && (... && std::constructible_from<T, Args>)
  [[nodiscard]] constexpr explicit(!(... && detail::ImplicitlyConvertibleScalar<Args, T>))
    cartesian_vector(Args&&... args) :
      _coordinates_{static_cast<T>(std::forward<Args>(args))...}
  {
  }

private:
  // Element-wise conversion from another vector of the same dimension. Delegating through an index
  // sequence lets us build `_coordinates_` in the member initializer list (real initialization, not
  // default-construct-then-assign), so `T` need not be default-constructible. Indexing the public
  // `_coordinates_` member directly (rather than `operator[]`, which always yields an lvalue)
  // forwards the value category, so one helper serves both the copy and the move constructor.
  template<typename V, std::size_t... Is>
  constexpr cartesian_vector(std::index_sequence<Is...>, V&& other) :
      // NOLINTNEXTLINE(bugprone-use-after-move)
      _coordinates_{static_cast<T>(std::forward<V>(other)._coordinates_[Is])...}
  {
  }

public:
  template<typename U>
    requires std::constructible_from<T, U>
  [[nodiscard]] constexpr explicit(!detail::ImplicitlyConvertibleScalar<U, T>)
    cartesian_vector(const cartesian_vector<U, N>& other) :
      cartesian_vector(std::make_index_sequence<N>{}, other)
  {
  }

  template<typename U>
    requires std::constructible_from<T, U>
  [[nodiscard]] constexpr explicit(!detail::ImplicitlyConvertibleScalar<U, T>)
    cartesian_vector(cartesian_vector<U, N>&& other) :
      cartesian_vector(std::make_index_sequence<N>{}, std::move(other))
  {
  }

  template<typename U>
    requires detail::ImplicitlyConvertibleScalar<U, T>
  constexpr cartesian_vector& operator=(const cartesian_vector<U, N>& other)
  {
    for (std::size_t i = 0; i < N; ++i) _coordinates_[i] = other[i];
    return *this;
  }

  template<typename U>
    requires detail::ImplicitlyConvertibleScalar<U, T>
  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  constexpr cartesian_vector& operator=(cartesian_vector<U, N>&& other)
  {
    for (std::size_t i = 0; i < N; ++i) _coordinates_[i] = std::move(other[i]);
    return *this;
  }

  [[nodiscard]] constexpr auto magnitude() const
    requires requires(T t) {
      requires(
                requires { hypot(t, t, t); } || requires { std::hypot(t, t, t); }) ||
                requires { ::mp_units::modulus(t); };
    }
  {
    if constexpr (ComplexScalar<T>) {
      // Hermitian norm sqrt(sum |zᵢ|²); the real branch keeps hypot for its overflow behavior
      using std::sqrt;
      return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
        return sqrt((... + (::mp_units::modulus(_coordinates_[Is]) * ::mp_units::modulus(_coordinates_[Is]))));
      }(std::make_index_sequence<N>{});
    } else {
      using std::hypot;
      if constexpr (N == 2)
        return hypot(_coordinates_[0], _coordinates_[1]);
      else
        return hypot(_coordinates_[0], _coordinates_[1], _coordinates_[2]);
    }
  }

  [[nodiscard]] constexpr auto norm() const
    requires requires(const cartesian_vector& v) { v.magnitude(); }
  {
    return magnitude();
  }

  // A zero vector has no direction, and dividing by its norm manufactures a NaN in every component
  // out of entirely finite input. That is not a NaN propagating, it is one being created, and it
  // spreads into whatever consumes the result with nothing pointing back here.
  [[nodiscard]] constexpr cartesian_vector unit() const
    requires treat_as_floating_point<T>
  MP_UNITS_PRE(norm() != T{})
  {
    MP_UNITS_EXPECTS(norm() != T{});
    return *this / norm();
  }

  // Bounds-checked the same way as `basic_fixed_string::operator[]`. The parameter is unsigned, so
  // a negative index does not read just before the array, it wraps to an enormous offset.
  [[nodiscard]] constexpr T& operator[](std::size_t index) MP_UNITS_PRE(index < N)
  {
    MP_UNITS_EXPECTS(index < N);
    return _coordinates_[index];
  }
  [[nodiscard]] constexpr const T& operator[](std::size_t index) const MP_UNITS_PRE(index < N)
  {
    MP_UNITS_EXPECTS(index < N);
    return _coordinates_[index];
  }

  // Component-wise real and imaginary parts, present only for complex elements. Their existence is
  // what marks this type as a complex (rather than real) representation through the `real`/`imag`
  // customization points.
  [[nodiscard]] constexpr auto real() const
    requires ComplexScalar<T>
  {
    return detail::cartesian_vector_from(std::make_index_sequence<N>{},
                                         [&](std::size_t i) { return ::mp_units::real(_coordinates_[i]); });
  }

  [[nodiscard]] constexpr auto imag() const
    requires ComplexScalar<T>
  {
    return detail::cartesian_vector_from(std::make_index_sequence<N>{},
                                         [&](std::size_t i) { return ::mp_units::imag(_coordinates_[i]); });
  }

  // tuple-like element access (enables structured bindings and vector quantity decomposition)

  /**
   * Returns a reference to the coordinate of a vector at a compile-time index
   *
   * Together with `std::tuple_size` and `std::tuple_element`, the `get` overloads make the vector
   * tuple-like. A structured binding calls them, and so does @ref mp_units::get, which splits a
   * vector quantity into its components.
   *
   * @code{.cpp}
   * // snippet-template: utility
   * utility::cartesian_vector wind{3., -4., 0.5};  // east, north and up, in m/s
   * auto [east, north, vertical] = wind;           // 3, -4, 0.5
   * get<2>(wind) = 0.;                             // [3, -4, 0], the horizontal wind only
   * @endcode
   *
   * @param v the vector
   *
   * @tparam Idx the index of the coordinate, `0` for x
   */
  template<std::size_t Idx>
  [[nodiscard]] friend constexpr T& get(cartesian_vector& v) noexcept
  {
    return v._coordinates_[Idx];
  }

  /**
   * Returns a reference to the coordinate of a constant vector at a compile-time index
   *
   * @param v the vector
   *
   * @tparam Idx the index of the coordinate, `0` for x
   */
  template<std::size_t Idx>
  [[nodiscard]] friend constexpr const T& get(const cartesian_vector& v) noexcept
  {
    return v._coordinates_[Idx];
  }

  /**
   * Returns an rvalue reference to the coordinate of an expiring vector at a compile-time index
   *
   * @param v the vector
   *
   * @tparam Idx the index of the coordinate, `0` for x
   */
  template<std::size_t Idx>
  // NOLINTNEXTLINE(cppcoreguidelines-rvalue-reference-param-not-moved)
  [[nodiscard]] friend constexpr T&& get(cartesian_vector&& v) noexcept
  {
    return std::move(v._coordinates_[Idx]);
  }

  /**
   * Returns a constant rvalue reference to the coordinate of an expiring constant vector at a
   * compile-time index
   *
   * @param v the vector
   *
   * @tparam Idx the index of the coordinate, `0` for x
   */
  template<std::size_t Idx>
  [[nodiscard]] friend constexpr const T&& get(const cartesian_vector&& v) noexcept
  {
    return std::move(v._coordinates_[Idx]);
  }

  [[nodiscard]] constexpr cartesian_vector operator+() const { return *this; }
  [[nodiscard]] constexpr cartesian_vector operator-() const
  {
    return detail::cartesian_vector_from(std::make_index_sequence<N>{},
                                         [&](std::size_t i) { return -_coordinates_[i]; });
  }

  template<typename U>
    requires requires(T& t, const U& u) {
      { t += u } -> std::same_as<T&>;
    }
  constexpr cartesian_vector& operator+=(const cartesian_vector<U, N>& other)
  {
    for (std::size_t i = 0; i < N; ++i) _coordinates_[i] += other[i];
    return *this;
  }

  template<typename U>
    requires requires(T& t, const U& u) {
      { t -= u } -> std::same_as<T&>;
    }
  constexpr cartesian_vector& operator-=(const cartesian_vector<U, N>& other)
  {
    for (std::size_t i = 0; i < N; ++i) _coordinates_[i] -= other[i];
    return *this;
  }

  template<typename U>
    requires requires(T& t, const U& u) {
      { t *= u } -> std::same_as<T&>;
    }
  constexpr cartesian_vector& operator*=(const U& value)
  {
    for (std::size_t i = 0; i < N; ++i) _coordinates_[i] *= value;
    return *this;
  }

  template<typename U>
    requires requires(T& t, const U& u) {
      { t /= u } -> std::same_as<T&>;
    }
  constexpr cartesian_vector& operator/=(const U& value)
  {
    for (std::size_t i = 0; i < N; ++i) _coordinates_[i] /= value;
    return *this;
  }

  /**
   * Returns the Euclidean length of a vector
   *
   * It is the square root of the sum of the squared coordinates, or of their squared moduli for
   * complex ones:
   *
   * @code{.cpp}
   * // snippet-template: utility
   * utility::cartesian_vector velocity{3., 4., 0.};  // m/s
   * double speed = norm(velocity);                   // 5
   * @endcode
   *
   * @param vec the vector
   *
   * @see @ref magnitude for the same value under the library's name
   */
  [[nodiscard]] friend constexpr auto norm(const cartesian_vector& vec)
    requires requires { vec.norm(); }
  {
    return vec.norm();
  }

  /**
   * Returns the Euclidean length of a vector
   *
   * It is the square root of the sum of the squared coordinates, or of their squared moduli for
   * complex ones:
   *
   * @code{.cpp}
   * // snippet-template: utility
   * utility::cartesian_vector velocity{3., 4., 0.};  // m/s
   * double speed = magnitude(velocity);              // 5
   * @endcode
   *
   * @param vec the vector
   *
   * @see @ref norm for the same value under the name linear algebra libraries use
   * @see @ref unit_vector for the direction of the vector
   */
  [[nodiscard]] friend constexpr auto magnitude(const cartesian_vector& vec)
    requires requires { vec.norm(); }
  {
    return vec.norm();
  }

  /**
   * Returns the vector of length one in the direction of a vector
   *
   * Only a vector with floating-point coordinates is accepted, and its length must not be zero.
   *
   * @code{.cpp}
   * // snippet-template: utility
   * utility::cartesian_vector displacement{3., 4., 0.};               // m
   * utility::cartesian_vector direction = unit_vector(displacement);  // [0.6, 0.8, 0]
   * @endcode
   *
   * @param vec the vector to normalize
   *
   * @see @ref magnitude for the length of the vector
   */
  [[nodiscard]] friend constexpr cartesian_vector unit_vector(const cartesian_vector& vec)
    requires treat_as_floating_point<T>
  {
    return vec.unit();
  }

#if MP_UNITS_HOSTED
  friend constexpr std::ostream& operator<<(std::ostream& os, const cartesian_vector& vec)
  {
    os << '[';
    for (std::size_t i = 0; i < N; ++i) os << (i == 0 ? "" : ", ") << vec[i];
    return os << ']';
  }
#endif
};

template<typename Arg, typename... Args>
  requires requires { typename std::common_type_t<Arg, Args...>; }
cartesian_vector(Arg, Args...) -> cartesian_vector<std::common_type_t<Arg, Args...>, 1 + sizeof...(Args)>;

}  // namespace mp_units::utility

namespace mp_units {

// Transition compatibility shim: `cartesian_vector` now lives in `mp_units::utility`; deprecated to
// steer users to the new location, to be removed in a future release.
/**
 * The former location of @ref utility::cartesian_vector
 */
MP_UNITS_EXPORT template<typename T = double, std::size_t N = 3>
using cartesian_vector [[deprecated("moved to mp_units::utility::cartesian_vector")]] = utility::cartesian_vector<T, N>;

}  // namespace mp_units

// The zero vector, which a quantity of it and `zero` compare against. Each element is the zero of
// the element type, which a value-initialized element isn't for every type.
template<typename T, std::size_t N>
  requires requires { mp_units::representation_values<T>::zero(); }
struct mp_units::representation_values<mp_units::utility::cartesian_vector<T, N>> {
  [[nodiscard]] static constexpr mp_units::utility::cartesian_vector<T, N> zero()
  {
    return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
      return mp_units::utility::cartesian_vector<T, N>{((void)Is, mp_units::representation_values<T>::zero())...};
    }(std::make_index_sequence<N>{});
  }
};

template<typename T, std::size_t N, typename U>
  requires requires { typename std::common_type_t<T, U>; }
struct std::common_type<mp_units::utility::cartesian_vector<T, N>, mp_units::utility::cartesian_vector<U, N>> {
  using type = mp_units::utility::cartesian_vector<std::common_type_t<T, U>, N>;
};

template<typename T, std::size_t N>
struct std::tuple_size<mp_units::utility::cartesian_vector<T, N>> : std::integral_constant<std::size_t, N> {};

template<std::size_t Idx, typename T, std::size_t N>
struct std::tuple_element<Idx, mp_units::utility::cartesian_vector<T, N>> {
  using type = T;
};

#if MP_UNITS_HOSTED
template<typename T, std::size_t N, typename Char>
struct MP_UNITS_STD_FMT::formatter<mp_units::utility::cartesian_vector<T, N>, Char> {
  // The format spec is the spec of the element type: it is parsed by the element formatter and
  // applied to every element on its own, while the brackets and the ", " separators stay fixed.
  MP_UNITS_STD_FMT::formatter<T, Char> element_formatter_{};

  template<typename ParseContext>
  constexpr auto parse(ParseContext& ctx)
  {
    return element_formatter_.parse(ctx);
  }

  template<typename FormatContext>
  auto format(const mp_units::utility::cartesian_vector<T, N>& vec, FormatContext& ctx) const
  {
    auto out = format_to(ctx.out(), "[");
    for (std::size_t i = 0; i < N; ++i) {
      if (i != 0) out = format_to(out, ", ");
      // the element formatter writes at `ctx.out()`, so advance the context past what
      // `format_to` wrote above before asking it to format the next element
      ctx.advance_to(out);
      out = element_formatter_.format(vec[i], ctx);
    }
    ctx.advance_to(out);
    return format_to(out, "]");
  }
};
#endif
