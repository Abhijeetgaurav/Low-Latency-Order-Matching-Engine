#pragma once

#include "order.hpp"

#include <deque>
#include <functional>
#include <iostream>
#include <iterator>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>

namespace matching {

template <typename PriceComparator>
class OrderBookSide {
public:
    using OrderList = std::list<Order>;
    using PriceLevelMap = std::map<Price, OrderList, PriceComparator>;

    void addOrder(const Order& order)
    {
        auto [levelIt, inserted] = orders_.try_emplace(order.price);
        (void)inserted;

        auto& ordersAtPrice = levelIt->second;
        ordersAtPrice.push_back(order);

        auto orderIt = std::prev(ordersAtPrice.end());
        orderIndex_.emplace(order.id, OrderLocation{levelIt, orderIt});
    }

    bool empty() const
    {
        return orders_.empty();
    }

    const Order* top() const
    {
        if (orders_.empty()) {
            return nullptr;
        }

        const auto& ordersAtPrice = orders_.begin()->second;
        return &ordersAtPrice.front();
    }

    void reduceTopQuantity(Quantity quantity)
    {
        if (orders_.empty()) {
            return;
        }

        auto bestPriceLevel = orders_.begin();
        auto& ordersAtPrice = bestPriceLevel->second;
        auto& topOrder = ordersAtPrice.front();

        if (quantity >= topOrder.quantity) {
            orderIndex_.erase(topOrder.id);
            ordersAtPrice.pop_front();

            if (ordersAtPrice.empty()) {
                orders_.erase(bestPriceLevel);
            }
            return;
        }

        topOrder.quantity -= quantity;
    }

    std::optional<Order> removeOrder(OrderId orderId)
    {
        auto indexIt = orderIndex_.find(orderId);
        if (indexIt == orderIndex_.end()) {
            return std::nullopt;
        }

        auto levelIt = indexIt->second.levelIt;
        auto orderIt = indexIt->second.orderIt;
        Order removed = *orderIt;

        auto& ordersAtPrice = levelIt->second;
        ordersAtPrice.erase(orderIt);
        orderIndex_.erase(indexIt);

        if (ordersAtPrice.empty()) {
            orders_.erase(levelIt);
        }

        return removed;
    }

    bool cancelOrder(OrderId orderId)
    {
        return removeOrder(orderId).has_value();
    }

    void print() const
    {
        for (const auto& [price, ordersAtPrice] : orders_) {
            (void)price;
            for (const auto& order : ordersAtPrice) {
                std::cout << "id=" << order.id
                          << " type=" << (order.type == OrderType::Limit ? "LIMIT" : "MARKET")
                          << " price=" << order.price
                          << " quantity=" << order.quantity
                          << '\n';
            }
        }
    }

private:
    struct OrderLocation {
        typename PriceLevelMap::iterator levelIt;
        typename OrderList::iterator orderIt;
    };

    PriceLevelMap orders_;
    std::unordered_map<OrderId, OrderLocation> orderIndex_;
};

using BuyOrderBook = OrderBookSide<std::greater<Price>>;
using SellOrderBook = OrderBookSide<std::less<Price>>;

} // namespace matching
