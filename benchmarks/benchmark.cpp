#include "matching_engine.hpp"

#include <chrono>
#include <iostream>

int main()
{
    matching::MatchingEngine engine(false);
    constexpr int orderCount = 100000;

    const auto start = std::chrono::steady_clock::now();

    for (int i = 1; i <= orderCount; ++i) {
        const auto side = (i % 2 == 0) ? matching::Side::Buy : matching::Side::Sell;
        const matching::Price price = (side == matching::Side::Buy) ? 250 + (i % 10) : 245 + (i % 10);
        engine.submitOrder({static_cast<matching::OrderId>(i), side, matching::OrderType::Limit, price, 10});
    }

    const auto end = std::chrono::steady_clock::now();
    const auto elapsedNs = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();

    std::cout << "orders=" << orderCount << '\n';
    std::cout << "trades=" << engine.tradeCount() << '\n';
    std::cout << "elapsedNs=" << elapsedNs << '\n';
    std::cout << "avgNsPerOrder=" << (elapsedNs / orderCount) << '\n';

    return 0;
}
