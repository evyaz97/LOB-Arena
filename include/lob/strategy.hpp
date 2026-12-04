#pragma once
#include <cmath>
#include "lob/types.hpp"

namespace lob {
    struct Quote {
        Price bid;
        Price ask;
    };

    struct MarketState{
        double fair_price;
        int64_t inventory;
        double time_left;
        double sigma;
    };

    struct NaiveStrategy{
        double half_spread;
        Quote compute_quote(const MarketState& state) const{
            Price bid = std::llround(state.fair_price - half_spread);
            Price ask = std::llround(state.fair_price + half_spread);
            if(bid >= ask){
                ask = bid + 1;
            }
            return Quote{bid, ask};
        }
    };

    struct AvellanedaStoikovStrategy{
        double gamma;
        double kappa;
        Quote compute_quote(const MarketState& state) const{
            double reservation_price = state.fair_price - state.inventory * gamma * state.sigma * state.sigma * state.time_left;
            double spread = gamma * state.sigma * state.sigma * state.time_left + (
                    2.0 / gamma) * std::log(1.0 + (gamma / kappa));
            Price bid = std::llround(reservation_price - spread / 2.0);
            Price ask = std::llround(reservation_price + spread / 2.0);
            if(ask <= bid){
                ask = bid + 1;
            }
            return Quote{bid, ask};
        }
    };
}