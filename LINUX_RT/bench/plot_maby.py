#!/usr/bin/env python3
import argparse
import re
from pathlib import Path

import matplotlib

matplotlib.use("svg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter

DARK = "#1F3A5F"
GRAY = "#6B7280"
GRID = "#E3E8EF"
COLORS = {"Linux": "#B85450", "PREEMPT_RT": "#3B6BA5", "AM263P4": "#82B366"}

TIME = [
    ("MCI", "Cycle interval (MCI)", "Time between two model cycles [µs]"),
    ("MTJ", "Timer-to-task latency (MTJ)", "Timer to model task [µs]"),
    ("MET", "Model execution time (MET)", "Model task start to model end [µs]"),
    ("XET", "Total execution time (XET)", "Model task start to CAN/ETH notified [µs]"),
    ("CEET", "CAN encode and send time (CEET)", "Encode start to last frame sent [µs]"),
]
PMU = [
    ("I-Cache Misses", "L1 I-cache misses", "Misses per model cycle"),
    ("D-Cache Misses", "L1 D-cache misses", "Misses per model cycle"),
    ("Instructions", "Instructions", "Instructions per model cycle"),
    ("CPU Cycles", "CPU cycles", "CPU cycles per model cycle"),
]
CLAMPED = {key for key, _, _ in TIME}


def series(label):
    system, _, load = label.partition(", ")
    return COLORS[system], (0, (4, 1.5)) if load == "Idle" else "-"


def parse(path):
    text = path.read_text(errors="replace").replace("\r", "")
    text = re.sub(r"\x1b\[[0-9;?]*[A-Za-z]", "\n", text)
    result, edges = {}, None
    for line in text.splitlines():
        ranges = re.findall(r";(\d+)\.\.(\d+)", line)
        if ranges:
            edges = [(int(lo), int(hi) + 1) for lo, hi in ranges]
            continue
        match = re.fullmatch(r"\s*([A-Za-z][\w -]*?)((?:;\d+)+)\s*", line)
        if match and edges:
            counts = [int(v) for v in match[2][1:].split(";")]
            if len(counts) != len(edges):
                raise SystemExit(f"{path}: {match[1]} is incomplete")
            result[match[1]] = (edges, counts)
        edges = None
    if not result:
        raise SystemExit(f"{path}: no histograms found")
    return result


def rebin(hist, width):
    edges, counts = hist
    merged = {}
    for (lo, _), count in zip(edges, counts):
        merged[lo // width * width] = merged.get(lo // width * width, 0) + count
    return [(lo, lo + width) for lo in merged], list(merged.values())


def quantile(hist, q):
    edges, counts = hist
    target, acc = q * sum(counts), 0
    for i, count in enumerate(counts):
        acc += count
        if count and acc >= target:
            return i
    return len(counts) - 1


def value(hist, q, clamped):
    edges, _ = hist
    i = quantile(hist, q)
    if clamped and i == len(edges) - 1:
        return f"≥ {edges[i][0]:,}"
    lo, hi = edges[i][0], edges[i][1] - 1
    return f"{lo:,}" if hi <= lo else f"{lo:,}–{hi:,}"


def compact(v, _):
    if abs(v) >= 1e6:
        return f"{v / 1e6:g}M"
    return f"{v / 1e3:g}K" if abs(v) >= 1e4 else f"{v:,.0f}"


def draw(ax, key, title, xlabel, runs):
    used, overflow = [], []
    width = max(data[key][0][0][1] - data[key][0][0][0] for _, data in runs if key in data)
    for label, data in runs:
        if key not in data:
            continue
        edges, counts = rebin(data[key], width)
        x = [lo for lo, _ in edges] + [edges[-1][1]]
        color, style = series(label)
        ax.stairs(counts, x, color=color, linewidth=1.5, linestyle=style, baseline=0.5)
        if len(runs) < 3:
            ax.stairs(counts, x, color=color, alpha=0.10, fill=True, baseline=0.5)
        hit = [e for e, c in zip(edges, counts) if c]
        used += [hit[0][0], hit[-1][1]]
        if key in CLAMPED and edges[0][0] and counts[0]:
            overflow.append(f"{label}: {counts[0]:,} cycles ≤ {edges[0][0]:,} µs")
        if key in CLAMPED and counts[-1]:
            overflow.append(f"{label}: {counts[-1]:,} cycles ≥ {edges[-1][0]:,} µs")
    if overflow:
        ax.text(0.995, 0.96, "\n".join(overflow), transform=ax.transAxes, ha="right", va="top", color=DARK, fontsize=8)
    if used:
        pad = max((max(used) - min(used)) * 0.04, 1)
        ax.set_xlim(min(used) - pad, max(used) + pad)
    ax.set_yscale("log")
    ax.set_ylim(bottom=0.5)
    ax.set_title(title, loc="left", color=DARK, fontweight="bold", fontsize=10)
    ax.set_xlabel(xlabel)
    ax.set_ylabel("Model cycles")
    ax.xaxis.set_major_formatter(FuncFormatter(compact))
    ax.grid(True, color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    ax.tick_params(which="both", length=0)
    for side in ("top", "right", "left"):
        ax.spines[side].set_visible(False)


def figure(metrics, runs, title, path):
    metrics = [m for m in metrics if any(m[0] in data for _, data in runs)]
    if not metrics:
        return
    wide = len(metrics) % 2
    rows = (len(metrics) + 1) // 2
    fig = plt.figure(figsize=(9, 2.7 * rows + 0.5))
    grid = fig.add_gridspec(rows, 2)
    for i, metric in enumerate(metrics):
        if wide and i == 0:
            ax = fig.add_subplot(grid[0, :])
        else:
            ax = fig.add_subplot(grid[(i + wide) // 2, (i + wide) % 2])
        draw(ax, *metric, runs)
    height = fig.get_figheight()
    if title:
        fig.text(0.012, 1 - 0.12 / height, title, va="top", fontsize=11, fontweight="bold")
    if len(runs) > 1:
        handles = [
            plt.Line2D([], [], color=series(label)[0], linestyle=series(label)[1], linewidth=2, label=label)
            for label, _ in runs
        ]
        fig.legend(handles=handles, loc="upper right" if title else "upper center", ncols=len(runs), frameon=False, labelcolor=DARK)
    fig.tight_layout(rect=(0, 0, 1, 1 - 0.42 / height), h_pad=1.6, w_pad=2)
    fig.savefig(path, metadata={"Date": None})
    plt.close(fig)
    print(path)


def table(runs):
    lines = ["| Value | System | Cycles | Median | 99.99 % | Maximum |", "|---|---|---|---|---|---|"]
    for key, title, _ in TIME + PMU:
        unit = " [µs]" if key in CLAMPED else ""
        for label, data in runs:
            if key not in data:
                continue
            cells = [value(data[key], q, key in CLAMPED) for q in (0.5, 0.9999, 1)]
            lines.append(f"| {title}{unit} | {label} | {sum(data[key][1]):,} | " + " | ".join(cells) + " |")
    print("\n".join(lines))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("runs", nargs="+", metavar="LABEL=FILE")
    parser.add_argument("-o", "--output", type=Path, required=True)
    parser.add_argument("-n", "--name", required=True)
    parser.add_argument("-t", "--title", default="")
    args = parser.parse_args()
    runs = []
    for run in args.runs:
        label, _, name = run.partition("=")
        if label.partition(", ")[0] not in COLORS:
            parser.error(f"{label}: label must start with {', '.join(COLORS)}")
        runs.append((label, parse(Path(name))))
    args.output.mkdir(parents=True, exist_ok=True)
    plt.rcParams.update({
        "font.family": ["Liberation Sans"],
        "font.size": 9,
        "svg.fonttype": "path",
        "svg.hashsalt": "maby",
        "text.color": DARK,
        "axes.labelcolor": GRAY,
        "xtick.color": GRAY,
        "ytick.color": GRAY,
        "axes.edgecolor": GRAY,
    })
    figure(TIME, runs, args.title, args.output / f"{args.name}-Time.svg")
    figure(PMU, runs, args.title, args.output / f"{args.name}-PMU.svg")
    table(runs)


if __name__ == "__main__":
    main()
