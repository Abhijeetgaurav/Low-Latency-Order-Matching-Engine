#pragma once

#include "order.hpp"
#include "order_book.hpp"
#include "trade.hpp"
#include "trade_listener.hpp"

#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <fstream>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <vector>

namespace matching {

class MatchingEngine {
public:
    explicit MatchingEngine(bool enableTradeLog = true);
    ~MatchingEngine();

    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    void submitOrder(const Order& order);
    void addTradeListener(std::shared_ptr<ITradeListener> listener);
    bool cancelOrder(OrderId orderId);
    bool modifyOrder(OrderId orderId, Side side, Price newPrice, Quantity newQuantity);

    void printBooks() const;
    void printTrades() const;

    const std::vector<Trade>& trades() const;
    std::size_t tradeCount() const;

private:
    using Clock = std::chrono::steady_clock;

    void matchBuyOrder(Order& incoming, Clock::time_point startTime);
    void matchSellOrder(Order& incoming, Clock::time_point startTime);
    void recordTrade(OrderId buyOrderId,
                     OrderId sellOrderId,
                     Price price,
                     Quantity quantity,
                     Clock::time_point startTime);
    void publishTrade(const Trade& trade);
    void enqueueTradeLog(const Trade& trade);
    void processTradeLogs();
    void stopTradeLogger();

    BuyOrderBook buyBook_;
    SellOrderBook sellBook_;
    std::vector<Trade> trades_;
    std::vector<std::shared_ptr<ITradeListener>> tradeListeners_;

    std::ofstream tradeLog_;
    bool logTrades_{true};
    bool stopLogger_{false};
    std::mutex logMutex_;
    std::condition_variable logCondition_;
    std::queue<Trade> pendingTradeLogs_;
    std::thread loggerThread_;

    TradeId nextTradeId_{1};
};

} // namespace matching
