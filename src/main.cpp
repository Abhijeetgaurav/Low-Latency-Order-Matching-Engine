#include "matching_engine.hpp"

#include <iostream>
#include <memory>

namespace {

class ConsoleTradeListener final : public matching::ITradeListener {
public:
    void onTrade(std::shared_ptr<const matching::Trade> trade) override
    {
        std::cout << "EVENT tradeId=" << trade->id
                  << " quantity=" << trade->quantity
                  << '\n';
    }
};

} // namespace

int main()
{
    matching::MatchingEngine engine;
    engine.addTradeListener(std::make_shared<ConsoleTradeListener>());

    engine.submitOrder({1, matching::Side::Buy, matching::OrderType::Limit, 255, 30});
    engine.submitOrder({2, matching::Side::Buy, matching::OrderType::Limit, 254, 40});
    engine.submitOrder({3, matching::Side::Sell, matching::OrderType::Limit, 253, 100});
    engine.submitOrder({4, matching::Side::Sell, matching::OrderType::Limit, 260, 25});
    engine.submitOrder({5, matching::Side::Buy, matching::OrderType::Market, matching::MarketOrderPrice, 10});

    engine.cancelOrder(4);
    engine.submitOrder({6, matching::Side::Buy, matching::OrderType::Limit, 250, 50});
    engine.modifyOrder(6, matching::Side::Buy, 252, 50);

    engine.printTrades();
    engine.printBooks();
    std::cout << "Total trades: " << engine.tradeCount() << '\n';

    return 0;
}
