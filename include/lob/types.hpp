#pragma once
#include <cstdint>

namespace lob{
    using Price = int64_t;
    using OrderId = uint64_t;
    using Quantity = uint64_t;

    enum class Side{
        Buy, 
        Sell
    };

    struct Order {
        OrderId id;
        Price price;
        Quantity quantity;
        Side side;
    };

    struct Trade {
        OrderId buy_order_id;
        OrderId sell_order_id;
        Price price;
        Quantity quantity;
    };
}