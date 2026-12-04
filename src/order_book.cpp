#include "lob/order_book.hpp"
#include <algorithm>
#include <iterator>

namespace lob {
    std::optional<Price> OrderBook::best_bid() const {
        if (bids_.empty()) {
            return std::nullopt;
        }
        return bids_.begin()->first;
    }

    std::optional<Price> OrderBook::best_ask() const {
        if (asks_.empty()) {
            return std::nullopt;
        }
        return asks_.begin()->first;
    }

    size_t OrderBook::order_count() const {
        return orders_.size();
    }

    bool OrderBook::cancel_order(OrderId id) {
        auto it = orders_.find(id);
        if (it == orders_.end()) {
            return false;
        }

        const Locator& locator = it->second;
        Level& level = (locator.side == Side::Buy) ? bids_[locator.price] : asks_[locator.price];
        level.erase(locator.order_iter);

        if (level.empty()) {
            if (locator.side == Side::Buy) {
                bids_.erase(locator.price);
            } else {
                asks_.erase(locator.price);
            }
        }

        orders_.erase(it);
        return true;
    }

    std::vector<Trade> OrderBook::add_order(const Order& incoming_order) {
    if (incoming_order.quantity == 0 || orders_.contains(incoming_order.id)) {
        return {};
    }

    Order order = incoming_order;
    std::vector<Trade> trades;

    if (order.side == Side::Buy) {
        while (order.quantity > 0 && !asks_.empty()) {
            auto best_price_it = asks_.begin();
            if (best_price_it->first > order.price) break;

            Level& level = best_price_it->second;
            while (order.quantity > 0 && !level.empty()) {
                Order& resting = level.front();
                Quantity qty = std::min(order.quantity, resting.quantity);
                trades.push_back(Trade{order.id, resting.id, resting.price, qty});
                order.quantity -= qty;
                resting.quantity -= qty;

                if (resting.quantity == 0) {
                    orders_.erase(resting.id);
                    level.pop_front();
                }
            }
            if (level.empty()) {
                asks_.erase(best_price_it); // moved OUTSIDE inner while!
            }
        }
    } else {
        while (order.quantity > 0 && !bids_.empty()) {
            auto best_price_it = bids_.begin();
            if (best_price_it->first < order.price) break;

            Level& level = best_price_it->second;
            while (order.quantity > 0 && !level.empty()) {
                Order& resting = level.front();
                Quantity qty = std::min(order.quantity, resting.quantity);
                trades.push_back(Trade{resting.id, order.id, resting.price, qty});
                order.quantity -= qty;
                resting.quantity -= qty;

                if (resting.quantity == 0) {
                    orders_.erase(resting.id);
                    level.pop_front();
                }
            }
            if (level.empty()) {
                bids_.erase(best_price_it); // moved OUTSIDE inner while!
            }
        }
    }

    if (order.quantity > 0) {
        Level& level = (order.side == Side::Buy) ? bids_[order.price] : asks_[order.price];
        level.push_back(order);
        orders_[order.id] = Locator{order.side, order.price, std::prev(level.end())};
    }

    return trades;
}
}

