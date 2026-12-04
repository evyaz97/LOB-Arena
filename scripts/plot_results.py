import csv
import matplotlib.pyplot as plt

steps, prices, n_pnl, n_inv, a_pnl, a_inv = [], [], [], [], [], []
with open("results.csv") as f:
    for row in csv.DictReader(f):
        steps.append(int(row["step"]))
        prices.append(float(row["fair_price"]))
        n_pnl.append(float(row["naive_pnl"]))
        n_inv.append(int(row["naive_inv"]))
        a_pnl.append(float(row["as_pnl"]))
        a_inv.append(int(row["as_inv"]))

fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(10, 8), sharex=True)

ax1.plot(steps, prices, color="black", lw=1.2)
ax1.set_ylabel("Fair Price (ticks)")
ax1.set_title("LOB Arena — Single Trading Day (Naive vs. Avellaneda–Stoikov)")
ax1.grid(alpha=0.3)

ax2.plot(steps, n_pnl, label="Naive MM", alpha=0.8)
ax2.plot(steps, a_pnl, label="Avellaneda–Stoikov MM", lw=1.8)
ax2.set_ylabel("PnL (ticks)")
ax2.legend()
ax2.grid(alpha=0.3)

ax3.plot(steps, n_inv, label="Naive MM", alpha=0.8)
ax3.plot(steps, a_inv, label="Avellaneda–Stoikov MM", lw=1.8)
ax3.axhline(0, color="gray", ls="--", lw=0.8)
ax3.set_ylabel("Inventory (shares)")
ax3.set_xlabel("Time Step")
ax3.legend()
ax3.grid(alpha=0.3)

plt.tight_layout()
plt.savefig("docs/arena_results.png", dpi=150)
print("Saved docs/arena_results.png")