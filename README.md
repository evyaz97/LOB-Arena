# LOB Arena

A modern **C++20 Limit Order Book** matching engine paired with a **stochastic market-making arena** comparing a Naive Market Maker against the **Avellaneda–Stoikov (2008)** optimal control strategy.

![LOB Arena Single Trading Day](docs/arena_results.png)

## Architecture & Complexity
- **Price-time priority matching engine** (`include/lob/order_book.hpp`, `src/order_book.cpp`)
- `std::map` (Red-Black Tree) for sorted Bid/Ask price levels (`O(1)` best bid/ask, `O(log P)` level insert)
- `std::list` per price level for FIFO execution + `std::unordered_map` order locator for **`O(1)` cancel**
- Integer tick pricing (`int64_t`) for exact matching with zero floating-point drift
- Verified with unit tests and **AddressSanitizer / UBSan** (`-fsanitize=address,undefined`)

## Benchmark (Release `-O3`, g++ 11.4, WSL Ubuntu)
- **1,000,000** mixed add/cancel ops in **0.156 s** → **~6.42M ops/sec** (**~156 ns/op**, 507k trades)

## 200-Day Market Making Arena (Common Random Numbers)
Simulated over 200 identical 1,000-step Brownian price paths ($S_0=10000$, $\sigma=20$, $\kappa=0.5$, $\gamma=0.002$) with exponential Poisson arrival intensity $\lambda(\delta)=Ae^{-\kappa\delta}$:

| Strategy | Mean Daily PnL | PnL Std Dev | Sharpe (Mean/SD) | Max \|Inventory\| |
|---|---:|---:|---:|---:|
| Naive MM | 697.1 | 233.1 | 2.99 | 48 |
| **Avellaneda–Stoikov MM** | **693.6** | **52.9** | **13.11** | **13** |

Avellaneda–Stoikov preserves the same expected profit while cutting PnL standard deviation by **4.4×** via inventory-adjusted reservation pricing $r = S_t - q\gamma\sigma^2(T-t)$.

## Build & Run
```bash
cmake -B build-rel -DCMAKE_BUILD_TYPE=Release && cmake --build build-rel
./build-rel/test_order_book
./build-rel/bench_order_book
./build-rel/arena
python3 scripts/plot_results.py
'''
