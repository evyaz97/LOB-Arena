#pragma once
#include <optional>
#include <list>
#include <map>
#include <unordered_map>
#include <vector>
#include <functional>
#include <cstddef>
#include "lob/types.hpp"

namespace lob {
    class OrderBook {
    private:
        using Level = std::list<Order>;
        std::map<Price, Level, std::greater<Price>> bids_;
        std::map<Price, Level> asks_;
        struct Locator { 
            Side side; 
            Price price;
            Level::iterator order_iter;
        };
        std::unordered_map<OrderId, Locator> orders_;

    public:
        std::vector<Trade> add_order(const Order& order);
        bool cancel_order(OrderId id);
        std::optional<Price> best_bid() const;
        std::optional<Price> best_ask() const;
        size_t order_count() const;
    };
}