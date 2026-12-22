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

#include <mp-units/bits/requires_hosted.h>
//
#include <mp-units/bits/module_macros.h>
#include <mp-units/ext/contracts.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity.h>
#include <mp-units/framework/quantity_point.h>
#include <mp-units/framework/unit.h>
#include <mp-units/utility/format.h>
#include <mp-units/utility/representation.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <iosfwd>
#include <limits>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>
#endif
#endif


namespace mp_units::utility {

/**
 * Identifies an independent source of uncertainty: a measurement, or a measured constant
 *
 * Ids of different kinds never coincide. A measurement created by `measure(value, u)` takes the
 * next value of a process-wide counter, and ids below 2³² are left to the user (see
 * `measure(value, u, id)`). The two ranges never overlap. A shared library built with hidden
 * visibility, or a Windows DLL, has its own copy of the counter, so `measure()` ids from two such
 * libraries can coincide.
 */
MP_UNITS_EXPORT using source_id = std::uint64_t;

/**
 * What `tracked<N>` does when a value depends on more than `N` sources
 */
MP_UNITS_EXPORT enum class source_overflow : std::uint8_t {
  /// The smallest components are folded into one synthetic source. Correlations of the folded
  /// sources with other values are lost. Everything else stays exact.
  fold,
  /// A value depending on more than `N` sources is a contract violation. With contracts disabled,
  /// the components are folded as with `fold`.
  contract
};

/**
 * The correlation model that treats every operand as an independent measurement
 *
 * A value stores a single standard uncertainty, and every operation combines the uncertainties of
 * its operands in quadrature. This is correct when the inputs are uncorrelated and no source of
 * uncertainty enters a calculation twice, and it is the cheapest model: `uncertain<double>` is two `double`s.
 */
MP_UNITS_EXPORT struct independent {};

/**
 * The correlation model that tracks up to `N` sources of uncertainty per value
 *
 * A value stores, for each source it depends on, the source's identity and its uncertainty
 * component `∂f/∂xᵢ · u(xᵢ)`. Components of the same source add before they are squared, so a
 * measurement that enters a calculation several times is accounted for exactly (`x - x` is
 * `0 ± 0`, `x * x` is `x² ± 2·x·u(x)`), and the result doesn't depend on how the formula is
 * written, wherever the derivatives exist. Measurements are created by `measure()`.
 *
 * When a value would exceed `N` sources, components no larger than the machine epsilon times the
 * largest one are dropped first, with their correlations. Such components are usually left by a
 * partial cancellation.
 *
 * @tparam N the number of sources a value can depend on before `Overflow` applies
 * @tparam Overflow what happens beyond `N` sources
 */
MP_UNITS_EXPORT template<std::size_t N = 8, source_overflow Overflow = source_overflow::contract>
  requires(N >= 1 && N <= 255)
struct tracked {
  static constexpr std::size_t capacity = N;
  static constexpr source_overflow on_overflow = Overflow;
};

/**
 * One component of the uncertainty budget of a tracked value
 *
 * `value` is `∂f/∂xᵢ · u(xᵢ)`, signed: the change of the value when the source moves by its
 * standard uncertainty. The standard uncertainty of the value is the root sum of squares of its
 * components.
 */
MP_UNITS_EXPORT template<typename T>
struct uncertainty_budget_entry {
  source_id source;
  T value;
};

namespace detail {

struct measurement_factory;

// A quantity or a point whose representation is the `uncertain` specialization `U`, or its exact
// `value_type`. The other operand of a hidden friend of `U` may be exact, and requiring one of these
// two representations keeps the friends of two different `uncertain` specializations from both
// being viable for the same call.
template<typename Q, typename U>
concept MeasuredOrExact = std::same_as<typename Q::rep, U> || std::same_as<typename Q::rep, typename U::value_type>;

// A measured quantity or point with the representation `U`, and two exact limits it compares with
template<typename Val, typename Lower, typename Upper, typename U>
concept BoundedBy = (mp_units::Quantity<Val> || mp_units::QuantityPoint<Val>) && std::same_as<typename Val::rep, U> &&
                    requires(const Val& val, const Lower& lower_limit, const Upper& upper_limit) {
                      { lower_limit <= val } -> std::convertible_to<bool>;
                      { val <= upper_limit } -> std::convertible_to<bool>;
                      { upper_limit < lower_limit } -> std::convertible_to<bool>;
                    };

template<typename Model>
constexpr bool is_tracked = false;
template<std::size_t N, source_overflow Overflow>
constexpr bool is_tracked<tracked<N, Overflow>> = true;

template<typename Model>
constexpr std::size_t tracked_capacity = 0;
template<std::size_t N, source_overflow Overflow>
constexpr std::size_t tracked_capacity<tracked<N, Overflow>> = N;

template<typename Model>
constexpr source_overflow tracked_overflow = source_overflow::fold;
template<std::size_t N, source_overflow Overflow>
constexpr source_overflow tracked_overflow<tracked<N, Overflow>> = Overflow;

// `tracked` stores sensitivities, which are meaningful only for a real floating-point type
template<typename Model, typename T>
concept CorrelationModelFor = std::same_as<Model, independent> || (is_tracked<Model> && std::floating_point<T>);

// The id space. With bit 63 clear, an id is a measurement:
//   [0, 2³²)          an explicit id given by the user,
//   [2³², 2³² + 2⁶²)  `measure()`: a process-wide counter.
// With bit 63 set, an id is derived and carries a hash in its lower 62 bits.
inline constexpr source_id synthetic_source_tag = source_id{2} << 62;  // folded on overflow
inline constexpr source_id constant_source_tag = source_id{3} << 62;   // a measured constant
inline constexpr source_id derived_hash_mask = (source_id{1} << 62) - 1;
inline constexpr source_id max_explicit_source = 0xFFFF'FFFFU;
inline constexpr source_id process_wide_source_base = max_explicit_source + 1;
inline constexpr source_id process_wide_sequence_mask = (source_id{1} << 62) - 1;

inline constexpr std::uint64_t fnv_offset_basis = 14695981039346656037U;
inline constexpr std::uint64_t fnv_prime = 1099511628211U;

[[nodiscard]] constexpr std::uint64_t fnv1a(std::uint64_t hash, std::uint64_t word)
{
  for (int byte = 0; byte < 8; ++byte) {
    hash ^= (word >> (8 * byte)) & 0xFFU;
    hash *= fnv_prime;
  }
  return hash;
}

[[nodiscard]] constexpr std::uint64_t fnv1a(std::uint64_t hash, std::string_view text)
{
  for (const char glyph : text) {
    hash ^= static_cast<unsigned char>(glyph);
    hash *= fnv_prime;
  }
  return hash;
}

// `std::sqrt` isn't `constexpr` before C++26. Newton's iteration from above, stopped when it no
// longer decreases. Exact for perfect squares.
template<std::floating_point T>
[[nodiscard]] constexpr T constexpr_sqrt(T arg)
{
  if (!std::is_constant_evaluated()) {
    using std::sqrt;
    return sqrt(arg);
  }
  if (arg == T{0} || arg != arg || arg == std::numeric_limits<T>::infinity()) return arg;
  if (arg < T{0}) return std::numeric_limits<T>::quiet_NaN();
  T root = arg > T{1} ? arg : T{1};
  while (true) {
    const T next = (root + arg / root) / T{2};
    if (!(next < root)) return root;
    root = next;
  }
}

template<std::floating_point T>
[[nodiscard]] constexpr T magnitude(T arg)
{
  return arg < T{0} ? -arg : arg;
}

template<std::floating_point T>
[[nodiscard]] constexpr bool is_nan(T arg)
{
  return arg != arg;
}

// The root sum of squares of the components, scaled by the largest so that the squares neither
// overflow nor underflow. An infinite component makes the result infinite and a NaN one makes it
// NaN, as `hypot` does: a NaN must never come out as a zero.
template<std::floating_point T, std::size_t K>
[[nodiscard]] constexpr T root_sum_of_squares(const std::array<T, K>& comps, std::size_t count)
{
  T largest{0};
  bool infinite = false;
  for (std::size_t pos = 0; pos < count; ++pos) {
    if (detail::is_nan(comps[pos])) return comps[pos];
    const T mag = detail::magnitude(comps[pos]);
    if (mag == std::numeric_limits<T>::infinity()) infinite = true;
    largest = std::max(largest, mag);
  }
  if (infinite) return std::numeric_limits<T>::infinity();
  if (count == 1 || largest == T{0}) return largest;
  T sum{0};
  for (std::size_t pos = 0; pos < count; ++pos) {
    const T scaled = comps[pos] / largest;
    sum += scaled * scaled;
  }
  return largest * detail::constexpr_sqrt(sum);
}

// The ranges sorted here hold at most 2N elements, and `std::sort` on a short `std::array` trips a
// GCC -Warray-bounds false positive.
template<typename It, typename Less>
constexpr void insertion_sort(It first, It last, Less less)
{
  for (It pos = first; pos != last; ++pos)
    for (It cur = pos; cur != first && less(*cur, *(cur - 1)); --cur) std::swap(*cur, *(cur - 1));
}

// The counter behind `measure()`. It is advanced only when a measurement is created, not by
// arithmetic, and in a single-threaded program the same sequence of calls gets the same ids on every
// run. A shared library built with hidden visibility, or a Windows DLL, has its own copy starting at 0.
inline std::atomic<std::uint64_t> process_wide_measurement_counter{0};

// The storage and the combination rules of a correlation model. An operation hands over everything
// a model may need:
// - the central value and the state of each operand,
// - the function itself, applied to plain values (`eval`), which a sampling model such as Monte
//   Carlo would apply to every sample, and which the linear models ignore,
// - one linear map per operand, taking an uncertainty component of the operand to the
//   corresponding component of the result (`term ↦ ∂f/∂x · term`),
// - for a binary operation, optionally one more map applied to the combined component (`post`).
// A map rather than a numeric derivative keeps the exact evaluation order of each formula, so
// `independent` computes exactly what it always did (`term / y` is not `(1 / y) * term` in floating
// point), and `post` exists for the same reason: `atan2` divides after combining.
template<typename Model>
struct correlation_model;

// the default `post` map
struct unchanged {
  template<typename U>
  [[nodiscard]] constexpr const U& operator()(const U& term) const
  {
    return term;
  }
};

template<>
struct correlation_model<independent> {
  template<typename T>
  struct state {
    T sigma{};
    [[nodiscard]] constexpr const T& standard_uncertainty() const { return sigma; }
  };

  template<typename T>
  [[nodiscard]] static constexpr state<T> measurement(const T& /* value */, T standard_uncertainty)
  {
    return {std::move(standard_uncertainty)};
  }

  template<typename T, typename Eval, typename Map>
  [[nodiscard]] static constexpr state<T> apply(const T& /* value */, const state<T>& arg, Eval /* eval */, Map map)
  {
    using std::abs;
    return {static_cast<T>(abs(map(arg.sigma)))};
  }

  template<typename T, typename Eval, typename MapLhs, typename MapRhs, typename Post = unchanged>
  [[nodiscard]] static constexpr state<T> combine(const T& /* lhs_value */, const state<T>& lhs,
                                                  const T& /* rhs_value */, const state<T>& rhs, Eval /* eval */,
                                                  MapLhs map_lhs, MapRhs map_rhs, Post post = {})
  {
    using std::hypot;
    return {static_cast<T>(post(static_cast<T>(hypot(map_lhs(lhs.sigma), map_rhs(rhs.sigma)))))};
  }
};

template<std::size_t N, source_overflow Overflow>
struct correlation_model<tracked<N, Overflow>> {
  // Only the first `size` entries of a state or a buffer are ever read. At run time the rest stays
  // uninitialized and isn't copied: zeroing and copying the whole capacity on every operation made
  // a tracked operation 2.5 to 4 times slower at N = 8 to 64.
  // Constant evaluation can't leave a subobject uninitialized, so there the arrays are zeroed.
  template<typename Entries, typename Ids, typename Size>
  // NOLINTNEXTLINE(cppcoreguidelines-special-member-functions)
  struct sized_storage {
    Entries component;
    Ids source;
    Size size = 0;

    constexpr sized_storage()
    {
      if (std::is_constant_evaluated()) {
        component = {};
        source = {};
      }
    }
    constexpr sized_storage(const sized_storage& other) : sized_storage() { copy_from(other); }
    constexpr sized_storage& operator=(const sized_storage& other)
    {
      if (this != &other) copy_from(other);
      return *this;
    }

  private:
    constexpr void copy_from(const sized_storage& other)
    {
      size = other.size;
      for (std::size_t pos = 0; pos < static_cast<std::size_t>(size); ++pos) {
        component[pos] = other.component[pos];
        source[pos] = other.source[pos];
      }
    }
  };

  // Structure of arrays: for a `float` an id is twice the size of a component, and interleaving
  // the two would pad every entry.
  template<typename T>
  struct state : sized_storage<std::array<T, N>, std::array<source_id, N>, std::uint8_t> {  // ids ascending
    [[nodiscard]] constexpr T standard_uncertainty() const
    {
      return detail::root_sum_of_squares(this->component, this->size);
    }
  };

  // components being merged, before they are compressed back into a state of capacity N
  template<typename T, std::size_t K>
  struct buffer : sized_storage<std::array<T, K>, std::array<source_id, K>, std::size_t> {
    using sized_storage<std::array<T, K>, std::array<source_id, K>, std::size_t>::component;
    using sized_storage<std::array<T, K>, std::array<source_id, K>, std::size_t>::source;
    using sized_storage<std::array<T, K>, std::array<source_id, K>, std::size_t>::size;

    constexpr void push(source_id src, T term)
    {
      if (term == T{0}) return;  // an exact cancellation (`x - x`) frees the slot
      source[size] = src;
      component[size++] = term;
    }
  };

  template<typename T, std::size_t K>
  [[nodiscard]] static constexpr state<T> copy_fitting(const buffer<T, K>& buf)
  {
    state<T> res;
    for (std::size_t pos = 0; pos < buf.size; ++pos) {
      res.source[pos] = buf.source[pos];
      res.component[pos] = buf.component[pos];
    }
    res.size = static_cast<std::uint8_t>(buf.size);
    return res;
  }

  // A partial cancellation leaves components at the level of rounding errors, which would still
  // take a slot each. They are dropped before an overflow is decided, and so is a real source that
  // small. What they contribute to the variance is below what `T` can represent next to the largest
  // component.
  template<typename T, std::size_t K>
  [[nodiscard]] static constexpr buffer<T, K> without_negligible(const buffer<T, K>& buf)
  {
    T largest{0};
    for (std::size_t pos = 0; pos < buf.size; ++pos) {
      if (detail::is_nan(buf.component[pos])) return buf;
      largest = std::max(largest, detail::magnitude(buf.component[pos]));
    }
    if (largest == std::numeric_limits<T>::infinity()) return buf;  // the threshold would drop everything
    const T threshold = std::numeric_limits<T>::epsilon() * largest;
    buffer<T, K> res;
    for (std::size_t pos = 0; pos < buf.size; ++pos)
      if (detail::magnitude(buf.component[pos]) > threshold) res.push(buf.source[pos], buf.component[pos]);
    return res;
  }

  template<typename T, std::size_t K>
  [[nodiscard]] static constexpr state<T> compress(const buffer<T, K>& buf)
  {
    if (buf.size <= N) return copy_fitting(buf);
    if constexpr (K <= N) {
      return copy_fitting(buf);  // unreachable: a buffer no larger than the state can't overflow
    } else {
      const buffer<T, K> significant = without_negligible(buf);
      if (significant.size <= N) return copy_fitting(significant);
      // a check inside the body, with no declaration contract to pair with, so `ASSERT`
      MP_UNITS_ASSERT(Overflow == source_overflow::fold);
      return fold(significant, state<T>{});
    }
  }

  // Keeps the N - 1 largest components and folds the others into one synthetic source with the
  // same norm. Its id is derived from the folded ids *and* from the direction of the folded
  // components (normalized, with the sign of the first one made positive), so only an identical or
  // negated combination of the same sources maps to the same synthetic source. A folded value
  // therefore still cancels against itself (`z - z` is `0 ± 0`), and two different combinations
  // of the same sources (`x + y` and `x - y`) are taken as independent rather than as one. The
  // folded sources lose their correlation with their occurrences elsewhere.
  template<typename T, std::size_t K>
  [[nodiscard]] static constexpr state<T> fold(const buffer<T, K>& buf, state<T> res)
  {
    // a NaN orders as the largest, so that the order stays a strict weak one
    const auto key = [&](std::size_t pos) {
      return detail::is_nan(buf.component[pos]) ? std::numeric_limits<T>::infinity()
                                                : detail::magnitude(buf.component[pos]);
    };
    std::array<std::size_t, K> order{};
    for (std::size_t pos = 0; pos < buf.size; ++pos) order[pos] = pos;
    detail::insertion_sort(order.begin(), order.begin() + static_cast<std::ptrdiff_t>(buf.size),
                           [&](std::size_t lhs, std::size_t rhs) {
                             const T lhs_key = key(lhs);
                             const T rhs_key = key(rhs);
                             return lhs_key != rhs_key ? lhs_key > rhs_key : buf.source[lhs] < buf.source[rhs];
                           });
    constexpr std::size_t kept = N - 1;
    const std::size_t folded_count = buf.size - kept;
    buffer<T, K> folded;  // the folded components, in id order
    {
      std::array<std::size_t, K> picked{};
      for (std::size_t pos = 0; pos < folded_count; ++pos) picked[pos] = order[kept + pos];
      detail::insertion_sort(picked.begin(), picked.begin() + static_cast<std::ptrdiff_t>(folded_count),
                             [&](std::size_t lhs, std::size_t rhs) { return buf.source[lhs] < buf.source[rhs]; });
      for (std::size_t pos = 0; pos < folded_count; ++pos)
        folded.push(buf.source[picked[pos]], buf.component[picked[pos]]);
    }
    const T norm = detail::root_sum_of_squares(folded.component, folded.size);
    const T sign = folded.component[0] < T{0} ? T{-1} : T{1};
    std::uint64_t hash = detail::fnv_offset_basis;
    for (std::size_t pos = 0; pos < folded.size; ++pos) {
      hash = detail::fnv1a(hash, folded.source[pos]);
      // the direction, bit for bit; `+ T{0}` turns a -0 into a +0
      hash = detail::fnv1a(
        hash, std::bit_cast<std::uint64_t>(static_cast<double>(sign * folded.component[pos] / norm + T{0})));
    }
    const source_id synthetic = detail::synthetic_source_tag | (hash & detail::derived_hash_mask);
    const T synthetic_component = sign * norm;

    // the kept components and the synthetic one, back in id order
    std::array<std::size_t, K> keep{};
    for (std::size_t pos = 0; pos < kept; ++pos) keep[pos] = order[pos];
    detail::insertion_sort(keep.begin(), keep.begin() + static_cast<std::ptrdiff_t>(kept),
                           [&](std::size_t lhs, std::size_t rhs) { return buf.source[lhs] < buf.source[rhs]; });
    std::size_t out = 0;
    bool placed = false;
    for (std::size_t pos = 0; pos < kept; ++pos) {
      const source_id src = buf.source[keep[pos]];
      if (!placed && !(src < synthetic)) {
        placed = true;
        if (src == synthetic) {  // a hash collision with a kept id: merged rather than duplicated
          res.source[out] = src;
          res.component[out++] = buf.component[keep[pos]] + synthetic_component;
          continue;
        }
        res.source[out] = synthetic;
        res.component[out++] = synthetic_component;
      }
      res.source[out] = src;
      res.component[out++] = buf.component[keep[pos]];
    }
    if (!placed) {
      res.source[out] = synthetic;
      res.component[out++] = synthetic_component;
    }
    res.size = static_cast<std::uint8_t>(out);
    return res;
  }

  // a sorted two-pointer merge of two id-ordered component lists
  template<typename T, std::size_t K, typename Lhs, typename Rhs, typename MapLhs, typename MapRhs>
  static constexpr void merge(buffer<T, K>& buf, const Lhs& lhs, MapLhs map_lhs, const Rhs& rhs, MapRhs map_rhs)
  {
    std::size_t lhs_pos = 0;
    std::size_t rhs_pos = 0;
    while (lhs_pos < lhs.size || rhs_pos < rhs.size) {
      if (rhs_pos == rhs.size || (lhs_pos < lhs.size && lhs.source[lhs_pos] < rhs.source[rhs_pos])) {
        buf.push(lhs.source[lhs_pos], static_cast<T>(map_lhs(lhs.component[lhs_pos])));
        ++lhs_pos;
      } else if (lhs_pos == lhs.size || rhs.source[rhs_pos] < lhs.source[lhs_pos]) {
        buf.push(rhs.source[rhs_pos], static_cast<T>(map_rhs(rhs.component[rhs_pos])));
        ++rhs_pos;
      } else {
        buf.push(lhs.source[lhs_pos],
                 static_cast<T>(map_lhs(lhs.component[lhs_pos])) + static_cast<T>(map_rhs(rhs.component[rhs_pos])));
        ++lhs_pos;
        ++rhs_pos;
      }
    }
  }

  // a measurement depending on the single source `src`
  template<typename T>
  [[nodiscard]] static constexpr state<T> measurement(const T& /* value */, T standard_uncertainty, source_id src)
  {
    state<T> res;
    if (standard_uncertainty != T{0}) {
      res.source[0] = src;
      res.component[0] = std::move(standard_uncertainty);
      res.size = 1;
    }
    return res;
  }

  template<typename T, typename Eval, typename Map>
  [[nodiscard]] static constexpr state<T> apply(const T& /* value */, const state<T>& arg, Eval /* eval */, Map map)
  {
    buffer<T, N> buf;
    for (std::size_t pos = 0; pos < arg.size; ++pos) buf.push(arg.source[pos], static_cast<T>(map(arg.component[pos])));
    return compress(buf);
  }

  template<typename T, typename Eval, typename MapLhs, typename MapRhs, typename Post = unchanged>
  [[nodiscard]] static constexpr state<T> combine(const T& /* lhs_value */, const state<T>& lhs,
                                                  const T& /* rhs_value */, const state<T>& rhs, Eval /* eval */,
                                                  MapLhs map_lhs, MapRhs map_rhs, Post post = {})
  {
    buffer<T, 2 * N> buf;
    merge(buf, lhs, map_lhs, rhs, map_rhs);
    if constexpr (std::same_as<Post, unchanged>)
      return compress(buf);
    else {
      buffer<T, 2 * N> mapped;
      for (std::size_t pos = 0; pos < buf.size; ++pos)
        mapped.push(buf.source[pos], static_cast<T>(post(buf.component[pos])));
      return compress(mapped);
    }
  }

  // a state of another capacity, folded if it does not fit
  template<typename T, typename Other>
  [[nodiscard]] static constexpr state<T> rebind(const Other& other)
  {
    constexpr std::size_t other_capacity = std::tuple_size_v<decltype(other.component)>;
    buffer<T, (other_capacity > N ? other_capacity : N)> buf;
    for (std::size_t pos = 0; pos < other.size; ++pos) buf.push(other.source[pos], other.component[pos]);
    return compress(buf);
  }

  // the sources of a unit conversion factor's uncertainty, merged into `arg` scaled to `val`
  template<typename T, std::size_t K>
  [[nodiscard]] static constexpr state<T> fold_constants(
    const state<T>& arg, const T& val, const std::array<mp_units::detail::magnitude_uncertainty_source, K>& sources)
  {
    // ∂(x·Π Cᵢ^eᵢ)/∂s · u(s) = x · relative_sensitivity(s); the library has already summed the
    // contributions of every constant to one source
    constexpr std::size_t capacity = K;
    buffer<T, capacity> constants;
    for (const mp_units::detail::magnitude_uncertainty_source& entry : sources)
      constants.push(detail::constant_source_tag |
                       (detail::fnv1a(detail::fnv_offset_basis, entry.source) & detail::derived_hash_mask),
                     static_cast<T>(static_cast<long double>(val) * entry.relative_sensitivity));
    for (std::size_t pos = 1; pos < constants.size; ++pos)  // id order, for the merge
      for (std::size_t cur = pos; cur > 0 && constants.source[cur] < constants.source[cur - 1]; --cur) {
        std::swap(constants.source[cur], constants.source[cur - 1]);
        std::swap(constants.component[cur], constants.component[cur - 1]);
      }
    buffer<T, N + capacity> buf;
    const auto identity = [](const T& term) { return term; };
    merge(buf, arg, identity, constants, identity);
    return compress(buf);
  }
};

}  // namespace detail

/**
 * The uncertainty budget of a tracked value, as returned by `uncertain::components()`
 *
 * A range of @ref uncertainty_budget_entry, ordered by source id. It holds a copy of the components,
 * so it stays valid after the value it came from is gone.
 */
MP_UNITS_EXPORT template<typename T, std::size_t N>
class uncertainty_budget {
public:
  [[nodiscard]] constexpr uncertainty_budget(const std::array<uncertainty_budget_entry<T>, N>& parts,
                                             std::size_t count) :
      parts_(parts), size_(count)
  {
  }

  [[nodiscard]] constexpr std::size_t size() const { return size_; }
  [[nodiscard]] constexpr bool empty() const { return size_ == 0; }
  [[nodiscard]] constexpr const uncertainty_budget_entry<T>* begin() const { return parts_.data(); }
  [[nodiscard]] constexpr const uncertainty_budget_entry<T>* end() const { return parts_.data() + size_; }
  [[nodiscard]] constexpr const uncertainty_budget_entry<T>& operator[](std::size_t index) const
    MP_UNITS_PRE(index < size())
  {
    MP_UNITS_EXPECTS(index < size());
    return parts_[index];
  }

private:
  std::array<uncertainty_budget_entry<T>, N> parts_;
  std::size_t size_;
};

/**
 * A representation type for values with uncertainties
 *
 * This class represents a value with its associated uncertainty (standard deviation),
 * providing automatic uncertainty propagation through mathematical operations.
 *
 * @tparam T The underlying real scalar type (e.g., double, float)
 * @tparam Model How the uncertainties of operands are combined: @ref independent (the default)
 *         or @ref tracked
 *
 * **Uncertainty Propagation:**
 *
 * The class implements first-order uncertainty propagation (linear approximation): every
 * operation knows its partial derivatives, and the uncertainty of the result follows from those of
 * its operands. With the default `independent` model this gives the standard formulas of error
 * analysis:
 *
 * - Addition/Subtraction: σ² = σ_x² + σ_y² (quadrature sum)
 * - Multiplication: σ_f² = (y·σ_x)² + (x·σ_y)² (partial derivatives in quadrature)
 * - Division: σ_f² = (σ_x/y)² + (x·σ_y/y²)²
 * - Functions: σ_f = |df/dx| × σ_x (derivative times uncertainty)
 *
 * **The correlation model:**
 *
 * - `independent` takes every operand as a separate measurement. A value is two `T`s, but a
 *   measurement that enters a calculation twice is counted as two: `x - x` reports a non-zero
 *   uncertainty, `x * x` an underestimated one, and the result depends on how the formula is
 *   written.
 * - `tracked<N>` remembers which measurements each value depends on, so correlations between
 *   intermediate results are exact, up to `N` sources per value. Measurements are created by
 *   `measure()`.
 *
 * **Limitations shared by both models:**
 *
 * 1. **First-Order Approximation:** Uses linear approximation (first derivative only).
 *    This is accurate when uncertainties are small relative to the values. For large
 *    relative uncertainties or highly non-linear functions, higher-order terms may be needed.
 *
 * 2. **Standard Uncertainties Only:** The uncertainty is one standard deviation (σ), and an
 *    expanded uncertainty assumes a normal distribution of the result. Degrees of freedom and
 *    the shape of the distribution are not tracked.
 *
 * **When NOT to Use:**
 * - When uncertainties are large relative to values (>10%) or the model is strongly non-linear
 * - When a coverage interval of a non-normal result is needed (use Monte Carlo instead)
 *
 * **Example:**
 * @code
 * // snippet-template: utility
 * quantity length = utility::uncertain{10.0, 0.1} * m;  // 10.0 ± 0.1 m
 * quantity width = utility::uncertain{5.0, 0.05} * m;   // 5.0 ± 0.05 m
 * quantity area = length * width;                       // 50.0 ± 0.71 m²
 * @endcode
 */
// The element type is constrained (rather than left a bare `typename`) so that an unsupported one
// is rejected where `uncertain<T>` is named instead of deep inside a propagation formula:
// - `RealScalar` is what the propagation relies on - a real field (`hypot` and the derivative
//   formulas are real-valued) that is totally ordered (the uncertainty precondition compares
//   against zero),
// - `disable_representation` additionally excludes the types the library itself refuses to store
//   in a `quantity` (notably `bool`), so `uncertain<T>` is never a valid representation built on
//   an invalid one. It is checked directly rather than through `RepresentationOf` because the
//   latter needs the quantity-character machinery, which is not complete at this include point,
// - `representation_values<T>::zero()` is what the uncertainty precondition compares against.
//   `RealScalar` does not imply it: it requires `std::copyable` and `std::equality_comparable`
//   rather than `std::regular`, so neither default-construction nor construction from `int` is
//   guaranteed. Stating it here also keeps the requirement independent of whether the
//   precondition macro expands to anything in a given configuration,
// - `std::three_way_comparable` is what the order of `uncertain<T>` is defined by: it compares the
//   central values with `<=>`,
// - `CorrelationModelFor` admits `tracked` for floating-point types only, as its components are
//   sensitivities.
MP_UNITS_EXPORT template<typename T, typename Model = independent>
  requires RealScalar<T> && (!disable_representation<T>) && requires { representation_values<T>::zero(); } &&
           std::three_way_comparable<T> && detail::CorrelationModelFor<Model, T>
class uncertain {
  using model_traits = detail::correlation_model<Model>;
  using state_type = typename model_traits::template state<T>;

public:
  using value_type = T;
  using model = Model;

  [[nodiscard]] uncertain() = default;

  /**
   * Converts an exact value to an uncertain one (value ± 0)
   *
   * Intentionally implicit - an exact value is losslessly representable as an uncertain value
   * with a zero uncertainty, which lets exact quantities join uncertainty propagation in
   * mixed-representation arithmetic.
   */
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  [[nodiscard]] constexpr explicit(false) uncertain(value_type val) : value_(std::move(val)) {}

  /**
   * Constructs an uncertain value
   *
   * Only for the `independent` model: a value with no identity can't be correlated with
   * anything, so a tracked value is created by `measure()` instead.
   *
   * @param val The central value
   * @param err The absolute standard uncertainty (must be non-negative)
   */
  // NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
  // The predicate names the parameter, not the member: a constructor's contract is checked before
  // the member initializers run, and naming `uncertainty_` there is ill-formed ("'this' required
  // when accessing a member").
  [[nodiscard]] constexpr explicit uncertain(value_type val, value_type err)
    requires std::same_as<Model, independent>
  MP_UNITS_PRE(!(err < representation_values<value_type>::zero())) : value_(std::move(val)), state_{std::move(err)}
  {
    MP_UNITS_EXPECTS(!(err < representation_values<value_type>::zero()));
  }

  /**
   * Converts a tracked value to a different capacity
   *
   * Implicit when nothing can be lost and the overflow policy is the same, explicit when the value
   * may depend on more sources than the target holds (handled by the target's overflow policy) or
   * when the policy changes.
   */
  template<std::size_t OtherN, source_overflow OtherOverflow>
    requires detail::is_tracked<Model>
  // NOLINTNEXTLINE(google-explicit-constructor, hicpp-explicit-conversions)
  [[nodiscard]] constexpr explicit(OtherN > detail::tracked_capacity<Model> ||
                                   OtherOverflow != detail::tracked_overflow<Model>)
    uncertain(const uncertain<T, tracked<OtherN, OtherOverflow>>& other) :
      value_(other.central_value()), state_(model_traits::template rebind<T>(other.state_))
  {
  }

  /**
   * Converts a tracked value to an independent one
   *
   * The standard uncertainty is kept and the record of its sources is dropped, so the result is
   * independent of everything, including the value it was converted from. Explicit for that
   * reason. The opposite direction is `as_measurement()`.
   */
  template<typename OtherModel>
    requires std::same_as<Model, independent> && detail::is_tracked<OtherModel>
  [[nodiscard]] constexpr explicit uncertain(const uncertain<T, OtherModel>& other) :
      value_(other.central_value()), state_{other.standard_uncertainty()}
  {
  }

  /// Returns the central value
  [[nodiscard]] constexpr const value_type& central_value() const { return value_; }

  /// Returns the absolute uncertainty (standard deviation)
  ///
  /// A reference to the stored value for `independent`. For `tracked`, computed and returned by
  /// value.
  [[nodiscard]] constexpr decltype(auto) standard_uncertainty() const { return state_.standard_uncertainty(); }

  /// Returns the relative standard uncertainty (σ/|x|)
  ///
  /// The absolute value follows GUM and the VIM: a relative standard uncertainty is a magnitude
  /// and is never negative, while the central value may well be (CODATA publishes negative
  /// magnetic moments and g-factors).
  // A zero central value is only a problem for an integral representation, where the division is
  // undefined; `uncertain<int>` is a supported instantiation. For a floating-point one the result
  // is an infinity, which is the honest answer for a relative uncertainty about zero. Written as a
  // disjunction rather than an `if constexpr` so it can sit on the declaration.
  [[nodiscard]] constexpr value_type relative_standard_uncertainty() const
    MP_UNITS_PRE(treat_as_floating_point<value_type> || central_value() != representation_values<value_type>::zero())
  {
    MP_UNITS_EXPECTS(treat_as_floating_point<value_type> ||
                     central_value() != representation_values<value_type>::zero());
    using std::abs;
    return standard_uncertainty() / abs(central_value());
  }

  /// Returns the lower bound of the uncertainty interval (value - σ)
  [[nodiscard]] constexpr value_type lower_bound() const { return central_value() - standard_uncertainty(); }

  /// Returns the upper bound of the uncertainty interval (value + σ)
  [[nodiscard]] constexpr value_type upper_bound() const { return central_value() + standard_uncertainty(); }

  /**
   * Returns the expanded uncertainty U = k·σ (GUM 6.2.1)
   *
   * @param coverage_factor The coverage factor `k`. The default `2` gives a coverage probability
   *        of about 95 % for a normal distribution (GUM 6.3.3).
   */
  [[nodiscard]] constexpr value_type expanded_uncertainty(value_type coverage_factor = static_cast<value_type>(2)) const
    MP_UNITS_PRE(!(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_EXPECTS(!(coverage_factor < representation_values<value_type>::zero()));
    return coverage_factor * standard_uncertainty();
  }

  // The accessors above as non-member functions, with the same names. They are what generic code
  // calls: the same spelling also takes a measured quantity or a measured point, below.

  /// `val.central_value()`
  [[nodiscard]] friend constexpr const value_type& central_value(const uncertain& val) { return val.central_value(); }

  /// `val.standard_uncertainty()`
  [[nodiscard]] friend constexpr decltype(auto) standard_uncertainty(const uncertain& val)
  {
    return val.standard_uncertainty();
  }

  /// `val.relative_standard_uncertainty()`
  [[nodiscard]] friend constexpr value_type relative_standard_uncertainty(const uncertain& val)
  {
    return val.relative_standard_uncertainty();
  }

  /// `val.expanded_uncertainty(coverage_factor)`
  [[nodiscard]] friend constexpr value_type expanded_uncertainty(
    const uncertain& val, value_type coverage_factor = static_cast<value_type>(2))
  {
    return val.expanded_uncertainty(coverage_factor);
  }

  /**
   * The central value of a measured quantity or point, as an exact quantity or point
   *
   * @code
   * // snippet-template: utility
   * const quantity length = utility::measure(2.0, 0.02) * m;
   * std::println("{}", central_value(length));         // 2 m
   * std::println("{}", standard_uncertainty(length));  // 0.02 m
   * @endcode
   */
  template<typename Val>
    requires(mp_units::Quantity<Val> || mp_units::QuantityPoint<Val>) && std::same_as<typename Val::rep, uncertain>
  [[nodiscard]] friend constexpr auto central_value(const Val& val)
  {
    if constexpr (mp_units::QuantityPoint<Val>)
      // a member of the same name hides this friend from unqualified lookup here, so the
      // quantity's value is read directly
      return mp_units::quantity_point<Val::reference, Val::point_origin, value_type>{
        mp_units::quantity<Val::reference, value_type>{
          val.quantity_ref_from(Val::point_origin).numerical_value_ref_in(Val::unit).central_value(), Val::reference},
        Val::point_origin};
    else
      return mp_units::quantity<Val::reference, value_type>{val.numerical_value_ref_in(Val::unit).central_value(),
                                                            Val::reference};
  }

  /**
   * The standard uncertainty of a measured quantity or point, as an exact quantity in its unit
   */
  template<typename Val>
    requires(mp_units::Quantity<Val> || mp_units::QuantityPoint<Val>) && std::same_as<typename Val::rep, uncertain>
  [[nodiscard]] friend constexpr auto standard_uncertainty(const Val& val)
  {
    return expanded_quantity(val, value_type{1});
  }

  // The coverage factor defaults through an overload: MSVC 19.51 rejects a default argument of a
  // template hidden friend that names a type (C2061).

  /**
   * The expanded uncertainty `k·σ` of a measured quantity or point, as an exact quantity in its
   * unit
   */
  template<typename Val>
    requires(mp_units::Quantity<Val> || mp_units::QuantityPoint<Val>) && std::same_as<typename Val::rep, uncertain>
  [[nodiscard]] friend constexpr auto expanded_uncertainty(const Val& val, value_type coverage_factor)
  {
    return expanded_quantity(val, coverage_factor);
  }

  /// `expanded_uncertainty(val, 2)`
  template<typename Val>
    requires(mp_units::Quantity<Val> || mp_units::QuantityPoint<Val>) && std::same_as<typename Val::rep, uncertain>
  [[nodiscard]] friend constexpr auto expanded_uncertainty(const Val& val)
  {
    return expanded_quantity(val, static_cast<value_type>(2));
  }

  /**
   * The relative standard uncertainty of a measured quantity, as a number
   *
   * Relative uncertainties of inputs in different units compare directly. In a product of powers,
   * each input contributes, to first order, its relative uncertainty times its exponent to that of
   * the result, which tells which input is worth measuring better. For `g = 4π²L/T²` from a
   * pendulum, the timing dominates:
   *
   * @code
   * // snippet-template: utility
   * const quantity pendulum_length = utility::measure(1.0, 5e-4) * m;
   * const quantity time_for_50_swings = utility::measure(100.3, 0.06) * s;
   * std::println("{:.1e}", relative_standard_uncertainty(pendulum_length));         // 5.0e-04
   * std::println("{:.1e}", 2 * relative_standard_uncertainty(time_for_50_swings));  // 1.2e-03
   * @endcode
   *
   * It is read in the unit of `val`, with no conversion. A conversion through a measured constant
   * adds the uncertainty of that constant, so `relative_standard_uncertainty(q.in(u))` may differ
   * from `relative_standard_uncertainty(q)`.
   */
  template<typename Val>
    requires mp_units::Quantity<Val> && std::same_as<typename Val::rep, uncertain>
  [[nodiscard]] friend constexpr value_type relative_standard_uncertainty(const Val& val)
  {
    return val.numerical_value_ref_in(Val::unit).relative_standard_uncertainty();
  }

  /**
   * The relative standard uncertainty of a measured point, relative to the zero of its quantity
   *
   * A relative uncertainty means something only against a true zero. A pressure read on a gauge
   * is measured from the atmosphere, but its relative uncertainty is the one of the absolute
   * pressure, so the point is divided by its distance from the natural origin of its quantity:
   *
   * @code
   * // snippet-template: utility
   * inline constexpr struct standard_atmosphere final :
   *   relative_point_origin<point<isq::pressure[Pa]>(101'325.)> {} standard_atmosphere;
   *
   * const quantity_point tyre = standard_atmosphere + utility::measure(220'000., 5'000.) * isq::pressure[Pa];
   * // 5 kPa of 321.325 kPa, not of the 220 kPa the gauge shows
   * std::println("{:.4f}", relative_standard_uncertainty(tyre));  // 0.0156
   * @endcode
   *
   * The library can't tell an absolute origin that is a physical zero from one that is a
   * convention, such as an epoch, so it accepts a point only when its absolute origin is the
   * natural origin of its quantity. For any other point, name the reference explicitly:
   * `relative_standard_uncertainty(pt.delta_from(origin))`.
   */
  template<typename Val>
    requires mp_units::QuantityPoint<Val> && std::same_as<typename Val::rep, uncertain> &&
             (mp_units::detail::is_natural_point_origin(Val::absolute_point_origin))
  [[nodiscard]] friend constexpr value_type relative_standard_uncertainty(const Val& val)
  {
    const auto from_zero = val.delta_from(Val::absolute_point_origin);
    return from_zero.numerical_value_ref_in(from_zero.unit).relative_standard_uncertainty();
  }

  /**
   * Returns the uncertainty budget: one component per source the value depends on
   *
   * The components are ordered by source id. The standard uncertainty is the root sum of their
   * squares, and a component's square divided by the squared uncertainty is the share of the
   * variance that source contributes. `uncertainty_component(value, input)` gives the component of one
   * measurement.
   *
   * @code
   * // snippet-template: utility
   * const auto base = utility::measure(10.0, 0.1);
   * const auto height = utility::measure(5.0, 0.2);
   * const auto area = base * height / 2.;
   * double variance = 0.;
   * for (const auto& part : area.components()) variance += part.value * part.value;
   * std::println("{}", variance == area.standard_uncertainty() * area.standard_uncertainty());  // true
   * @endcode
   */
  [[nodiscard]] constexpr auto components() const
    requires detail::is_tracked<Model>
  {
    std::array<uncertainty_budget_entry<value_type>, detail::tracked_capacity<Model>> parts{};
    for (std::size_t pos = 0; pos < state_.size; ++pos) parts[pos] = {state_.source[pos], state_.component[pos]};
    return uncertainty_budget{parts, state_.size};
  }

  /**
   * The covariance of two tracked values
   *
   * The sum, over the sources both depend on, of the products of their components (GUM F.1.2.3,
   * Eq. (F.2)). `covariance(x, x)` is the variance of `x`.
   */
  [[nodiscard]] friend constexpr value_type covariance(const uncertain& lhs, const uncertain& rhs)
    requires detail::is_tracked<Model>
  {
    value_type sum{0};
    std::size_t lhs_pos = 0;
    std::size_t rhs_pos = 0;
    while (lhs_pos < lhs.state_.size && rhs_pos < rhs.state_.size) {
      if (lhs.state_.source[lhs_pos] < rhs.state_.source[rhs_pos])
        ++lhs_pos;
      else if (rhs.state_.source[rhs_pos] < lhs.state_.source[lhs_pos])
        ++rhs_pos;
      else
        sum += lhs.state_.component[lhs_pos++] * rhs.state_.component[rhs_pos++];
    }
    return sum;
  }

  /**
   * The correlation coefficient of two tracked values, in [-1, 1]
   *
   * `covariance(lhs, rhs) / (u(lhs) · u(rhs))`. A NaN when either value is exact.
   */
  [[nodiscard]] friend constexpr value_type correlation(const uncertain& lhs, const uncertain& rhs)
    requires detail::is_tracked<Model>
  {
    return covariance(lhs, rhs) / (lhs.standard_uncertainty() * rhs.standard_uncertainty());
  }

  /**
   * The covariance of two tracked quantities or points, as an exact quantity in the product of
   * their units
   *
   * Two results of one calculation that are passed on together, for example to a Kalman filter or
   * a fit, need their covariance as well as their uncertainties. Energy and momentum computed from
   * the same mass and speed vary together:
   *
   * @code
   * // snippet-template: utility
   * const quantity mass = utility::measure(2.0, 0.02) * kg;
   * const quantity speed = utility::measure(3.0, 0.1) * (m / s);
   * const quantity energy = 0.5 * mass * speed * speed;
   * const quantity momentum = mass * speed;
   * // the off-diagonal entry of the covariance matrix the consumer receives
   * std::println("{::N[.4f]}", covariance(energy, momentum));  // 0.1254 kg² m³/s³
   * @endcode
   *
   * Each operand is read in its own unit, with no conversion. The origin of a point doesn't matter,
   * because it is exact.
   */
  template<typename Lhs, typename Rhs>
    requires(mp_units::Quantity<Lhs> || mp_units::QuantityPoint<Lhs>) && std::same_as<typename Lhs::rep, uncertain> &&
            (mp_units::Quantity<Rhs> || mp_units::QuantityPoint<Rhs>) && std::same_as<typename Rhs::rep, uncertain> &&
            detail::is_tracked<Model>
  [[nodiscard]] friend constexpr mp_units::quantity<Lhs::reference * Rhs::reference, value_type> covariance(
    const Lhs& lhs, const Rhs& rhs)
  {
    return {covariance(own_numerical_value(lhs), own_numerical_value(rhs)), Lhs::reference * Rhs::reference};
  }

  /**
   * The correlation coefficient of two tracked quantities or points, in [-1, 1]
   *
   * It says, without a unit, how strongly two results vary together, and so whether a consumer may
   * treat them as independent. Energy and momentum computed from the same mass and speed are almost
   * fully correlated:
   *
   * @code
   * // snippet-template: utility
   * const quantity mass = utility::measure(2.0, 0.02) * kg;
   * const quantity speed = utility::measure(3.0, 0.1) * (m / s);
   * std::println("{:.3f}", correlation(0.5 * mass * speed * speed, mass * speed));  // 0.990
   * @endcode
   *
   * Each operand is read in its own unit, with no conversion, so the origin of a point doesn't
   * matter. A NaN when either operand is exact.
   */
  template<typename Lhs, typename Rhs>
    requires(mp_units::Quantity<Lhs> || mp_units::QuantityPoint<Lhs>) && std::same_as<typename Lhs::rep, uncertain> &&
            (mp_units::Quantity<Rhs> || mp_units::QuantityPoint<Rhs>) && std::same_as<typename Rhs::rep, uncertain> &&
            detail::is_tracked<Model>
  [[nodiscard]] friend constexpr value_type correlation(const Lhs& lhs, const Rhs& rhs)
  {
    return correlation(own_numerical_value(lhs), own_numerical_value(rhs));
  }

  // Deferred reason 1 for both overloads of `uncertainty_component`.

  /**
   * The component of a tracked value that comes from one measurement
   *
   * `∂f/∂x · u(x)`, signed, for the measurement `input`, or zero when the value doesn't depend on
   * it (GUM 5.1.3). `input` depends on at most one source, such as a value returned by `measure()`
   * or a copy of one. A value converted through a measured constant, or a later input of
   * `measure_correlated`, usually depends on more. The first input of `measure_correlated` depends
   * on one source, and when that source also drives later inputs, its component isn't that input's
   * share.
   *
   * @code
   * // snippet-template: utility
   * const auto base = utility::measure(10.0, 0.1);
   * const auto height = utility::measure(5.0, 0.2);
   * const auto area = base * height / 2.;
   * std::println("{}", uncertainty_component(area, base));    // 0.25
   * std::println("{}", uncertainty_component(area, height));  // 1
   * @endcode
   */
  [[nodiscard]] friend constexpr value_type uncertainty_component(const uncertain& result, const uncertain& input)
    requires detail::is_tracked<Model>
  MP_UNITS_PRE_DEFERRED(input.state_.size <= 1)
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(input.state_.size <= 1);
    if (input.state_.size == 0) return value_type{0};
    for (std::size_t pos = 0; pos < result.state_.size; ++pos)
      if (result.state_.source[pos] == input.state_.source[0]) return result.state_.component[pos];
    return value_type{0};
  }

  /**
   * The component of a measured quantity that comes from one measured quantity
   *
   * The quantity form of `uncertainty_component`, in the unit of `result`.
   */
  template<typename Result, typename Input>
    requires mp_units::Quantity<Result> && mp_units::Quantity<Input> && std::same_as<typename Result::rep, uncertain> &&
             std::same_as<typename Input::rep, uncertain> && detail::is_tracked<Model>
  [[nodiscard]] friend constexpr mp_units::quantity<Result::reference, value_type> uncertainty_component(
    const Result& result, const Input& input)
    MP_UNITS_PRE_DEFERRED(input.numerical_value_ref_in(Input::unit).state_.size <= 1)
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(input.numerical_value_ref_in(Input::unit).state_.size <= 1);
    return {
      uncertainty_component(result.numerical_value_ref_in(Result::unit), input.numerical_value_ref_in(Input::unit)),
      Result::reference};
  }

  // Deferred reason 1 for every hidden friend below that takes a coverage factor.

  /**
   * Checks whether two measured values agree within their uncertainties
   *
   * Metrological compatibility (VIM 2.47): `|x - y| <= k·u(x - y)`. With the `independent` model
   * `u(x - y) = √(σ_x² + σ_y²)`; with `tracked` the correlation between the two values is taken
   * into account, so two results derived from the same measurement are compared correctly. An
   * exact value is the case `σ = 0`, so the same function checks a measurement against a
   * reference value. Unlike `==`, the relation is not transitive.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // two laboratories measure the same acceleration of free fall
   * utility::uncertain lab_a{9.81, 0.02};
   * utility::uncertain lab_b{9.86, 0.02};
   * bool agree = metrologically_compatible(lab_a, lab_b);                   // true
   * bool agree_at_one_sigma = metrologically_compatible(lab_a, lab_b, 1.);  // false
   * @endcode
   *
   * @param lhs the first value
   * @param rhs the second value
   * @param coverage_factor the coverage factor `k`, `2` (about 95 % for a normal distribution) by
   *        default, which must not be negative
   * @return `true` if the central values differ by at most `k` times the standard uncertainty of
   *         their difference
   *
   * @see @ref certainly_within for comparing a measured value with the limits of a specification
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  [[nodiscard]] friend constexpr bool metrologically_compatible(const uncertain& lhs, const uncertain& rhs,
                                                                value_type coverage_factor = static_cast<value_type>(2))
    MP_UNITS_PRE_DEFERRED(!(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(coverage_factor < representation_values<value_type>::zero()));
    using std::abs;
    const uncertain difference = lhs - rhs;
    return abs(difference.central_value()) <= coverage_factor * difference.standard_uncertainty();
  }

  /**
   * Checks whether the whole expanded uncertainty interval lies within the limits
   *
   * Conformity with a specification (JCGM 106): the value is accepted only if
   * `[value - U, value + U]`, with `U = k·σ`, fits inside the limits.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * utility::uncertain diameter{10.04, 0.01};
   * bool accepted = certainly_within(diameter, 9.95, 10.05);  // false, 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured value
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, `2` (about 95 % for a normal distribution) by
   *        default, which must not be negative
   * @return `true` if `[value - U, value + U]` lies within `[lower_limit, upper_limit]`
   *
   * @see @ref possibly_within for the interval that only has to overlap the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  [[nodiscard]] friend constexpr bool certainly_within(const uncertain& val, const value_type& lower_limit,
                                                       const value_type& upper_limit,
                                                       value_type coverage_factor = static_cast<value_type>(2))
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const value_type expanded = val.expanded_uncertainty(coverage_factor);
    return lower_limit <= val.central_value() - expanded && val.central_value() + expanded <= upper_limit;
  }

  /**
   * Checks whether the expanded uncertainty interval overlaps the limits
   *
   * It returns `true` when the interval `[value - U, value + U]`, with `U = k·σ`, has at least
   * one point in common with the limits, so the value can't be rejected as outside them.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * utility::uncertain diameter{10.04, 0.01};
   * bool not_rejected = possibly_within(diameter, 9.95, 10.05);  // true, although 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured value
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, `2` (about 95 % for a normal distribution) by
   *        default, which must not be negative
   * @return `true` if `[value - U, value + U]` overlaps `[lower_limit, upper_limit]`
   *
   * @see @ref certainly_within for the interval that has to lie within the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  [[nodiscard]] friend constexpr bool possibly_within(const uncertain& val, const value_type& lower_limit,
                                                      const value_type& upper_limit,
                                                      value_type coverage_factor = static_cast<value_type>(2))
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const value_type expanded = val.expanded_uncertainty(coverage_factor);
    return val.central_value() - expanded <= upper_limit && lower_limit <= val.central_value() + expanded;
  }

  /**
   * Checks whether two measured quantities, or two measured points, agree within their
   * uncertainties for a given coverage factor
   *
   * The quantity form of `metrologically_compatible`. Both operands are converted to their
   * common unit by `lhs - rhs`, including the uncertainty of a conversion factor built from a
   * measured constant. An operand may be exact, with `value_type` as its representation.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity measured = utility::uncertain{9.812, 0.002} * (m / s2);
   * quantity standard = 9.80665 * (m / s2);
   * bool agree = metrologically_compatible(measured, standard, 3.);  // true, 0.00535 ≤ 3 × 0.002
   * @endcode
   *
   * @param lhs the first quantity or point
   * @param rhs the second quantity or point
   * @param coverage_factor the coverage factor `k`, which must not be negative
   * @return `true` if the central values differ by at most `k` times the standard uncertainty of
   *         their difference
   *
   * @tparam Lhs the type of the first quantity or point
   * @tparam Rhs the type of the second quantity or point
   *
   * @see @ref certainly_within for comparing a measured value with the limits of a specification
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Lhs, typename Rhs>
    requires((mp_units::Quantity<Lhs> && mp_units::Quantity<Rhs>) ||
             (mp_units::QuantityPoint<Lhs> && mp_units::QuantityPoint<Rhs>)) &&
            detail::MeasuredOrExact<Lhs, uncertain> && detail::MeasuredOrExact<Rhs, uncertain> &&
            requires(const Lhs& lhs, const Rhs& rhs) { lhs - rhs; }
  [[nodiscard]] friend constexpr bool metrologically_compatible(const Lhs& lhs, const Rhs& rhs,
                                                                value_type coverage_factor)
    MP_UNITS_PRE_DEFERRED(!(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(coverage_factor < representation_values<value_type>::zero()));
    const auto difference = lhs - rhs;
    return metrologically_compatible(difference.numerical_value_ref_in(difference.unit),
                                     representation_values<value_type>::zero(), coverage_factor);
  }

  // The coverage factor of the quantity forms defaults through an overload: MSVC 19.51 rejects
  // a default argument of a template hidden friend that names a type (C2061).

  /**
   * Checks whether two measured quantities, or two measured points, agree within their
   * uncertainties
   *
   * The coverage factor is `2`, about 95 % for a normal distribution. Points with different
   * origins can be compared when the origins share an absolute origin, as those of °C and K do:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity_point room = point<deg_C>(utility::uncertain{20.0, 0.1});
   * bool agree = metrologically_compatible(room, point<K>(293.3));  // true, 0.15 K ≤ 2 × 0.1 K
   * @endcode
   *
   * @param lhs the first quantity or point
   * @param rhs the second quantity or point
   * @return `true` if the central values differ by at most twice the standard uncertainty of
   *         their difference
   *
   * @tparam Lhs the type of the first quantity or point
   * @tparam Rhs the type of the second quantity or point
   *
   * @see @ref certainly_within for comparing a measured value with the limits of a specification
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Lhs, typename Rhs>
    requires((mp_units::Quantity<Lhs> && mp_units::Quantity<Rhs>) ||
             (mp_units::QuantityPoint<Lhs> && mp_units::QuantityPoint<Rhs>)) &&
            detail::MeasuredOrExact<Lhs, uncertain> && detail::MeasuredOrExact<Rhs, uncertain> &&
            requires(const Lhs& lhs, const Rhs& rhs) { lhs - rhs; }
  [[nodiscard]] friend constexpr bool metrologically_compatible(const Lhs& lhs, const Rhs& rhs)
  {
    return metrologically_compatible(lhs, rhs, static_cast<value_type>(2));
  }

  /**
   * Checks whether the whole expanded uncertainty interval of a measured quantity, or of a
   * measured point, lies within the limits for a given coverage factor
   *
   * The quantity form of `certainly_within`. The limits are taken as exact (only the central
   * value of an uncertain limit is used), and are compared with the value in their common unit.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity diameter = utility::uncertain{10.035, 0.01} * mm;
   * bool accepted = certainly_within(diameter, 9.95 * mm, 10.05 * mm, 1.);  // true, 10.035 + 0.01 < 10.05
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, which must not be negative
   * @return `true` if `val ± k·σ` lies within `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref possibly_within for the interval that only has to overlap the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool certainly_within(const Val& val, const Lower& lower_limit,
                                                       const Upper& upper_limit, value_type coverage_factor)
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const auto expanded = expanded_quantity(val, coverage_factor);
    return lower_limit <= val - expanded && val + expanded <= upper_limit;
  }

  /**
   * Checks whether the whole expanded uncertainty interval of a measured quantity, or of a
   * measured point, lies within the limits
   *
   * The coverage factor is `2`, about 95 % for a normal distribution. The limits are taken as
   * exact (only the central value of an uncertain limit is used), and are compared with the value
   * in their common unit:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * quantity diameter = utility::uncertain{10.04, 0.01} * mm;
   * bool accepted = certainly_within(diameter, 9.95 * mm, 10.05 * mm);  // false, 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @return `true` if `val ± 2σ` lies within `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref possibly_within for the interval that only has to overlap the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool certainly_within(const Val& val, const Lower& lower_limit,
                                                       const Upper& upper_limit)
  {
    return certainly_within(val, lower_limit, upper_limit, static_cast<value_type>(2));
  }

  /**
   * Checks whether the expanded uncertainty interval of a measured quantity, or of a measured
   * point, overlaps the limits for a given coverage factor
   *
   * The quantity form of `possibly_within`. The limits are taken as exact (only the central
   * value of an uncertain limit is used), and are compared with the value in their common unit.
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity diameter = utility::uncertain{10.04, 0.01} * mm;
   * bool not_rejected = possibly_within(diameter, 9.95 * mm, 10.05 * mm, 3.);  // true
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @param coverage_factor the coverage factor `k`, which must not be negative
   * @return `true` if `val ± k·σ` overlaps `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref certainly_within for the interval that has to lie within the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool possibly_within(const Val& val, const Lower& lower_limit,
                                                      const Upper& upper_limit, value_type coverage_factor)
    MP_UNITS_PRE_DEFERRED(!(upper_limit < lower_limit) &&
                          !(coverage_factor < representation_values<value_type>::zero()))
  {
    MP_UNITS_PRE_DEFERRED_COMPAT(!(upper_limit < lower_limit) &&
                                 !(coverage_factor < representation_values<value_type>::zero()));
    const auto expanded = expanded_quantity(val, coverage_factor);
    return val - expanded <= upper_limit && lower_limit <= val + expanded;
  }

  /**
   * Checks whether the expanded uncertainty interval of a measured quantity, or of a measured
   * point, overlaps the limits
   *
   * The coverage factor is `2`, about 95 % for a normal distribution. The limits are taken as
   * exact (only the central value of an uncertain limit is used), and are compared with the value
   * in their common unit:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // a shaft specified as 10 ± 0.05 mm, read by a gauge with a standard uncertainty of 0.01 mm
   * quantity diameter = utility::uncertain{10.04, 0.01} * mm;
   * bool not_rejected = possibly_within(diameter, 9.95 * mm, 10.05 * mm);  // true, although 10.04 + 2 × 0.01 > 10.05
   * @endcode
   *
   * @param val the measured quantity or point
   * @param lower_limit the lowest value the specification accepts
   * @param upper_limit the highest value the specification accepts, which must not be below
   *        `lower_limit`
   * @return `true` if `val ± 2σ` overlaps `[lower_limit, upper_limit]`
   *
   * @tparam Val the type of the measured quantity or point
   * @tparam Lower the type of the lower limit
   * @tparam Upper the type of the upper limit
   *
   * @see @ref certainly_within for the interval that has to lie within the limits
   * @see @ref metrologically_compatible for comparing two measured values
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<typename Val, typename Lower, typename Upper>
    requires detail::BoundedBy<Val, Lower, Upper, uncertain>
  [[nodiscard]] friend constexpr bool possibly_within(const Val& val, const Lower& lower_limit,
                                                      const Upper& upper_limit)
  {
    return possibly_within(val, lower_limit, upper_limit, static_cast<value_type>(2));
  }

  // Every operation below is written once, as its value, the same function on plain values, and one
  // linear map per operand (the partial derivative applied to an uncertainty component). The
  // correlation model decides what it uses: the linear models combine the mapped components, and a
  // sampling model would apply the function to each sample. The maps keep the evaluation order of
  // the classic formulas quoted in their comments, so the `independent` model computes them bit for
  // bit.

  /// Unary negation (uncertainty unchanged)
  [[nodiscard]] constexpr uncertain operator-() const
  {
    return {value_type(-central_value()),
            model_traits::apply(
              central_value(), state_, [](const value_type& sample) { return value_type(-sample); },
              [](const value_type& term) { return -term; })};
  }

  /**
   * Addition of two uncertain values
   * @note With `independent`: σ² = σ_x² + σ_y²
   */
  [[nodiscard]] friend constexpr uncertain operator+(const uncertain& lhs, const uncertain& rhs)
  {
    return {lhs.central_value() + rhs.central_value(),
            model_traits::combine(
              lhs.central_value(), lhs.state_, rhs.central_value(), rhs.state_,
              [](const value_type& lhs_sample, const value_type& rhs_sample) { return lhs_sample + rhs_sample; },
              [](const value_type& term) { return term; }, [](const value_type& term) { return term; })};
  }

  /**
   * Subtraction of two uncertain values
   * @note With `independent`: σ² = σ_x² + σ_y², which is wrong for correlated values (`x - x`);
   *       `tracked` gives `0 ± 0` there.
   */
  [[nodiscard]] friend constexpr uncertain operator-(const uncertain& lhs, const uncertain& rhs)
  {
    return {lhs.central_value() - rhs.central_value(),
            model_traits::combine(
              lhs.central_value(), lhs.state_, rhs.central_value(), rhs.state_,
              [](const value_type& lhs_sample, const value_type& rhs_sample) { return lhs_sample - rhs_sample; },
              [](const value_type& term) { return term; }, [](const value_type& term) { return -term; })};
  }

  /**
   * Multiplication of two uncertain values
   *
   * @note With `independent`: σ_f² = (y·σ_x)² + (x·σ_y)²
   * @note This is the absolute form of `(σ_f/f)² = (σ_x/x)² + (σ_y/y)²`. The two agree for
   *       non-zero operands, but the relative form divides by the value, so it yields NaN when
   *       an operand is zero (`0 ± 0.1` is a perfectly ordinary measurement).
   */
  [[nodiscard]] friend constexpr uncertain operator*(const uncertain& lhs, const uncertain& rhs)
  {
    return {lhs.central_value() * rhs.central_value(),
            model_traits::combine(
              lhs.central_value(), lhs.state_, rhs.central_value(), rhs.state_,
              [](const value_type& lhs_sample, const value_type& rhs_sample) { return lhs_sample * rhs_sample; },
              [&](const value_type& term) { return rhs.central_value() * term; },
              [&](const value_type& term) { return lhs.central_value() * term; })};
  }

  /**
   * Multiplication by an exact scalar
   * @note The scalar is treated as exact (no uncertainty). Formula: σ_f = |k| × σ_x
   */
  [[nodiscard]] friend constexpr uncertain operator*(const uncertain& lhs,
                                                     const std::convertible_to<value_type> auto& value)
  {
    return {static_cast<value_type>(lhs.central_value() * value),
            model_traits::apply(
              lhs.central_value(), lhs.state_,
              [&](const value_type& sample) { return static_cast<value_type>(sample * value); },
              [&](const value_type& term) { return static_cast<value_type>(value * term); })};
  }

  /// Multiplication by an exact scalar (commutative)
  [[nodiscard]] friend constexpr uncertain operator*(const std::convertible_to<value_type> auto& value,
                                                     const uncertain& rhs)
  {
    return {static_cast<value_type>(value * rhs.central_value()),
            model_traits::apply(
              rhs.central_value(), rhs.state_,
              [&](const value_type& sample) { return static_cast<value_type>(value * sample); },
              [&](const value_type& term) { return static_cast<value_type>(value * term); })};
  }

  /**
   * Division of two uncertain values
   *
   * @note With `independent`: σ_f² = (σ_x/y)² + (x·σ_y/y²)²
   * @note The absolute form is used for the same reason as in `operator*`: it stays well-defined
   *       for a zero numerator.
   */
  [[nodiscard]] friend constexpr uncertain operator/(const uncertain& lhs, const uncertain& rhs)
  {
    const value_type val = lhs.central_value() / rhs.central_value();
    return {val, model_traits::combine(
                   lhs.central_value(), lhs.state_, rhs.central_value(), rhs.state_,
                   [](const value_type& lhs_sample, const value_type& rhs_sample) { return lhs_sample / rhs_sample; },
                   [&](const value_type& term) { return term / rhs.central_value(); },
                   [&](const value_type& term) { return value_type(-(val * (term / rhs.central_value()))); })};
  }

  /**
   * Division by an exact scalar
   * @note The scalar is treated as exact (no uncertainty). Formula: σ_f = σ_x / |k|
   */
  [[nodiscard]] friend constexpr uncertain operator/(const uncertain& lhs,
                                                     const std::convertible_to<value_type> auto& value)
  {
    return {static_cast<value_type>(static_cast<value_type>(lhs.central_value()) / value),
            model_traits::apply(
              lhs.central_value(), lhs.state_,
              [&](const value_type& sample) { return static_cast<value_type>(sample / value); },
              [&](const value_type& term) { return static_cast<value_type>(term / value); })};
  }

  /**
   * Division of an exact scalar by an uncertain value
   * @note Formula: σ_f = |f| × (σ_x / x)
   */
  [[nodiscard]] friend constexpr uncertain operator/(const std::convertible_to<value_type> auto& value,
                                                     const uncertain& rhs)
  {
    const auto val = static_cast<value_type>(value / rhs.central_value());
    return {val, model_traits::apply(
                   rhs.central_value(), rhs.state_,
                   [&](const value_type& sample) { return static_cast<value_type>(value / sample); },
                   [&](const value_type& term) { return value_type(-(val * (term / rhs.central_value()))); })};
  }

  // Each compound assignment is the binary operation assigned back, so a value keeps the identity of
  // the sources it depends on: `x -= x` is `0 ± 0` with `tracked`. A `quantity` with an uncertain
  // representation needs them for its own compound assignments, and so does a bounds policy that
  // wraps a point into its range.

  /// `lhs = lhs + rhs`
  constexpr uncertain& operator+=(const uncertain& rhs) &
  {
    *this = *this + rhs;
    return *this;
  }

  /// `lhs = lhs - rhs`
  constexpr uncertain& operator-=(const uncertain& rhs) &
  {
    *this = *this - rhs;
    return *this;
  }

  /// `lhs = lhs * rhs`
  constexpr uncertain& operator*=(const uncertain& rhs) &
  {
    *this = *this * rhs;
    return *this;
  }

  /// `lhs = lhs * value`, with an exact scalar
  constexpr uncertain& operator*=(const std::convertible_to<value_type> auto& value) &
  {
    *this = *this * value;
    return *this;
  }

  /// `lhs = lhs / rhs`
  constexpr uncertain& operator/=(const uncertain& rhs) &
  {
    *this = *this / rhs;
    return *this;
  }

  /// `lhs = lhs / value`, with an exact scalar
  constexpr uncertain& operator/=(const std::convertible_to<value_type> auto& value) &
  {
    *this = *this / value;
    return *this;
  }

  /**
   * Scaling by the factor of a unit conversion
   *
   * Scales the value as the library scales a floating-point number, and adds the uncertainty of the
   * factor, which a factor built from measured constants has. The `independent` model takes the two
   * as independent, so they combine in quadrature: `σ' = √(σ² + (x·u_r)²)`. Because of that,
   * converting back into the constant's own unit adds the uncertainty again instead of removing it.
   * The `tracked` model adds one component per source of the factor's uncertainty. A constant met in
   * two conversions is therefore one source, and its contributions cancel in the ratio of two such
   * values.
   * User code doesn't need to call this operator. A unit conversion calls it:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the gravitational parameter of a 1000 kg body
   * quantity mass = 1000. * kg;
   * quantity parameter = utility::uncertain{1.0} * codata::newtonian_constant_of_gravitation * mass;
   * quantity in_si = parameter.in(m3 / s2);  // 6.6743e-08 ± 1.5e-12 m³/s²
   * @endcode
   *
   * @param lhs the value to scale
   * @tparam M the conversion factor
   * @return `lhs` scaled by the factor, with the uncertainty of the factor combined with its own
   *
   * @see [Measurement Uncertainty](docs:how_to_guides/advanced_usage/working_with_measurement_uncertainty)
   */
  template<UnitMagnitude M>
  [[nodiscard]] friend constexpr uncertain operator*(const uncertain& lhs, M)
  {
    uncertain scaled = mp_units::detail::scale_fp<M{}>(lhs);
    if constexpr (detail::is_tracked<Model>) {
      constexpr const auto& sources = mp_units::detail::magnitude_uncertainty_sources<M{}>;
      if constexpr (sources.size() == 0)
        return scaled;
      else
        return {scaled.central_value(), model_traits::fold_constants(scaled.state_, scaled.central_value(), sources)};
    } else {
      constexpr long double factor_uncertainty = mp_units::relative_standard_uncertainty<long double>(M{});
      if constexpr (factor_uncertainty == 0.0L)
        return scaled;
      else {
        using std::hypot;
        return {scaled.central_value(), state_type{static_cast<value_type>(hypot(
                                          static_cast<long double>(scaled.standard_uncertainty()),
                                          static_cast<long double>(scaled.central_value()) * factor_uncertainty))}};
      }
    }
  }

  /**
   * Comparison of two uncertain values
   *
   * `RealScalar` requires `std::totally_ordered`, so a real scalar representation cannot opt out
   * of ordering. Both the order and equality compare the central values only, so two values with
   * the same central value and different uncertainties are equal, and the order is at most a weak
   * one. A comparison with an exact value, such as a bound or zero, depends on the central value
   * alone. The comparison is not statistical: two values with different central values compare as
   * unequal even when their uncertainty intervals overlap. `metrologically_compatible` tells whether
   * two values agree within their uncertainties, and `certainly_within` and `possibly_within` tell
   * whether a value lies within limits. Compare `standard_uncertainty()` to tell two values with the same
   * central value apart.
   */
  [[nodiscard]] friend constexpr bool operator==(const uncertain& lhs, const uncertain& rhs)
  {
    return lhs.central_value() == rhs.central_value();
  }

  [[nodiscard]] friend constexpr std::common_comparison_category_t<std::compare_three_way_result_t<value_type>,
                                                                   std::weak_ordering>
  operator<=>(const uncertain& lhs, const uncertain& rhs)
  {
    return lhs.central_value() <=> rhs.central_value();
  }

  friend std::ostream& operator<<(std::ostream& os, const uncertain& arg)
  {
    return os << arg.central_value() << " ± " << arg.standard_uncertainty();
  }

  /**
   * Computes the absolute value of an uncertain value
   *
   * The uncertainty is unchanged. The derivative is ±1, and at zero the sign of the value decides.
   * @ref mp_units::abs calls it for a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity offset = utility::uncertain{-0.3, 0.05} * mm;
   * quantity misalignment = abs(offset);  // 0.3 ± 0.05 mm
   * @endcode
   *
   * @param arg the value to take the absolute value of
   * @return The absolute value of `arg`, with the uncertainty of `arg`
   */
  [[nodiscard]] friend constexpr uncertain abs(const uncertain& arg)
    requires requires { abs(arg.central_value()); } || requires { std::abs(arg.central_value()); }
  {
    using std::abs;
    const bool negative = arg.central_value() < representation_values<value_type>::zero();
    return {abs(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(abs(sample)); },
              [&](const value_type& term) { return negative ? value_type(-term) : term; })};
  }

  /**
   * Raises an uncertain value to an exact power
   *
   * The uncertainty propagates as `σ_f = |n·f/x·σ_x|`, so for a non-zero `x` the relative
   * uncertainty is multiplied by `|n|`. @ref mp_units::pow calls it for a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // radiated power grows with the fourth power of the temperature
   * quantity temperature = delta<K>(utility::uncertain{300., 3.});
   * quantity fourth_power = pow<4>(temperature);  // 8.1e+09 ± 3.24e+08 K⁴
   * @endcode
   *
   * @param base the base
   * @param exponent the exponent, which carries no uncertainty
   * @return `base` raised to the power `exponent`
   */
  template<typename Exponent>
  [[nodiscard]] friend constexpr uncertain pow(const uncertain& base, const Exponent& exponent)
    requires requires { pow(base.central_value(), exponent); } || requires { std::pow(base.central_value(), exponent); }
  {
    using std::pow;
    // the exponent keeps its own type, so a fractional one isn't truncated for an integral value
    // type, and the `double` that `std::pow` then returns is converted back to the value type
    const auto val = static_cast<value_type>(pow(base.central_value(), exponent));
    const auto eval = [&](const value_type& sample) { return static_cast<value_type>(pow(sample, exponent)); };
    // `n·f/x` is `0/0` at zero, so the derivative is computed directly there
    if (base.central_value() == representation_values<value_type>::zero()) {
      const auto slope = static_cast<value_type>(exponent * pow(base.central_value(), exponent - value_type{1}));
      return {val, model_traits::apply(base.central_value(), base.state_, eval,
                                       [&](const value_type& term) { return static_cast<value_type>(slope * term); })};
    }
    return {val, model_traits::apply(base.central_value(), base.state_, eval, [&](const value_type& term) {
              return static_cast<value_type>(exponent * val / base.central_value() * term);
            })};
  }

  /**
   * Computes the square root of an uncertain value
   *
   * The uncertainty propagates as `σ_f = σ_x / (2√x)`, so the relative uncertainty is halved.
   * @ref mp_units::sqrt calls it for a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity area = isq::area(utility::uncertain{16., 0.4} * m2);
   * quantity side = sqrt(area);  // 4 ± 0.05 m
   * @endcode
   *
   * @param arg the radicand
   * @return The square root of `arg`
   */
  [[nodiscard]] friend constexpr uncertain sqrt(const uncertain& arg)
    requires requires { sqrt(arg.central_value()); } || requires { std::sqrt(arg.central_value()); }
  {
    using std::sqrt;
    const auto val = sqrt(arg.central_value());
    return {val, model_traits::apply(
                   arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(sqrt(sample)); },
                   [&](const value_type& term) { return term / (value_type{2} * val); })};
  }

  /**
   * Computes e raised to the power of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |f·σ_x|`, so the relative uncertainty of the result is
   * the absolute uncertainty of the exponent. The first-order approximation therefore needs a
   * small `σ_x`, whatever the value of `x`. Argument-dependent lookup finds it for the number of
   * a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the voltage left on a capacitor 3 ms into a discharge with a measured time constant
   * quantity elapsed = 3. * ms;
   * quantity time_constant = utility::uncertain{2., 0.1} * ms;
   * quantity voltage = 12. * V * exp((-elapsed / time_constant).numerical_value_in(one));  // ≈ 2.68 ± 0.2 V
   * @endcode
   *
   * @param arg the exponent
   * @return The number e raised to the power of `arg`
   */
  [[nodiscard]] friend constexpr uncertain exp(const uncertain& arg)
    requires requires { exp(arg.central_value()); } || requires { std::exp(arg.central_value()); }
  {
    using std::exp;
    const auto val = exp(arg.central_value());
    return {val, model_traits::apply(
                   arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(exp(sample)); },
                   [&](const value_type& term) { return val * term; })};
  }

  /**
   * Computes the natural logarithm of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |σ_x / x|`, so the relative uncertainty of the argument
   * becomes the absolute uncertainty of the result:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the decay constant of a source whose count rate fell to a quarter in 10 s
   * utility::uncertain count_ratio{4., 0.1};
   * quantity elapsed = 10. * s;
   * quantity decay_constant = log(count_ratio) / elapsed;  // 0.138629 ± 0.0025 1/s
   * @endcode
   *
   * @param arg the argument
   * @return The natural logarithm of `arg`
   *
   * @see @ref log10 for the common logarithm
   * @see @ref log2 for the binary logarithm
   */
  [[nodiscard]] friend constexpr uncertain log(const uncertain& arg)
    requires requires { log(arg.central_value()); } || requires { std::log(arg.central_value()); }
  {
    using std::log;
    return {log(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(log(sample)); },
              [&](const value_type& term) { return term / arg.central_value(); })};
  }

  /**
   * Computes the common (base-10) logarithm of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |σ_x / (x·ln 10)|`:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the gain of an amplifier from a measured power ratio
   * utility::uncertain power_ratio{100., 5.};
   * auto gain_in_db = 10. * log10(power_ratio);  // 20 ± 0.217147
   * @endcode
   *
   * @param arg the argument
   * @return The common logarithm of `arg`
   *
   * @see @ref log for the natural logarithm
   * @see @ref log2 for the binary logarithm
   */
  [[nodiscard]] friend constexpr uncertain log10(const uncertain& arg)
    requires requires { log10(arg.central_value()); } || requires { std::log10(arg.central_value()); }
  {
    using std::log;
    using std::log10;
    return {log10(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(log10(sample)); },
              [&](const value_type& term) { return term / (arg.central_value() * log(value_type{10})); })};
  }

  /**
   * Computes the binary (base-2) logarithm of an uncertain value
   *
   * The uncertainty propagates as `σ_f = |σ_x / (x·ln 2)|`:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the number of doublings of a culture that grew eightfold
   * utility::uncertain growth{8., 0.4};
   * auto doublings = log2(growth);  // 3 ± 0.0721348
   * @endcode
   *
   * @param arg the argument
   * @return The binary logarithm of `arg`
   *
   * @see @ref log for the natural logarithm
   * @see @ref log10 for the common logarithm
   */
  [[nodiscard]] friend constexpr uncertain log2(const uncertain& arg)
    requires requires { log2(arg.central_value()); } || requires { std::log2(arg.central_value()); }
  {
    using std::log;
    using std::log2;
    return {log2(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(log2(sample)); },
              [&](const value_type& term) { return term / (arg.central_value() * log(value_type{2})); })};
  }

  /**
   * Computes the cube root of an uncertain value
   *
   * The uncertainty propagates as `σ_f = σ_x / (3·f²)`, so the relative uncertainty is divided
   * by three. @ref mp_units::cbrt calls it for a quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * quantity capacity = isq::volume(utility::uncertain{27., 0.27} * m3);
   * quantity edge = cbrt(capacity);  // 3 ± 0.01 m
   * @endcode
   *
   * @param arg the radicand
   * @return The cube root of `arg`
   */
  [[nodiscard]] friend constexpr uncertain cbrt(const uncertain& arg)
    requires requires { cbrt(arg.central_value()); } || requires { std::cbrt(arg.central_value()); }
  {
    using std::cbrt;
    const auto val = cbrt(arg.central_value());
    return {val, model_traits::apply(
                   arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(cbrt(sample)); },
                   [&](const value_type& term) { return term / (value_type{3} * val * val); })};
  }

  /**
   * Computes the sine of an uncertain angle in radians
   *
   * The uncertainty propagates as `σ_f = |cos(x)|·σ_x`. @ref si::sin calls it for an angle with
   * an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the height of a point sighted at a measured distance and elevation
   * quantity distance = utility::uncertain{100., 0.5} * m;
   * quantity elevation = utility::uncertain{0.3, 0.002} * rad;
   * quantity height = distance * si::sin(elevation);  // 29.552 ± 0.241536 m
   * @endcode
   *
   * @param arg the angle in radians
   * @return The sine of `arg`
   */
  [[nodiscard]] friend constexpr uncertain sin(const uncertain& arg)
    requires requires { sin(arg.central_value()); } || requires { std::sin(arg.central_value()); }
  {
    using std::cos;
    using std::sin;
    const auto derivative = cos(arg.central_value());
    return {sin(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(sin(sample)); },
              [&](const value_type& term) { return derivative * term; })};
  }

  /**
   * Computes the cosine of an uncertain angle in radians
   *
   * The uncertainty propagates as `σ_f = |sin(x)|·σ_x`. @ref si::cos calls it for an angle with
   * an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the horizontal distance to a point sighted at a measured distance and elevation
   * quantity distance = utility::uncertain{100., 0.5} * m;
   * quantity elevation = utility::uncertain{0.3, 0.002} * rad;
   * quantity horizontal = distance * si::cos(elevation);  // 95.5336 ± 0.481311 m
   * @endcode
   *
   * @param arg the angle in radians
   * @return The cosine of `arg`
   */
  [[nodiscard]] friend constexpr uncertain cos(const uncertain& arg)
    requires requires { cos(arg.central_value()); } || requires { std::cos(arg.central_value()); }
  {
    using std::cos;
    using std::sin;
    const auto derivative = value_type(-sin(arg.central_value()));
    return {cos(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(cos(sample)); },
              [&](const value_type& term) { return derivative * term; })};
  }

  /**
   * Computes the tangent of an uncertain angle in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / cos²(x)`. @ref si::tan calls it for an angle with
   * an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the height of a tower sighted from 50 m away
   * quantity baseline = 50. * m;
   * quantity elevation = utility::uncertain{0.6, 0.005} * rad;
   * quantity height = baseline * si::tan(elevation);  // 34.2068 ± 0.367011 m
   * @endcode
   *
   * @param arg the angle in radians
   * @return The tangent of `arg`
   */
  [[nodiscard]] friend constexpr uncertain tan(const uncertain& arg)
    requires requires { tan(arg.central_value()); } || requires { std::tan(arg.central_value()); }
  {
    using std::cos;
    using std::tan;
    const auto cos_val = cos(arg.central_value());
    return {tan(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(tan(sample)); },
              [&](const value_type& term) { return term / (cos_val * cos_val); })};
  }

  /**
   * Computes the arc sine of an uncertain value, in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / √(1 - x²)`. @ref si::asin calls it for a
   * _dimensionless_ quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the incline of a 5 m ladder whose top is measured at a height of 3 m
   * quantity height = utility::uncertain{3., 0.1} * m;
   * quantity ladder = 5. * m;
   * quantity incline = si::asin(height / ladder);  // 0.643501 ± 0.025 rad
   * @endcode
   *
   * @param arg the sine, in `[-1, 1]`
   * @return The arc sine of `arg`, in radians
   */
  [[nodiscard]] friend constexpr uncertain asin(const uncertain& arg)
    requires requires { asin(arg.central_value()); } || requires { std::asin(arg.central_value()); }
  {
    using std::asin;
    using std::sqrt;
    const auto root = sqrt(value_type{1} - arg.central_value() * arg.central_value());
    return {asin(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(asin(sample)); },
              [&](const value_type& term) { return term / root; })};
  }

  /**
   * Computes the arc cosine of an uncertain value, in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / √(1 - x²)`, the same as for @ref asin.
   * @ref si::acos calls it for a _dimensionless_ quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the incline of a 5 m ladder whose foot is measured 4 m from the wall
   * quantity foot = utility::uncertain{4., 0.1} * m;
   * quantity ladder = 5. * m;
   * quantity incline = si::acos(foot / ladder);  // 0.643501 ± 0.0333333 rad
   * @endcode
   *
   * @param arg the cosine, in `[-1, 1]`
   * @return The arc cosine of `arg`, in radians
   */
  [[nodiscard]] friend constexpr uncertain acos(const uncertain& arg)
    requires requires { acos(arg.central_value()); } || requires { std::acos(arg.central_value()); }
  {
    using std::acos;
    using std::sqrt;
    const auto root = sqrt(value_type{1} - arg.central_value() * arg.central_value());
    return {acos(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(acos(sample)); },
              [&](const value_type& term) { return value_type(-(term / root)); })};
  }

  /**
   * Computes the arc tangent of an uncertain value, in radians
   *
   * The uncertainty propagates as `σ_f = σ_x / (1 + x²)`. @ref si::atan calls it for a
   * _dimensionless_ quantity with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the pitch of a roof with a measured rise over a 4 m run
   * quantity rise = utility::uncertain{3., 0.1} * m;
   * quantity run = 4. * m;
   * quantity pitch = si::atan(rise / run);  // 0.643501 ± 0.016 rad
   * @endcode
   *
   * @param arg the tangent
   * @return The arc tangent of `arg`, in radians
   *
   * @see @ref atan2 for two measured legs
   */
  [[nodiscard]] friend constexpr uncertain atan(const uncertain& arg)
    requires requires { atan(arg.central_value()); } || requires { std::atan(arg.central_value()); }
  {
    using std::atan;
    const auto denominator = value_type{1} + arg.central_value() * arg.central_value();
    return {atan(arg.central_value()),
            model_traits::apply(
              arg.central_value(), arg.state_, [](const value_type& sample) { return value_type(atan(sample)); },
              [&](const value_type& term) { return term / denominator; })};
  }

  /**
   * Computes the arc tangent of `y/x` from two uncertain values, in radians
   *
   * The signs of both arguments select the quadrant, as for `std::atan2`. With the `independent`
   * model, the uncertainty propagates as `σ_f² = ((x·σ_y)² + (y·σ_x)²) / (x² + y²)²`.
   * @ref si::atan2 calls it for two quantities with an `uncertain` representation:
   *
   * @code{.cpp}
   * // snippet-template: codata
   * // the pitch of a roof with a measured rise and run
   * quantity rise = utility::uncertain{3., 0.1} * m;
   * quantity run = utility::uncertain{4., 0.1} * m;
   * quantity pitch = si::atan2(rise, run);  // 0.643501 ± 0.02 rad
   * @endcode
   *
   * @param lhs the `y` coordinate
   * @param rhs the `x` coordinate
   * @return The angle of the point `(x, y)` from the positive `x` axis, in radians
   *
   * @see @ref atan for a ratio
   */
  // Combined first and divided after (`post`), so that `independent` keeps `hypot(...) / (x² + y²)`
  // exactly.
  [[nodiscard]] friend constexpr uncertain atan2(const uncertain& lhs, const uncertain& rhs)
    requires requires { atan2(lhs.central_value(), rhs.central_value()); } ||
             requires { std::atan2(lhs.central_value(), rhs.central_value()); }
  {
    using std::atan2;
    const auto sum_of_squares = rhs.central_value() * rhs.central_value() + lhs.central_value() * lhs.central_value();
    return {atan2(lhs.central_value(), rhs.central_value()),
            model_traits::combine(
              lhs.central_value(), lhs.state_, rhs.central_value(), rhs.state_,
              [](const value_type& lhs_sample, const value_type& rhs_sample) {
                return value_type(atan2(lhs_sample, rhs_sample));
              },
              [&](const value_type& term) { return rhs.central_value() * term; },
              [&](const value_type& term) { return value_type(-(lhs.central_value() * term)); },
              [&](const value_type& term) { return term / sum_of_squares; })};
  }

private:
  template<typename OtherT, typename OtherModel>
    requires RealScalar<OtherT> && (!disable_representation<OtherT>) &&
             requires { representation_values<OtherT>::zero(); } && std::three_way_comparable<OtherT> &&
             detail::CorrelationModelFor<OtherModel, OtherT>
  friend class uncertain;
  friend struct detail::measurement_factory;

  [[nodiscard]] constexpr uncertain(value_type val, state_type st) : value_(std::move(val)), state_(std::move(st)) {}

  // the number of a measured quantity, or of a point from its own origin, in its own unit
  template<typename Val>
  [[nodiscard]] static constexpr const uncertain& own_numerical_value(const Val& val)
  {
    if constexpr (mp_units::QuantityPoint<Val>)
      return val.quantity_ref_from(Val::point_origin).numerical_value_ref_in(Val::unit);
    else
      return val.numerical_value_ref_in(Val::unit);
  }

  // `k·σ` of a measured quantity or point, as an exact quantity in its unit
  template<typename Val>
  [[nodiscard]] static constexpr auto expanded_quantity(const Val& val, const value_type& coverage_factor)
  {
    if constexpr (mp_units::QuantityPoint<Val>)
      return expanded_quantity(val.quantity_ref_from(Val::point_origin), coverage_factor);
    else
      return mp_units::quantity<Val::reference, value_type>{
        val.numerical_value_ref_in(Val::unit).expanded_uncertainty(coverage_factor), Val::reference};
  }

  value_type value_{};
  state_type state_{};
};

namespace detail {

// Creates measurements, for the free functions below; the only friend of `uncertain` outside it
struct measurement_factory {
  template<typename Model, typename T>
  [[nodiscard]] static constexpr uncertain<T, Model> single(T value, T standard_uncertainty, source_id src)
  {
    auto measured = correlation_model<Model>::measurement(value, std::move(standard_uncertainty), src);
    return {std::move(value), std::move(measured)};
  }

  // The covariance matrix is factored as `L·Lᵀ = Σ` (Cholesky), and value `i` depends on the
  // sources `j <= i` with the components `L[i][j]`.
  template<typename Model, typename T, std::size_t K>
  [[nodiscard]] static constexpr std::array<uncertain<T, Model>, K> correlated(
    const std::array<T, K>& values, const std::array<std::array<T, K>, K>& covariance,
    const std::array<source_id, K>& sources)
  {
    std::array<std::array<T, K>, K> factor{};
    for (std::size_t col = 0; col < K; ++col) {
      T diagonal = covariance[col][col];
      for (std::size_t inner = 0; inner < col; ++inner) diagonal -= factor[col][inner] * factor[col][inner];
      // a pivot that is negative beyond rounding means the matrix is not positive semi-definite;
      // one that is zero within rounding means the variable is a combination of the previous ones
      const T tolerance = T{4} * static_cast<T>(K) * std::numeric_limits<T>::epsilon() * covariance[col][col];
      MP_UNITS_ASSERT(!(diagonal < -tolerance));
      factor[col][col] = diagonal > tolerance ? detail::constexpr_sqrt(diagonal) : T{0};
      for (std::size_t row = col + 1; row < K; ++row) {
        T off_diagonal = covariance[row][col];
        for (std::size_t inner = 0; inner < col; ++inner) off_diagonal -= factor[row][inner] * factor[col][inner];
        factor[row][col] = factor[col][col] != T{0} ? off_diagonal / factor[col][col] : T{0};
      }
    }
    using traits = correlation_model<Model>;
    std::array<uncertain<T, Model>, K> res{};
    for (std::size_t row = 0; row < K; ++row) {
      // ids may come in any order, so the components are inserted in id order
      typename traits::template buffer<T, K> buf;
      for (std::size_t col = 0; col <= row; ++col) {
        if (factor[row][col] == T{0}) continue;
        std::size_t pos = buf.size;
        buf.push(sources[col], factor[row][col]);
        for (; pos > 0 && buf.source[pos] < buf.source[pos - 1]; --pos) {
          std::swap(buf.source[pos], buf.source[pos - 1]);
          std::swap(buf.component[pos], buf.component[pos - 1]);
        }
      }
      res[row] = uncertain<T, Model>(values[row], traits::compress(buf));
    }
    return res;
  }

  template<typename T, std::size_t K>
  [[nodiscard]] static constexpr std::array<std::array<T, K>, K> covariance_from(
    const std::array<T, K>& standard_uncertainties, const std::array<std::array<T, K>, K>& correlation)
  {
    std::array<std::array<T, K>, K> res{};
    for (std::size_t row = 0; row < K; ++row)
      for (std::size_t col = 0; col < K; ++col)
        res[row][col] = standard_uncertainties[row] * correlation[row][col] * standard_uncertainties[col];
    return res;
  }

  [[nodiscard]] static source_id next_id()
  {
    return process_wide_source_base +
           (process_wide_measurement_counter.fetch_add(1, std::memory_order_relaxed) & process_wide_sequence_mask);
  }

  template<std::size_t K>
  [[nodiscard]] static std::array<source_id, K> next_ids()
  {
    std::array<source_id, K> res{};
    for (source_id& src : res) src = next_id();
    return res;
  }
};

// explicit ids: below 2³², and pairwise distinct
template<std::size_t K>
[[nodiscard]] constexpr bool valid_explicit_sources(const std::array<source_id, K>& ids)
{
  for (std::size_t pos = 0; pos < K; ++pos) {
    if (ids[pos] > max_explicit_source) return false;
    for (std::size_t other = 0; other < pos; ++other)
      if (ids[other] == ids[pos]) return false;
  }
  return true;
}

}  // namespace detail

/**
 * A new measurement, independent of all others
 *
 * Its identity comes from a process-wide counter, so measurements created through one copy of the
 * counter never share one. A shared library built with hidden visibility, or a Windows DLL, has its
 * own copy of the counter, and measurements from two such libraries can share an identity. In a
 * single-threaded program the same sequence of calls gives the same identities on every run.
 * Copies of the value keep the identity, so a calculation knows when two values depend on the
 * same measurement. In constant evaluation there is no counter, and the overload taking an
 * explicit `source_id` is used instead.
 *
 * @code
 * // snippet-template: utility
 * const auto reading = utility::measure(10.0, 1.0);
 * std::println("{}", reading - reading);  // 0 ± 0
 * std::println("{}", reading * reading);  // 100 ± 20
 * @endcode
 *
 * @tparam Model the correlation model of the result, `tracked<>` by default
 * @param value The central value
 * @param standard_uncertainty The absolute standard uncertainty (must be non-negative)
 */
MP_UNITS_EXPORT template<typename Model = tracked<>, typename T>
[[nodiscard]] uncertain<T, Model> measure(T value, T standard_uncertainty)
  MP_UNITS_PRE(!(standard_uncertainty < representation_values<T>::zero()))
{
  MP_UNITS_EXPECTS(!(standard_uncertainty < representation_values<T>::zero()));
  if constexpr (std::same_as<Model, independent>)
    return uncertain<T, Model>(std::move(value), std::move(standard_uncertainty));
  else
    return detail::measurement_factory::single<Model>(std::move(value), std::move(standard_uncertainty),
                                                      detail::measurement_factory::next_id());
}

/**
 * A new measurement with an identity chosen by the caller
 *
 * For constant evaluation, where `measure(value, u)` has no counter to take an identity from, and
 * for a measurement whose identity comes from outside the program, such as a value read back
 * together with its id. The caller guarantees that no other measurement uses the same id. Ids
 * below 2³² are available for this, and `measure(value, u)` never issues them.
 *
 * @code
 * // snippet-template: utility
 * constexpr double difference = [] {
 *   const auto reading = utility::measure(10.0, 1.0, utility::source_id{1});
 *   return (reading - reading).standard_uncertainty();
 * }();
 * static_assert(difference == 0.0);
 * @endcode
 *
 * @tparam Model the correlation model of the result, `tracked<>` by default
 * @param value The central value
 * @param standard_uncertainty The absolute standard uncertainty (must be non-negative)
 * @param id The identity of the measurement, below 2³²
 */
// The id is taken as exactly `source_id`, so that a stray third number (`measure(1.0, 0.1, 0.5)`)
// does not convert to an id.
MP_UNITS_EXPORT template<typename Model = tracked<>, typename T>
  requires detail::is_tracked<Model>
[[nodiscard]] constexpr uncertain<T, Model> measure(T value, T standard_uncertainty, std::same_as<source_id> auto id)
  MP_UNITS_PRE(!(standard_uncertainty < representation_values<T>::zero()) && id <= detail::max_explicit_source)
{
  MP_UNITS_EXPECTS(!(standard_uncertainty < representation_values<T>::zero()) && id <= detail::max_explicit_source);
  return detail::measurement_factory::single<Model>(std::move(value), std::move(standard_uncertainty), id);
}

/**
 * Takes an independent value as a new measurement
 *
 * This is the only way from the `independent` model to a tracked one. The value has no identity,
 * so it gets a new one. Taking the same value twice creates two independent measurements.
 */
MP_UNITS_EXPORT template<typename Model = tracked<>, typename T>
[[nodiscard]] uncertain<T, Model> as_measurement(const uncertain<T, independent>& val)
{
  return measure<Model>(val.central_value(), val.standard_uncertainty());
}

/**
 * Measurements with a known covariance matrix
 *
 * The matrix is factored as `L·Lᵀ = Σ` (Cholesky), and value `i` depends on new independent
 * sources `j <= i` with the components `L[i][j]`. The results reproduce the variances and
 * covariances of the matrix, and every later calculation honours them. Their uncertainty budgets
 * are expressed in those factor sources, not in the inputs, and depend on the order of the inputs.
 *
 * @param values The central values
 * @param covariance The covariance matrix, symmetric and positive semi-definite
 */
MP_UNITS_EXPORT template<typename Model = tracked<>, typename T, std::size_t K>
  requires detail::is_tracked<Model> && (K <= detail::tracked_capacity<Model>)
[[nodiscard]] std::array<uncertain<T, Model>, K> measure_correlated(const std::array<T, K>& values,
                                                                    const std::array<std::array<T, K>, K>& covariance)
{
  return detail::measurement_factory::correlated<Model>(values, covariance, detail::measurement_factory::next_ids<K>());
}

/**
 * Measurements with a known covariance matrix, with the identities of the factor sources chosen
 * by the caller
 *
 * The form of `measure_correlated` for constant evaluation. The ids are below 2³² and distinct.
 */
MP_UNITS_EXPORT template<typename Model = tracked<>, typename T, std::size_t K>
  requires detail::is_tracked<Model> && (K <= detail::tracked_capacity<Model>)
[[nodiscard]] constexpr std::array<uncertain<T, Model>, K> measure_correlated(
  const std::array<T, K>& values, const std::array<std::array<T, K>, K>& covariance,
  const std::array<source_id, K>& ids) MP_UNITS_PRE(detail::valid_explicit_sources(ids))
{
  MP_UNITS_EXPECTS(detail::valid_explicit_sources(ids));
  return detail::measurement_factory::correlated<Model>(values, covariance, ids);
}

/**
 * Measurements with known standard uncertainties and correlation coefficients
 *
 * The form a fit report usually gives. Equivalent to `measure_correlated` with the covariance
 * matrix `u[i]·r[i][j]·u[j]`.
 *
 * @param values The central values
 * @param standard_uncertainties The absolute standard uncertainties
 * @param correlation The correlation matrix: symmetric, ones on the diagonal, positive
 *        semi-definite
 */
MP_UNITS_EXPORT template<typename Model = tracked<>, typename T, std::size_t K>
  requires detail::is_tracked<Model> && (K <= detail::tracked_capacity<Model>)
[[nodiscard]] std::array<uncertain<T, Model>, K> measure_correlated(const std::array<T, K>& values,
                                                                    const std::array<T, K>& standard_uncertainties,
                                                                    const std::array<std::array<T, K>, K>& correlation)
{
  return measure_correlated<Model>(values,
                                   detail::measurement_factory::covariance_from(standard_uncertainties, correlation));
}

/**
 * Measurements with known standard uncertainties and correlation coefficients, with the
 * identities of the factor sources chosen by the caller
 *
 * The form of `measure_correlated` for constant evaluation. The ids are below 2³² and distinct.
 */
MP_UNITS_EXPORT template<typename Model = tracked<>, typename T, std::size_t K>
  requires detail::is_tracked<Model> && (K <= detail::tracked_capacity<Model>)
[[nodiscard]] constexpr std::array<uncertain<T, Model>, K> measure_correlated(
  const std::array<T, K>& values, const std::array<T, K>& standard_uncertainties,
  const std::array<std::array<T, K>, K>& correlation, const std::array<source_id, K>& ids)
  MP_UNITS_PRE(detail::valid_explicit_sources(ids))
{
  MP_UNITS_EXPECTS(detail::valid_explicit_sources(ids));
  return measure_correlated<Model>(
    values, detail::measurement_factory::covariance_from(standard_uncertainties, correlation), ids);
}

/**
 * `uncertain` with the `tracked` correlation model
 *
 * We want a value that knows which sources its uncertainty comes from, so that one source met in
 * two places cancels. The masses of the Sun and of the Earth are both defined through `G`, and
 * converting each of them to kilograms on its own still cancels `G` in their ratio:
 *
 * @code{.cpp}
 * // snippet-template: codata
 * const quantity sun = (utility::tracked_uncertain{1.0} * iau::solar_mass).in(kg);
 * const quantity earth = (utility::tracked_uncertain{1.0} * iau::terrestrial_mass).in(kg);
 * std::println("{:.3f}", relative_standard_uncertainty(sun / earth) / relative_standard_uncertainty(sun));  // 0.000
 * @endcode
 *
 * @tparam T the element type
 * @tparam N the most sources a value keeps
 * @tparam Overflow what happens when a value would depend on more than `N` sources
 */
MP_UNITS_EXPORT template<typename T = double, std::size_t N = 8, source_overflow Overflow = source_overflow::contract>
using tracked_uncertain = uncertain<T, tracked<N, Overflow>>;

namespace detail {

// Significand digits (without the sign and the radix separator) and the decimal exponent of
// a value rendered with a scientific presentation type.
struct scientific_parts {
  std::string digits;
  int exponent = 0;
};

[[nodiscard]] inline scientific_parts split_scientific(std::string_view text)
{
  const auto exp_pos = text.find_first_of("eE");
  scientific_parts parts;
  for (const char glyph : text.substr(0, exp_pos))
    if ('0' <= glyph && glyph <= '9') parts.digits.push_back(glyph);
  if (exp_pos == std::string_view::npos) return parts;

  auto exp_text = text.substr(exp_pos + 1);
  const bool negative = !exp_text.empty() && exp_text.front() == '-';
  if (!exp_text.empty() && (exp_text.front() == '-' || exp_text.front() == '+')) exp_text.remove_prefix(1);
  for (const char glyph : exp_text) parts.exponent = parts.exponent * 10 + (glyph - '0');
  if (negative) parts.exponent = -parts.exponent;
  return parts;
}

// The shortest decimal form of `val` that reads back as `val`, the digits `{}` prints for
// it, as its significant digits and the exponent of the first of them.
template<std::floating_point T>
[[nodiscard]] scientific_parts shortest_decimal(T val)
{
  const std::string text = MP_UNITS_STD_FMT::format("{}", val);
  const auto exp_pos = text.find_first_of("eE");
  scientific_parts parts;
  int before_point = -1;
  for (const char glyph : std::string_view{text}.substr(0, exp_pos)) {
    if (glyph == '.')
      before_point = static_cast<int>(parts.digits.size());
    else if ('0' <= glyph && glyph <= '9')
      parts.digits.push_back(glyph);
  }
  if (before_point < 0) before_point = static_cast<int>(parts.digits.size());
  const auto leading = parts.digits.find_first_not_of('0');
  if (leading == std::string::npos) return {"0", 0};
  parts.digits.erase(0, leading);
  parts.digits.erase(parts.digits.find_last_not_of('0') + 1);
  const int exponent =
    exp_pos == std::string::npos ? 0 : split_scientific(std::string_view{text}.substr(exp_pos)).exponent;
  parts.exponent = exponent + before_point - static_cast<int>(leading) - 1;
  return parts;
}

// `parts` rounded to `count` significant digits, a tie to even, carrying into the exponent
// when the digits round up to the next power of ten
[[nodiscard]] inline scientific_parts round_significant(scientific_parts parts, int count)
{
  const auto kept = static_cast<std::size_t>(count);
  if (parts.digits.size() <= kept) {
    parts.digits.resize(kept, '0');
    return parts;
  }
  const char first_dropped = parts.digits[kept];
  const bool more_dropped = parts.digits.find_first_not_of('0', kept + 1) != std::string::npos;
  const bool odd = (parts.digits[kept - 1] - '0') % 2 == 1;
  parts.digits.resize(kept);
  if (first_dropped > '5' || (first_dropped == '5' && (more_dropped || odd))) {
    auto pos = kept;
    while (pos > 0 && parts.digits[pos - 1] == '9') parts.digits[--pos] = '0';
    if (pos > 0) {
      ++parts.digits[pos - 1];
    } else {
      parts.digits.insert(parts.digits.begin(), '1');
      parts.digits.pop_back();
      ++parts.exponent;
    }
  }
  return parts;
}

// `value`, moved by one step to the other side of a decimal tie at `position` (the power of
// ten of the last digit shown) when the formatter of `T` would round it away from the even
// digit. That formatter rounds the binary value, and the nearest `double` to `2.675` lies
// below it, so `{:.2f}` prints `2.67` although `2.675` rounded to even is `2.68`.
template<std::floating_point T>
[[nodiscard]] T round_as_written(T value, int position, bool scientific)
{
  using std::abs;
  using std::nextafter;
  if (value == representation_values<T>::zero()) return value;
  const scientific_parts written = shortest_decimal(value);
  const int kept = written.exponent - position + 1;
  const bool tie =
    kept >= (scientific ? 1 : 0) && std::cmp_equal(kept, written.digits.size() - 1) && written.digits.back() == '5';
  if (!tie) return value;
  const bool round_up = kept > 0 && (written.digits[static_cast<std::size_t>(kept) - 1] - '0') % 2 == 1;
  const T abs_value = abs(value);
  const std::string shown = scientific ? MP_UNITS_STD_FMT::format("{:.{}e}", abs_value, kept - 1)
                                       : MP_UNITS_STD_FMT::format("{:.{}f}", abs_value, -position);
  const auto significant = [](std::string digits) {
    digits.erase(0, std::min(digits.find_first_not_of('0'), digits.size()));
    return digits;
  };
  const bool rounds_up = significant(split_scientific(shown).digits) !=
                         significant(written.digits.substr(0, static_cast<std::size_t>(kept)));
  if (rounds_up == round_up) return value;
  // `value` is the nearest `T` to the tie, so the next one in that direction lies past it
  return nextafter(value, round_up ? value * 2 : representation_values<T>::zero());
}

/**
 * Renders `value(digits)` as specified in ISO 80000-1:2022, 7.2.4
 *
 * The digits in parentheses are the standard uncertainty expressed in terms of the least
 * significant digits of the value (`23.4782(32)` means `23.4782 ± 0.0032`). The uncertainty
 * is rounded from its shortest decimal form, the digits `{}` prints for it, with a tie going
 * to the even digit. So `1.5e-15` rounded to one digit is `2`, as it is written, although the
 * nearest `double` lies just below the tie. The value is rounded as it is written too. Its
 * digits still come from the formatter of `T`, so that `#` and `L` apply to it, and a value
 * whose nearest `T` lies on the wrong side of a decimal tie is moved across the tie first. A
 * carry (`9.99` becoming `10.0`) is resolved by the same rules that round any other number.
 *
 * @param sig_digits the number of significant digits of the uncertainty
 * @param type the presentation type: `e`/`f`/`g` and their uppercase forms, or `\0` for auto
 * @param sign the `sign` format option
 * @param format_value renders the value itself, given the number of decimals to quote it to and
 *        whether the scientific form was selected; supplied by the caller so that the `#` and
 *        `L` options reach the underlying formatter of `T`
 */
template<std::floating_point T, typename ValueFormatter>
[[nodiscard]] std::string format_concise(T value, T uncertainty_value, int sig_digits, char type, char sign,
                                         const ValueFormatter& format_value)
{
  using std::isfinite;
  const bool upper = (type == 'E' || type == 'F' || type == 'G');
  // Deriving how many digits to show never goes through the user's `#` and `L` options: the
  // count in parentheses is a plain integer, and a localized radix separator or an enforced
  // one would only get in the way of reading the exponent back out.
  const auto fmt_sci = [upper](T val, int decimals) {
    return upper ? MP_UNITS_STD_FMT::format("{:.{}E}", val, decimals)
                 : MP_UNITS_STD_FMT::format("{:.{}e}", val, decimals);
  };
  const auto with_sign = [sign](std::string text) {
    if (sign != '-' && !text.empty() && text.front() != '-') text.insert(text.begin(), sign);
    return text;
  };

  // Neither component can be quoted to a common decimal place, so fall back to the `±` form.
  if (!isfinite(value) || !isfinite(uncertainty_value))
    return with_sign(MP_UNITS_STD_FMT::format("{} ± {}", value, uncertainty_value));

  // Without an uncertainty there is no rounding rule; keep every digit the value shows.
  if (uncertainty_value == representation_values<T>::zero()) {
    std::string text = MP_UNITS_STD_FMT::format("{}", value);
    const auto exp_pos = text.find_first_of("eE");
    text.insert(exp_pos == std::string::npos ? text.size() : exp_pos, "(0)");
    return with_sign(std::move(text));
  }

  const scientific_parts unc = round_significant(shortest_decimal(uncertainty_value), sig_digits);
  const int place = unc.exponent - (sig_digits - 1);
  const int value_exponent = split_scientific(fmt_sci(value, 6)).exponent;

  // Quoting a value whose last shown digit sits left of the decimal point would leave its
  // trailing zeros ambiguous, exactly the ambiguity ISO 80000-1:2022, 7.2.4 warns about, so
  // `place > 0` switches to the scientific form where the significant digits are explicit.
  const bool scientific =
    (type == 'e' || type == 'E') || (type != 'f' && type != 'F' && (value_exponent < -4 || place > 0));
  // where the value's last shown digit sits, as the branches below choose it
  value = round_as_written(value, scientific ? std::min(place, value_exponent) : std::min(place, 0), scientific);

  int decimals = 0;
  int shown_place = 0;
  if (scientific) {
    decimals = (value_exponent > place) ? value_exponent - place : 0;
    // Rounding may carry into the next power of ten (9.99e2 becoming 1.00e3), which moves the
    // exponent and therefore the number of mantissa digits needed to reach `place`.
    int shown_exponent = split_scientific(fmt_sci(value, decimals)).exponent;
    if (shown_exponent != value_exponent) {
      decimals = (shown_exponent > place) ? shown_exponent - place : 0;
      shown_exponent = split_scientific(fmt_sci(value, decimals)).exponent;
    }
    shown_place = shown_exponent - decimals;
  } else {
    decimals = (place < 0) ? -place : 0;
    shown_place = -decimals;
  }

  // The parenthesized number counts units of the last digit actually shown, which is coarser
  // than `place` whenever the uncertainty outruns the digits the value can carry.
  std::string digits = unc.digits;
  for (int i = shown_place; i < place; ++i) digits.push_back('0');

  std::string text = format_value(value, decimals, scientific);
  const auto exp_pos = text.find_first_of("eE");
  text.insert(exp_pos == std::string::npos ? text.size() : exp_pos, "(" + digits + ")");
  return with_sign(std::move(text));
}

}  // namespace detail

}  // namespace mp_units::utility

template<typename T, typename U, typename Model>
  requires requires { typename std::common_type_t<T, U>; }
struct std::common_type<mp_units::utility::uncertain<T, Model>, mp_units::utility::uncertain<U, Model>> {
  using type = mp_units::utility::uncertain<std::common_type_t<T, U>, Model>;
};

// Two capacities of `tracked` meet in the larger one, as the implicit conversion between them does.
// `independent` and `tracked` have no common type: neither converts to the other implicitly.
template<typename T, typename U, std::size_t N1, std::size_t N2, mp_units::utility::source_overflow Overflow>
  requires(N1 != N2) && requires { typename std::common_type_t<T, U>; }
struct std::common_type<mp_units::utility::uncertain<T, mp_units::utility::tracked<N1, Overflow>>,
                        mp_units::utility::uncertain<U, mp_units::utility::tracked<N2, Overflow>>> {
  using type =
    mp_units::utility::uncertain<std::common_type_t<T, U>, mp_units::utility::tracked<(N1 > N2 ? N1 : N2), Overflow>>;
};

// An exact value joins uncertainty propagation as `value ± 0`, so mixed-representation quantity
// arithmetic (e.g., an `uncertain` quantity plus an exact one) converges on `uncertain`.
template<typename T, typename Model, typename U>
  requires(std::is_arithmetic_v<U>) && requires { typename std::common_type_t<T, U>; }
struct std::common_type<mp_units::utility::uncertain<T, Model>, U> {
  using type = mp_units::utility::uncertain<std::common_type_t<T, U>, Model>;
};

template<typename T, typename Model, typename U>
  requires(std::is_arithmetic_v<U>) && requires { typename std::common_type_t<T, U>; }
struct std::common_type<U, mp_units::utility::uncertain<T, Model>> {
  using type = mp_units::utility::uncertain<std::common_type_t<T, U>, Model>;
};

/**
 * Formatting support for `uncertain`
 *
 * By default both components are printed as `value ± uncertainty`, each formatted with the
 * `format-spec` of the underlying representation type.
 *
 * A `~` appended to that spec selects instead the concise notation of ISO 80000-1:2022,
 * 7.2.4, in which the value is quoted to the last significant digit of the uncertainty and
 * the uncertainty follows in parentheses, counted in units of that digit. Where the default
 * form prints both components losslessly, this one quotes the value to the precision the
 * uncertainty justifies (GUM 7.2.6); for a constant transcribed from a metrology table it
 * reproduces the published notation verbatim:
 *
 * @code
 * // snippet-template: utility
 * utility::uncertain val{6.67430e-11, 1.5e-15};
 * std::println("{}", val);        // 6.6743e-11 ± 1.5e-15
 * std::println("{:~}", val);      // 6.67430(15)e-11
 * std::println("{:.1~}", val);    // 6.6743(2)e-11
 * @endcode
 *
 * In the concise form `precision` gives the number of significant digits of the uncertainty
 * (two by default, as used by CODATA and recommended by GUM 7.2.6) rather than a digit count
 * for the value, and `type` selects between the scientific (`e`) and fixed (`f`) forms. The
 * default picks the one that leaves no trailing digit of the value ambiguous.
 */
template<typename T, typename Model, typename Char>
struct MP_UNITS_STD_FMT::formatter<mp_units::utility::uncertain<T, Model>, Char> : formatter<T, Char> {
  // The options of the concise notation. `unit_symbol_formatting` is a public type because the
  // `unit_symbol` API takes one; these have no consumer outside this formatter, so they stay here.
  struct concise_formatting {
    int significant_digits = 2;
    char sign = '-';
    char type = '\0';
    bool alternate = false;
    bool localized = false;
  };
  struct format_specs : mp_units::utility::fill_align_width_format_specs<Char>, concise_formatting {};
  format_specs specs_{};
  bool concise_ = false;

  // Finds the end of this replacement field, skipping over the nested `{...}` of a dynamic
  // width or precision so that their closing braces are not mistaken for the field's own.
  template<std::forward_iterator It>
  [[nodiscard]] static constexpr It find_spec_end(It begin, It end)
  {
    for (auto it = begin; it != end; ++it) {
      if (*it == '{') {
        while (it != end && *it != '}') ++it;
        if (it == end) break;
      } else if (*it == '}')
        return it;
    }
    return end;
  }

  // Parses a concise spec, which follows `std-format-spec` up to the terminating '~'. The
  // options are taken in the order the standard grammar defines them, so this cannot use
  // `parse_fill_align_width` (that one goes straight from the alignment to the width, while
  // `sign` and `#` sit in between).
  template<std::forward_iterator It>
  constexpr It parse_concise_specs(It begin, It end, MP_UNITS_STD_FMT::basic_format_parse_context<Char>& ctx)
  {
    auto it = begin;
    if (it == end) return end;

    it = mp_units::utility::parse_align(it, end, specs_);
    if (it != end && (*it == '+' || *it == '-' || *it == ' ')) specs_.sign = static_cast<char>(*it++);
    if (it != end && *it == '#') {
      specs_.alternate = true;
      ++it;
    }
    if (it != end) it = mp_units::utility::parse_dynamic_spec(it, end, specs_.width, specs_.width_ref, ctx);
    if (it != end && *it == '.') {
      ++it;
      if (it == end || *it < '0' || '9' < *it)
        MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("dynamic precision is not supported with the '~' format option"));
      const int precision = mp_units::utility::parse_nonnegative_int(it, end, -1);
      if (precision <= 0)
        MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("the '~' precision (significant digits) must be positive"));
      specs_.significant_digits = precision;
    }
    if (it != end && *it == 'L') {
      specs_.localized = true;
      ++it;
    }
    if (it != end) {
      constexpr auto valid_types = std::string_view{"eEfFgG"};
      if (valid_types.find(static_cast<char>(*it)) != std::string_view::npos) specs_.type = static_cast<char>(*it++);
    }
    if (it != end) MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid format specifier for 'uncertain'"));
    return end;
  }

public:
  constexpr auto parse(MP_UNITS_STD_FMT::basic_format_parse_context<Char>& ctx) -> decltype(ctx.begin())
  {
    const auto begin = ctx.begin();
    const auto spec_end = find_spec_end(begin, ctx.end());
    if (spec_end == begin || *(spec_end - 1) != '~') return formatter<T, Char>::parse(ctx);

    if constexpr (!std::floating_point<T>)
      MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("the '~' option requires a floating-point representation type"));

    concise_ = true;
    parse_concise_specs(begin, spec_end - 1, ctx);
    return spec_end;  // consume the terminating '~'
  }

  template<typename FormatContext>
  auto format(const mp_units::utility::uncertain<T, Model>& arg, FormatContext& ctx) const
  {
    // `parse` rejects '~' for the other representation types, so the concise renderer is
    // never instantiated for them.
    if constexpr (std::floating_point<T>)
      if (concise_) {
        auto specs = specs_;
        mp_units::utility::handle_dynamic_spec<mp_units::utility::width_checker>(specs.width, specs.width_ref, ctx);
        // The number of decimals is derived from the uncertainty rather than taken from the
        // spec, so the value is rendered through a spec rebuilt around it. That keeps `#` and
        // `L` working, which the standard formatter of `T` applies for us.
        const auto format_value = [&specs, &ctx](const T& val, int decimals, bool scientific) {
          const bool upper = (specs.type == 'E' || specs.type == 'F' || specs.type == 'G');
          std::string spec = "{:";
          if (specs.alternate) spec += '#';
          spec += '.';
          spec += std::to_string(decimals);
          if (specs.localized) spec += 'L';
          spec += scientific ? (upper ? 'E' : 'e') : (upper ? 'F' : 'f');
          spec += '}';
          if (specs.localized)
            return MP_UNITS_STD_FMT::vformat(MP_UNITS_FMT_LOCALE(ctx.locale()), spec,
                                             MP_UNITS_STD_FMT::make_format_args(val));
          return MP_UNITS_STD_FMT::vformat(spec, MP_UNITS_STD_FMT::make_format_args(val));
        };
        const std::string text =
          mp_units::utility::detail::format_concise(arg.central_value(), arg.standard_uncertainty(),
                                                    specs.significant_digits, specs.type, specs.sign, format_value);
        return mp_units::utility::write_padded<Char>(ctx.out(), std::basic_string_view<Char>{text.data(), text.size()},
                                                     specs.width, specs.align, specs.fill);
      }

    auto out = formatter<T, Char>::format(arg.central_value(), ctx);
    out = MP_UNITS_STD_FMT::format_to(out, " ± ");
    ctx.advance_to(out);
    return formatter<T, Char>::format(arg.standard_uncertainty(), ctx);
  }
};
