#!/usr/bin/env python3
"""
Regenerate Figure 3 (normalized gap-fluctuation term |B(N)|/sqrt(E_N)).

Self-contained: reads gap_fluctuation_data.txt from this directory (bundled)
and writes gap_fluctuation_decay.pdf next to it. No absolute paths.

Input format (gap_fluctuation_data.txt): whitespace-separated columns
    N   B(N)   |B(N)|/sqrt(E_N)
at logarithmically spaced checkpoints from the exhaustive scan.

Run:  python3 make_gap_fluctuation_figure.py
"""
import os
import numpy as np
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

HERE = os.path.dirname(os.path.abspath(__file__))
INFILE = os.path.join(HERE, "gap_fluctuation_data.txt")
OUTFILE = os.path.join(HERE, "gap_fluctuation_decay.pdf")

d = np.loadtxt(INFILE)
N = d[:, 0]
R = np.abs(d[:, 2])

# Exact powers-of-ten anchors (from AB_split_powers_of_ten.csv), incl. N=1e9.
pN = np.array([1e4, 1e5, 1e6, 1e7, 1e8, 1e9])
pR = np.array([4.294e-4, 2.401e-4, 5.648e-5, 2.578e-6, 1.402e-5, 6.175e-7])

fig, ax = plt.subplots(figsize=(7.6, 4.6))
m = (N >= 1e5) & (R > 0)
ax.loglog(N[m], R[m], "o", ms=3, alpha=0.5, color="#4878a8",
          label="log-spaced checkpoints (exact)")
ax.loglog(pN, pR, "D", ms=7, color="#c44", zorder=5,
          label="powers of ten (exact)")
xs = np.logspace(4, 11, 50)
ax.loglog(xs, 6.175e-7 * (xs / 1e9) ** -0.5, "--", lw=1.1, color="k",
          label=r"heuristic $\propto N^{-1/2}$, anchored at $10^9$")
ax.axvline(1e8, ls=":", lw=0.8, color="gray")
ax.axvline(1e9, ls=":", lw=0.8, color="gray")
ax.set_xlabel(r"$N$")
ax.set_ylabel(r"$|B(N)|/\sqrt{E_N}$")
ax.set_title("Normalized gap-fluctuation contribution")
ax.grid(True, which="both", alpha=0.25)
ax.legend(fontsize=8, loc="lower left")
ax.set_ylim(1e-8, 2e-3)
fig.tight_layout()
fig.savefig(OUTFILE, bbox_inches="tight")
print("wrote", OUTFILE)
