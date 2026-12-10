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

// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
// !!! Before you commit any changes to this file please make sure to check if it !!!
// !!! renders correctly in the documentation "Examples" section.                 !!!
// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!

#include <mp-units/compat_macros.h>
#include <mp-units/ext/format.h>
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <chrono>
#include <iostream>
#endif
#ifdef MP_UNITS_MODULES
import mp_units;
#else
#include <mp-units/systems/isq.h>
#include <mp-units/systems/si.h>
#endif

using namespace mp_units;

// clang-format off
inline constexpr struct dim_currency final : base_dimension<"$"> {} dim_currency;
// clang-format on

QUANTITY_SPEC(currency, dim_currency);
QUANTITY_SPEC(principal, currency);
QUANTITY_SPEC(interest_rate, inverse(isq::duration));
QUANTITY_SPEC(interest, currency, principal * interest_rate * isq::duration);

static_assert(utility::implicitly_convertible(principal * interest_rate * isq::duration, interest));
static_assert(!utility::implicitly_convertible(currency * interest_rate * isq::duration, interest));
static_assert(!utility::implicitly_convertible(principal * interest_rate, interest));
static_assert(!utility::implicitly_convertible(principal, interest));
static_assert(!utility::implicitly_convertible(interest, principal));
static_assert(!utility::explicitly_convertible(interest_rate, isq::frequency));

// clang-format off
inline constexpr struct euro        final : named_unit<"EUR", kind_of<currency>> {} euro;
// The year of a day-count convention: ACT/360 divides the actual number of days by 360, ACT/365F by 365
inline constexpr struct year_360    final : named_unit<symbol_text{u8"a₃₆₀", "a360"}, mag<360> * non_si::day> {} year_360;
inline constexpr struct year_365    final : named_unit<symbol_text{u8"a₃₆₅", "a365"}, mag<365> * non_si::day> {} year_365;
inline constexpr struct basis_point final : named_unit<"bp", mag_ratio<1, 10'000> * one> {} basis_point;
// clang-format on

// The actual number of days. The 30/360 and ACT/ACT conventions and business-day
// adjustments need a date library.
[[nodiscard]] quantity<isq::duration[non_si::day], int> actual_days(std::chrono::sys_days start,
                                                                    std::chrono::sys_days end)
{
  return value_cast<int>(quantity{end - start});
}

// Present value of the repayment at the start date, discounted with simple interest at
// the curve rate `zero_rate`
[[nodiscard]] quantity<currency[euro]> present_value(QuantityOf<currency> auto repayment,
                                                     QuantityOf<interest_rate> auto zero_rate,
                                                     QuantityOf<isq::duration> auto period)
{
  return repayment / (1. * one + zero_rate * period);
}

int main()
{
  using namespace std::chrono;
  using namespace std::chrono_literals;

  // A deposit placed for 91 days at a rate quoted ACT/360, as in the EUR money market
  const quantity period = actual_days(2027y / January / 15, 2027y / April / 16);
  const quantity amount = principal(10'000'000. * euro);
  const quantity rate = interest_rate(3.25 * percent / year_360);

  // Interest = principal × rate × time
  const quantity<interest[euro]> earned = amount * rate * period;
  // const quantity<interest[euro]> no_time = amount * rate;                   // ❌ the period left out
  // const quantity<interest[euro]> bare = amount * rate * 91.;                // ❌ a bare day count
  // const quantity<principal[euro]> mixed_up = earned;                        // ❌ interest isn't principal
  // const quantity<interest_rate[percent / year_360]> flat = 3.25 * percent;  // ❌ a rate is per time
  // const quantity as_frequency = rate.in(si::hertz);                         // ❌ a rate isn't a frequency
  const quantity repayment = amount + earned;

  std::cout << MP_UNITS_STD_FMT::format("Deposit:   {::N[.2f]} for {}\n", amount, period);
  std::cout << MP_UNITS_STD_FMT::format("Rate:      {::N[.2f]} = {::N[.4f]}\n", rate, rate.in(percent / year_365));
  std::cout << MP_UNITS_STD_FMT::format("Interest:  {::N[.2f]}\n", earned);
  std::cout << MP_UNITS_STD_FMT::format("Repayment: {::N[.2f]}\n\n", repayment);

  // The deposit marked to a zero curve quoted ACT/365F
  const quantity zero_rate = interest_rate(3.40 * percent / year_365);
  const quantity value = present_value(repayment, zero_rate, period);

  // DV01: the change in value for a one basis point move of the curve, central difference
  const quantity one_bp = interest_rate(1. * basis_point / year_365);
  const quantity dv01 =
    (present_value(repayment, zero_rate - one_bp, period) - present_value(repayment, zero_rate + one_bp, period)) /
    (2. * one_bp);

  std::cout << MP_UNITS_STD_FMT::format("Zero rate: {::N[.2f]}\n", zero_rate);
  std::cout << MP_UNITS_STD_FMT::format("Value:     {::N[.2f]}\n", value);
  std::cout << MP_UNITS_STD_FMT::format("DV01:      {::N[.2f]} = {::N[.2f]}\n\n",
                                        dv01.in(euro / (basis_point / year_365)),
                                        dv01.in(euro / (basis_point / year_360)));

  // P&L of a parallel shift of the curve, from DV01 and from a full revaluation
  const quantity shift = interest_rate(25. * basis_point / year_365);
  const quantity<currency[euro]> estimated = -dv01 * shift;
  const quantity<currency[euro]> revalued = present_value(repayment, zero_rate + shift, period) - value;
  std::cout << MP_UNITS_STD_FMT::format("Curve +{::N[.0f]}:\n", shift);
  std::cout << MP_UNITS_STD_FMT::format("  P&L from DV01:        {::N[.2f]}\n", estimated);
  std::cout << MP_UNITS_STD_FMT::format("  P&L from revaluation: {::N[.2f]}\n", revalued);
}
