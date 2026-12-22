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
#include <mp-units/bits/diagnostic_annotations.h>
#include <mp-units/bits/diagnostics.h>
#include <mp-units/bits/hacks.h>
#include <mp-units/bits/module_macros.h>
#include <mp-units/bits/text_tools.h>
#include <mp-units/compat_macros.h>
#include <mp-units/ext/fixed_string.h>
#include <mp-units/ext/inplace_vector.h>
#include <mp-units/ext/type_traits.h>
#include <mp-units/framework/dimension_concepts.h>
#include <mp-units/framework/symbol_text.h>
#include <mp-units/framework/symbolic_expression.h>
#if MP_UNITS_HOSTED
#include <mp-units/bits/ostream.h>
#include <mp-units/utility/format.h>
#endif

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/ext/contracts.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <cstdint>
#include <iterator>
#include <string_view>
#include <type_traits>
#if MP_UNITS_HOSTED
#include <string>
#endif
#endif  // MP_UNITS_IMPORT_STD
#endif  // MP_UNITS_IN_MODULE_INTERFACE

namespace mp_units {

template<detail::SymbolicTerm... Expr>
struct derived_dimension;

MP_UNITS_EXPORT struct dimension_one;

namespace detail {

template<typename... Expr>
struct derived_dimension_impl : expr_fractions<dimension_one, Expr...> {};

#if MP_UNITS_HOSTED
template<typename CharT, typename Traits, Dimension D>
std::basic_ostream<CharT, Traits>& dimension_to_stream(std::basic_ostream<CharT, Traits>& os, D d);
#endif

#if MP_UNITS_DIAGNOSTIC_ANNOTATIONS
// The pretty name of a dimension, empty for a helper base that is not one
template<typename T>
consteval std::string dimension_pretty_name()
{
  if constexpr (!Dimension<T>)
    return {};
  else if constexpr (is_specialization_of<T, derived_dimension>)
    return fraction_pretty_name(typename T::_num_{}, typename T::_den_{},
                                []<typename F>() { return dimension_pretty_name<F>(); });
  else
    return type_pretty_name<T>();
}
#endif

// Every dimension is spelled in diagnostics as code names it: `isq::dim_length`,
// `isq::dim_length / pow<2>(isq::dim_time)`
struct MP_UNITS_DISPLAY_AS_INHERITED(dimension_pretty_name) dimension_interface {
#if MP_UNITS_HOSTED
  template<typename CharT, typename Traits, Dimension D>
  friend std::basic_ostream<CharT, Traits>& operator<<(std::basic_ostream<CharT, Traits>& os, D d)
  {
    return detail::dimension_to_stream(os, d);
  }
#endif

  template<Dimension Lhs, Dimension Rhs>
  [[nodiscard]] friend consteval Dimension auto operator*(Lhs, Rhs)
  {
    return expr_multiply<derived_dimension, dimension_one>(Lhs{}, Rhs{});
  }

  template<Dimension Lhs, Dimension Rhs>
  [[nodiscard]] friend consteval Dimension auto operator/(Lhs, Rhs)
  {
    return expr_divide<derived_dimension, dimension_one>(Lhs{}, Rhs{});
  }

  template<Dimension Lhs, Dimension Rhs>
  [[nodiscard]] friend consteval bool operator==(Lhs, Rhs)
  {
    return std::is_same_v<Lhs, Rhs>;
  }

  // Clang <= 18 does not support default template arguments in friend function templates.
  // The two overloads below are a workaround. The intended library API (and the one that
  // should be proposed for ISO standardization) is a single function template:
  //
  //   template<std::intmax_t Num, std::intmax_t Den = 1, Dimension D>
  //     requires(Den != 0)
  //   [[nodiscard]] friend consteval Dimension auto pow(D d)
  //   {
  //     return detail::expr_pow<Num, Den, derived_dimension, struct dimension_one>(d);
  //   }
  /**
   * Raises a dimension to the `Num/Den` power
   *
   * Code rarely computes a dimension because every quantity specification has one already.
   * A generic function may still compare the dimension it gets with the one it expects:
   *
   * @code{.cpp}
   * // a variance is in the square of the dimension of the value it describes, whatever its kind
   * template<QuantityPoint QP, Quantity Var>
   *   requires(Var::dimension == pow<2>(QP::dimension))
   * void print_estimate(QP value, Var variance)
   * {
   *   std::cout << value << " ± " << sqrt(variance) << "\n";
   * }
   * @endcode
   *
   * @param d the base
   * @return `d` raised to the `Num/Den` power
   *
   * @tparam Num the numerator of the exponent
   * @tparam Den the denominator of the exponent, which can't be zero
   * @tparam D the type of the dimension
   *
   * @see @ref sqrt for the square root
   * @see @ref cbrt for the cube root
   * @see @ref inverse for the power of -1
   */
  template<std::intmax_t Num, std::intmax_t Den, Dimension D>
    requires(Den != 0)
  [[nodiscard]] friend consteval Dimension auto pow(D d)
  {
    return detail::expr_pow<Num, Den, derived_dimension, struct dimension_one>(d);
  }

  /**
   * Raises a dimension to the integral power `Num`
   *
   * @param d the base
   * @return `d` raised to the power `Num`
   *
   * @tparam Num the exponent
   * @tparam D the type of the dimension
   *
   * @see @ref sqrt for the square root
   * @see @ref cbrt for the cube root
   * @see @ref inverse for the power of -1
   */
  template<std::intmax_t Num, Dimension D>
  [[nodiscard]] friend consteval Dimension auto pow(D d)
  {
    return detail::expr_pow<Num, 1, derived_dimension, struct dimension_one>(d);
  }

  /**
   * Computes the square root of a dimension
   *
   * A generic function uses it to compare the dimension it gets with the one it expects:
   *
   * @code{.cpp}
   * // an outlier lies more than three standard deviations from the prediction
   * template<Quantity Residual, Quantity Var>
   *   requires(sqrt(Var::dimension) == Residual::dimension)
   * bool is_outlier(Residual residual, Var variance)
   * {
   *   return abs(residual) > 3 * sqrt(variance);
   * }
   * @endcode
   *
   * @param d the radicand
   * @return The square root of `d`
   *
   * @see @ref cbrt for the cube root
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval Dimension auto sqrt(Dimension auto d) { return pow<1, 2>(d); }
  /**
   * Computes the cube root of a dimension
   *
   * A type that tracks only the dimension of a value, as in pure dimensional analysis, uses it to
   * give the dimension of a cube root:
   *
   * @code{.cpp}
   * // a symbolic expression that tracks the dimension of what it computes
   * template<Dimension auto D>
   * struct dim_expr {
   *   std::string text;
   * };
   *
   * template<Dimension auto D>
   * dim_expr<cbrt(D)> cube_root(const dim_expr<D>& arg) { return {"cbrt(" + arg.text + ")"}; }
   * @endcode
   *
   * @param d the radicand
   * @return The cube root of `d`
   *
   * @see @ref sqrt for the square root
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval Dimension auto cbrt(Dimension auto d) { return pow<1, 3>(d); }
  // `dimension_one` is defined after this interface, so the identity is passed as a type
  /**
   * Computes the inverse of a dimension
   *
   * A type that tracks only the dimension of a value, as in pure dimensional analysis, uses it to
   * give the dimension of a reciprocal:
   *
   * @code{.cpp}
   * // a symbolic expression that tracks the dimension of what it computes
   * template<Dimension auto D>
   * struct dim_expr {
   *   std::string text;
   * };
   *
   * template<Dimension auto D>
   * dim_expr<inverse(D)> reciprocal(const dim_expr<D>& arg) { return {"1 / " + arg.text}; }
   * @endcode
   *
   * @param d the dimension to invert
   * @return The inverse of `d`
   *
   * @see @ref pow for any rational power
   */
  [[nodiscard]] friend consteval Dimension auto inverse(Dimension auto d)
  {
    return detail::expr_invert<derived_dimension, struct dimension_one>(d);
  }
};

}  // namespace detail

/**
 * A dimension of a base quantity
 *
 * Base quantity is a quantity in a conventionally chosen subset of a given system of quantities, where no quantity
 * in the subset can be expressed in terms of the other quantities within that subset. They are referred to as
 * being mutually independent since a base quantity cannot be expressed as a product of powers of the other base
 * quantities.
 *
 * `Symbol` template parameter is an unique identifier of the base dimension. The same identifiers can be multiplied
 * and divided which will result with an adjustment of its factor in an exponent of a `derived_dimension`
 * (in case of zero the dimension will be simplified and removed from further analysis of current expresion).
 *
 * User should derive a strong type from this class template rather than use it directly in the source code.
 * For example:
 *
 * @code{.cpp}
 * inline constexpr struct dim_length : base_dimension<"L"> {} dim_length;
 * inline constexpr struct dim_time : base_dimension<"T"> {} dim_time;
 * inline constexpr struct dim_mass : base_dimension<"M"> {} dim_mass;
 * @endcode
 *
 * @note A common convention in this library is to assign the same name for a type and an object of this type.
 *       Besides defining them user never works with the dimension types in the source code. All operations
 *       are done on the objects. Contrarily, the dimension types are the only one visible in the compilation
 *       errors. Having them of the same names improves user experience and somehow blurs those separate domains.
 *
 * @tparam Symbol an unique identifier of the base dimension used to provide dimensional analysis support
 */
MP_UNITS_EXPORT template<symbol_text Symbol>
struct base_dimension : detail::dimension_interface {
  static constexpr decltype(Symbol) _symbol_ = Symbol;  ///< Unique base dimension identifier
};

/**
 * A dimension of a derived quantity
 *
 * Derived dimension is an expression of the dependence of a quantity on the base quantities of a system of quantities
 * as a product of powers of factors corresponding to the base quantities, omitting any numerical factors.
 *
 * Instead of using a raw list of exponents this library decided to use symbolic expression syntax to make types
 * more digestible for the user. The positive exponents are ordered first and all negative exponents are put as a list
 * into the `per<...>` class template. If a power of exponent is different than `1` the dimension type is enclosed in
 * `power<Dim, Num, Den>` class template. Otherwise, it is just put directly in the list without any wrapper. There
 * is also one special case. In case all of the exponents are negative than the `dimension_one` being a dimension of
 * a dimensionless quantity is put in the front to increase the readability.
 *
 * For example:
 *
 * @code{.cpp}
 * // snippet-template: isq
 * inline constexpr auto dim_frequency = inverse(dim_time);
 * inline constexpr auto dim_speed = dim_length / dim_time;
 * inline constexpr auto dim_acceleration = dim_speed / dim_time;
 * inline constexpr auto dim_force = dim_mass * dim_acceleration;
 * inline constexpr auto dim_energy = dim_force * dim_length;
 * @endcode
 *
 * - `dim_frequency` is of type `derived_dimension<dimension_one, per<dim_time>>`
 * - `dim_speed` is of type `derived_dimension<dim_length, per<dim_time>>`
 * - `dim_acceleration` is of type `derived_dimension<dim_length, per<power<dim_time, 2>>>`
 * - `dim_force` is of type `derived_dimension<dim_length, dim_mass, per<power<dim_time, 2>>>`
 * - `dim_energy` is of type `derived_dimension<power<dim_length, 2>, dim_mass, per<power<dim_time, 2>>>`
 *
 * @note A common convention in this library is to assign the same name for a type and an object of this type.
 *       Besides defining them user never works with the dimension types in the source code. All operations
 *       are done on the objects. Contrarily, the dimension types are the only one visible in the compilation
 *       errors. Having them of the same names improves user experience and somehow blurs those separate domains.
 *
 * @tparam Expr a parameter pack consisting tokens allowed in the dimension specification
 *         (base dimensions, `dimension_one`, `power<Dim, Num, Den>`, `per<...>`)
 *
 * @note User should not instantiate this type! It is not exported from the C++ module. The library will
 *       instantiate this type automatically based on the dimensional arithmetic equation provided by the user.
 */
template<detail::SymbolicTerm... Expr>
struct derived_dimension final : detail::dimension_interface, detail::derived_dimension_impl<Expr...> {};

/**
 * The dimension in which every base dimension has the exponent zero
 *
 * It is the dimension of @ref dimensionless and of every quantity defined from it. Such a
 * quantity may appear as a count or be created as a ratio of two quantities of the same
 * dimension:
 *
 * @code{.cpp}
 * // a screen 527 mm wide and 296 mm high
 * quantity aspect_ratio = isq::width(527. * mm) / isq::height(296. * mm);
 * constexpr bool is_ratio = aspect_ratio.dimension == dimension_one;  // true
 * @endcode
 *
 * @see [Dimensionless Quantities](docs:users_guide/framework_basics/dimensionless_quantities) in the
 * User's Guide
 */
MP_UNITS_EXPORT inline constexpr struct dimension_one final :
    detail::dimension_interface,
    detail::derived_dimension_impl<> {
} dimension_one;

MP_UNITS_EXPORT_BEGIN

// The suppression covers the whole definition: Clang up to 21 reports the deprecated member from
// the implicitly defined copy constructor, while a user naming `encoding` is still warned
MP_UNITS_DIAGNOSTIC_PUSH
MP_UNITS_DIAGNOSTIC_IGNORE_DEPRECATED
struct dimension_symbol_formatting {
  MP_UNITS_DEPRECATED_HACK([[deprecated("2.5.0: Use `char_set` instead")]])
  character_set encoding = character_set::unicode;
  character_set char_set = encoding;
};
MP_UNITS_DIAGNOSTIC_POP

MP_UNITS_EXPORT_END

namespace detail {

template<typename CharT, std::output_iterator<CharT> Out, Dimension D>
  requires requires { D::_symbol_; }
[[nodiscard]] constexpr Out dimension_symbol_impl(Out out, D, const dimension_symbol_formatting& fmt,
                                                  bool negative_power)
{
  return copy_symbol<CharT>(D::_symbol_, fmt.char_set, negative_power, out);
}

template<typename CharT, std::output_iterator<CharT> Out, typename F, int Num, int... Den>
[[nodiscard]] constexpr auto dimension_symbol_impl(Out out, const power<F, Num, Den...>&,
                                                   const dimension_symbol_formatting& fmt, bool negative_power)
{
  out = dimension_symbol_impl<CharT>(out, F{}, fmt, false);  // negative power component will be added below if needed
  return copy_symbol_exponent<CharT, Num, Den...>(fmt.char_set, negative_power, out);
}

template<typename CharT, std::output_iterator<CharT> Out, typename... Ms>
[[nodiscard]] constexpr Out dimension_symbol_impl(Out out, const type_list<Ms...>&,
                                                  const dimension_symbol_formatting& fmt, bool negative_power)
{
  return (..., (out = dimension_symbol_impl<CharT>(out, Ms{}, fmt, negative_power)));
}

template<typename CharT, std::output_iterator<CharT> Out, typename... Nums, typename... Dens>
[[nodiscard]] constexpr Out dimension_symbol_impl(Out out, const type_list<Nums...>& nums,
                                                  const type_list<Dens...>& dens,
                                                  const dimension_symbol_formatting& fmt)
{
  if constexpr (sizeof...(Nums) == 0 && sizeof...(Dens) == 0) {
    // dimensionless quantity
    *out++ = '1';
    return out;
  } else if constexpr (sizeof...(Dens) == 0) {
    // no denominator
    return dimension_symbol_impl<CharT>(out, nums, fmt, false);
  } else {
    if constexpr (sizeof...(Nums) > 0) out = dimension_symbol_impl<CharT>(out, nums, fmt, false);
    return dimension_symbol_impl<CharT>(out, dens, fmt, true);
  }
}

template<typename CharT, std::output_iterator<CharT> Out, typename... Expr>
[[nodiscard]] constexpr Out dimension_symbol_impl(Out out, const derived_dimension_impl<Expr...>&,
                                                  const dimension_symbol_formatting& fmt, bool negative_power)
  MP_UNITS_PRE(negative_power == false)
{
  (void)negative_power;
  MP_UNITS_EXPECTS(negative_power == false);
  return dimension_symbol_impl<CharT>(out, typename derived_dimension_impl<Expr...>::_num_{},
                                      typename derived_dimension_impl<Expr...>::_den_{}, fmt);
}


}  // namespace detail

/**
 * Writes the symbol of a dimension to an output iterator
 *
 * Use it to append the symbol to text that is being built, or when the formatting is known
 * only at run time:
 *
 * @code{.cpp}
 * std::string label = "power: ";
 * dimension_symbol_to(std::back_inserter(label), get_dimension(isq::power), {.char_set = character_set::basic});
 * // label == "power: L^2MT^-3"
 * @endcode
 *
 * @param out the iterator to write to
 * @param d the dimension
 * @param fmt the formatting options
 * @return The iterator past the last character written
 *
 * @tparam CharT the character type of the output
 * @tparam Out the type of the output iterator
 * @tparam D the type of the dimension
 *
 * @see @ref dimension_symbol for the symbol as a compile-time constant
 * @see @ref dimension_symbol_formatting for the formatting options
 * @see [Text Output](docs:users_guide/framework_basics/text_output#dimension_symbol_to) in the User's Guide
 */
MP_UNITS_EXPORT template<typename CharT = char, std::output_iterator<CharT> Out, Dimension D>
constexpr Out dimension_symbol_to(Out out, D d, const dimension_symbol_formatting& fmt = dimension_symbol_formatting{})
{
  return detail::dimension_symbol_impl<CharT>(out, d, fmt, false);
}

namespace detail {

MP_UNITS_EXPORT template<dimension_symbol_formatting fmt, typename CharT, Dimension D>
[[nodiscard]] consteval auto dimension_symbol_impl(D)
{
  constexpr auto oversized_symbol_text = []() consteval {
    // std::basic_string<CharT> text;  // TODO uncomment when https://wg21.link/P3032 is supported
    detail::inplace_vector<CharT, 128> text;
    dimension_symbol_to<CharT>(std::back_inserter(text), D{}, fmt);
    return text;
  }();
  return basic_fixed_string<CharT, oversized_symbol_text.size()>(std::from_range, oversized_symbol_text);
}

template<dimension_symbol_formatting fmt, typename CharT, Dimension D>
constexpr auto dimension_symbol_result = dimension_symbol_impl<fmt, CharT>(D{});

}  // namespace detail

// TODO Refactor to `dimension_symbol(D, fmt)` when P1045: constexpr Function Parameters is available
/**
 * Returns the symbol of a dimension, generated at compile time
 *
 * The formatting is a template argument because the text is generated during compilation.
 * The view refers to text with static storage duration, so it never dangles.
 *
 * @code{.cpp}
 * constexpr Dimension auto dim_power = get_dimension(isq::power);
 * constexpr std::string_view symbol = dimension_symbol(dim_power);                                        // L²MT⁻³
 * constexpr std::string_view portable = dimension_symbol<{.char_set = character_set::basic}>(dim_power);  // L^2MT^-3
 * @endcode
 *
 * It needs no formatting library, so generic code can write the symbol to any stream:
 *
 * @code{.cpp}
 * // a data file records the dimension of each channel, so that a reader can check it before use
 * template<Quantity Q>
 * void write_channel_header(std::ostream& os, std::string_view name)
 * {
 *   os << name << ' ' << dimension_symbol<{.char_set = character_set::basic}>(Q::dimension) << '\n';
 * }
 * @endcode
 *
 * @tparam fmt the formatting options
 * @tparam CharT the character type of the result
 * @tparam D the type of the dimension
 *
 * @see @ref dimension_symbol_to for writing the symbol to an output iterator
 * @see @ref dimension_symbol_formatting for the formatting options
 * @see [Text Output](docs:users_guide/framework_basics/text_output#dimension_symbol) in the User's Guide
 */
MP_UNITS_EXPORT template<dimension_symbol_formatting fmt = dimension_symbol_formatting{}, typename CharT = char,
                         Dimension D>
[[nodiscard]] consteval std::basic_string_view<CharT> dimension_symbol(D)
{
  return detail::dimension_symbol_result<fmt, CharT, D>.view();
}

#if MP_UNITS_HOSTED

template<typename CharT, typename Traits, Dimension D>
std::basic_ostream<CharT, Traits>& detail::dimension_to_stream(std::basic_ostream<CharT, Traits>& os, D d)
{
  return detail::to_stream(os, [&](std::basic_ostream<CharT, Traits>& oss) {
    mp_units::dimension_symbol_to<CharT>(std::ostream_iterator<CharT, CharT, Traits>(oss), d);
  });
}

#endif  // MP_UNITS_HOSTED

}  // namespace mp_units

#if MP_UNITS_HOSTED

//
// Grammar
//
// dimension-format-spec = [fill-and-align], [width], [dimension-spec];
// dimension-spec        = [character-set];
// character-set         = 'U' | 'P';
//
template<typename D, typename Char>
  requires(MP_UNITS_FORMATTER_HACK(D, mp_units::Dimension<D>))
class MP_UNITS_STD_FMT::formatter<D, Char> {
  struct format_specs :
      mp_units::utility::fill_align_width_format_specs<Char>,
      mp_units::dimension_symbol_formatting {};
  format_specs specs_{};

  template<std::forward_iterator It>
  constexpr It parse_dimension_specs(It begin, It end)
  {
    auto it = begin;
    if (it == end || *it == '}') return begin;

    constexpr auto valid_modifiers = std::string_view{"UP"};
    for (; it != end && *it != '}'; ++it) {
      // not `valid_modifiers.find(*it)`, which would narrow a wide character to a valid modifier
      if (mp_units::detail::find_first_of(it, it + 1, valid_modifiers.begin(), valid_modifiers.end()) != it)
        MP_UNITS_THROW(MP_UNITS_STD_FMT::format_error("invalid dimension modifier specified"));
    }
    end = it;

    if (it = mp_units::utility::at_most_one_of(begin, end, "UP"); it != end)
      specs_.char_set = (*it == 'U') ? mp_units::character_set::unicode : mp_units::character_set::basic;

    return end;
  }

public:
  constexpr auto parse(MP_UNITS_STD_FMT::basic_format_parse_context<Char>& ctx) -> decltype(ctx.begin())
  {
    const auto begin = ctx.begin();
    auto end = ctx.end();

    auto it = parse_fill_align_width(ctx, begin, end, specs_);
    if (it == end) return it;

    return parse_dimension_specs(it, end);
  }

  template<typename FormatContext>
  constexpr auto format(const D& d, FormatContext& ctx) const -> decltype(ctx.out())
  {
    auto specs = specs_;
    mp_units::utility::handle_dynamic_spec<mp_units::utility::width_checker>(specs.width, specs.width_ref, ctx);

    // Use a fixed-size stack buffer so that dimension_symbol_to is always instantiated
    // with Char* regardless of the FormatContext iterator type. This collapses all
    // call-site instantiations of dimension_symbol_impl to a single one (Char*).
    Char buf[128];
    const Char* const end = mp_units::dimension_symbol_to<Char>(buf, d, specs);
    return mp_units::utility::write_padded<Char>(ctx.out(), std::basic_string_view<Char>{buf, end}, specs.width,
                                                 specs.align, specs.fill);
  }
};

#endif  // MP_UNITS_HOSTED
