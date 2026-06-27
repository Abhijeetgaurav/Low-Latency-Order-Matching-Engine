#pragma once

#include "order.hpp"

#include <chrono>

namespace matching {

struct Trade {
    TradeId id{};
    OrderId buyOrderId{};
    OrderId sellOrderId{};
    Price price{};
    Quantity quantity{};
    std::chrono::nanoseconds latency{};
};

} // namespace matching
