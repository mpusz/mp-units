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

// clang-format reads a header that uses `^^` as Objective-C, where `^` starts a block
// clang-format Language: Cpp

#pragma once

#include <mp-units/bits/module_macros.h>

#ifndef MP_UNITS_IN_MODULE_INTERFACE
#include <mp-units/framework/quantity_spec.h>
#ifndef MP_UNITS_IMPORT_STD
#include <version>
#if defined(__cpp_impl_reflection)
#include <concepts>
#include <meta>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>
#endif
#endif
#endif

// The check reports a conflict by throwing during constant evaluation, so it needs constexpr exceptions
#if defined(__cpp_impl_reflection) && defined(__cpp_constexpr_exceptions)

namespace mp_units::utility {

namespace detail {

// A quantity that declares an opposite itself rather than inheriting one from its parent
template<typename T>
constexpr bool declares_opposite = false;
template<mp_units::detail::NamedQuantitySpec T>
  requires mp_units::detail::HasOpposite<T>
constexpr bool declares_opposite<T> = mp_units::detail::declares_opposite_itself<T>();

template<typename T>
using declared_opposite_t = MP_UNITS_NONCONST_TYPE(T::_opposite_);

// `X` is `Q` or a descendant that stays on the side of `Q` in a pair, as for
// `detail::are_opposite`: every quantity on the way is a real scalar of the same kind
template<typename Q, typename X>
constexpr bool is_a_v = mp_units::detail::real_scalar_chain<Q, X>() &&
                        std::is_same_v<mp_units::detail::kind_root<Q>, mp_units::detail::kind_root<X>>;

struct opposite_declaration {
  std::meta::info quantity;
  std::meta::info opposite;
};

// One `opposite_of` declaration that contradicts another
struct opposite_conflict {
  opposite_declaration declaration;
  opposite_declaration other;
  std::string message;
};

consteval void collect_opposite_declarations(std::meta::info scope, std::vector<opposite_declaration>& out)
{
  if (!std::meta::is_namespace(scope))
    MP_UNITS_THROW(std::invalid_argument(
      "`opposites_consistent` scans namespaces: " + std::string(std::meta::display_string_of(scope)) + " is not one"));

  // GCC 16 rejects a range-for loop over the result of `members_of` in a recursive call, with
  // "accessing outside its lifetime" when the temporary is destroyed, so the result gets a name
  // UPSTREAM(gcc 16, none)
  const std::vector<std::meta::info> members = std::meta::members_of(scope, std::meta::access_context::unchecked());
  constexpr std::meta::info declares = ^^declares_opposite;
  constexpr std::meta::info opposite = ^^declared_opposite_t;
  for (const std::meta::info member : members) {
    if (std::meta::is_namespace(member)) {
      if (!std::meta::is_namespace_alias(member)) collect_opposite_declarations(member, out);
    } else if (std::meta::is_type(member) && !std::meta::is_type_alias(member) && std::meta::is_class_type(member) &&
               std::meta::is_complete_type(member) &&
               std::meta::extract<bool>(std::meta::substitute(declares, {member})))
      out.push_back({member, std::meta::dealias(std::meta::substitute(opposite, {member}))});
  }
}

[[nodiscard]] consteval bool is_a(std::meta::info of, std::meta::info quantity)
{
  constexpr std::meta::info is_a_template = ^^is_a_v;
  return std::meta::extract<bool>(std::meta::substitute(is_a_template, {of, quantity}));
}

[[nodiscard]] consteval std::string name_of(std::meta::info entity)
{
  return "`" + std::string(std::meta::display_string_of(entity)) + "`";
}

// The definition of a quantity checks the declarations along its own chain and the chain of its
// opposite. Two declarations elsewhere in the tree can still contradict each other through the
// side of a pair that doesn't declare it, because nothing on that side records the pair:
// - a quantity below that side declares an opposite that is not below the declaring side, and
// - a quantity is declared the opposite of one below that side by a quantity not below the
//   declaring side.
// These are the definition-time checks applied from the other side of the pair.
template<std::same_as<std::meta::info>... Ns>
[[nodiscard]] consteval std::vector<opposite_conflict> opposite_conflicts(Ns... namespaces)
{
  std::vector<opposite_declaration> declarations;
  // a namespace alias names the namespace to scan; the aliases nested in it are skipped, because
  // they name namespaces scanned elsewhere or outside the given ones
  (detail::collect_opposite_declarations(std::meta::dealias(namespaces), declarations), ...);

  std::vector<opposite_conflict> conflicts;
  for (const opposite_declaration& decl : declarations) {
    for (const opposite_declaration& other : declarations) {
      if (decl.quantity == other.quantity) continue;
      const std::string head = name_of(decl.quantity) + " declares " + name_of(decl.opposite) + " its opposite, but ";
      const std::string pair = ", the opposite of " + name_of(other.quantity) + ", while ";
      if (is_a(other.opposite, decl.quantity) && !is_a(other.quantity, decl.opposite))
        conflicts.push_back({decl, other,
                             head + name_of(decl.quantity) + " is a " + name_of(other.opposite) + pair +
                               name_of(decl.opposite) + " is not a " + name_of(other.quantity)});
      else if (is_a(other.opposite, decl.opposite) && !is_a(other.quantity, decl.quantity))
        conflicts.push_back({decl, other,
                             head + name_of(decl.opposite) + " is a " + name_of(other.opposite) + pair +
                               name_of(decl.quantity) + " is not a " + name_of(other.quantity)});
    }
  }
  return conflicts;
}

}  // namespace detail

MP_UNITS_EXPORT_BEGIN

/**
 * Checks that the `opposite_of` declarations in the given namespaces agree with each other
 *
 * A definition checks only its own chain and the chain of its opposite, and the side of a pair
 * that doesn't declare the pair keeps no record of it. Two quantities on that side can then be
 * declared opposite to each other, and @ref to_opposite would negate a value whose sign means the
 * same in both:
 *
 * @code{.cpp}
 * // snippet-template: none (needs reflection: `^^glider`)
 * namespace glider {
 *
 * QUANTITY_SPEC(sink_rate, isq::speed, possibly_negative);
 * QUANTITY_SPEC(climb_rate, isq::speed, possibly_negative, opposite_of<sink_rate>);
 * QUANTITY_SPEC(polar_sink_rate, sink_rate);
 * QUANTITY_SPEC(effective_sink_rate, sink_rate, opposite_of<polar_sink_rate>);
 *
 * }  // namespace glider
 *
 * static_assert(utility::opposites_consistent(^^glider));  // ❌ two sink rates declared opposite
 * @endcode
 *
 * The check finds every quantity specification declared in the namespaces and in the namespaces
 * nested in them. For `climb_rate` declared opposite to `sink_rate`, it reports a `sink_rate` that
 * declares an opposite which isn't a `climb_rate`, and a quantity which isn't a `climb_rate` that
 * declares an opposite which is a `sink_rate`. A `sink_rate` here is `sink_rate` itself or a
 * descendant that stays in the pair: below a quantity that isn't a real scalar, or below a strict
 * kind, a pair is a pair of its own. A definition already makes both checks on the side that
 * declares the pair.
 *
 * Call it once where a system of quantities is complete, and name every namespace that declares
 * a pair in it, the namespaces of the systems it builds on included. `isq::depth` declares
 * `isq::altitude` its opposite, so two altitudes of a user's system declared opposite to each
 * other are reported only when both `^^my_system` and `^^mp_units::isq` are scanned. The check
 * sees the declarations reachable where it is called. It doesn't see a quantity declared in a class
 * or a function, a specialization of a class template, or a quantity in a header that isn't
 * included or a module that isn't imported. It also doesn't find the limitation of a more
 * specific pair described for @ref opposite_of: the quantity that doesn't declare such a pair
 * keeps the more general one, and a check outside the conversions can't change that.
 *
 * The function is available with C++26 reflection and constexpr exceptions.
 *
 * @param namespaces reflections of the namespaces to scan, such as `^^mp_units::isq`
 * @return `true` if the declarations agree; otherwise the call throws `std::logic_error` naming
 * both declarations, so an uncaught call doesn't compile. Without exceptions, such a call doesn't
 * compile either, but without that message.
 *
 * @see @ref opposite_of for declaring a pair
 */
template<std::same_as<std::meta::info>... Ns>
  requires(sizeof...(Ns) > 0)
[[nodiscard]] consteval bool opposites_consistent(Ns... namespaces)
{
  const std::vector<detail::opposite_conflict> conflicts = detail::opposite_conflicts(namespaces...);
  if (!conflicts.empty()) MP_UNITS_THROW(std::logic_error(conflicts.front().message));
  return true;
}

MP_UNITS_EXPORT_END

}  // namespace mp_units::utility

#endif
