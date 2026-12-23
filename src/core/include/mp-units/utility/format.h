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

// Formatting library for C++ - the core API for char/UTF-8
//
// Copyright (c) 2012 - present, Victor Zverovich
// All rights reserved.
//
// For the license information refer to format.h.

// NOLINTBEGIN(cppcoreguidelines-pro-bounds-pointer-arithmetic, cppcoreguidelines-pro-type-union-access)
#pragma once

// The pieces a `std::formatter` specialization is built from, in `mp_units::utility`:
//
// - `fmt_align`, `fill_t`, `fmt_arg_ref`, and `fill_align_width_format_specs` describe the
//   fill/align/width part of a `std-format-spec`,
// - `parse_align`, `parse_dynamic_spec`, `parse_fill_align_width`, and `parse_nonnegative_int`
//   parse it (`parse_fill_align_width` covers the common case in one call, the others let a
//   formatter interleave its own options in the order the standard grammar defines them),
// - `handle_dynamic_spec` with `width_checker` resolves a `{}` width against the format
//   arguments at format time, and `write_padded` writes the result honoring fill and alignment.
//
// The library's own formatters for `unit`, `dimension`, `quantity`, and `uncertain` are written
// against exactly this set, so it is known to be sufficient for a non-trivial formatter.
//
// TODO these should be exposed by the C++ Standard Library

#include <mp-units/bits/diagnostics.h>
#include <mp-units/bits/requires_hosted.h>
//
#include <mp-units/bits/module_macros.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/algorithm.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/ext/contracts.h>
#include <mp-units/ext/format.h>
#include <mp-units/ext/type_traits.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <concepts>
#include <cstdint>
#include <limits>
#include <string>
#include <string_view>
#endif
#endif

// most of the below code is based on/copied from fmtlib

// The vocabulary of a `std-format-spec`. Public so that users can write their own formatters
// on top of the same pieces the library's formatters use.
// TODO the below should be exposed by the C++ Standard Library (used in our examples)
namespace mp_units::utility {
MP_UNITS_EXPORT_BEGIN

/**
 * The alignment of a formatted value within its field width
 *
 * @ref parse_fill_align_width takes the alignment to use when the specification gives none. The
 * formatter of `quantity` passes `right`:
 *
 * @code{.cpp}
 * // snippet-template: none (pseudo-code: a formatter member function shown outside its class)
 * constexpr auto parse(std::format_parse_context& ctx)
 * {
 *   return utility::parse_fill_align_width(ctx, ctx.begin(), ctx.end(), specs_, utility::fmt_align::right);
 * }
 * @endcode
 */
enum class fmt_align : std::int8_t {
  /// No alignment was given
  none,
  /// Aligned to the left, the `<` token
  left,
  /// Aligned to the right, the `>` token
  right,
  /// Centered, the `^` token
  center,
  /// Padded as `left`. @ref parse_align has no token for it
  numeric
};

/**
 * How a format specification gives a dynamic width or precision
 *
 * @ref handle_dynamic_spec reads the argument that a @ref fmt_arg_ref of `index` or `name` kind
 * refers to.
 */
enum class fmt_arg_id_kind : std::int8_t {
  /// No dynamic value, as in `{:10}` or `{}`
  none,
#if MP_UNITS_USE_FMTLIB
  /// By the name of an argument, as in `{:{width}}`, with {fmt} only
  name,
#endif
  /// By the index of an argument, as in `{:{1}}` or `{:{}}`
  index
};

template<typename Char>
struct fmt_arg_ref {
  fmt_arg_id_kind kind = fmt_arg_id_kind::none;
  union value {
    int index = 0;
#if MP_UNITS_USE_FMTLIB
    std::basic_string_view<Char> name;
#endif

    constexpr value() {}
    constexpr explicit value(int idx) : index(idx) {}
#if MP_UNITS_USE_FMTLIB
    constexpr explicit value(std::basic_string_view<Char> n) : name(n) {}
#endif
  } val{};

  fmt_arg_ref() = default;
  constexpr explicit fmt_arg_ref(int index) : kind(fmt_arg_id_kind::index), val(index) {}
#if MP_UNITS_USE_FMTLIB
  constexpr explicit fmt_arg_ref(std::basic_string_view<Char> name) : kind(fmt_arg_id_kind::name), val(name) {}
#endif

  [[nodiscard]] constexpr fmt_arg_ref& operator=(int idx)
  {
    kind = fmt_arg_id_kind::index;
    val.index = idx;
    return *this;
  }
};

template<typename Char>
struct fill_t {
private:
  static constexpr std::size_t max_size = 4 / sizeof(Char);
  // At most one codepoint (so one char32_t or four utf-8 char8_t)
  std::array<Char, max_size> data_ = {Char{' '}};
  unsigned char size_ = 1;

public:
  constexpr fill_t& operator=(std::basic_string_view<Char> str)
  {
    auto size = str.size();
    if (size > max_size) MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid fill"));
    for (std::size_t i = 0; i < size && i < max_size; ++i) data_[i] = str[i];
    size_ = static_cast<unsigned char>(size);
    return *this;
  }

  [[nodiscard]] constexpr std::size_t size() const { return size_; }
  [[nodiscard]] constexpr const Char* data() const { return data_.data(); }

  [[nodiscard]] constexpr Char& operator[](std::size_t index) { return data_[index]; }
  [[nodiscard]] constexpr const Char& operator[](std::size_t index) const { return data_[index]; }
};

MP_UNITS_EXPORT_END
namespace detail {

// Converts a character to ASCII. Returns a number > 127 on conversion failure.
template<std::integral Char>
[[nodiscard]] constexpr Char to_ascii(Char value)
{
  return value;
}

template<typename Char>
  requires std::is_enum_v<Char>
[[nodiscard]] constexpr std::underlying_type_t<Char> to_ascii(Char value)
{
  return value;
}

// Casts a nonnegative integer to unsigned.
template<typename Int>
[[nodiscard]] constexpr std::make_unsigned_t<Int> to_unsigned(Int value)
  MP_UNITS_PRE(std::is_unsigned_v<Int> || value >= 0)
{
  MP_UNITS_EXPECTS(std::is_unsigned_v<Int> || value >= 0);
  return static_cast<std::make_unsigned_t<Int>>(value);
}

template<class Handler, typename FormatArg>
[[nodiscard]] constexpr int get_dynamic_spec(FormatArg arg)
{
  unsigned long long value = 0;
#if (defined MP_UNITS_USE_FMTLIB && FMT_VERSION >= 110000)
  // for some reason the requires expression below does not work with fmt
  value = arg.visit(Handler{});
#else
  if constexpr (requires { arg.visit(Handler{}); })
    value = arg.visit(Handler{});
  else
    value = MP_UNITS_STD_FMT::visit_format_arg(Handler{}, arg);
#endif
  if (value > detail::to_unsigned(std::numeric_limits<int>::max())) {
    MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("number is too big"));
  }
  return static_cast<int>(value);
}

template<typename Context, typename ID>
[[nodiscard]] constexpr auto get_arg(Context& ctx, ID id) -> decltype(ctx.arg(id))
{
  auto arg = ctx.arg(MP_UNITS_FMT_TO_ARG_ID(id));
  if (!arg) MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("argument not found"));
  return arg;
}

}  // namespace detail

// TODO the below should be exposed by the C++ Standard Library (used in our examples)
MP_UNITS_EXPORT_BEGIN

/**
 * Replaces a width with the format argument that a format specification refers to
 *
 * A specification such as `{:{}}` or `{:{1}}` takes its width from another argument.
 * @ref parse_dynamic_spec can only record which argument that is, because the arguments are
 * unknown while parsing. A formatter's `format` calls this function to read the argument.
 * `format` is `const`, so the formatter calls it on a copy of the parsed specification. When
 * `ref` refers to no argument, `value` is left as it is.
 *
 * It throws `format_error` if the argument doesn't exist or its value doesn't fit in an `int`.
 * @ref width_checker also throws it for a negative argument and for one that isn't an integer,
 * including `bool`, `char`, and `wchar_t`.
 *
 * @param value the width, overwritten with the value of the argument
 * @param ref the reference to the argument, as @ref parse_dynamic_spec recorded it
 * @param ctx the format context that holds the arguments
 *
 * @tparam Handler the checker that turns the argument into a number, @ref width_checker for a width
 *
 * @see @ref parse_fill_align_width for a complete formatter that calls it
 */
template<class Handler, typename Context>
constexpr void handle_dynamic_spec(int& value, fmt_arg_ref<typename Context::char_type> ref, Context& ctx)
{
  switch (ref.kind) {
    case fmt_arg_id_kind::none:
      break;
    case fmt_arg_id_kind::index:
      value = detail::get_dynamic_spec<Handler>(detail::get_arg(ctx, ref.val.index));
      break;
#if MP_UNITS_USE_FMTLIB
    case fmt_arg_id_kind::name:
      value = detail::get_dynamic_spec<Handler>(detail::get_arg(ctx, ref.val.name));
      break;
#endif
  }
}

MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_UNREACHABLE
struct width_checker {
  template<typename T>
  [[nodiscard]] constexpr unsigned long long operator()(T value) const
  {
    if constexpr (::mp_units::detail::is_integer<T>) {
      if constexpr (std::numeric_limits<T>::is_signed)
        if (value < 0) MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("negative width"));
      return static_cast<unsigned long long>(value);
    }
    MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("width is not integer"));
  }
};
MP_UNITS_DIAGNOSTIC_POP

/**
 * Parses the decimal digits at the start of a range as an `int`
 *
 * Parsing stops at the first character that is not a digit. A formatter calls it for a number
 * of its own in the format specification, such as a precision:
 *
 * @code{.cpp}
 * std::string_view precision = "3e";
 * auto pos = precision.begin();
 * int digits = utility::parse_nonnegative_int(pos, precision.end(), -1);  // 3, and `pos` points at 'e'
 * @endcode
 *
 * A formatter of a user type whose precision counts significant digits, as the concise notation
 * of @ref uncertain does, reads that number with it:
 *
 * @code{.cpp}
 * // the `N` of `{:.N}`, or 2 when the specification gives none
 * constexpr int significant_digits(std::string_view spec)
 * {
 *   if (spec.size() < 2 || spec[0] != '.' || spec[1] < '0' || '9' < spec[1]) return 2;
 *   auto digits = spec.begin() + 1;
 *   return utility::parse_nonnegative_int(digits, spec.end(), -1);
 * }
 * @endcode
 *
 * The first character must be a digit.
 *
 * @param begin the position of the first digit, advanced past the last one
 * @param end the end of the range
 * @param error_value the result for a number the function rejects
 * @return The number, or `error_value` if it is larger than the largest `int` or has more digits
 *         than it, leading zeros included
 *
 * @see @ref parse_dynamic_spec for a width that can also come from an argument
 */
template<std::forward_iterator It>
[[nodiscard]] constexpr int parse_nonnegative_int(It& begin, It end, int error_value)
  MP_UNITS_PRE(begin != end && '0' <= *begin && *begin <= '9')
{
  MP_UNITS_EXPECTS(begin != end && '0' <= *begin && *begin <= '9');
  unsigned value = 0, prev = 0;
  auto pos = begin;
  do {
    prev = value;
    value = value * 10 + unsigned(*pos - '0');
    ++pos;
  } while (pos != end && '0' <= *pos && *pos <= '9');
  auto num_digits = pos - begin;
  begin = pos;
  if (num_digits <= std::numeric_limits<int>::digits10) return static_cast<int>(value);
  // Check for overflow.
  const unsigned max = detail::to_unsigned((std::numeric_limits<int>::max)());
  return num_digits == std::numeric_limits<int>::digits10 + 1 && prev * 10ull + unsigned(pos[-1] - '0') <= max
           ? static_cast<int>(value)
           : error_value;
}

MP_UNITS_EXPORT_END
namespace detail {

template<typename Char>
[[nodiscard]] constexpr bool is_name_start(Char c)
{
  return ('a' <= c && c <= 'z') || ('A' <= c && c <= 'Z') || c == '_';
}

template<std::forward_iterator It, typename Handler>
[[nodiscard]] constexpr const It do_parse_arg_id(It begin, It end, Handler& handler)
{
  auto ch = *begin;
  if (ch >= '0' && ch <= '9') {
    int index = 0;
    constexpr int max = (std::numeric_limits<int>::max)();
    if (ch != '0')
      index = parse_nonnegative_int(begin, end, max);
    else
      ++begin;
    if (begin == end || (*begin != '}' && *begin != ':'))
      MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid format string"));
    handler.on_index(index);
    return begin;
  }
  if (ch == '%') return begin;  // mp-units extension
  if (!detail::is_name_start(ch)) {
    MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid format string"));
  }
  auto it = begin;
  do {
    ++it;
  } while (it != end && (detail::is_name_start(*it) || ('0' <= *it && *it <= '9')));
#if MP_UNITS_USE_FMTLIB
  handler.on_name({begin, detail::to_unsigned(it - begin)});
#else
  MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("named arguments are not supported in the C++ standard facilities"));
#endif

  return it;
}

template<std::forward_iterator It, typename Handler>
[[nodiscard]] constexpr It parse_arg_id(It begin, It end, Handler& handler) MP_UNITS_PRE(begin != end)
{
  MP_UNITS_EXPECTS(begin != end);
  auto ch = *begin;
  if (ch != '}' && ch != ':') return detail::do_parse_arg_id(begin, end, handler);
  handler.on_auto();
  return begin;
}

template<typename Char>
struct dynamic_spec_id_handler {
  MP_UNITS_STD_FMT::basic_format_parse_context<Char>& ctx;
  fmt_arg_ref<Char>& ref;

  constexpr void on_auto()
  {
    const int id = MP_UNITS_FMT_FROM_ARG_ID(ctx.next_arg_id());
    ref = fmt_arg_ref<Char>(id);
#if MP_UNITS_USE_FMTLIB
    ctx.check_dynamic_spec(id);
#elif __cpp_lib_format >= 202305L
    ctx.check_dynamic_spec_integral(MP_UNITS_FMT_TO_ARG_ID(id));
#endif
  }

  constexpr void on_index(int id)
  {
    ref = fmt_arg_ref<Char>(id);
    ctx.check_arg_id(MP_UNITS_FMT_TO_ARG_ID(id));
#if MP_UNITS_USE_FMTLIB
    ctx.check_dynamic_spec(id);
#elif __cpp_lib_format >= 202305L
    ctx.check_dynamic_spec_integral(MP_UNITS_FMT_TO_ARG_ID(id));
#endif
  }

#if MP_UNITS_USE_FMTLIB
  constexpr void on_name([[maybe_unused]] std::basic_string_view<Char> id)
  {
    ref = fmt_arg_ref<Char>(id);
    ctx.check_arg_id(id);
  }
#endif
};

}  // namespace detail

/**
 * Parses a width that is either a number or a reference to a format argument
 *
 * A number, as in `{:10}`, is stored in `value`. A reference in braces, as in `{:{}}` or
 * `{:{1}}`, is stored in `ref`, and the formatter's `format` reads the argument later with
 * @ref handle_dynamic_spec. Named references, as in `{:{width}}`, are supported with {fmt}
 * only. If the range starts with neither a digit nor `{`, or with `{%`, nothing is parsed.
 *
 * @ref parse_fill_align_width calls it right after the alignment. A formatter whose own
 * options sit between the alignment and the width, as the sign does in the standard grammar,
 * calls @ref parse_align, parses those options, and then calls this function.
 *
 * It throws `format_error` for a number that doesn't fit in an `int` and for a malformed
 * reference. The range must not be empty.
 *
 * @param begin the start of the width
 * @param end the end of the format specification
 * @param value the width, set if the range starts with a number
 * @param ref the reference to the argument, set if the range starts with `{`
 * @param ctx the parse context, which numbers and checks the argument
 * @return The position after the width
 *
 * @see @ref parse_fill_align_width for a complete formatter
 */
MP_UNITS_EXPORT template<std::forward_iterator It, typename Char = std::iter_value_t<It>>
[[nodiscard]] constexpr It parse_dynamic_spec(It begin, It end, int& value, fmt_arg_ref<Char>& ref,
                                              MP_UNITS_STD_FMT::basic_format_parse_context<Char>& ctx)
  MP_UNITS_PRE(begin != end)
{
  MP_UNITS_EXPECTS(begin != end);
  if ('0' <= *begin && *begin <= '9') {
    const int val = parse_nonnegative_int(begin, end, -1);
    if (val != -1)
      value = val;
    else
      MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("number is too big"));
  } else if (*begin == '{') {
    ++begin;
    if (*begin == '%') return begin - 1;  // mp-units extension
    auto handler = detail::dynamic_spec_id_handler<Char>{ctx, ref};
    if (begin != end) begin = detail::parse_arg_id(begin, end, handler);
    if (begin != end && *begin == '}') return ++begin;
    MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid format string"));
  }
  return begin;
}

namespace detail {

template<std::input_iterator It>
constexpr int code_point_length([[maybe_unused]] It begin)
{
  // an explicit `else`, or MSVC Debug reports the code after the `return` unreachable for a wide `Char` (C4702)
  if constexpr (sizeof(std::iter_value_t<It>) != 1)
    return 1;
  else {
    constexpr std::array lengths = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
                                    0, 0, 0, 0, 0, 0, 0, 0, 2, 2, 2, 2, 3, 3, 4, 0};
    const int len = lengths[static_cast<std::size_t>(static_cast<unsigned char>(*begin)) >> 3];

    // Compute the pointer to the next character early so that the next
    // iteration can start working on the next character. Neither Clang
    // nor GCC figure out this reordering on their own.
    return len + !len;
  }
}

}  // namespace detail

/**
 * Returns the position of the one modifier of a mutually exclusive group in a format specification
 *
 * A format specification may offer a group of letters of which at most one may be given, such
 * as the text encodings `U`, `A`, and `P` of the `unit` formatter:
 *
 * @code{.cpp}
 * std::string_view spec = "Ad";
 * auto encoding = utility::at_most_one_of(spec.begin(), spec.end(), "UAP");  // points at 'A'
 * @endcode
 *
 * A formatter of a user type checks a group of its own the same way, for example a bearing
 * printed in degrees with `{:d}` or as a compass point with `{:c}`:
 *
 * @code{.cpp}
 * constexpr char bearing_style(std::string_view spec)
 * {
 *   auto style = utility::at_most_one_of(spec.begin(), spec.end(), "dc");
 *   return style != spec.end() ? *style : 'd';
 * }
 * @endcode
 *
 * The result is `end` if no letter of the group is present. It throws `format_error` if two
 * are, which includes the same letter given twice.
 *
 * @param begin the start of the format specification
 * @param end the end of the format specification
 * @param modifiers the letters of the group
 */
MP_UNITS_EXPORT template<std::forward_iterator It>
[[nodiscard]] constexpr It at_most_one_of(It begin, It end, std::string_view modifiers)
{
  const It it = ::mp_units::detail::find_first_of(begin, end, modifiers.begin(), modifiers.end());
  if (it != end && ::mp_units::detail::find_first_of(it + 1, end, modifiers.begin(), modifiers.end()) != end)
    MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("only one of '" + std::string(modifiers) + "' modifiers allowed"));
  return it;
}

/**
 * Parses the fill and the alignment at the start of a format specification
 *
 * The alignment is one of `<`, `>`, and `^`, and the character before it, if any, is the fill.
 * A formatter calls it on its own when it has options between the alignment and the width,
 * such as a sign:
 *
 * @code{.cpp}
 * std::string_view spec = "*^+10";
 * utility::fill_align_width_format_specs<char> specs;
 * auto rest = utility::parse_align(spec.begin(), spec.end(), specs);  // fill '*', align center, `rest` points at '+'
 * @endcode
 *
 * A formatter of a user type that takes a sign, as the concise notation of @ref uncertain does,
 * parses its specification in three steps:
 *
 * @code{.cpp}
 * struct gauge_format_specs : utility::fill_align_width_format_specs<char> {
 *   char sign = '-';
 * };
 *
 * // parses `[[fill]align][sign][width]`, as in "{:*^+10}"
 * constexpr auto parse_gauge_specs(std::format_parse_context& ctx, gauge_format_specs& specs)
 * {
 *   auto it = utility::parse_align(ctx.begin(), ctx.end(), specs);
 *   if (it != ctx.end() && (*it == '+' || *it == ' ')) specs.sign = *it++;
 *   if (it != ctx.end()) it = utility::parse_dynamic_spec(it, ctx.end(), specs.width, specs.width_ref, ctx);
 *   return it;
 * }
 * @endcode
 *
 * If the specification gives no alignment, nothing is parsed and `default_align` is stored. It
 * throws `format_error` for `{` as the fill. The range must not be empty.
 *
 * @param begin the start of the format specification
 * @param end the end of the format specification
 * @param specs the specification whose `fill` and `align` are set
 * @param default_align the alignment stored when the specification gives none
 * @return The position after the alignment
 *
 * @tparam Specs a type with `fill` and `align` members, such as @ref fill_align_width_format_specs
 *
 * @see @ref parse_dynamic_spec for the width that may follow
 * @see @ref parse_fill_align_width for the fill, the alignment, and the width in one call
 */
MP_UNITS_EXPORT template<std::forward_iterator It, typename Specs>
[[nodiscard]] constexpr It parse_align(It begin, It end, Specs& specs, fmt_align default_align = fmt_align::none)
  MP_UNITS_PRE(begin != end)
{
  MP_UNITS_EXPECTS(begin != end);
  auto align = fmt_align::none;
  auto pos = begin + detail::code_point_length(begin);
  if (end - pos <= 0) pos = begin;
  for (;;) {
    switch (detail::to_ascii(*pos)) {
      case '<':
        align = fmt_align::left;
        break;
      case '>':
        align = fmt_align::right;
        break;
      case '^':
        align = fmt_align::center;
        break;
    }
    if (align != fmt_align::none) {
      if (pos != begin) {
        auto ch = *begin;
        if (ch == '}') return begin;
        if (ch == '{') MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid fill character '{'"));
        specs.fill = {begin, pos};
        begin = pos + 1;
      } else {
        ++begin;
      }
      break;
    }
    if (pos == begin) break;
    pos = begin;
  }
  if (align == fmt_align::none) align = default_align;  // mp-units extension
  specs.align = align;
  return begin;
}

namespace detail {

// Based on `fmt::detail::display_width_of` (fmtlib 12.2): East Asian wide and fullwidth
// characters and the emoji blocks take two columns, everything else one.
[[nodiscard]] constexpr int display_width_of(std::uint32_t cp) noexcept
{
  return 1 + (cp >= 0x1100 &&
              (cp <= 0x115f ||                                    // Hangul Jamo init. consonants
               cp == 0x2329 ||                                    // LEFT-POINTING ANGLE BRACKET
               cp == 0x232a ||                                    // RIGHT-POINTING ANGLE BRACKET
               (cp >= 0x2e80 && cp <= 0xa4cf && cp != 0x303f) ||  // CJK ... Yi except IDEOGRAPHIC HALF FILL SPACE
               (cp >= 0xac00 && cp <= 0xd7a3) ||                  // Hangul Syllables
               (cp >= 0xf900 && cp <= 0xfaff) ||                  // CJK Compatibility Ideographs
               (cp >= 0xfe10 && cp <= 0xfe19) ||                  // Vertical Forms
               (cp >= 0xfe30 && cp <= 0xfe6f) ||                  // CJK Compatibility Forms
               (cp >= 0xff00 && cp <= 0xff60) ||                  // Fullwidth Forms
               (cp >= 0xffe0 && cp <= 0xffe6) ||                  // Fullwidth Forms
               (cp >= 0x20000 && cp <= 0x2fffd) ||                // CJK
               (cp >= 0x30000 && cp <= 0x3fffd) ||                //
               (cp >= 0x1f300 && cp <= 0x1f64f) ||                // Misc Symbols and Pictographs + Emoticons
               (cp >= 0x1f900 && cp <= 0x1f9ff)));                // Supplemental Symbols and Pictographs
}

// The estimated display width of `s` in columns, which is what [format.string.std] pads to.
// Counting code units instead pads every non-ASCII unit symbol short (`g₀`, `°`, `Ω`, `µm`).
// Like fmtlib, single-byte text is decoded as UTF-8 (a malformed byte counts as one column) and
// wider character types count one column per code unit.
template<typename Char>
[[nodiscard]] constexpr int display_width(std::basic_string_view<Char> s) noexcept
{
  if constexpr (sizeof(Char) != 1)
    return static_cast<int>(s.size());
  else {
    int width = 0;
    std::size_t i = 0;
    while (i < s.size()) {
      const auto lead = static_cast<unsigned char>(s[i]);
      const auto len = static_cast<std::size_t>(lead < 0x80           ? 1
                                                : (lead >> 5) == 0x6  ? 2
                                                : (lead >> 4) == 0xe  ? 3
                                                : (lead >> 3) == 0x1e ? 4
                                                                      : 0);
      std::uint32_t cp = (len == 1) ? lead : (lead & (0x7fU >> len));
      bool valid = len != 0 && i + len <= s.size();
      for (std::size_t k = 1; valid && k < len; ++k) {
        const auto cont = static_cast<unsigned char>(s[i + k]);
        valid = (cont & 0xc0) == 0x80;
        cp = (cp << 6) | (cont & 0x3fU);
      }
      if (valid) {
        width += display_width_of(cp);
        i += len;
      } else {
        ++width;
        ++i;
      }
    }
    return width;
  }
}

}  // namespace detail

// The fill/align/width part of a `std-format-spec` and the padding it drives.
// TODO the below should be exposed by the C++ Standard Library (used in our examples)
MP_UNITS_EXPORT_BEGIN

template<typename Char>
struct fill_align_width_format_specs {
  fill_t<Char> fill;
  fmt_align align : 4 = fmt_align::none;
  int width = 0;
  fmt_arg_ref<Char> width_ref;
};

/**
 * Parses the fill, the alignment, and the width at the start of a format specification
 *
 * Together with @ref handle_dynamic_spec and @ref write_padded, it lets a formatter of a user
 * type accept the same `[[fill]align][width]` options as the formatters of the library:
 *
 * @code{.cpp}
 * struct axis_label {
 *   std::string_view name;
 *   std::string_view symbol;
 * };
 *
 * template<>
 * struct std::formatter<axis_label> {
 *   utility::fill_align_width_format_specs<char> specs_;
 *
 *   constexpr auto parse(std::format_parse_context& ctx)
 *   {
 *     return utility::parse_fill_align_width(ctx, ctx.begin(), ctx.end(), specs_);
 *   }
 *
 *   auto format(const axis_label& label, std::format_context& ctx) const
 *   {
 *     auto specs = specs_;
 *     utility::handle_dynamic_spec<utility::width_checker>(specs.width, specs.width_ref, ctx);
 *     const std::string text = std::format("{} [{}]", label.name, label.symbol);
 *     return utility::write_padded<char>(ctx.out(), text, specs.width, specs.align, specs.fill);
 *   }
 * };
 *
 * const axis_label time_column{"time", "s"};
 * const axis_label speed_column{"speed", "km/h"};
 * std::cout << std::format("|{:^12}|{:*>{}}|", time_column, speed_column, 16);  // |  time [s]  |****speed [km/h]|
 * @endcode
 *
 * It parses nothing if the specification is empty or starts with `}`.
 *
 * @param ctx the parse context, which checks the index of a width argument
 * @param begin the start of the format specification
 * @param end the end of the format specification
 * @param specs the specification whose `fill`, `align`, `width`, and `width_ref` are set
 * @param default_align the alignment stored when the specification gives none
 * @return The position after the width
 *
 * @tparam Specs a type with the members of @ref fill_align_width_format_specs
 *
 * @see @ref parse_align for a grammar with options between the alignment and the width
 * @see @ref parse_dynamic_spec for the width after such options
 */
template<std::forward_iterator It, typename Specs>
[[nodiscard]] constexpr It parse_fill_align_width(
  MP_UNITS_STD_FMT::basic_format_parse_context<std::iter_value_t<It>>& ctx, It begin, It end, Specs& specs,
  fmt_align default_align = fmt_align::none)
{
  auto it = begin;
  if (it == end || *it == '}') return it;

  it = mp_units::utility::parse_align(it, end, specs, default_align);
  if (it == end) return it;

  return mp_units::utility::parse_dynamic_spec(it, end, specs.width, specs.width_ref, ctx);
}

/**
 * Writes a string padded to a width with a fill character
 *
 * A formatter that has built its text writes it with this function to honor the fill, the
 * alignment, and the width of the format specification. The width is counted in display
 * columns, estimated as {fmt} does, not in bytes, so `µ`, two bytes in UTF-8, takes one column:
 *
 * @code{.cpp}
 * std::string padded;
 * utility::write_padded<char>(std::back_inserter(padded), "µm", 4, utility::fmt_align::right, {});  // "  µm"
 * @endcode
 *
 * Text as wide as `width` or wider is written unpadded. @ref fmt_align::none and
 * @ref fmt_align::numeric pad on the right, as @ref fmt_align::left does.
 *
 * @param out the output iterator
 * @param s the text
 * @param width the width to pad to, in columns
 * @param align the side of the padding
 * @param fill the character to pad with
 * @return The output iterator past the written text
 *
 * @tparam Char the character type of the text
 *
 * @see @ref parse_fill_align_width for a complete formatter that calls it
 */
template<typename Char, std::output_iterator<Char> Out>
constexpr Out write_padded(Out out, std::basic_string_view<Char> s, int width, fmt_align align,
                           const fill_t<Char>& fill)
{
  const int len = detail::display_width(s);
  const int pad = (width > len) ? width - len : 0;
  const int lpad = (align == fmt_align::center) ? pad / 2 : (align == fmt_align::right) ? pad : 0;
  const int rpad = pad - lpad;
  auto write_fill = [&](int n) {
    for (int i = 0; i < n; ++i)
      for (std::size_t j = 0; j < fill.size(); ++j) *out++ = fill[j];
  };
  write_fill(lpad);
  MP_UNITS_DIAGNOSTIC_PUSH
  // Loop variable shadows a `si::unit_symbols` short name when `using namespace si::unit_symbols`
  // is in scope at the call site (MSVC C4459); the local variable here is the documented
  // canonical name for this trivial loop.
  MP_UNITS_DIAGNOSTIC_IGNORE_SHADOW
  for (Char c : s) *out++ = c;
  MP_UNITS_DIAGNOSTIC_POP
  write_fill(rpad);
  return out;
}

MP_UNITS_EXPORT_END
}  // namespace mp_units::utility

// NOLINTEND(cppcoreguidelines-pro-bounds-pointer-arithmetic, cppcoreguidelines-pro-type-union-access)
