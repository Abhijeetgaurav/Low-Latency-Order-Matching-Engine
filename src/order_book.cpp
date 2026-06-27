#include "order_book.hpp"

// #include <iostream>

// namespace matching
// {

//     void BuyOrderBook::addOrder(const Order &order)
//     {
//         orders_[order.price].push_back(order);
//     }

//     void BuyOrderBook::print() const
//     {
//         // uses structure bindings, a c++ 17 feature
//         for (const auto &[price, ordersAtPrice] : orders_)
//         {
//             for (const auto &order : ordersAtPrice)
//             {
//                 std::cout << "id=" << order.id
//                           << " price=" << order.price
//                           << " quantity=" << order.quantity
//                           << '\n';
//             }
//         }
//     }
// }