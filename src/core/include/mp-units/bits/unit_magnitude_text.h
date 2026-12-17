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

#include <mp-units/bits/text_tools.h>
#include <mp-units/compat_macros.h>
#include <mp-units/framework/symbol_text.h>
#include <mp-units/framework/unit_magnitude.h>
#include <mp-units/framework/unit_symbol_formatting.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <limits>
#include <tuple>
#include <type_traits>
#if __cpp_lib_text_encoding
#include <text_encoding>
#endif
#endif
#endif

// The text of a magnitude, as it appears inside the parentheses of a scaled unit's symbol. It is
// computed from the terms of the magnitude (`desc_of`).

namespace mp_units::detail {

/**
 * The rational part (the sign and the integer bases), the constants with positive exponents and the
 * constants with negative exponents of a magnitude
 */
template<auto... Elems>
[[nodiscard]] consteval auto extract_components(unit_magnitude<Elems...> self)
{
  using mag = unit_magnitude<Elems...>;
  return std::tuple{
    detail::materialize<filter_plan<filter_mode::rational_part, mag>>(self, detail::magnitude_one(self)),
    detail::materialize<filter_plan<filter_mode::positive_constants, mag>>(self, detail::magnitude_one(self)),
    detail::materialize<filter_plan<filter_mode::negative_constants, mag>>(self, detail::magnitude_one(self))};
}

// Writes a text given as its two null-terminated spellings, as `copy` writes a `symbol_text`, so that
// the callers don't have to build a `symbol_text`.
template<typename CharT, std::output_iterator<CharT> Out>
[[nodiscard]] constexpr Out copy_symbol_texts(const char8_t* utf8, const char* basic, character_set char_set, Out out)
{
  if (char_set == character_set::unicode) {
    if constexpr (std::is_same_v<CharT, char8_t>) {
      for (; *utf8 != u8'\0'; ++utf8) *out++ = *utf8;
      return out;
    } else if constexpr (std::is_same_v<CharT, char>) {
#if __cpp_lib_text_encoding
      if (std::text_encoding::literal().mib() != std::text_encoding::id::UTF8) {
        for (; *basic != '\0'; ++basic) *out++ = *basic;
        return out;
      }
#endif
      for (; *utf8 != u8'\0'; ++utf8) *out++ = static_cast<char>(*utf8);
      return out;
    } else if constexpr (is_transcoded_char<CharT>) {
      const char8_t* end = utf8;
      while (*end != u8'\0') ++end;
      return detail::transcode_utf8<CharT>(utf8, end, out);
    } else if constexpr (is_widened_char<CharT>)
      return ::mp_units::detail::copy_symbol_texts<CharT>(utf8, basic, character_set::basic, out);
    else
      MP_UNITS_THROW(std::invalid_argument("UTF-8 text can't be copied to CharT output"));
  } else {
    if constexpr (std::is_same_v<CharT, char>) {
      for (; *basic != '\0'; ++basic) *out++ = *basic;
      return out;
    } else if constexpr (is_widened_char<CharT>) {
      // the basic character set is ASCII in the literal encoding, so each character maps to its value
      for (; *basic != '\0'; ++basic) *out++ = static_cast<CharT>(*basic);
      return out;
    } else
      MP_UNITS_THROW(std::invalid_argument("Portable text can't be copied to CharT output"));
  }
}

template<typename CharT, std::output_iterator<CharT> Out>
[[nodiscard]] constexpr Out print_separator(Out out, const unit_symbol_formatting& fmt)
{
  if (fmt.separator == unit_symbol_separator::half_high_dot) {
    if (fmt.char_set != character_set::unicode)
      MP_UNITS_THROW(
        std::invalid_argument("'unit_symbol_separator::half_high_dot' can be only used with 'character_set::unicode'"));
    return detail::copy_symbol_texts<CharT>(u8"⋅" /* U+22C5 DOT OPERATOR */, " ", fmt.char_set, out);
  }
  *out++ = ' ';
  return out;
}

template<typename CharT, std::output_iterator<CharT> Out>
[[nodiscard]] constexpr Out copy_digits(std::uintmax_t value, Out out)
{
  char digits[std::numeric_limits<std::uintmax_t>::digits10 + 1] = {};
  std::size_t count = 0;
  do {
    digits[count++] = static_cast<char>('0' + value % 10u);
    value /= 10u;
  } while (value != 0u);
  while (count > 0) *out++ = static_cast<CharT>(digits[--count]);
  return out;
}

inline constexpr const char8_t* superscript_digits[] = {
  u8"⁰" /* U+2070 */, u8"¹" /* U+00B9 */, u8"²" /* U+00B2 */, u8"³" /* U+00B3 */, u8"⁴" /* U+2074 */,
  u8"⁵" /* U+2075 */, u8"⁶" /* U+2076 */, u8"⁷" /* U+2077 */, u8"⁸" /* U+2078 */, u8"⁹" /* U+2079 */};

inline constexpr const char* basic_digits[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};

// An integer exponent: `²`, `⁻¹` (basic `^2`, `^-1`).
template<typename CharT, std::output_iterator<CharT> Out>
[[nodiscard]] constexpr Out copy_superscript(std::intmax_t value, character_set char_set, Out out)
{
  out = detail::copy_symbol_texts<CharT>(u8"", "^", char_set, out);
  if (value < 0) out = detail::copy_symbol_texts<CharT>(u8"⁻" /* U+207B SUPERSCRIPT MINUS */, "-", char_set, out);
  const std::uintmax_t abs_value = value < 0 ? static_cast<std::uintmax_t>(-value) : static_cast<std::uintmax_t>(value);
  std::uintmax_t scale = 1;
  while (abs_value / scale >= 10u) scale *= 10u;
  for (; scale > 0u; scale /= 10u) {
    const std::size_t digit = abs_value / scale % 10u;
    out = detail::copy_symbol_texts<CharT>(superscript_digits[digit], basic_digits[digit], char_set, out);
  }
  return out;
}

// The exponent `num/den` (both positive) of a factor, negated when `negative_power` is set:
// nothing for one, a superscript for an integer, `^(n/d)` for a fraction.
template<typename CharT, std::output_iterator<CharT> Out>
[[nodiscard]] constexpr Out copy_factor_exponent(std::intmax_t num, std::intmax_t den, bool negative_power,
                                                 character_set char_set, Out out)
{
  if (den != 1) {
    *out++ = static_cast<CharT>('^');
    if (negative_power) *out++ = static_cast<CharT>('-');
    *out++ = static_cast<CharT>('(');
    out = detail::copy_digits<CharT>(static_cast<std::uintmax_t>(num), out);
    *out++ = static_cast<CharT>('/');
    out = detail::copy_digits<CharT>(static_cast<std::uintmax_t>(den), out);
    *out++ = static_cast<CharT>(')');
    return out;
  }
  if (num != 1 || negative_power) return detail::copy_superscript<CharT>(negative_power ? -num : num, char_set, out);
  return out;
}

// An exact unsigned integer of up to 512 digits, in base-10000 limbs, least significant first.
struct big_decimal {
  static constexpr std::size_t capacity = 128;
  static constexpr std::uint64_t limb_base = 10'000;
  std::uint64_t limbs[capacity] = {1};
  std::size_t size = 1;

  constexpr void multiply(std::uintmax_t factor)
  {
    std::uint64_t factor_limbs[5] = {};
    std::size_t factor_size = 0;
    do {
      factor_limbs[factor_size++] = factor % limb_base;
      factor /= limb_base;
    } while (factor != 0u);
    std::uint64_t product[capacity + 5] = {};
    for (std::size_t limb_pos = 0; limb_pos < size; ++limb_pos)
      for (std::size_t factor_pos = 0; factor_pos < factor_size; ++factor_pos)
        product[limb_pos + factor_pos] += limbs[limb_pos] * factor_limbs[factor_pos];
    std::uint64_t carry = 0;
    std::size_t new_size = 0;
    for (std::size_t limb_pos = 0; limb_pos < size + factor_size || carry != 0u; ++limb_pos) {
      const std::uint64_t value = product[limb_pos] + carry;
      limbs[limb_pos] = value % limb_base;
      carry = value / limb_base;
      new_size = limb_pos + 1;
    }
    while (new_size > 1 && limbs[new_size - 1] == 0u) --new_size;
    size = new_size;
  }

  template<typename CharT, std::output_iterator<CharT> Out>
  [[nodiscard]] constexpr Out copy_to(Out out) const
  {
    out = detail::copy_digits<CharT>(limbs[size - 1], out);
    for (std::size_t pos = size - 1; pos > 0; --pos)
      for (std::uint64_t scale = limb_base / 10u; scale > 0u; scale /= 10u)
        *out++ = static_cast<CharT>('0' + limbs[pos - 1] / scale % 10u);
    return out;
  }
};

[[nodiscard]] constexpr std::size_t bit_width_of(std::uintmax_t value)
{
  std::size_t width = 0;
  for (; value != 0u; value >>= 1u) ++width;
  return width;
}

// The power of ten printed apart from the rational part, zero when its exponent is below three in
// absolute value.
template<std::size_t N>
[[nodiscard]] constexpr std::intmax_t printed_power_of_10(const mag_desc<N>& desc)
{
  std::intmax_t power_of_2 = 0;
  std::intmax_t power_of_5 = 0;
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind != term_kind::integer || term.den != 1) continue;
    if (term.prime == 2) power_of_2 = term.num;
    if (term.prime == 5) power_of_5 = term.num;
  }
  // `detail::abs` is `consteval` on most compilers, and this also runs at runtime
  auto absolute = [](std::intmax_t value) { return value < 0 ? -value : value; };
  if (power_of_2 == 0 || power_of_5 == 0 || (power_of_2 > 0) != (power_of_5 > 0)) return 0;
  const std::intmax_t power_of_10 = absolute(power_of_2) < absolute(power_of_5) ? power_of_2 : power_of_5;
  return absolute(power_of_10) < 3 ? 0 : power_of_10;
}

// The exponent of an integer base in the integer of one line, after the power of ten is divided out.
[[nodiscard]] constexpr std::intmax_t line_exponent(const mag_term& term, std::intmax_t power_of_10,
                                                    bool numerator_line)
{
  std::intmax_t power = term.num;
  if (term.prime == 2 || term.prime == 5) power -= power_of_10;
  return numerator_line ? power : -power;
}

// `true` if the integer of each line fits `big_decimal` where it needs one: a line with a single
// prime prints as its power.
template<std::size_t N>
[[nodiscard]] consteval bool magnitude_text_fits_impl(const mag_desc<N>& desc)
{
  const std::intmax_t power_of_10 = detail::printed_power_of_10(desc);
  // a limb of 10'000 holds more than 13 bits
  constexpr std::size_t max_bits = (big_decimal::capacity - 1) * 13;
  for (const bool numerator_line : {true, false}) {
    std::size_t bits = 0;
    std::size_t prime_count = 0;
    for (std::size_t pos = 0; pos < desc.size; ++pos) {
      const mag_term& term = desc.terms[pos];
      if (term.kind != term_kind::integer || term.den != 1) continue;
      const std::intmax_t power = detail::line_exponent(term, power_of_10, numerator_line);
      if (power <= 0) continue;
      ++prime_count;
      bits += detail::bit_width_of(static_cast<std::uintmax_t>(term.prime)) * static_cast<std::size_t>(power);
    }
    if (prime_count > 1 && bits > max_bits) return false;
  }
  return true;
}

template<typename M>
constexpr bool magnitude_text_fits = detail::magnitude_text_fits_impl(desc_of<M>);

// One line of the text, the numerator or the denominator: the integer, then the integer bases with
// fractional exponents, then the constants.
template<std::size_t N>
struct magnitude_line {
  // the integer: one, a number that fits `std::intmax_t`, the power of a single prime, or digits
  std::uintmax_t number = 1;
  bool is_power = false;
  std::intmax_t power_exp = 0;
  bool is_big = false;
  big_decimal big{};
  std::size_t size = 0;  // the count of factors, the integer included unless it is one
};

template<std::size_t N>
[[nodiscard]] constexpr magnitude_line<N> make_magnitude_line(const mag_desc<N>& desc, std::intmax_t power_of_10,
                                                              bool numerator_line)
{
  magnitude_line<N> line{};
  // the integer, over the primes with integer exponents and the power of ten divided out
  std::size_t prime_count = 0;
  bool overflow = false;
  std::uintmax_t value = 1;
  std::intmax_t last_prime = 0;
  std::intmax_t last_exp = 0;
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind != term_kind::integer || term.den != 1) continue;
    const std::intmax_t power = detail::line_exponent(term, power_of_10, numerator_line);
    if (power <= 0) continue;
    ++prime_count;
    last_prime = term.prime;
    last_exp = power;
    for (std::intmax_t step = 0; step < power && !overflow; ++step) {
      if (value > static_cast<std::uintmax_t>(std::numeric_limits<std::intmax_t>::max()) /
                    static_cast<std::uintmax_t>(term.prime))
        overflow = true;
      else
        value *= static_cast<std::uintmax_t>(term.prime);
    }
  }
  if (!overflow)
    line.number = value;
  else if (prime_count == 1) {
    line.is_power = true;
    line.number = static_cast<std::uintmax_t>(last_prime);
    line.power_exp = last_exp;
  } else {
    // the exact digits, computed only for a number that needs them
    line.is_big = true;
    for (std::size_t pos = 0; pos < desc.size; ++pos) {
      const mag_term& term = desc.terms[pos];
      if (term.kind != term_kind::integer || term.den != 1) continue;
      const std::intmax_t power = detail::line_exponent(term, power_of_10, numerator_line);
      for (std::intmax_t step = 0; step < power; ++step) line.big.multiply(static_cast<std::uintmax_t>(term.prime));
    }
  }
  if (line.is_power || line.is_big || line.number != 1) ++line.size;
  for (std::size_t pos = 0; pos < desc.size; ++pos) {
    const mag_term& term = desc.terms[pos];
    if (term.kind == term_kind::sign || (term.kind == term_kind::integer && term.den == 1)) continue;
    if ((term.num > 0) == numerator_line) ++line.size;
  }
  return line;
}

template<typename CharT, std::output_iterator<CharT> Out, std::size_t N>
[[nodiscard]] constexpr Out copy_magnitude_line(Out out, const mag_desc<N>& desc, const magnitude_line<N>& line,
                                                bool numerator_line, bool negative_power, bool& first,
                                                const unit_symbol_formatting& fmt)
{
  auto separate = [&] {
    if (!first) out = detail::print_separator<CharT>(out, fmt);
    first = false;
  };
  if (line.is_power || line.is_big || line.number != 1) {
    separate();
    if (line.is_big)
      out = line.big.template copy_to<CharT>(out);
    else
      out = detail::copy_digits<CharT>(line.number, out);
    out = detail::copy_factor_exponent<CharT>(line.is_power ? line.power_exp : 1, 1, negative_power, fmt.char_set, out);
  }
  // the integer bases with fractional exponents first, then the constants, each in ascending order
  for (const term_kind kind : {term_kind::integer, term_kind::constant}) {
    for (std::size_t pos = 0; pos < desc.size; ++pos) {
      const mag_term& term = desc.terms[pos];
      if (term.kind != kind || (kind == term_kind::integer && term.den == 1) || (term.num > 0) != numerator_line)
        continue;
      separate();
      if (kind == term_kind::integer)
        out = detail::copy_digits<CharT>(static_cast<std::uintmax_t>(term.prime), out);
      else
        out = detail::copy_symbol_texts<CharT>(term.utf8, term.basic, fmt.char_set, out);
      out = detail::copy_factor_exponent<CharT>(term.num < 0 ? -term.num : term.num, term.den, negative_power,
                                                fmt.char_set, out);
    }
  }
  return out;
}

template<typename CharT, std::output_iterator<CharT> Out, std::size_t N>
[[nodiscard]] constexpr Out copy_magnitude_text(Out out, const mag_desc<N>& desc, const unit_symbol_formatting& fmt)
{
  if (desc.size == 0) return out;
  if (desc.negative) *out++ = static_cast<CharT>('-');

  const std::intmax_t power_of_10 = detail::printed_power_of_10(desc);

  const magnitude_line<N> num_line = detail::make_magnitude_line(desc, power_of_10, true);
  const magnitude_line<N> den_line = detail::make_magnitude_line(desc, power_of_10, false);

  bool first = true;
  const bool solidus =
    den_line.size > 0 && (fmt.solidus == unit_symbol_solidus::always ||
                          (fmt.solidus == unit_symbol_solidus::one_denominator && den_line.size == 1));
  out = detail::copy_magnitude_line<CharT>(out, desc, num_line, true, false, first, fmt);
  if (solidus) {
    if (num_line.size == 0) *out++ = static_cast<CharT>('1');
    *out++ = static_cast<CharT>('/');
    const bool parentheses = den_line.size > 1;
    if (parentheses) *out++ = static_cast<CharT>('(');
    first = true;
    out = detail::copy_magnitude_line<CharT>(out, desc, den_line, false, false, first, fmt);
    if (parentheses) *out++ = static_cast<CharT>(')');
  } else
    out = detail::copy_magnitude_line<CharT>(out, desc, den_line, false, true, first, fmt);

  if (power_of_10 != 0) {
    if (num_line.size + den_line.size > 0)
      out = detail::copy_symbol_texts<CharT>(u8" × " /* U+00D7 MULTIPLICATION SIGN */, " x ", fmt.char_set, out);
    *out++ = static_cast<CharT>('1');
    *out++ = static_cast<CharT>('0');
    out = detail::copy_superscript<CharT>(power_of_10, fmt.char_set, out);
  }
  return out;
}

/**
 * Writes the text of a magnitude as it appears inside the parentheses of a scaled unit's symbol
 *
 * `mag<1>` prints nothing and a negative magnitude a `-` before its absolute value. The rational
 * part prints as `num/den` where `fmt.solidus` allows it, otherwise with negative exponents. Its
 * power of ten is divided out as ` × 10ᵏ` when `|k| >= 3`. An integer base with a fractional exponent prints like a
 * constant, after the rational part and before the constants.
 */
template<typename CharT, std::output_iterator<CharT> Out, auto... Elems>
  requires magnitude_text_fits<unit_magnitude<Elems...>>
[[nodiscard]] constexpr Out magnitude_symbol(Out out, unit_magnitude<Elems...>, const unit_symbol_formatting& fmt)
{
  return detail::copy_magnitude_text<CharT>(out, desc_of<unit_magnitude<Elems...>>, fmt);
}

}  // namespace mp_units::detail
