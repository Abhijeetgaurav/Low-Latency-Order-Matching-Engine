#pragma once

#include <cstdint>

namespace matching {

using OrderId = std::uint64_t;
using TradeId = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::uint32_t;

constexpr Price MarketOrderPrice = 0;

enum class Side {
    Buy,
    Sell
};

enum class OrderType {
    Limit,
    Market
};

struct Order {
    OrderId id{};
    Side side{};
    OrderType type{};
    Price price{};
    Quantity quantity{};
};

} // namespace matching
