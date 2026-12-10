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
#ifdef MP_UNITS_IMPORT_STD
import std;
#else
#include <array>
#include <iomanip>
#include <iostream>
#endif
#ifdef MP_UNITS_MODULES
import mp_units.core;
#else
#include <mp-units/core.h>
#endif

using namespace mp_units;

// clang-format off
inline constexpr struct dim_currency final : base_dimension<"$"> {} dim_currency;
// clang-format on

QUANTITY_SPEC(currency, dim_currency);
QUANTITY_SPEC(market_quantity, dimensionless, strict_kind);
QUANTITY_SPEC(price, currency / market_quantity);
QUANTITY_SPEC(trade_value, currency, price* market_quantity);

static_assert(utility::implicitly_convertible(price * market_quantity, trade_value));
static_assert(utility::implicitly_convertible(trade_value / market_quantity, price));
static_assert(utility::implicitly_convertible(trade_value, currency));
static_assert(!utility::implicitly_convertible(currency, trade_value));

// clang-format off
inline constexpr struct us_dollar   final : named_unit<"USD",   kind_of<currency>>             {} us_dollar;
inline constexpr struct us_dollar_2 final : named_unit<"USD_2", mag_power<10, -2> * us_dollar> {} us_dollar_2;
inline constexpr struct us_dollar_4 final : named_unit<"USD_4", mag_power<10, -4> * us_dollar> {} us_dollar_4;
inline constexpr struct us_dollar_6 final : named_unit<"USD_6", mag_power<10, -6> * us_dollar> {} us_dollar_6;
inline constexpr struct us_dollar_8 final : named_unit<"USD_8", mag_power<10, -8> * us_dollar> {} us_dollar_8;
inline constexpr struct share       final : named_unit<"sh",    one, kind_of<market_quantity>> {} share;
// clang-format on

namespace unit_symbols {

inline constexpr auto USD = us_dollar;
inline constexpr auto USD_2 = us_dollar_2;
inline constexpr auto USD_4 = us_dollar_4;
inline constexpr auto USD_6 = us_dollar_6;
inline constexpr auto USD_8 = us_dollar_8;
inline constexpr auto sh = share;

}  // namespace unit_symbols

// Prices are affine: $0 is a meaningful absolute reference, not an arbitrary offset
using Price = quantity_point<price[us_dollar / share]>;
using Shares = quantity<market_quantity[share], int>;
using TradeValue = quantity<trade_value[us_dollar_8], std::int64_t>;

struct Fill {
  Price price;
  Shares qty;
};

[[nodiscard]] TradeValue fill_value(const Fill& f)
{
  return f.price.delta_from_zero().in<std::int64_t>(us_dollar_8 / share, rounded) * f.qty;
}

std::ostream& operator<<(std::ostream& os, const Fill& f) { return os << f.qty << " @ " << f.price; }

int main()
{
  using namespace unit_symbols;

  // Three partial fills of a single buy order
  const std::array fills = {
    Fill{Price{12.95 * USD / sh}, 137 * sh},
    Fill{Price{12.40 * USD / sh}, 126 * sh},
    Fill{Price{12.70 * USD / sh}, 85 * sh},
  };

  // Trade value = price × shares; the derived 'trade_value' quantity spec enforces this
  // TradeValue bad = fills[0].price.delta_from_zero() + fills[1].price.delta_from_zero();  // does not
  // compile

  TradeValue total_value = {};
  Shares total_qty = {};
  for (const auto& f : fills) {
    total_value += fill_value(f);
    total_qty += f.qty;
  }

  // Dividing the trade value by shares recovers a price (not trade_value), enforced at compile time
  // TradeValue bad = total_value / total_qty;  // does not compile
  // The average is the only division; an integer one would truncate, so it is done in `double`
  const quantity cost_basis_raw = value_cast<double>(total_value) / total_qty;
  const Price cost_basis{cost_basis_raw};
  const Price cost_basis_r2{round<USD_2 / sh>(cost_basis_raw)};
  const Price cost_basis_r4{round<USD_4 / sh>(cost_basis_raw)};
  const Price cost_basis_r6{round<USD_6 / sh>(cost_basis_raw)};
  const Price cost_basis_r8{round<USD_8 / sh>(cost_basis_raw)};

  std::cout << "Fills:\n";
  for (const auto& f : fills) std::cout << "  " << f << "  (value: " << fill_value(f) << ")\n";
  std::cout << std::setprecision(12);
  std::cout << "Total:              " << total_qty << ",  value: " << total_value << "\n";
  std::cout << "Cost basis:         " << cost_basis << "\n";
  std::cout << "Cost basis (USD_2): " << cost_basis_r2 << "\n";
  std::cout << "Cost basis (USD_4): " << cost_basis_r4 << "\n";
  std::cout << "Cost basis (USD_6): " << cost_basis_r6 << "\n";
  std::cout << "Cost basis (USD_8): " << cost_basis_r8 << "\n";
}
