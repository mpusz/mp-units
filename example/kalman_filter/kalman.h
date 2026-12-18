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
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <array>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <locale>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/framework/quantity.h>
#include <mp-units/framework/quantity_point.h>
#include <mp-units/math.h>
#include <mp-units/utility/format.h>
#endif

// The functions follow the notation and the equation numbers of "Kalman Filter from the Ground Up"
// by Alex Becker (2nd edition), so that each example reads next to the chapter it comes from.
namespace kalman {

// Chapters 3-5: one state variable and its variance, with the equations of Tables 4.2 and 5.1.
// The State Extrapolation Equation depends on the dynamic model, so each example writes its own.

// State Update Equation (3.3, 4.18): x̂n,n = x̂n,n-1 + Kn (zn - x̂n,n-1)
// An α-β-γ filter uses it with a fixed gain α; a Kalman filter computes the gain each time.
template<typename T, typename Z, mp_units::QuantityOf<mp_units::dimensionless> K>
  requires requires(const T& prediction, const Z& measurement, K gain) {
    { prediction + gain * (measurement - prediction) } -> std::convertible_to<T>;
  }
[[nodiscard]] constexpr T state_update(const T& prediction, const Z& measurement, K gain)
{
  return prediction + gain * (measurement - prediction);
}

// Kalman Gain Equation (4.12): Kn = pn,n-1 / (pn,n-1 + rn)
template<mp_units::Quantity P, mp_units::Quantity R>
  requires requires(P lhs, R rhs) { lhs + rhs; }
[[nodiscard]] constexpr mp_units::QuantityOf<mp_units::dimensionless> auto kalman_gain(P prediction_variance,
                                                                                       R measurement_variance)
{
  return prediction_variance / (prediction_variance + measurement_variance);
}

// Covariance Update Equation (4.17): pn,n = (1 - Kn) pn,n-1
template<mp_units::Quantity P, mp_units::QuantityOf<mp_units::dimensionless> K>
[[nodiscard]] constexpr P covariance_update(P prediction_variance, K gain)
{
  return (1 - gain) * prediction_variance;
}

// Covariance Extrapolation Equation for constant dynamics (5.1): pn+1,n = pn,n + qn
template<mp_units::Quantity P, mp_units::Quantity Q>
  requires requires(P lhs, Q rhs) {
    { lhs + rhs } -> std::convertible_to<P>;
  }
[[nodiscard]] constexpr P covariance_extrapolation(P estimate_variance, Q process_noise_variance)
{
  return estimate_variance + process_noise_variance;
}

// Chapter 9 onwards: the state is a vector and its uncertainty a covariance matrix.

// A column of quantities of possibly different kinds and units, such as a state vector
// (position, velocity, acceleration). An element may be a point, such as an absolute position
// or the temperature of a liquid in °C.
template<typename... Ts>
  requires(sizeof...(Ts) > 0) && ((mp_units::Quantity<Ts> || mp_units::QuantityPoint<Ts>) && ...)
class vector {
  std::tuple<Ts...> elements_;

  template<typename V, std::size_t... Is>
  constexpr vector(const V& other, std::index_sequence<Is...>) : elements_(get<Is>(other)...)
  {
  }
public:
  static constexpr std::size_t size = sizeof...(Ts);

  constexpr explicit(false) vector(Ts... ts) : elements_(std::move(ts)...) {}

  // the result of an equation converts to the declared type only if every element converts implicitly
  template<typename... Us>
    requires(sizeof...(Us) == sizeof...(Ts)) && (std::convertible_to<Us, Ts> && ...)
  constexpr explicit(false) vector(const vector<Us...>& other) : vector(other, std::index_sequence_for<Us...>{})
  {
  }

  template<std::size_t I>
  [[nodiscard]] friend constexpr const auto& get(const vector& vec)
  {
    return std::get<I>(vec.elements_);
  }
};

namespace detail {

template<typename T>
constexpr bool is_vector = false;

template<typename... Ts>
constexpr bool is_vector<vector<Ts...>> = true;

}  // namespace detail

// A matrix of rows, each a vector. In a Kalman filter, the unit of each element is the product of
// a row unit and a column unit: the covariance of position and velocity is in m²/s.
template<typename... Rows>
  requires(sizeof...(Rows) > 0) && (detail::is_vector<Rows> && ...)
class matrix {
  std::tuple<Rows...> rows_;

  template<typename M, std::size_t... Is>
  constexpr matrix(const M& other, std::index_sequence<Is...>) : rows_(get<Is>(other)...)
  {
  }
public:
  static constexpr std::size_t size = sizeof...(Rows);

  constexpr explicit(false) matrix(Rows... rows) : rows_(std::move(rows)...) {}

  template<typename... Us>
    requires(sizeof...(Us) == sizeof...(Rows)) && (std::convertible_to<Us, Rows> && ...)
  constexpr explicit(false) matrix(const matrix<Us...>& other) : matrix(other, std::index_sequence_for<Us...>{})
  {
  }

  template<std::size_t I>
  [[nodiscard]] friend constexpr const auto& get(const matrix& mat)
  {
    return std::get<I>(mat.rows_);
  }

  template<std::size_t I, std::size_t J>
  [[nodiscard]] friend constexpr const auto& get(const matrix& mat)
  {
    return get<J>(std::get<I>(mat.rows_));
  }
};

namespace detail {

// A point can't be multiplied by a matrix, so the equations take its coordinate: the quantity
// measured from its absolute origin. Measurements and state elements then share one origin.
template<typename T>
[[nodiscard]] constexpr mp_units::Quantity auto coordinate(const T& value)
{
  if constexpr (mp_units::QuantityPoint<T>)
    return value.delta_from(T::absolute_point_origin);
  else
    return value;
}

template<typename T, mp_units::Quantity Q>
[[nodiscard]] constexpr T from_coordinate(const Q& coord)
{
  if constexpr (mp_units::QuantityPoint<T>)
    return (T::absolute_point_origin + coord).point_for(T::point_origin);
  else
    return coord;
}

template<typename V, std::size_t... Is>
[[nodiscard]] constexpr auto coordinates(const V& vec, std::index_sequence<Is...>)
{
  return vector{coordinate(get<Is>(vec))...};
}

template<typename V, typename C, std::size_t... Is>
[[nodiscard]] constexpr V from_coordinates(const C& coords, std::index_sequence<Is...>)
{
  return V{from_coordinate<std::remove_cvref_t<decltype(get<Is>(std::declval<V>()))>>(get<Is>(coords))...};
}

template<std::size_t J, typename M, std::size_t... Is>
[[nodiscard]] constexpr auto column(const M& mat, std::index_sequence<Is...>)
{
  return vector{get<Is, J>(mat)...};
}

}  // namespace detail

// linear algebra

template<typename... As, typename... Bs>
  requires(sizeof...(As) == sizeof...(Bs))
[[nodiscard]] constexpr mp_units::Quantity auto dot(const vector<As...>& lhs, const vector<Bs...>& rhs)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return (... + (get<Is>(lhs) * get<Is>(rhs)));
  }(std::index_sequence_for<As...>{});
}

template<typename... As, typename... Bs>
  requires(sizeof...(As) == sizeof...(Bs))
[[nodiscard]] constexpr auto operator+(const vector<As...>& lhs, const vector<Bs...>& rhs)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return vector{(get<Is>(lhs) + get<Is>(rhs))...};
  }(std::index_sequence_for<As...>{});
}

template<mp_units::Quantity Q, typename... Ts>
[[nodiscard]] constexpr auto operator*(const Q& s, const vector<Ts...>& vec)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return vector{(s * get<Is>(vec))...};
  }(std::index_sequence_for<Ts...>{});
}

template<typename... Rows, typename... Ts>
[[nodiscard]] constexpr auto operator*(const matrix<Rows...>& mat, const vector<Ts...>& vec)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return vector{dot(get<Is>(mat), vec)...};
  }(std::index_sequence_for<Rows...>{});
}

template<typename... Rows>
[[nodiscard]] constexpr auto transpose(const matrix<Rows...>& mat)
{
  using first_row = std::tuple_element_t<0, std::tuple<Rows...>>;
  return [&]<std::size_t... Js>(std::index_sequence<Js...>) {
    return matrix{detail::column<Js>(mat, std::index_sequence_for<Rows...>{})...};
  }(std::make_index_sequence<first_row::size>{});
}

template<typename... As, typename... Bs>
[[nodiscard]] constexpr auto operator*(const matrix<As...>& lhs, const matrix<Bs...>& rhs)
{
  const auto bt = transpose(rhs);
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return matrix{(bt * get<Is>(lhs))...};
  }(std::index_sequence_for<As...>{});
}

template<typename... As, typename... Bs>
  requires(sizeof...(As) == sizeof...(Bs))
[[nodiscard]] constexpr auto operator+(const matrix<As...>& lhs, const matrix<Bs...>& rhs)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return matrix{(get<Is>(lhs) + get<Is>(rhs))...};
  }(std::index_sequence_for<As...>{});
}

template<mp_units::Quantity Q, typename... Rows>
[[nodiscard]] constexpr auto operator*(const Q& s, const matrix<Rows...>& mat)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return matrix{(s * get<Is>(mat))...};
  }(std::index_sequence_for<Rows...>{});
}

template<typename... As, typename... Bs>
  requires(sizeof...(As) == sizeof...(Bs))
[[nodiscard]] constexpr auto operator-(const vector<As...>& lhs, const vector<Bs...>& rhs)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return vector{(get<Is>(lhs) - get<Is>(rhs))...};
  }(std::index_sequence_for<As...>{});
}

// I - M for a square matrix M with a dimensionless diagonal, such as Kn H
template<typename... Rows>
  requires((Rows::size == sizeof...(Rows)) && ...)
[[nodiscard]] constexpr auto identity_minus(const matrix<Rows...>& mat)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    auto row = [&]<std::size_t I, std::size_t... Js>(std::index_sequence<Js...>) {
      auto element = [&]<std::size_t J>() {
        if constexpr (I == J)
          return 1 * mp_units::one - get<I, J>(mat);
        else
          return -get<I, J>(mat);
      };
      return vector{element.template operator()<Js>()...};
    };
    return matrix{row.template operator()<Is>(std::index_sequence_for<Rows...>{})...};
  }(std::index_sequence_for<Rows...>{});
}

// the inverse of a 1x1 or a 2x2 matrix, such as the innovation covariance H P Hᵀ + R
// of one or two measurements
template<typename Row>
  requires(Row::size == 1)
[[nodiscard]] constexpr auto inverse(const matrix<Row>& mat)
{
  return matrix{vector{1 / get<0, 0>(mat)}};
}

template<typename Row1, typename Row2>
  requires(Row1::size == 2) && (Row2::size == 2)
[[nodiscard]] constexpr auto inverse(const matrix<Row1, Row2>& mat)
{
  const auto& [m00, m01, m10, m11] = std::tie(get<0, 0>(mat), get<0, 1>(mat), get<1, 0>(mat), get<1, 1>(mat));
  const mp_units::Quantity auto det = m00 * m11 - m01 * m10;
  return matrix{vector{m11 / det, -m01 / det},  //
                vector{-m10 / det, m00 / det}};
}

// the block-diagonal matrix of two blocks of the same type, such as the same motion model on
// the X and Y axes; the elements of the off-diagonal blocks are zeros of the same units
template<typename... Rows>
[[nodiscard]] constexpr auto block_diagonal(const matrix<Rows...>& first, const matrix<Rows...>& second)
{
  auto concat = []<typename... Ts, typename... Us>(const vector<Ts...>& left, const vector<Us...>& right) {
    return [&]<std::size_t... Is, std::size_t... Js>(std::index_sequence<Is...>, std::index_sequence<Js...>) {
      return vector{get<Is>(left)..., get<Js>(right)...};
    }(std::index_sequence_for<Ts...>{}, std::index_sequence_for<Us...>{});
  };
  auto zeros = []<typename... Ts>(const vector<Ts...>&) { return vector{Ts::zero()...}; };
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return matrix{concat(get<Is>(first), zeros(get<Is>(first)))..., concat(zeros(get<Is>(second)), get<Is>(second))...};
  }(std::index_sequence_for<Rows...>{});
}

// the five equations of the multidimensional filter (Section 9.1)

// State Extrapolation Equation (9.2): x̂n+1,n = F x̂n,n
template<typename... Ts, typename... Rows>
[[nodiscard]] constexpr vector<Ts...> state_extrapolation(const vector<Ts...>& estimate,
                                                          const matrix<Rows...>& transition)
{
  const auto coords = transition * detail::coordinates(estimate, std::index_sequence_for<Ts...>{});
  return detail::from_coordinates<vector<Ts...>>(coords, std::index_sequence_for<Ts...>{});
}

// State Extrapolation Equation with a control input (9.1): x̂n+1,n = F x̂n,n + G un
template<typename... Ts, typename... Rows, typename G, mp_units::Quantity U>
[[nodiscard]] constexpr vector<Ts...> state_extrapolation(const vector<Ts...>& estimate,
                                                          const matrix<Rows...>& transition, const G& control,
                                                          const U& input)
{
  const auto coords = transition * detail::coordinates(estimate, std::index_sequence_for<Ts...>{}) + input * control;
  return detail::from_coordinates<vector<Ts...>>(coords, std::index_sequence_for<Ts...>{});
}

// Covariance Extrapolation Equation (9.6): Pn+1,n = F Pn,n Fᵀ + Q
template<typename P, typename F, typename Q>
[[nodiscard]] constexpr P covariance_extrapolation(const P& estimate_covariance, const F& transition,
                                                   const Q& process_noise)
{
  return transition * estimate_covariance * transpose(transition) + process_noise;
}

// Kalman Gain Equation (9.21): Kn = Pn,n-1 Hᵀ (H Pn,n-1 Hᵀ + Rn)⁻¹
template<typename... Rows, typename H, typename R>
[[nodiscard]] constexpr auto kalman_gain(const matrix<Rows...>& prediction_covariance, const H& observation,
                                         const R& measurement_covariance)
{
  const auto pht = prediction_covariance * transpose(observation);
  return pht * inverse(observation * pht + measurement_covariance);
}

// State Update Equation (9.23): x̂n,n = x̂n,n-1 + Kn (zn - H x̂n,n-1)
template<typename... Ts, typename... Zs, typename... Rows, typename K>
[[nodiscard]] constexpr vector<Ts...> state_update(const vector<Ts...>& prediction, const vector<Zs...>& measurement,
                                                   const matrix<Rows...>& observation, const K& gain)
{
  const auto innovation = detail::coordinates(measurement, std::index_sequence_for<Zs...>{}) -
                          observation * detail::coordinates(prediction, std::index_sequence_for<Ts...>{});
  return prediction + gain * innovation;
}

// Covariance Update Equation in the Joseph form (9.24): Pn,n = (I - Kn H) Pn,n-1 (I - Kn H)ᵀ + Kn Rn Knᵀ
template<typename... Rows, typename K, typename H, typename R>
[[nodiscard]] constexpr matrix<Rows...> covariance_update(const matrix<Rows...>& prediction_covariance, const K& gain,
                                                          const H& observation, const R& measurement_covariance)
{
  const auto joseph = identity_minus(gain * observation);
  return joseph * prediction_covariance * transpose(joseph) + gain * measurement_covariance * transpose(gain);
}

// the extended Kalman filter (Chapter 13): the dynamic model f or the measurement model h is
// nonlinear; the covariance equations above take their Jacobians in place of F and H

// State Extrapolation Equation (13.75): x̂n+1,n = f(x̂n,n)
template<typename... Ts, std::invocable<const vector<Ts...>&> F>
[[nodiscard]] constexpr vector<Ts...> state_extrapolation(const vector<Ts...>& estimate, const F& dynamic_model)
{
  return dynamic_model(estimate);
}

// State Update Equation (13.72): x̂n,n = x̂n,n-1 + Kn (zn - h(x̂n,n-1))
template<typename... Ts, typename... Zs, std::invocable<const vector<Ts...>&> H, typename K>
[[nodiscard]] constexpr vector<Ts...> state_update(const vector<Ts...>& prediction, const vector<Zs...>& measurement,
                                                   const H& measurement_model, const K& gain)
{
  return prediction + gain * (measurement - measurement_model(prediction));
}


// the unscented Kalman filter (Chapter 14): the filter passes a few sigma points around the estimate
// through the models f and h, and computes the mean and the covariance of the results; it needs no Jacobian

template<typename... Rows, typename... Us>
  requires(sizeof...(Rows) == sizeof...(Us))
[[nodiscard]] constexpr auto operator-(const matrix<Rows...>& lhs, const matrix<Us...>& rhs)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return matrix{(get<Is>(lhs) - get<Is>(rhs))...};
  }(std::index_sequence_for<Rows...>{});
}

// the outer product a bᵀ of two vectors
template<typename... As, typename... Bs>
[[nodiscard]] constexpr auto outer(const vector<As...>& lhs, const vector<Bs...>& rhs)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return matrix{(get<Is>(lhs) * rhs)...};
  }(std::index_sequence_for<As...>{});
}

// the lower triangular matrix L of the Cholesky decomposition M = L Lᵀ, a square root of a
// covariance matrix M; the element (i, j) of M must convert to the unit of the state variable i
// times the unit of the state variable j, so a column of L is in the units of the state vector
template<typename... Rows>
  requires((Rows::size == sizeof...(Rows)) && ...)
[[nodiscard]] auto cholesky(const matrix<Rows...>& mat)
{
  constexpr std::size_t dim = sizeof...(Rows);
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    // the types of the state variables are the square roots of the diagonal
    using state = std::tuple<decltype(sqrt(get<Is, Is>(mat)))...>;
    std::array<std::array<double, dim>, dim> elements{};
    auto numbers = [&]<std::size_t I>() {
      ((elements[I][Is] = get<I, Is>(mat).numerical_value_in(std::tuple_element_t<I, state>::unit *
                                                             std::tuple_element_t<Is, state>::unit)),
       ...);
    };
    (numbers.template operator()<Is>(), ...);

    std::array<std::array<double, dim>, dim> lower{};
    for (std::size_t row = 0; row < dim; ++row)
      for (std::size_t col = 0; col <= row; ++col) {
        double sum = elements[row][col];
        for (std::size_t inner = 0; inner < col; ++inner) sum -= lower[row][inner] * lower[col][inner];
        lower[row][col] = row == col ? std::sqrt(sum) : sum / lower[col][col];
      }

    auto row = [&]<std::size_t I>() { return vector{(lower[I][Is] * std::tuple_element_t<I, state>::reference)...}; };
    return matrix{row.template operator()<Is>()...};
  }(std::index_sequence_for<Rows...>{});
}

// the spread of the sigma points and their weights; the mean is taken relative to the first point,
// so its weight in the mean, w0(m) = 1 - 2N wi, isn't needed
struct sigma_point_weights {
  mp_units::quantity<mp_units::one> spread;         // N + κ, or N + λ in the modified algorithm
  mp_units::quantity<mp_units::one> w0_covariance;  // w0(c), the weight of the first point in the covariance
  mp_units::quantity<mp_units::one> wi;             // the weight of each other point
};

// Sigma Points Weights (14.8): w0 = κ/(N + κ), wi = 1/(2(N + κ)), with N + κ = 3 for a Gaussian
// distribution
template<std::size_t N>
[[nodiscard]] constexpr sigma_point_weights original_weights()
{
  const double kappa = 3. - N;
  return {(N + kappa) * mp_units::one, kappa / (N + kappa) * mp_units::one, 1. / (2 * (N + kappa)) * mp_units::one};
}

// the modified algorithm (14.21, 14.24): λ = α²(N + κ) - N, w0(c) = λ/(N + λ) + (1 - α² + β),
// wi = 1/(2(N + λ))
template<std::size_t N>
[[nodiscard]] constexpr sigma_point_weights modified_weights(double sigma_alpha, double beta = 2., double kappa = 0.)
{
  const double lambda = sigma_alpha * sigma_alpha * (N + kappa) - N;
  return {(N + lambda) * mp_units::one,
          (lambda / (N + lambda) + (1 - sigma_alpha * sigma_alpha + beta)) * mp_units::one,
          1. / (2 * (N + lambda)) * mp_units::one};
}

// Sigma Points (14.6, 14.23): X(0) = x̂, and x̂ plus and minus each column of the square root of
// (N + κ) P, or of (N + λ) P in the modified algorithm
template<typename... Ts, typename P>
[[nodiscard]] auto sigma_points(const vector<Ts...>& estimate, const P& covariance, const sigma_point_weights& weights)
{
  const auto root = cholesky(weights.spread * covariance);
  auto column = [&]<std::size_t J>() { return detail::column<J>(root, std::index_sequence_for<Ts...>{}); };
  return [&]<std::size_t... Js>(std::index_sequence<Js...>) {
    return std::array<vector<Ts...>, 2 * sizeof...(Ts) + 1>{
      estimate, vector<Ts...>(estimate + column.template operator()<Js>())...,
      vector<Ts...>(estimate - column.template operator()<Js>())...};
  }(std::index_sequence_for<Ts...>{});
}

// Sigma Points Propagation (14.7, 14.14): each point through the dynamic model f or the
// measurement model h
template<typename V, std::size_t M, std::invocable<const V&> F>
[[nodiscard]] auto propagate(const std::array<V, M>& points, const F& model)
{
  return [&]<std::size_t... Is>(std::index_sequence<Is...>) {
    return std::array{model(points[Is])...};
  }(std::make_index_sequence<M>{});
}

// the weighted covariance and cross-covariance (14.9, 14.19): Σ wi (X(i) - x̂)(Z(i) - z̄)ᵀ
template<typename X, typename Z, std::size_t M>
[[nodiscard]] auto cross_covariance(const std::array<X, M>& x_points, const X& x_mean, const std::array<Z, M>& z_points,
                                    const Z& z_mean, const sigma_point_weights& weights)
{
  auto sum = weights.w0_covariance * outer(x_points[0] - x_mean, z_points[0] - z_mean);
  for (std::size_t idx = 1; idx < M; ++idx)
    sum = sum + weights.wi * outer(x_points[idx] - x_mean, z_points[idx] - z_mean);
  return sum;
}

template<typename V, typename C>
struct distribution {
  V mean;
  C covariance;
};

// the Unscented Transform (14.9, 14.15, 14.19): the weighted mean of the points, and their weighted
// covariance plus the noise Q or R
template<typename V, std::size_t M, typename N>
[[nodiscard]] auto unscented_transform(const std::array<V, M>& points, const sigma_point_weights& weights,
                                       const N& noise)
{
  // a point can't be multiplied by a weight; as the weights of the mean sum to one, the mean is
  // the first point plus the weighted sum of the differences from it
  auto sum = weights.wi * (points[1] - points[0]);
  for (std::size_t idx = 2; idx < M; ++idx) sum = sum + weights.wi * (points[idx] - points[0]);
  const V mean = points[0] + sum;
  auto covariance = cross_covariance(points, mean, points, mean, weights) + noise;
  return distribution<V, decltype(covariance)>{mean, covariance};
}

// the equations of the update take the predicted measurement z̄n with its covariance Pzn, so
// that an R passed in place of Pzn doesn't compile

// Kalman Gain (14.18): Kn = Pxzn (Pzn)⁻¹
template<typename... Rows, typename Z, typename C>
[[nodiscard]] constexpr auto kalman_gain(const matrix<Rows...>& cross_covariance,
                                         const distribution<Z, C>& predicted_measurement)
{
  return cross_covariance * inverse(predicted_measurement.covariance);
}

// State Update (14.16): x̂n,n = x̂n,n-1 + Kn (zn - z̄n)
template<typename... Ts, typename... Zs, typename Z, typename C, typename K>
[[nodiscard]] constexpr vector<Ts...> state_update(const vector<Ts...>& prediction, const vector<Zs...>& measurement,
                                                   const distribution<Z, C>& predicted_measurement, const K& gain)
{
  return prediction + gain * (measurement - predicted_measurement.mean);
}

// Covariance Update (14.20): Pn,n = Pn,n-1 - Kn Pzn Knᵀ
template<typename... Rows, typename K, typename Z, typename C>
[[nodiscard]] constexpr matrix<Rows...> covariance_update(const matrix<Rows...>& prediction_covariance, const K& gain,
                                                          const distribution<Z, C>& predicted_measurement)
{
  return prediction_covariance - gain * predicted_measurement.covariance * transpose(gain);
}

}  // namespace kalman

template<typename... Ts, typename Char>
class MP_UNITS_STD_FMT::formatter<kalman::vector<Ts...>, Char> {
  using format_specs = mp_units::utility::fill_align_width_format_specs<Char>;
  format_specs specs_{};
  std::array<std::basic_string<Char>, sizeof...(Ts)> format_str_;
  std::tuple<MP_UNITS_STD_FMT::formatter<Ts, Char>...> formatters_{};

  template<std::forward_iterator It, typename Formatter>
  constexpr It parse_default_spec(It begin, It end, Formatter& f, std::string& format_str)
  {
    // NOLINTNEXTLINE(bugprone-inc-dec-in-conditions)
    if (begin == end || *begin++ != '[')
      throw MP_UNITS_STD_FMT::format_error("`default-spec` should contain a `[` character");
    auto it = begin;
    for (int nested_brackets = 0; it != end && !(*it == ']' && nested_brackets == 0); it++) {
      if (*it == '[') ++nested_brackets;
      if (*it == ']') {
        if (nested_brackets == 0) throw MP_UNITS_STD_FMT::format_error("unmatched ']' in format string");
        --nested_brackets;
      }
    }
    format_str = "{:" + std::string(begin, it) + '}';
    if (it == end) throw MP_UNITS_STD_FMT::format_error("unmatched '[' in format string");
    MP_UNITS_STD_FMT::basic_format_parse_context<Char> ctx(std::string_view(begin, it));
    auto ptr = f.parse(ctx);
    if (ptr != it) throw MP_UNITS_STD_FMT::format_error("invalid subentity format '" + std::string(begin, it) + "'");
    return ++it;  // skip `]`
  }

  template<std::forward_iterator It, std::size_t... Is>
  [[nodiscard]] constexpr It parse_default_spec(It begin, It end, size_t idx, std::index_sequence<Is...>)
  {
    auto parse = [&](bool flag, auto& f, std::basic_string<Char>& str) {
      return flag ? parse_default_spec(begin, end, f, str) : begin;
    };
    return std::max({parse(idx == Is, std::get<Is>(formatters_), format_str_[Is])...});
  }

  template<std::forward_iterator It>
  [[nodiscard]] constexpr It parse_defaults_specs(It begin, It end)
  {
    if (begin == end || *begin == '}') return begin;
    if (*begin++ != ':') throw MP_UNITS_STD_FMT::format_error("`defaults-specs` should start with a `:`");
    do {
      auto c = *begin++;
      if (c < '0' || c >= static_cast<char>('0' + sizeof...(Ts)))
        throw MP_UNITS_STD_FMT::format_error(std::string("unknown `subentity-id` token '") + c + "'");
      const size_t idx = static_cast<size_t>(c - '0');
      begin = parse_default_spec(begin, end, idx, std::index_sequence_for<Ts...>{});
    } while (begin != end && *begin != '}');
    return begin;
  }

  template<typename OutputIt, typename FormatContext, std::size_t Idx>
  OutputIt format_vector(OutputIt out, const kalman::vector<Ts...>& s, FormatContext& ctx,
                         std::index_sequence<Idx>) const
  {
    const std::locale locale = MP_UNITS_FMT_LOCALE(ctx.locale());
    auto f = [&](const std::basic_string<Char>& str, const auto& v) {
      return MP_UNITS_STD_FMT::vformat_to(out, locale, str, MP_UNITS_STD_FMT::make_format_args(v));
    };
    return f(get<Idx>(format_str_), get<Idx>(s));
  }

  template<typename OutputIt, typename FormatContext, std::size_t Idx, std::size_t... Rest>
    requires(sizeof...(Rest) > 0)
  OutputIt format_vector(OutputIt out, const kalman::vector<Ts...>& s, FormatContext& ctx,
                         std::index_sequence<Idx, Rest...>) const
  {
    const std::locale locale = MP_UNITS_FMT_LOCALE(ctx.locale());
    auto f = [&](const std::basic_string<Char>& str, const auto& v) {
      return MP_UNITS_STD_FMT::vformat_to(out, locale, str, MP_UNITS_STD_FMT::make_format_args(v));
    };
    return f(get<Idx>(format_str_), get<Idx>(s)), ((*out++ = ' ', f(get<Rest>(format_str_), get<Rest>(s))), ...);
  }

public:
  constexpr formatter()
  {
    for (auto& str : format_str_) str = "{}";
  }

  constexpr auto parse(format_parse_context& ctx) -> decltype(ctx.begin())
  {
    auto begin = ctx.begin(), end = ctx.end();

    begin = parse_fill_align_width(ctx, begin, end, specs_, mp_units::utility::fmt_align::right);
    if (begin == end) return begin;

    return parse_defaults_specs(begin, end);
  }

  template<typename FormatContext>
  auto format(const kalman::vector<Ts...>& s, FormatContext& ctx) const -> decltype(ctx.out())
  {
    auto specs = specs_;
    mp_units::utility::handle_dynamic_spec<mp_units::utility::width_checker>(specs.width, specs.width_ref, ctx);

    if (specs.width == 0) {
      // Avoid extra copying if width is not specified
      format_vector(ctx.out(), s, ctx, std::index_sequence_for<Ts...>{});
      return ctx.out();
    }
    std::basic_string<Char> quantity_buffer;
    format_vector(std::back_inserter(quantity_buffer), s, ctx, std::index_sequence_for<Ts...>{});

    return mp_units::utility::write_padded<Char>(ctx.out(), std::basic_string_view<Char>{quantity_buffer}, specs.width,
                                                 specs.align, specs.fill);
  }
};
