#!/usr/bin/env python3
import argparse
from pathlib import Path

import matplotlib

matplotlib.use("svg")
import matplotlib.pyplot as plt
import numpy as np

DARK = "#1F3A5F"
GRAY = "#6B7280"
RED = "#C2352B"
BLUE = "#2B4BA8"
DEADLINE = 6.0
BOUND = 4.8


def without_real_time(t):
    return np.exp(-((np.log(t) - np.log(1.9)) ** 2) / (2 * 0.62 ** 2)) / t * 1.7


def with_real_time(t):
    x = np.clip((t - 1.8) / (BOUND - 1.8), 0, 1)
    return 12.5 * x ** 2 * (1 - x) ** 2


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("-o", "--output", type=Path, required=True)
    args = parser.parse_args()
    plt.rcParams.update({"font.family": ["Liberation Sans"], "font.size": 10, "svg.fonttype": "path", "axes.edgecolor": GRAY, "text.color": DARK, "axes.labelcolor": DARK, "svg.hashsalt": "maby"})

    t = np.linspace(0.05, 10, 1200)
    general, bounded = without_real_time(t), with_real_time(t)
    inside = t <= BOUND
    late = t >= DEADLINE

    fig, ax = plt.subplots(figsize=(9, 3.6), layout="constrained")
    ax.plot(t, general, color=RED, linewidth=1.8, label="Without real-time capability")
    ax.fill_between(t, general, color=RED, alpha=0.08, linewidth=0)
    ax.fill_between(t[late], general[late], color=RED, alpha=0.35, linewidth=0)
    ax.plot(t[inside], bounded[inside], color=BLUE, linewidth=1.8, label="With real-time capability")
    ax.fill_between(t[inside], bounded[inside], color=BLUE, alpha=0.12, linewidth=0)

    ax.set_xlim(0, 10)
    ax.set_ylim(0, 1.18)
    ax.vlines(BOUND, 0, 0.62, color=BLUE, linewidth=1.4, linestyle="--")
    ax.text(BOUND, 0.65, "Upper bound\nof the system", color=BLUE, ha="center", va="bottom", fontsize=9)
    ax.vlines(DEADLINE, 0, 0.92, color=DARK, linewidth=1.8)
    ax.text(DEADLINE, 0.95, "Deadline of the application", color=DARK, ha="center", va="bottom", fontsize=9)
    ax.annotate("Late responses", (6.7, without_real_time(6.7) * 0.6), xytext=(7.5, 0.36), color=RED, fontsize=9,
                arrowprops={"arrowstyle": "->", "color": RED, "linewidth": 1})

    ax.set_xlabel("Response time")
    ax.set_ylabel("Probability")
    ax.set_xticks([])
    ax.set_yticks([])
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    ax.legend(loc="upper right", frameon=False, labelcolor=DARK, fontsize=9)
    path = args.output / "RT-Response-Time.svg"
    fig.savefig(path, metadata={"Date": None})
    print(path)


if __name__ == "__main__":
    main()
