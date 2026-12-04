#include "lob/order_book.hpp"
#include <chrono>
#include <iostream>
#include <random>

using namespace lob;

int main() {
    constexpr int N = 1'000'000;
    OrderBook book;
    std::mt19937_64 rng(42);
    std::uniform_int_distribution<Price> price_dist(990, 1010);
    std::uniform_int_distribution<Quantity> qty_dist(1, 10);
    std::uniform_int_distribution<int> action_dist(0, 9); // 0..6 = add, 7..9 = cancel

    OrderId next_id = 1;
    uint64_t total_trades = 0;

    auto start = std::chrono::steady_clock::now();

    for (int i = 0; i < N; ++i) {
        if(action_dist(rng) < 7 || next_id == 1) {
            Order order{
                .id = next_id++,
                .price = price_dist(rng),
                .quantity = qty_dist(rng),
                .side = (rng() % 2 == 0 ? Side::Buy : Side::Sell)
            };
            auto trades = book.add_order(order);
            total_trades += trades.size();
        } else {
            if (next_id > 1) {
                OrderId cancel_id = rng() % (next_id - 1) + 1;
                book.cancel_order(cancel_id);
            }
        }
    }

    auto end = std::chrono::steady_clock::now();
    double secs = std::chrono::duration<double>(end - start).count();
    std::cout << N << " ops in " << secs << " s ("
              << (N / secs) / 1e6 << " M ops/sec, "
              << (secs * 1e9 / N) << " ns/op)\n"
              << "Trades: " << total_trades << ", Resting: " << book.order_count() << "\n";
}