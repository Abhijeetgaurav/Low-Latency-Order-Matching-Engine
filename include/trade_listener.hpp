#pragma once

#include "trade.hpp"

#include <memory>

namespace matching {

class ITradeListener {
public:
    virtual ~ITradeListener() = default;

    virtual void onTrade(std::shared_ptr<const Trade> trade) = 0;
};

} // namespace matching
