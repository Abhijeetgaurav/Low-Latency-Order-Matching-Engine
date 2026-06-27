#include "matching_engine.hpp"

#include <gtest/gtest.h>
#include <memory>
#include <vector>

namespace {

class RecordingTradeListener final : public matching::ITradeListener {
public:
    void onTrade(std::shared_ptr<const matching::Trade> trade) override
    {
        trades.push_back(trade);
    }

    std::vector<std::shared_ptr<const matching::Trade>> trades;
};

} // namespace

TEST(MatchingEngine, SellOrderMatchesRestingBuyOrders)
{
    matching::MatchingEngine engine(false);

    engine.submitOrder({1, matching::Side::Buy, matching::OrderType::Limit, 255, 30});
    engine.submitOrder({2, matching::Side::Buy, matching::OrderType::Limit, 254, 40});
    engine.submitOrder({3, matching::Side::Sell, matching::OrderType::Limit, 253, 100});

    ASSERT_EQ(engine.trades().size(), 2U);
    EXPECT_EQ(engine.trades()[0].price, 255);
    EXPECT_EQ(engine.trades()[0].quantity, 30U);
    EXPECT_EQ(engine.trades()[1].price, 254);
    EXPECT_EQ(engine.trades()[1].quantity, 40U);
}

TEST(MatchingEngine, MarketBuyConsumesBestSell)
{
    matching::MatchingEngine engine(false);

    engine.submitOrder({1, matching::Side::Sell, matching::OrderType::Limit, 253, 50});
    engine.submitOrder({2, matching::Side::Buy, matching::OrderType::Market, matching::MarketOrderPrice, 20});

    ASSERT_EQ(engine.trades().size(), 1U);
    EXPECT_EQ(engine.trades()[0].price, 253);
    EXPECT_EQ(engine.trades()[0].quantity, 20U);
}

TEST(MatchingEngine, CancelPreventsFutureMatch)
{
    matching::MatchingEngine engine(false);

    engine.submitOrder({1, matching::Side::Sell, matching::OrderType::Limit, 253, 50});
    EXPECT_TRUE(engine.cancelOrder(1));

    engine.submitOrder({2, matching::Side::Buy, matching::OrderType::Limit, 260, 50});
    EXPECT_TRUE(engine.trades().empty());
}

TEST(MatchingEngine, PublishesImmutableTradeEventsToListeners)
{
    matching::MatchingEngine engine(false);
    auto listener = std::make_shared<RecordingTradeListener>();
    engine.addTradeListener(listener);

    engine.submitOrder({1, matching::Side::Buy, matching::OrderType::Limit, 250, 100});
    engine.submitOrder({2, matching::Side::Sell, matching::OrderType::Limit, 249, 40});

    ASSERT_EQ(listener->trades.size(), 1U);
    EXPECT_EQ(listener->trades[0]->buyOrderId, 1U);
    EXPECT_EQ(listener->trades[0]->sellOrderId, 2U);
    EXPECT_EQ(listener->trades[0]->quantity, 40U);
}
