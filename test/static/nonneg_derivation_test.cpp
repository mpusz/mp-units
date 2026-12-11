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

// Non-negativity derived from expressions, and the leading sign tag of a derived
// quantity specification

#include <mp-units/math.h>
#include <mp-units/systems/hep.h>
#include <mp-units/systems/isq.h>
#include <mp-units/systems/natural.h>
#include <mp-units/systems/si.h>
#if MP_UNITS_HOSTED
#include <mp-units/utility/cartesian_vector.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <complex>
#endif
#endif

namespace {

using namespace mp_units;
using namespace mp_units::si::unit_symbols;

constexpr auto I = isq::electric_current;

// `q` carries the sign tag `Tag` over the equation `plain`
template<typename Tag, QuantitySpec Q, QuantitySpec P>
consteval bool tagged_as(Q q, P plain)
{
  if constexpr (detail::is_sign_tagged<Q>)
    return std::is_same_v<typename detail::untagged_derived<Q>::tag, Tag> && detail::strip_sign(q) == plain;
  else
    return false;
}

// an equation of non-negative factors is non-negative; the empty product is not
static_assert(is_non_negative(isq::length / isq::time));
static_assert(is_non_negative(isq::mass / isq::volume));
static_assert(!is_non_negative(isq::length * I));
static_assert(!is_non_negative(dimensionless));

// a kind stands for its whole tree, signed members included, so it carries no sign
static_assert(!is_non_negative(kind_of<isq::length>));
static_assert(!is_non_negative(get_quantity_spec(m)));
static_assert(!is_non_negative(get_quantity_spec(m / s)));
static_assert(!is_non_negative(get_quantity_spec(A)));

// a kind cancels by dimension, not by value: in `t / alt * h` the two lengths differ
static_assert(!is_non_negative(isq::duration / kind_of<isq::length> * kind_of<isq::length>));
static_assert(!is_non_negative((isq::duration(10. * s) / (-5. * m) * (2. * m)).quantity_spec));
// a unit power is a product of values, not a square of one
static_assert(!is_non_negative(get_quantity_spec(m2)));

// the tag leads the arguments and is not a factor
constexpr auto pn_speed = possibly_negative(isq::length / isq::time);
static_assert(tagged_as<struct mp_units::possibly_negative>(pn_speed, isq::length / isq::time));
static_assert(!is_non_negative(pn_speed));
static_assert(get_dimension(pn_speed) == get_dimension(isq::length / isq::time));
static_assert(tagged_as<struct mp_units::possibly_negative>(possibly_negative(isq::speed), isq::speed));

// the tag appears only where it differs from what the factors say
static_assert(possibly_negative(isq::altitude) == isq::altitude);
static_assert(possibly_negative(I) == I);
static_assert(tagged_as<struct mp_units::possibly_negative>(possibly_negative(dimensionless), dimensionless));

// an operation knows more than the factors: a square is not a product of two values
static_assert(tagged_as<struct mp_units::non_negative>(pow<2>(I), I* I));
static_assert(is_non_negative(pow<2>(I)));
static_assert(!is_non_negative(I * I));
static_assert(is_non_negative(sqrt(pow<2>(I))));
static_assert(is_non_negative(pow<2>(I) * isq::length));
static_assert(!is_non_negative(pow<2>(I) * I));
static_assert(!is_non_negative(pow<3>(I)));
static_assert(is_non_negative(pow<2>(pn_speed)));

// the tag is computed again by every operation, so it never cancels
static_assert(!is_non_negative(pn_speed / possibly_negative(isq::length)));
static_assert(!is_non_negative(I / I));
static_assert(tagged_as<struct mp_units::possibly_negative>(I / I, dimensionless));
static_assert(!is_non_negative(I * isq::time / I));

// a plain dimensionless operand scales like a raw number
static_assert(isq::length * dimensionless == isq::length);
static_assert(isq::length * (isq::length / isq::length) == isq::length);

// conversions ignore the tag
static_assert(utility::implicitly_convertible(pn_speed, isq::speed));
static_assert(utility::implicitly_convertible(isq::speed, pn_speed));
static_assert(utility::interconvertible(pow<2>(I), I* I));
static_assert(get_kind(possibly_negative(isq::speed)) == get_kind(isq::speed));

// values
constexpr quantity len = isq::length(2. * m);
static_assert((-2. * len).quantity_spec == isq::length);
static_assert((-2. * one * len).quantity_spec == isq::length);
static_assert(!is_non_negative((len * possibly_negative(-2.)).quantity_spec));
static_assert(!is_non_negative(possibly_negative(len).quantity_spec));
static_assert(!is_non_negative(possibly_negative(3. * (m / s)).quantity_spec));
[[maybe_unused]] constexpr quantity<isq::length[m]> back = possibly_negative(len);

// a ratio of non-negative quantities stays non-negative, also when the dimensions cancel
static_assert(is_non_negative(isq::length / isq::length));
static_assert(detail::strip_sign(isq::length / isq::length) == dimensionless);
static_assert(!is_non_negative(dimensionless));

// `non_negative(x)` states the sign: a spec is marked, a value is checked once and marked
static_assert(is_non_negative(non_negative(I)));
static_assert(is_non_negative(non_negative(dimensionless)));
static_assert(non_negative(isq::length) == isq::length);
static_assert(is_non_negative(non_negative(isq::electric_current(2. * A)).quantity_spec));
static_assert(is_non_negative(non_negative(2. * A).quantity_spec));
static_assert(is_non_negative(non_negative(2.).quantity_spec));
static_assert(non_negative(2. * A).numerical_value_in(A) == 2.);

// only a real scalar has a sign to state
template<typename T>
concept can_mark_non_negative = requires(const T& value) { non_negative(value); };
static_assert(can_mark_non_negative<quantity<si::ampere, double>>);
static_assert(can_mark_non_negative<double>);
#if MP_UNITS_HOSTED
static_assert(!can_mark_non_negative<quantity<si::ampere, std::complex<double>>>);
static_assert(!can_mark_non_negative<quantity<si::metre, utility::cartesian_vector<double>>>);
static_assert(!can_mark_non_negative<std::complex<double>>);
#endif
// a quantity specification that is never a real scalar has no sign either, whatever the
// representation; a kind may be a real scalar, so it is marked
static_assert(can_mark_non_negative<quantity<isq::length[m], double>>);
static_assert(!can_mark_non_negative<quantity<isq::velocity[m / s], double>>);

template<auto QS>
concept can_mark_spec_non_negative = requires { non_negative(QS); };
static_assert(can_mark_spec_non_negative<isq::length>);
static_assert(can_mark_spec_non_negative<isq::length / isq::duration>);
static_assert(can_mark_spec_non_negative<kind_of<isq::length>>);
static_assert(can_mark_spec_non_negative<dimensionless>);
static_assert(!can_mark_spec_non_negative<isq::velocity>);
static_assert(!can_mark_spec_non_negative<isq::displacement / isq::duration>);
static_assert(!can_mark_spec_non_negative<isq::electric_current_phasor>);
static_assert(!can_mark_spec_non_negative<isq::velocity * kind_of<isq::time>>);
static_assert(can_mark_spec_non_negative<isq::speed * kind_of<isq::time>>);

// the sign of the named result follows its equation
static_assert(is_non_negative(isq::kinetic_energy));
static_assert(!is_non_negative(isq::energy));
static_assert(!is_non_negative(isq::damping_coefficient));
static_assert(!is_non_negative(isq::logarithmic_decrement));

// with a parent and an equation, a quantity is non-negative only when both are, unless it states
// its sign: either one may admit a negative value
QUANTITY_SPEC(climb_rate, isq::speed, isq::altitude / isq::duration);
static_assert(!is_non_negative(climb_rate));         // a signed equation under a non-negative parent
static_assert(!is_non_negative(natural::momentum));  // `mass * velocity` under `energy`
QUANTITY_SPEC(stored_energy, isq::mechanical_energy, isq::mass* pow<2>(isq::speed));
QUANTITY_SPEC(stored_energy_magnitude, isq::mechanical_energy, isq::mass* pow<2>(isq::speed), non_negative);
static_assert(!is_non_negative(stored_energy));
static_assert(is_non_negative(stored_energy_magnitude));

// other systems of quantities agree with the ISQ on the sign of the same quantity
static_assert(is_non_negative(hep::speed));
static_assert(is_non_negative(hep::mass));
static_assert(!is_non_negative(hep::effective_mass));
static_assert(!is_non_negative(hep::momentum));
static_assert(!is_non_negative(hep::force));
static_assert(!is_non_negative(hep::pressure));
static_assert(is_non_negative(natural::speed));
static_assert(!is_non_negative(natural::velocity));
static_assert(!is_non_negative(natural::force));

// The sign helpers build a reference as the reference operators do. `Smpl / Hz` is not a unit of
// `sample_count / sampling_rate`, while `512 * Smpl / sampling_rate(48 kHz)` is a valid quantity.
QUANTITY_SPEC(sample_count, dimensionless, strict_kind);
QUANTITY_SPEC(sample_duration, isq::period_duration);
QUANTITY_SPEC(sampling_rate, isq::frequency, sample_count / sample_duration);
inline constexpr struct sample final : named_unit<"Smpl", one, kind_of<sample_count>> {
} sample;

constexpr quantity samples_per_rate = 512. * sample / sampling_rate(48'000. * Hz);
static_assert(samples_per_rate.unit == sample / Hz);
#if MP_UNITS_HOSTED
static_assert(decltype(abs(samples_per_rate))::unit == sample / Hz);
static_assert(decltype(pow<2>(samples_per_rate))::unit == pow<2>(sample / Hz));

[[maybe_unused]] void runtime_cases()
{
  quantity phi = 30. * deg;
  quantity q = isq::voltage(230. * V) * isq::electric_current(10. * A) * si::sin(phi);
  static_assert(!is_non_negative(q.quantity_spec));
  quantity east = isq::speed(12. * (m / s)) * si::cos(phi);
  static_assert(!is_non_negative(east.quantity_spec));
  quantity<isq::speed[m / s]> projected = east;  // still implicit
  static_assert(!is_non_negative(decltype(si::sin(phi))::quantity_spec));
  static_assert(is_non_negative(decltype(abs(isq::voltage(-3. * V)))::quantity_spec));
  static_assert(is_non_negative(decltype(abs(si::sin(phi)))::quantity_spec));
  static_assert(is_non_negative(decltype(hypot(I(3. * A), I(4. * A)))::quantity_spec));
  // a power of one value: an even numerator or an even denominator is non-negative
  static_assert(is_non_negative(decltype(pow<2>(isq::electric_current(3. * A)))::quantity_spec));
  static_assert(!is_non_negative(decltype(pow<3>(isq::electric_current(3. * A)))::quantity_spec));
  static_assert(is_non_negative(decltype(sqrt(isq::area(4. * m2)))::quantity_spec));
  static_assert(is_non_negative(decltype(pow<2>(dimensionless(-3. * one)))::quantity_spec));
  static_assert(!is_non_negative(decltype(pow<3>(dimensionless(-3. * one)))::quantity_spec));
  // a value of a kind keeps its reference: the precondition of `sqrt` checks its sign at run time
  static_assert(decltype(pow<2>(3. * A))::reference == pow<2>(A));
  static_assert(decltype(sqrt(4. * m2))::reference == m);
  static_assert(decltype(abs(-3. * V))::reference == V);
  static_assert(decltype(abs(-42. * one))::reference == one);
  (void)q;
  (void)projected;
}
#endif  // MP_UNITS_HOSTED

}  // namespace
