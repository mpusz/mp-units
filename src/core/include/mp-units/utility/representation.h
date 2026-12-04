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

// The `mp_units::utility` namespace is the public *extension/authoring* API tier: stable, supported,
// and exported, but intentionally NOT part of the minimal standardization-targeted `mp_units::` API.
// It is what a customer needs to write their own representation types / tools the way the library
// does. `detail` stays private (never exported); the `utility` concepts below are independent public
// definitions that merely delegate to the private ones, so the standardization surface remains
// exactly `mp_units::` minus `mp_units::utility`.

#include <mp-units/bits/module_macros.h>
#include <mp-units/framework/representation_concepts.h>

/**
 * Tools for authoring representation types and other extensions
 *
 * Stable and supported, but not part of the API proposed for standardization. It holds the
 * concepts, traits, and helpers a representation type needs to work like the library's own,
 * and the representation types the library provides, such as @ref cartesian_vector and
 * @ref uncertain.
 *
 * @code{.cpp}
 * // snippet-template: utility
 * // a median filter of a user's own needs ordered values, so it rejects a complex or a vector representation
 * template<utility::RealScalar Rep>
 * quantity<si::metre, Rep> median(std::span<const quantity<si::metre, Rep>> samples);
 *
 * // a wind velocity stored in a vector type the namespace provides
 * quantity wind = isq::velocity(utility::cartesian_vector{3., -4., 0.} * (m / s));
 * @endcode
 */
namespace mp_units::utility {

// The value-classification concepts a customer needs to build, test, or constrain their own
// abstractions on top of the library. Each is the public face of a private `detail` concept (the
// `detail` ones stay invisible). Deliberately a small, stable set: the field (real/complex), the
// scalar kinds, and the tensor order. The algebra primitives, scaling engine, and representation
// concepts that drive them remain implementation detail.

// The order and scalar concepts below are chains of cached per-type slot values rather than nested
// disjunctions, which clang 21 took more than 25 minutes to rank in a set of three overloads
// (llvm/llvm-project#248700).

/// A real-field representation type.
MP_UNITS_EXPORT template<typename T>
concept Real = ::mp_units::detail::Real<T>;

/// A complex-field representation type.
MP_UNITS_EXPORT template<typename T>
concept Complex = ::mp_units::detail::Complex<T>;

/// A real scalar (tensor order 0): real field, totally ordered, self-scalable. Refines `Scalar`.
MP_UNITS_EXPORT template<typename T>
concept RealScalar = ::mp_units::detail::RealScalar<T>;

/// A complex scalar (tensor order 0): complex field with `real()`/`imag()`/`modulus()`. Refines `Scalar`.
MP_UNITS_EXPORT template<typename T>
concept ComplexScalar = ::mp_units::detail::ComplexScalar<T>;

/// A scalar (real or complex, tensor order 0) - the element type a vector/tensor is built from.
/// Refines `Vector`.
MP_UNITS_EXPORT template<typename T>
concept Scalar = ::mp_units::detail::Scalar<T>;

/// A vector (a scalar, or a magnitude-bearing tensor-order-1 type). Refines `Tensor`.
MP_UNITS_EXPORT template<typename T>
concept Vector = ::mp_units::detail::Vector<T>;

/// A second-order tensor (or a lower-order type filling its slot).
MP_UNITS_EXPORT template<typename T>
concept Tensor = ::mp_units::detail::Tensor<T>;

}  // namespace mp_units::utility
