#include "matching_engine.hpp"

#include <cstdlib>
#include <iostream>

int main()
{
    matching::MatchingEngine engine(false);

    engine.submitOrder({1, matching::Side::Buy, matching::OrderType::Limit, 250, 100});
    engine.submitOrder({2, matching::Side::Sell, matching::OrderType::Limit, 249, 50});

    if (engine.tradeCount() != 1) {
        std::cerr << "expected exactly one trade\n";
        return EXIT_FAILURE;
    }

    const auto& trade = engine.trades().front();
    if (trade.buyOrderId != 1 || trade.sellOrderId != 2 || trade.quantity != 50) {
        std::cerr << "unexpected trade record\n";
        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}
