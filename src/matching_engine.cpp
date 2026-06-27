#include "matching_engine.hpp"

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace matching {

MatchingEngine::MatchingEngine(bool enableTradeLog)
    : logTrades_(enableTradeLog)
{
    if (logTrades_) {
        std::filesystem::create_directories("outputs");
        tradeLog_.open("outputs/trades.log", std::ios::out | std::ios::trunc);
        if (!tradeLog_.is_open()) {
            throw std::runtime_error("failed to open outputs/trades.log");
        }
        loggerThread_ = std::thread(&MatchingEngine::processTradeLogs, this);
    }
}

MatchingEngine::~MatchingEngine()
{
    stopTradeLogger();
}

void MatchingEngine::submitOrder(const Order& order)
{
    if (order.quantity == 0) {
        throw std::invalid_argument("order quantity must be greater than zero");
    }

    if (order.type == OrderType::Limit && order.price <= 0) {
        throw std::invalid_argument("limit order price must be greater than zero");
    }

    Order incoming = order;
    const auto startTime = Clock::now();

    if (incoming.side == Side::Buy) {
        matchBuyOrder(incoming, startTime);

        if (incoming.quantity > 0 && incoming.type == OrderType::Limit) {
            buyBook_.addOrder(incoming);
        }
        return;
    }

    matchSellOrder(incoming, startTime);

    if (incoming.quantity > 0 && incoming.type == OrderType::Limit) {
        sellBook_.addOrder(incoming);
    }
}

void MatchingEngine::addTradeListener(std::shared_ptr<ITradeListener> listener)
{
    if (!listener) {
        throw std::invalid_argument("trade listener cannot be null");
    }

    tradeListeners_.push_back(std::move(listener));
}

bool MatchingEngine::cancelOrder(OrderId orderId)
{
    return buyBook_.cancelOrder(orderId) || sellBook_.cancelOrder(orderId);
}

bool MatchingEngine::modifyOrder(OrderId orderId, Side side, Price newPrice, Quantity newQuantity)
{
    if (newPrice <= 0 || newQuantity == 0) {
        return false;
    }

    auto removed = side == Side::Buy
        ? buyBook_.removeOrder(orderId)
        : sellBook_.removeOrder(orderId);

    if (!removed.has_value()) {
        return false;
    }

    auto replacement = *removed;
    replacement.price = newPrice;
    replacement.quantity = newQuantity;
    replacement.type = OrderType::Limit;
    submitOrder(replacement);
    return true;
}

void MatchingEngine::printBooks() const
{
    std::cout << "BUY BOOK\n";
    buyBook_.print();

    std::cout << "SELL BOOK\n";
    sellBook_.print();
}

void MatchingEngine::printTrades() const
{
    std::cout << "TRADES\n";

    for (const auto& trade : trades_) {
        std::cout << "id=" << trade.id
                  << " buyOrderId=" << trade.buyOrderId
                  << " sellOrderId=" << trade.sellOrderId
                  << " price=" << trade.price
                  << " quantity=" << trade.quantity
                  << " latencyNs=" << trade.latency.count()
                  << '\n';
    }
}

const std::vector<Trade>& MatchingEngine::trades() const
{
    return trades_;
}

std::size_t MatchingEngine::tradeCount() const
{
    return trades_.size();
}

void MatchingEngine::matchBuyOrder(Order& incoming, Clock::time_point startTime)
{
    while (incoming.quantity > 0) {
        const Order* bestSell = sellBook_.top();

        if (bestSell == nullptr) {
            break;
        }

        const bool canTrade = incoming.type == OrderType::Market || bestSell->price <= incoming.price;
        if (!canTrade) {
            break;
        }

        const Quantity tradeQuantity = std::min(incoming.quantity, bestSell->quantity);
        recordTrade(incoming.id, bestSell->id, bestSell->price, tradeQuantity, startTime);

        incoming.quantity -= tradeQuantity;
        sellBook_.reduceTopQuantity(tradeQuantity);
    }
}

void MatchingEngine::matchSellOrder(Order& incoming, Clock::time_point startTime)
{
    while (incoming.quantity > 0) {
        const Order* bestBuy = buyBook_.top();

        if (bestBuy == nullptr) {
            break;
        }

        const bool canTrade = incoming.type == OrderType::Market || incoming.price <= bestBuy->price;
        if (!canTrade) {
            break;
        }

        const Quantity tradeQuantity = std::min(incoming.quantity, bestBuy->quantity);
        recordTrade(bestBuy->id, incoming.id, bestBuy->price, tradeQuantity, startTime);

        incoming.quantity -= tradeQuantity;
        buyBook_.reduceTopQuantity(tradeQuantity);
    }
}

void MatchingEngine::recordTrade(OrderId buyOrderId,
                                 OrderId sellOrderId,
                                 Price price,
                                 Quantity quantity,
                                 Clock::time_point startTime)
{
    const auto latency = std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now() - startTime);

    trades_.push_back({
        nextTradeId_++,
        buyOrderId,
        sellOrderId,
        price,
        quantity,
        latency
    });

    publishTrade(trades_.back());
    enqueueTradeLog(trades_.back());
}

void MatchingEngine::publishTrade(const Trade& trade)
{
    if (tradeListeners_.empty()) {
        return;
    }

    auto event = std::make_shared<const Trade>(trade);
    for (const auto& listener : tradeListeners_) {
        listener->onTrade(event);
    }
}

void MatchingEngine::enqueueTradeLog(const Trade& trade)
{
    if (!logTrades_) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(logMutex_);
        pendingTradeLogs_.push(trade);
    }
    logCondition_.notify_one();
}

void MatchingEngine::processTradeLogs()
{
    while (true) {
        Trade trade;

        {
            std::unique_lock<std::mutex> lock(logMutex_);
            logCondition_.wait(lock, [this] {
                return stopLogger_ || !pendingTradeLogs_.empty();
            });

            if (stopLogger_ && pendingTradeLogs_.empty()) {
                break;
            }

            trade = pendingTradeLogs_.front();
            pendingTradeLogs_.pop();
        }

        tradeLog_ << "id=" << trade.id
                  << ",buyOrderId=" << trade.buyOrderId
                  << ",sellOrderId=" << trade.sellOrderId
                  << ",price=" << trade.price
                  << ",quantity=" << trade.quantity
                  << ",latencyNs=" << trade.latency.count()
                  << '\n';
    }

    tradeLog_.flush();
}

void MatchingEngine::stopTradeLogger()
{
    if (!logTrades_) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(logMutex_);
        stopLogger_ = true;
    }
    logCondition_.notify_all();

    if (loggerThread_.joinable()) {
        loggerThread_.join();
    }
}

} // namespace matching
