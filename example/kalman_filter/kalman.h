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
#include <iterator>
#include <locale>
#include <string>
#include <tuple>
#include <utility>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/framework/quantity.h>
#include <mp-units/framework/quantity_point.h>
#include <mp-units/math.h>
#include <mp-units/systems/isq/base_quantities.h>
#include <mp-units/utility/format.h>
#endif

namespace kalman {

namespace detail {

template<mp_units::QuantitySpec auto... QSs>
constexpr bool are_time_derivatives = true;

template<mp_units::QuantitySpec auto QS1, mp_units::QuantitySpec auto QS2, mp_units::QuantitySpec auto... QSs>
constexpr bool are_time_derivatives<QS1, QS2, QSs...> =
  mp_units::utility::implicitly_convertible(QS1 / mp_units::isq::duration, QS2) && are_time_derivatives<QS2, QSs...>;

}  // namespace detail

// system state: a point (e.g. position) followed by its time derivatives (e.g. velocity), which are deltas
template<mp_units::QuantityPoint QP, mp_units::Quantity... Qs>
  requires(sizeof...(Qs) <= 2) && detail::are_time_derivatives<QP::quantity_spec, Qs::quantity_spec...>
class system_state {
  std::tuple<QP, Qs...> variables_;
public:
  constexpr explicit system_state(QP qp, Qs... qs) : variables_(std::move(qp), std::move(qs)...) {}

  template<std::size_t Idx>
  [[nodiscard]] friend constexpr auto& get(system_state<QP, Qs...>& s)
  {
    return get<Idx>(s.variables_);
  }

  template<std::size_t Idx>
  [[nodiscard]] friend constexpr const auto& get(const system_state<QP, Qs...>& s)
  {
    return get<Idx>(s.variables_);
  }
};

template<typename T>
concept SystemState = mp_units::is_specialization_of<T, system_state>;


// system state estimation
template<mp_units::QuantityPoint QP, mp_units::Quantity... Rest>
  requires requires { typename system_state<QP, Rest...>; }
class system_state_estimate {
public:
  using state_type = system_state<QP, Rest...>;
  using standard_deviation_type = QP::quantity_type;
  using variance_type =
    mp_units::quantity<pow<2>(standard_deviation_type::reference), typename standard_deviation_type::rep>;
private:
  state_type state_;
  variance_type variance_;
public:
  constexpr system_state_estimate(state_type state, standard_deviation_type standard_deviation) :
      state_(state), variance_(pow<2>(standard_deviation))
  {
  }
  constexpr system_state_estimate(state_type state, variance_type variance) : state_(state), variance_(variance) {}
  [[nodiscard]] constexpr const state_type& state() const { return state_; }
  [[nodiscard]] constexpr const variance_type& variance() const { return variance_; }
  [[nodiscard]] constexpr standard_deviation_type standard_deviation() const { return sqrt(variance_); }
};

// kalman gain
template<mp_units::Quantity Q1, mp_units::Quantity Q2>
  requires requires(Q1 lhs, Q2 rhs) { lhs + rhs; }
[[nodiscard]] constexpr mp_units::quantity<mp_units::dimensionless[mp_units::one]> kalman_gain(
  Q1 variance_in_estimate, Q2 variance_in_measurement)
{
  return variance_in_estimate / (variance_in_estimate + variance_in_measurement);
}

// state update
template<typename QP, mp_units::QuantityPointOf<QP::quantity_spec> QM, mp_units::QuantityOf<mp_units::dimensionless> K>
[[nodiscard]] constexpr system_state<QP> state_update(const system_state<QP>& predicted, QM measured, K gain)
{
  return system_state<QP>{get<0>(predicted) + gain * (measured - get<0>(predicted))};
}

template<typename QP1, typename Q2, mp_units::QuantityPointOf<QP1::quantity_spec> QM,
         mp_units::QuantityOf<mp_units::dimensionless> K, mp_units::QuantityOf<mp_units::isq::duration> T>
[[nodiscard]] constexpr system_state<QP1, Q2> state_update(const system_state<QP1, Q2>& predicted, QM measured,
                                                           std::array<K, 2> gain, T interval)
{
  const auto qp1 = fma(get<0>(gain), measured - get<0>(predicted), get<0>(predicted));
  const auto q2 = fma(get<1>(gain), (measured - get<0>(predicted)) / interval, get<1>(predicted));
  return system_state<QP1, Q2>{qp1, q2};
}

template<typename QP1, typename Q2, typename Q3, mp_units::QuantityPointOf<QP1::quantity_spec> QM,
         mp_units::QuantityOf<mp_units::dimensionless> K, mp_units::QuantityOf<mp_units::isq::duration> T>
[[nodiscard]] constexpr system_state<QP1, Q2, Q3> state_update(const system_state<QP1, Q2, Q3>& predicted, QM measured,
                                                               std::array<K, 3> gain, T interval)
{
  const auto qp1 = fma(get<0>(gain), measured - get<0>(predicted), get<0>(predicted));
  const auto q2 = fma(get<1>(gain), (measured - get<0>(predicted)) / interval, get<1>(predicted));
  const auto q3 = fma(get<2>(gain), (measured - get<0>(predicted)) / (interval * interval / 2), get<2>(predicted));
  return system_state<QP1, Q2, Q3>{qp1, q2, q3};
}

// covariance update
template<mp_units::Quantity Q, mp_units::QuantityOf<mp_units::dimensionless> K>
[[nodiscard]] constexpr Q covariance_update(Q uncertainty, K gain)
{
  return (1 - gain) * uncertainty;
}

template<mp_units::QuantityPoint QP, mp_units::Quantity... Qs, mp_units::QuantityPoint QM,
         mp_units::QuantityOf<mp_units::dimensionless> K>
[[nodiscard]] constexpr system_state_estimate<QP, Qs...> state_estimate_update(
  const system_state_estimate<QP, Qs...>& previous, QM measurement, K gain)
{
  return {state_update(previous.state(), measurement, gain), covariance_update(previous.variance(), gain)};
};


// state extrapolation
template<typename QP1, typename Q2, mp_units::QuantityOf<mp_units::isq::duration> T>
[[nodiscard]] constexpr system_state<QP1, Q2> state_extrapolation(const system_state<QP1, Q2>& estimated, T interval)
{
  const auto qp1 = fma(get<1>(estimated), interval, get<0>(estimated));
  const auto q2 = get<1>(estimated);
  return system_state<QP1, Q2>{qp1, q2};
}

template<typename QP1, typename Q2, typename Q3, mp_units::QuantityOf<mp_units::isq::duration> T>
[[nodiscard]] constexpr system_state<QP1, Q2, Q3> state_extrapolation(const system_state<QP1, Q2, Q3>& estimated,
                                                                      T interval)
{
  const auto qp1 = get<2>(estimated) * pow<2>(interval) / 2 + fma(get<1>(estimated), interval, get<0>(estimated));
  const auto q2 = fma(get<2>(estimated), interval, get<1>(estimated));
  const auto q3 = get<2>(estimated);
  return system_state<QP1, Q2, Q3>{qp1, q2, q3};
}

// covariance extrapolation
template<mp_units::Quantity Q1, mp_units::Quantity Q2>
  requires requires(Q1 lhs, Q2 rhs) { lhs + rhs; }
[[nodiscard]] constexpr mp_units::Quantity auto covariance_extrapolation(Q1 uncertainty, Q2 process_noise_variance)
{
  return uncertainty + process_noise_variance;
}

}  // namespace kalman

template<typename... Ts, typename Char>
class MP_UNITS_STD_FMT::formatter<kalman::system_state<Ts...>, Char> {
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
  OutputIt format_system_state(OutputIt out, const kalman::system_state<Ts...>& s, FormatContext& ctx,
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
  OutputIt format_system_state(OutputIt out, const kalman::system_state<Ts...>& s, FormatContext& ctx,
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
  auto format(const kalman::system_state<Ts...>& s, FormatContext& ctx) const -> decltype(ctx.out())
  {
    auto specs = specs_;
    mp_units::utility::handle_dynamic_spec<mp_units::utility::width_checker>(specs.width, specs.width_ref, ctx);

    if (specs.width == 0) {
      // Avoid extra copying if width is not specified
      format_system_state(ctx.out(), s, ctx, std::index_sequence_for<Ts...>{});
      return ctx.out();
    }
    std::basic_string<Char> quantity_buffer;
    format_system_state(std::back_inserter(quantity_buffer), s, ctx, std::index_sequence_for<Ts...>{});

    return mp_units::utility::write_padded<Char>(ctx.out(), std::basic_string_view<Char>{quantity_buffer}, specs.width,
                                                 specs.align, specs.fill);
  }
};
