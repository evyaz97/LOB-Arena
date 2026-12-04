#include "lob/order_book.hpp"
#include "lob/strategy.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <vector>

using namespace lob;

struct StepLog {
    double pnl;
    int64_t inv;
};

template <typename Strategy>
std::vector<StepLog> run_day(const Strategy& strat,
                             const std::vector<double>& prices,
                             const std::vector<double>& u_buy,
                             const std::vector<double>& u_sell,
                             double sigma, double A, double kappa) {
    const int T = static_cast<int>(prices.size());
    const double dt = 1.0 / T;

    OrderBook book;
    OrderId next_id = 1;
    double cash = 0.0;
    int64_t inv = 0;
    std::vector<StepLog> log;
    log.reserve(T);

    for (int t = 0; t < T; ++t) {
        double time_left = static_cast<double>(T - t) / T; // relative time left in the day
        Quote q = strat.compute_quote({prices[t], inv, time_left, sigma});

        OrderId bid_id = next_id++;
        OrderId ask_id = next_id++;
        book.add_order({.id = bid_id, .price = q.bid, .quantity = 1, .side = Side::Buy});
        book.add_order({.id = ask_id, .price = q.ask, .quantity = 1, .side = Side::Sell});

        double p_ask = std::min(1.0, A * std::exp(-kappa * (q.ask - prices[t])) * dt);
        if (u_buy[t] < p_ask) {
            auto trades = book.add_order({.id = next_id++, .price = q.ask, .quantity = 1, .side = Side::Buy});
            for (const auto& tr : trades) {
                cash += static_cast<double>(tr.price) * tr.quantity;
                inv  -= static_cast<int64_t>(tr.quantity);
            }
        }
        double p_bid = std::min(1.0, A * std::exp(-kappa * (prices[t] - q.bid)) * dt);
        if (u_sell[t] < p_bid) {
            auto trades = book.add_order({.id = next_id++, .price = q.bid, .quantity = 1, .side = Side::Sell});
            for (const auto& tr : trades) {
                cash -= static_cast<double>(tr.price) * tr.quantity;
                inv  += static_cast<int64_t>(tr.quantity);
            }
        }
        book.cancel_order(bid_id);
        book.cancel_order(ask_id);

        log.push_back({cash + inv * prices[t], inv});
    }
    return log;
}

int main() {
    constexpr int T = 1000; // number of steps in a day
    constexpr int EPISODES = 200; // number of days to simulate
    constexpr double S0 = 10000.0, sigma = 20.0, A = 500.0, kappa = 0.5, gamma = 0.002;
    const double dt = 1.0 / T;

    NaiveStrategy naive{.half_spread = 2.4};
    AvellanedaStoikovStrategy as_mm{.gamma = gamma, .kappa = kappa};

    std::mt19937_64 rng(42);
    std::normal_distribution<double> norm(0.0, 1.0);
    std::uniform_real_distribution<double> unif(0.0, 1.0);

    std::vector<double> naive_pnls, as_pnls;
    int64_t naive_max_inv = 0, as_max_inv = 0;

    for (int ep = 0; ep < EPISODES; ++ep) {
        std::vector<double> prices(T), u_buy(T), u_sell(T);
        double s = S0;
        for (int t = 0; t < T; ++t) {
            s += sigma * std::sqrt(dt) * norm(rng);
            prices[t] = s;
            u_buy[t] = unif(rng);
            u_sell[t] = unif(rng);
        }

        auto n_log = run_day(naive, prices, u_buy, u_sell, sigma, A, kappa);
        auto a_log = run_day(as_mm, prices, u_buy, u_sell, sigma, A, kappa);

        naive_pnls.push_back(n_log.back().pnl);
        as_pnls.push_back(a_log.back().pnl);
        for (const auto& x : n_log) naive_max_inv = std::max(naive_max_inv, std::abs(x.inv));
        for (const auto& x : a_log) as_max_inv    = std::max(as_max_inv,    std::abs(x.inv));

        // Save Episode 0 step-by-step for Python plots (M4)
        if (ep == 0) {
            std::ofstream out("results.csv");
            out << "step,fair_price,naive_pnl,naive_inv,as_pnl,as_inv\n";
            for (int t = 0; t < T; ++t) {
                out << t << "," << prices[t] << ","
                    << n_log[t].pnl << "," << n_log[t].inv << ","
                    << a_log[t].pnl << "," << a_log[t].inv << "\n";
            }
        }
    }

    auto stats = [](const std::vector<double>& v) {
        double mean = 0.0;
        for (double x : v) mean += x;
        mean /= v.size();
        double var = 0.0;
        for (double x : v) var += (x - mean) * (x - mean);
        double sd = std::sqrt(var / v.size());
        return std::pair{mean, sd};
    };

    auto [nm, ns] = stats(naive_pnls);
    auto [am, as] = stats(as_pnls);
    std::cout << "=== 200-Day Arena (identical random paths) ===\n"
              << "Naive MM  | mean PnL: " << nm << " | std dev: " << ns
              << " | Sharpe (mean/sd): " << (nm / ns) << " | max |inv|: " << naive_max_inv << "\n"
              << "AS MM     | mean PnL: " << am << " | std dev: " << as
              << " | Sharpe (mean/sd): " << (am / as) << " | max |inv|: " << as_max_inv << "\n";
}