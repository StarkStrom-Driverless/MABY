#!/usr/bin/env python3
import argparse
import re
from pathlib import Path

import matplotlib

matplotlib.use("svg")
import matplotlib.pyplot as plt
import numpy as np
from matplotlib.ticker import FuncFormatter

DARK = "#1F3A5F"
GRAY = "#6B7280"
GRID = "#E3E8EF"
SYSTEMS = ("Linux", "PREEMPT_RT", "AM263P4")
COLORS = {"Idle": "#3FA7E0", "memrate 1": "#EDA100", "memrate 2": "#C2352B", "CAN/ETH traffic": "#1B9E77"}

TIME = [
    ("MCI", "Cycle interval (MCI)", "Time between two model cycles [µs]"),
    ("MTJ", "Timer-to-task latency (MTJ)", "Timer to model task [µs]"),
    ("MET", "Model execution time (MET)", "Model task start to model end [µs]"),
    ("XET", "Total execution time (XET)", "Model task start to CAN/ETH notified [µs]"),
]
CACHE = [("I-Cache Misses", "L1 I-cache misses"), ("D-Cache Misses", "L1 D-cache misses"), ("L2-Cache Misses", "L2 cache misses")]
PERIOD = 2000
LINEAR = 10
VARIANTS = {"": "With taskset (isolated core 3)", "no taskset": "Without taskset (cores 0 and 1)"}


def split(label):
    system, load, variant = (label.split(", ") + ["", ""])[:3]
    return system, load, variant


def series(label):
    return COLORS[split(label)[1]]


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
            result[match[1]] = (edges, counts, {})
        limit = re.fullmatch(r"\s*(\w.*) (MIN|MAX);(\d+)\s*", line)
        if limit and limit[1] in result:
            result[limit[1]][2][limit[2]] = int(limit[3])
        edges = None
    if not result:
        raise SystemExit(f"{path}: no histograms found")
    return result


def scale(v, offset):
    v = np.asarray(v, dtype=float)
    if not offset:
        return np.log10(np.maximum(v, 0.5))
    d = np.abs(v - offset)
    return np.sign(v - offset) * np.log10(1 + d / LINEAR)


def unscale(v, offset):
    v = np.asarray(v, dtype=float)
    if not offset:
        return 10 ** v
    d = np.abs(v)
    return offset + np.sign(v) * LINEAR * (10 ** d - 1)


def bins(hist, offset):
    edges, counts, _ = hist
    shift = 0.5 if offset else 0
    used = [i for i, count in enumerate(counts) if count]
    x = [lo - shift for lo, _ in edges[used[0]:used[-1] + 1]] + [edges[used[-1]][1] - shift]
    return [x[0] if offset else max(x[0], 1), *x[1:]], counts[used[0]:used[-1] + 1]


def limits(hist):
    edges, counts, exact = hist
    used = [i for i, count in enumerate(counts) if count]
    low = f"{exact['MIN']:,}" if "MIN" in exact else f"≤ {edges[used[0]][1] - 1:,}" if used[0] == 0 else f"{edges[used[0]][0]:,}"
    high = f"{exact['MAX']:,}" if "MAX" in exact else f"≥ {edges[used[-1]][0]:,}" if used[-1] == len(edges) - 1 else f"{edges[used[-1]][1] - 1:,}"
    return low, high


def quantile(hist, q):
    edges, counts, _ = hist
    target, acc = q * sum(counts), 0
    for i, count in enumerate(counts):
        acc += count
        if count and acc >= target:
            return i
    return len(counts) - 1


def value(hist, q):
    edges, _, _ = hist
    lo, hi = edges[quantile(hist, q)]
    return f"{lo:,}" if hi - lo == 1 else f"{lo:,}–{hi - 1:,}"


def x_axis(ax, offset, low, high):
    ax.set_xscale("function", functions=(lambda v: scale(v, offset), lambda v: unscale(v, offset)))
    decades = [10 ** e for e in range(5)]
    fine = [m * d for d in decades for m in range(2, 10)]
    if offset:
        reach = max(offset - low, high - offset) * 1.15
        left, right = offset - reach, offset + reach
        steps = [d for d in decades if d >= LINEAR and scale(offset + d, offset) > 0.16 * scale(right, offset)]
        if reach < 2 * LINEAR:
            steps = range(2, int(reach) + 1, 2)
        major = [offset - d for d in steps] + [offset] + [offset + d for d in steps]
        minor = [offset - v for v in fine] + [offset + v for v in fine]
    else:
        left, right = low / 1.08, high * 1.08
        major, minor = (range(int(left) + 1, int(right) + 1), []) if right / left < 5 else (decades, fine)
    ax.set_xlim(left, right)
    ax.set_xticks([t for t in major if left <= t <= right])
    ax.set_xticks([t for t in minor if left <= t <= right], minor=True)
    if not offset:
        ax.xaxis.set_minor_formatter(FuncFormatter(lambda v, _: f"{v:,.0f}" if f"{v:.0f}"[0] in "25" else ""))
        ax.tick_params(axis="x", which="minor", labelsize=8)
    else:
        ax.tick_params(axis="x", which="major", labelsize=8)
    ax.grid(True, which="minor", axis="x", color=GRID, linewidth=0.4)


def draw(ax, key, title, xlabel, runs, span=()):
    used, clamped = [], []
    offset = PERIOD if key == "MCI" else 0
    for label, data in runs:
        if key not in data:
            continue
        edges, counts, exact = data[key]
        x, y = bins(data[key], offset)
        color = series(label)
        ax.stairs(y, x, color=color, linewidth=1.6, baseline=1e-3)
        if len(runs) < 4:
            ax.stairs(y, x, color=color, alpha=0.12, fill=True, baseline=1e-3)
        used += [x[0], x[-1]]
        if edges[0][0] and counts[0]:
            clamped.append(f"{label}: {counts[0]:,} cycles ≤ {edges[0][0]:,} µs")
        if counts[-1]:
            longest = f", longest {exact['MAX']:,} µs" if "MAX" in exact else ""
            clamped.append(f"{label}: {counts[-1]:,} cycles ≥ {edges[-1][0]:,} µs{longest}")
    if clamped:
        ax.text(0.995, 0.96, "\n".join(clamped), transform=ax.transAxes, ha="right", va="top", color=DARK, fontsize=8)
    x_axis(ax, offset, min([*used, *span]), max([*used, *span]))
    ax.set_yscale("log")
    ax.set_ylim(bottom=0.5)
    ax.set_title(title, loc="left", color=DARK, fontweight="bold", fontsize=10)
    ax.set_xlabel(xlabel)
    ax.set_ylabel("Model cycles")
    ax.xaxis.set_major_formatter(FuncFormatter(lambda v, _: f"{v:,.0f}"))
    ax.grid(True, color=GRID, linewidth=0.8)
    ax.set_axisbelow(True)
    ax.tick_params(which="both", length=0)
    for side in ("top", "right", "left"):
        ax.spines[side].set_visible(False)


def extremes(ax, key, runs, paired=False):
    rows = [("", "Load" if paired else "System", "Min [µs]", "Max [µs]")]
    for label, data in runs:
        name = split(label)[1] if paired else label
        if key in data:
            rows.append((series(label), name, *limits(data[key])))
        elif not data:
            rows.append((series(label), name, "", "Not measured yet"))
    width, height = 262, 14
    left = ax.get_position().width * ax.figure.get_figwidth() * 72 / 2 - width / 2
    where = dict(xycoords="axes points", textcoords="axes points", annotation_clip=False)
    for i, (color, label, low, high) in enumerate(rows):
        y = -46 - i * height
        style = dict(va="center", fontsize=8, color=DARK, fontweight="bold" if i == 0 else "normal", **where)
        if color:
            ax.annotate("■", (left + 4, y), xytext=(left + 4, y), **{**style, "color": color})
        ax.annotate(label, (left + 17, y), xytext=(left + 17, y), **style)
        ax.annotate(low, (left + 195, y), xytext=(left + 195, y), ha="right", **style)
        ax.annotate(high, (left + width - 4, y), xytext=(left + width - 4, y), ha="right", **style)
        line = dict(arrowstyle="-", color=GRAY if i in (0, len(rows) - 1) else GRID, linewidth=0.8, shrinkA=0, shrinkB=0)
        ax.annotate("", (left, y - height / 2), xytext=(left + width, y - height / 2), arrowprops=line, **where)
    ax.annotate("", (left, -46 + height / 2), xytext=(left + width, -46 + height / 2), arrowprops=dict(arrowstyle="-", color=GRAY, linewidth=0.8, shrinkA=0, shrinkB=0), **where)


def figure(metrics, runs, title, path):
    metrics = [m for m in metrics if any(m[0] in data for _, data in runs)]
    if not any(label.startswith("AM263P4") for label, _ in runs):
        metrics = [m for m in metrics if m[0] != "MTJ"]
    wide = len(metrics) % 2
    rows = (len(metrics) + 1) // 2
    plot = 2.0
    block = plot + 1.05 + 14 / 72 * (len(runs) + 1)
    height = block * rows + 0.3
    fig = plt.figure(figsize=(9, height))
    top = height - 0.45
    for row in range(rows):
        cells = [(0.07, 0.915)] if wide and row == 0 else [(0.07, 0.41), (0.575, 0.41)]
        for x, width in cells:
            index = 0 if wide and row == 0 else 2 * row - wide + (x > 0.5)
            ax = fig.add_axes((x, (top - 0.3 - plot) / height, width, plot / height))
            draw(ax, *metrics[index], runs)
            extremes(ax, metrics[index][0], runs)
        top -= block
    if title:
        fig.text(0.012, 1 - 0.12 / height, title, va="top", fontsize=11, fontweight="bold")
    handles = [plt.Line2D([], [], color=series(label), linewidth=4, label=label) for label, _ in runs]
    fig.legend(handles=handles, loc="upper right" if title else "upper center", ncols=len(runs), frameon=False, labelcolor=DARK)
    fig.savefig(path, metadata={"Date": None})
    plt.close(fig)
    print(path)


def paired_figure(metrics, runs, path):
    metrics = [m for m in metrics if m[0] != "MTJ"]
    plot, loads = 2.0, list(dict.fromkeys(split(label)[1] for label, _ in runs))
    block = plot + 1.05 + 14 / 72 * (len(loads) + 1)
    height = block * len(metrics) + 0.55
    fig = plt.figure(figsize=(9, height))
    top = height - 0.7
    for metric in metrics:
        key = metric[0]
        span = []
        for _, data in runs:
            if key in data:
                x, _ = bins(data[key], PERIOD if key == "MCI" else 0)
                span += [x[0], x[-1]]
        axes = []
        for x, variant in zip((0.07, 0.575), VARIANTS):
            part = [run for run in runs if split(run[0])[2] == variant]
            ax = fig.add_axes((x, (top - 0.3 - plot) / height, 0.41, plot / height))
            draw(ax, *metric, part, span)
            extremes(ax, key, part, True)
            axes.append(ax)
        for ax in axes:
            ax.set_ylim(top=max(a.get_ylim()[1] for a in axes))
        top -= block
    for x, text in zip((0.07, 0.575), VARIANTS.values()):
        fig.text(x + 0.205, 1 - 0.42 / height, text, ha="center", va="top", fontsize=11, fontweight="bold")
    handles = [plt.Line2D([], [], color=COLORS[load], linewidth=4, label=load) for load in loads]
    fig.legend(handles=handles, loc="upper center", ncols=len(loads), frameon=False, labelcolor=DARK)
    fig.savefig(path, metadata={"Date": None})
    plt.close(fig)
    print(path)


def group(label):
    system, _, variant = split(label)
    return system if system == "AM263P4" else f"{system}\n{variant or 'taskset'}"


def cache_figure(runs, path):
    kinds = [
        ("Median", lambda hist: hist[0][quantile(hist, 0.5)][1] - 1),
        ("Maximum", lambda hist: hist[2]["MAX"]),
    ]
    centers, ticks, x = [], {}, 0
    for i, (label, _) in enumerate(runs):
        system = group(label)
        if i and system != group(runs[i - 1][0]):
            x += 0.6
        centers.append(x)
        ticks.setdefault(system, []).append(x)
        x += 1
    metrics = [m for m in CACHE if any(m[0] in data for _, data in runs)]
    fig, axes = plt.subplots(len(metrics), len(kinds), figsize=(9, 2.6 * len(metrics) + 0.3), squeeze=False)
    for line, (key, title) in zip(axes, metrics):
        for ax, (kind, pick) in zip(line, kinds):
            known = [(x, label, data[key]) for x, (label, data) in zip(centers, runs) if key in data]
            values = [pick(hist) for _, _, hist in known]
            bars = ax.bar([x for x, _, _ in known], values, width=0.86, color=[series(label) for _, label, _ in known])
            for system, positions in ticks.items():
                for x, (label, data) in zip(centers, runs):
                    if x in positions and not data:
                        ax.text(x, 0.03, "Not measured yet", transform=ax.get_xaxis_transform(), ha="center", va="bottom", rotation=90, fontsize=7, color=GRAY)
                if system == "AM263P4" and not any(x in positions for x, _, _ in known):
                    ax.text(sum(positions) / len(positions), 0.03, "No L2 cache", transform=ax.get_xaxis_transform(), ha="center", fontsize=8, color=GRAY)
            ax.set_xlim(centers[0] - 0.6, centers[-1] + 0.6)
            ax.bar_label(bars, labels=[f"{v:,}" for v in values], padding=2, fontsize=6.5, color=DARK)
            ax.set_title(f"{title}, {kind.lower()}", loc="left", color=DARK, fontweight="bold", fontsize=10)
            ax.set_ylabel("Misses per model cycle")
            ax.set_xticks([sum(v) / len(v) for v in ticks.values()], list(ticks), fontsize=6.5)
            ax.yaxis.set_major_formatter(FuncFormatter(lambda v, _: f"{v:,.0f}"))
            ax.margins(y=0.12)
            ax.grid(True, axis="y", color=GRID, linewidth=0.8)
            ax.set_axisbelow(True)
            ax.tick_params(length=0)
            for side in ("top", "right", "left"):
                ax.spines[side].set_visible(False)
    names = dict.fromkeys(split(label)[1] for label, _ in runs)
    handles = [plt.Line2D([], [], color=COLORS[name], linewidth=4, label=name) for name in names]
    fig.legend(handles=handles, loc="upper center", ncols=len(handles), frameon=False, labelcolor=DARK)
    fig.tight_layout(rect=(0, 0, 1, 0.95), h_pad=2, w_pad=2)
    fig.savefig(path, metadata={"Date": None})
    plt.close(fig)
    print(path)


def table(runs):
    keys = [k for k in CACHE if any(k[0] in data for _, data in runs)]
    lines = ["| System | " + " | ".join(f"{title} {kind}" for _, title in keys for kind in ("min", "median", "max")) + " |"]
    lines.append("|---" + "|---:" * 3 * len(keys) + "|")
    for label, data in runs:
        if not data:
            continue
        cells = []
        for key, _ in keys:
            cells += [limits(data[key])[0], value(data[key], 0.5), limits(data[key])[1]] if key in data else ["–"] * 3
        lines.append(f"| {label} | " + " | ".join(cells) + " |")
    print("\n".join(lines))


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("runs", nargs="+", metavar="LABEL=FILE")
    parser.add_argument("-o", "--output", type=Path, required=True)
    parser.add_argument("-n", "--name", required=True)
    parser.add_argument("-t", "--title", default="")
    parser.add_argument("-c", "--cache", action="store_true")
    args = parser.parse_args()
    runs = []
    for run in args.runs:
        label, _, name = run.partition("=")
        system, load, variant = split(label)
        if system not in SYSTEMS or load not in COLORS or variant not in VARIANTS:
            parser.error(f"{label}: label must be one of {', '.join(SYSTEMS)} followed by one of {', '.join(COLORS)} and optionally by no taskset")
        runs.append((label, parse(Path(name)) if name else {}))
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
    if args.cache:
        cache_figure(runs, args.output / f"{args.name}-Cache.svg")
    elif any(split(label)[2] for label, _ in runs):
        paired_figure(TIME, runs, args.output / f"{args.name}-Time.svg")
    else:
        figure(TIME, runs, args.title, args.output / f"{args.name}-Time.svg")
    table(runs)


if __name__ == "__main__":
    main()
