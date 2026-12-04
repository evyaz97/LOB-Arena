#include "lob/order_book.hpp"
#include <cassert>
#include <iostream>

using namespace lob;

int main() {
    // 1. Empty book
    OrderBook book;
    assert(!book.best_bid().has_value());
    assert(!book.best_ask().has_value());
    assert(book.order_count() == 0);

    // 2. Resting orders (no cross)
    assert(book.add_order({.id = 1, .price = 99,  .quantity = 4, .side = Side::Buy}).empty());
    assert(book.add_order({.id = 2, .price = 101, .quantity = 3, .side = Side::Sell}).empty());
    assert(book.add_order({.id = 3, .price = 101, .quantity = 4, .side = Side::Sell}).empty());
    assert(book.add_order({.id = 4, .price = 102, .quantity = 5, .side = Side::Sell}).empty());
    assert(book.best_bid() == 99);
    assert(book.best_ask() == 101);
    assert(book.order_count() == 4);

    // 3. FIFO + partial fill: Buy 5 @ 101 fills #2 (3) then #3 (2 of 4)
    auto trades = book.add_order({.id = 5, .price = 101, .quantity = 5, .side = Side::Buy});
    assert(trades.size() == 2);
    assert(trades[0].buy_order_id == 5 && trades[0].sell_order_id == 2 && trades[0].price == 101 && trades[0].quantity == 3);
    assert(trades[1].buy_order_id == 5 && trades[1].sell_order_id == 3 && trades[1].price == 101 && trades[1].quantity == 2);
    assert(book.best_ask() == 101); // #3 still has 2 left
    assert(book.order_count() == 3); // #1, #3, #4

    // 4. Cancel #3 -> empties level 101, so best_ask jumps to 102
    assert(book.cancel_order(3) == true);
    assert(book.cancel_order(3) == false); // already gone
    assert(book.best_ask() == 102);
    assert(book.order_count() == 2);

    trades = book.add_order({.id = 6, .price = 99, .quantity = 7, .side = Side::Sell});
    assert(trades.size() == 1);
    assert(trades[0].buy_order_id == 1 && trades[0].sell_order_id == 6 && trades[0].price == 99 && trades[0].quantity == 4);
    assert(!book.best_bid().has_value());
    assert(book.best_ask() == 99);
    assert(book.order_count() == 2);
    std::cout << "All tests passed!\n";
    return 0;
}