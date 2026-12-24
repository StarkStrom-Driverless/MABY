#!/usr/bin/env python3
"""Turn maby-bench result directories into tables and plots.

Usage: evaluate.py RESULT_DIR [RESULT_DIR ...] [-o OUTPUT_DIR]
       evaluate.py --csv RESULTS.csv [--hist-dir DIR] [-o OUTPUT_DIR]
       evaluate.py --empty [-o OUTPUT_DIR]

Every directory below the given ones that contains a meta.txt is one run.
Writes results.csv (one row per run), results.md and results_tables.typ
(pivot tables per metric) and SVG/PNG plots into OUTPUT_DIR.

--csv reads hand-collected results instead of maby-bench directories: one
row per measurement with kernel, isolation, load, duration_s, interval_us,
lat_min_us, lat_avg_us, lat_max_us, the raw perf counts (cycles,
instructions, r03, r04, r16, r17) and optionally the histogram file name
(looked up in --hist-dir, default: hist/ next to the CSV).

--empty writes only the tables, with every configuration and load level but
no values, so the paper can include them before any measurement exists.
"""

import argparse
import csv
import math
import statistics
from collections import defaultdict
from pathlib import Path

KERNEL_LABEL = {"std": "Linux", "rt": "PREEMPT_RT", "xeno": "Xenomai"}
KERNEL_ORDER = ["std", "rt", "xeno"]
ISOLATION_LABEL = {"noiso": "no isolation", "iso": "isolated"}
ISOLATION_ORDER = ["noiso", "iso"]

# perf event name -> column name
PERF_EVENTS = {
    "cycles": "cycles",
    "instructions": "instructions",
    "r03": "l1d_refill",
    "r04": "l1d_access",
    "r16": "l2_access",
    "r17": "l2_refill",
}

# column, table/axis title, unit, number format
METRICS = [
    ("lat_max_us", "Maximum latency", "µs", "{:.1f}"),
    ("lat_p9999_us", "99.99 % latency", "µs", "{:.0f}"),
    ("lat_avg_us", "Average latency", "µs", "{:.1f}"),
    ("l2_refill_per_wakeup", "L2 refills per wake-up", "", "{:.3g}"),
    ("l2_miss_rate", "L2 miss rate", "%", "{:.3g}"),
    ("l1d_miss_rate", "L1D miss rate", "%", "{:.3g}"),
]


def read_meta(path):
    meta = {}
    for line in path.read_text().splitlines():
        if "=" in line:
            key, value = line.split("=", 1)
            meta[key] = value
    return meta


def percentile(counts, q):
    """Upper edge (µs) of the 1 µs bucket that contains the q-quantile."""
    total = sum(counts)
    if total == 0:
        return math.nan
    target = q * total
    acc = 0
    for bucket, count in enumerate(counts):
        acc += count
        if acc >= target:
            return float(bucket + 1)
    return float(len(counts))


def parse_cyclictest(run):
    return parse_cyclictest_hist(run / "hist.txt")


def parse_cyclictest_hist(path):
    """cyclictest --histfile: one line per 1 µs bucket, then summary lines."""
    counts, overflow, stats = [], 0, {}
    for line in path.read_text().splitlines():
        if line.startswith("# Min Latencies:"):
            stats["lat_min_us"] = float(line.split()[3])
        elif line.startswith("# Avg Latencies:"):
            stats["lat_avg_us"] = float(line.split()[3])
        elif line.startswith("# Max Latencies:"):
            stats["lat_max_us"] = float(line.split()[3])
        elif line.startswith("# Histogram Overflows:"):
            overflow = int(line.split()[3])
        elif line and not line.startswith("#"):
            counts.append(int(line.split()[1]))
    # cyclictest prints its average truncated to whole µs; the histogram gives
    # the mean of the (1 µs) bucket values more precisely
    total = sum(counts)
    if total:
        stats["lat_avg_us"] = sum(i * c for i, c in enumerate(counts)) / total
    # overflows lie above the histogram range: count them in the last bucket
    if counts:
        counts[-1] += overflow
    return stats, counts


def parse_latency(run):
    """Xenomai latency: summary in the RTS line, histogram from -g."""
    stats = {}
    for line in (run / "tool.txt").read_text().splitlines():
        if line.startswith("RTS|"):
            fields = [f.strip() for f in line.split("|")]
            stats["lat_min_us"] = float(fields[1])
            stats["lat_avg_us"] = float(fields[2])
            stats["lat_max_us"] = float(fields[3])
            stats["overruns"] = int(fields[4])
            stats["mode_switches"] = int(fields[5])
    hist = run / "hist.txt"
    return stats, parse_latency_hist(hist)[1] if hist.exists() else []


def parse_latency_hist(path):
    """latency -g: a header with min/avg/max, then "bucket_center count+1"
    lines (the +1 is for log plots), plus one sentinel line with count 1
    before and after the populated range. latency puts every wake-up into
    this histogram (by absolute value)."""
    counts, stats = [], {}
    if True:
        for line in path.read_text().splitlines():
            if line.startswith("#") and line.count("|") >= 5:
                fields = [f.strip() for f in line[1:].split("|")]
                try:
                    stats["lat_min_us"], stats["lat_avg_us"], stats["lat_max_us"] = map(float, fields[:3])
                except ValueError:
                    pass  # the column title line
                continue
            if not line.strip() or line.startswith("#"):
                continue
            center, value = line.split()[:2]
            bucket = int(float(center))
            count = int(float(value)) - 1
            if count <= 0:
                continue
            if bucket >= len(counts):
                counts.extend([0] * (bucket + 1 - len(counts)))
            counts[bucket] += count
    return stats, counts


def parse_perf(run):
    """perf stat -x, : value,unit,event,run-time,percent,..."""
    values = {}
    path = run / "perf.csv"
    if not path.exists():
        return values
    for line in path.read_text().splitlines():
        if not line.strip() or line.startswith("#"):
            continue
        fields = line.split(",")
        if len(fields) < 3:
            continue
        event = fields[2].split(":")[0]
        if event in PERF_EVENTS:
            try:
                values[PERF_EVENTS[event]] = float(fields[0])
            except ValueError:  # <not counted> / <not supported>
                values[PERF_EVENTS[event]] = math.nan
    return values


def ratio(a, b):
    if a is None or b is None or b == 0 or math.isnan(a) or math.isnan(b):
        return math.nan
    return a / b


def derive(row):
    wakeups = row["duration_s"] * 1e6 / row["interval_us"]
    row["l2_refill_per_wakeup"] = ratio(row.get("l2_refill"), wakeups)
    row["l2_miss_rate"] = 100 * ratio(row.get("l2_refill"), row.get("l2_access"))
    row["l1d_miss_rate"] = 100 * ratio(row.get("l1d_refill"), row.get("l1d_access"))


def number(text):
    text = (text or "").strip()
    return float(text) if text else math.nan


def rows_from_csv(path, hist_dir):
    rows = []
    with path.open(newline="") as f:
        for rec in csv.DictReader(f):
            row = {
                "run": f"{path.name}:{rec['kernel']}_{rec['isolation']}_m{rec['load']}",
                "kernel": rec["kernel"].strip(),
                "isolation": rec["isolation"].strip(),
                "load": int(rec["load"]),
                "rep": int(rec.get("rep") or 1),
                "duration_s": number(rec["duration_s"]),
                "interval_us": number(rec["interval_us"]),
                "lat_min_us": number(rec.get("lat_min_us")),
                "lat_avg_us": number(rec.get("lat_avg_us")),
                "lat_max_us": number(rec.get("lat_max_us")),
            }
            for event, column in PERF_EVENTS.items():
                row[column] = number(rec.get(event))
            counts = []
            name = (rec.get("histfile") or "").strip()
            if name and (hist_dir / name).exists():
                if row["kernel"] == "xeno":
                    stats, counts = parse_latency_hist(hist_dir / name)
                else:
                    stats, counts = parse_cyclictest_hist(hist_dir / name)
                # min/avg/max from the histogram file unless given in the CSV
                for key, value in stats.items():
                    if math.isnan(row.get(key, math.nan)):
                        row[key] = value
            row["lat_p99_us"] = percentile(counts, 0.99)
            row["lat_p9999_us"] = percentile(counts, 0.9999)
            row["_counts"] = counts
            derive(row)
            rows.append(row)
    return rows


def parse_run(run):
    meta = read_meta(run / "meta.txt")
    row = {
        "run": str(run),
        "kernel": meta["kernel"],
        "isolation": meta["isolation"],
        "load": int(meta["load"]),
        "rep": int(meta.get("rep", 1)),
        "duration_s": float(meta["duration_s"]),
        "interval_us": float(meta["interval_us"]),
        "cpu": int(meta["cpu"]),
    }
    if row["kernel"] == "xeno":
        stats, counts = parse_latency(run)
    else:
        stats, counts = parse_cyclictest(run)
    row.update(stats)
    row["lat_p99_us"] = percentile(counts, 0.99)
    row["lat_p9999_us"] = percentile(counts, 0.9999)
    row["_counts"] = counts

    perf = parse_perf(run)
    row.update(perf)
    derive(row)

    temps = []
    log = run / "thermal.log"
    if log.exists():
        for line in log.read_text().splitlines():
            parts = line.split()
            if len(parts) >= 2 and parts[1] != "NA":
                temps.append(int(parts[1]) / 1000)
    row["temp_max_c"] = max(temps) if temps else math.nan
    return row


def summarize(rows):
    """Group repetitions: worst case for latency maxima, mean otherwise."""
    groups = defaultdict(list)
    for row in rows:
        groups[(row["kernel"], row["isolation"], row["load"])].append(row)
    summary = {}
    for key, runs in groups.items():
        entry = {"runs": len(runs)}
        for column, *_ in METRICS:
            values = [r.get(column, math.nan) for r in runs]
            values = [v for v in values if not math.isnan(v)]
            if not values:
                entry[column] = math.nan
            elif column in ("lat_max_us", "lat_p9999_us"):
                entry[column] = max(values)
            else:
                entry[column] = statistics.mean(values)
        summary[key] = entry
    return summary


SHOW_ISOLATION = True


def label(kernel, iso):
    if SHOW_ISOLATION:
        return f"{KERNEL_LABEL[kernel]}, {ISOLATION_LABEL[iso]}"
    return KERNEL_LABEL[kernel]


def configurations(summary):
    present = {(k, i) for k, i, _ in summary}
    return [(k, i) for k in KERNEL_ORDER for i in ISOLATION_ORDER if (k, i) in present]


def fmt(value, pattern):
    return "–" if value is None or math.isnan(value) else pattern.format(value)


def write_csv(rows, path):
    columns = []
    for row in rows:
        for key in row:
            if key not in columns and not key.startswith("_"):
                columns.append(key)
    with path.open("w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=columns, extrasaction="ignore")
        writer.writeheader()
        writer.writerows(rows)


def write_markdown(summary, loads, path):
    lines = [
        "# Benchmark results",
        "",
        "Latency: cyclictest (Linux, PREEMPT_RT) and Xenomai latency. The two",
        "tools are not directly comparable: latency subtracts a calibrated offset.",
        "Cache counters: perf, measured CPU only, whole measurement.",
        "Repetitions: worst case for maximum and 99.99 %, mean otherwise.",
        "",
    ]
    for column, title, unit, pattern in METRICS:
        lines.append(f"## {title}" + (f" [{unit}]" if unit else ""))
        lines.append("")
        lines.append("| Configuration | " + " | ".join(f"memrate {n}" for n in loads) + " |")
        lines.append("|---|" + "---|" * len(loads))
        for kernel, iso in configurations(summary):
            cells = [fmt(summary.get((kernel, iso, n), {}).get(column), pattern) for n in loads]
            lines.append(f"| {label(kernel, iso)} | " + " | ".join(cells) + " |")
        lines.append("")
    path.write_text("\n".join(lines))


def write_typst(summary, loads, path):
    out = [
        "// Generated by DOC/sphinx/eval/evaluate.py. Import into the paper with",
        '// #import "results_tables.typ": tab_lat_max_us, ...',
        "",
    ]
    for column, title, unit, pattern in METRICS:
        header = ", ".join(["[*Configuration*]"] + [f"[*memrate {n}*]" for n in loads])
        rows = []
        for kernel, iso in configurations(summary):
            cells = [fmt(summary.get((kernel, iso, n), {}).get(column), pattern) for n in loads]
            rows.append(", ".join([f"[{label(kernel, iso)}]"] + [f"[{c}]" for c in cells]))
        unit_text = f" [{unit}]" if unit else ""
        out.append(f"// {title}{unit_text}")
        out.append(f"#let tab_{column} = table(")
        out.append(f"  columns: (auto,{' 1fr,' * len(loads)}),")
        out.append("  stroke: 0.5pt + luma(180),")
        out.append("  align: (left," + " right," * len(loads) + "),")
        out.append(f"  {header},")
        for row in rows:
            out.append(f"  {row},")
        out.append(")")
        out.append("")
    path.write_text("\n".join(out))


RAW_COLUMNS = [
    ("lat_min_us", "min [µs]"), ("lat_avg_us", "avg [µs]"), ("lat_max_us", "max [µs]"),
    ("cycles", "cycles"), ("instructions", "instructions"),
    ("l1d_access", "L1D access"), ("l1d_refill", "L1D refill"),
    ("l2_access", "L2 access"), ("l2_refill", "L2 refill"),
]


def write_typst_raw(rows, path):
    """All measured values per run, for the appendix."""
    def cell(value, column):
        if value is None or (isinstance(value, float) and math.isnan(value)):
            return "–"
        return f"{value:.1f}" if column.startswith("lat_") else f"{value:.0f}"
    out = ["", "// Raw values per measurement",
           "#let tab_raw = table(",
           f"  columns: (auto, auto,{' auto,' * len(RAW_COLUMNS)}),",
           "  stroke: 0.5pt + luma(180),",
           "  align: (left, right," + " right," * len(RAW_COLUMNS) + "),",
           "  " + ", ".join(["[*Configuration*]", "[*memrate*]"] + [f"[*{t}*]" for _, t in RAW_COLUMNS]) + ","]
    for r in rows:
        load = f"{r['load']} (run {r['rep']})" if r.get("rep", 1) > 1 else f"{r['load']}"
        cells = [f"[{label(r['kernel'], r['isolation'])}]", f"[{load}]"]
        cells += [f"[{cell(r.get(c), c)}]" for c, _ in RAW_COLUMNS]
        out.append("  " + ", ".join(cells) + ",")
    out.append(")")
    with path.open("a") as f:
        f.write("\n".join(out) + "\n")


def plot(summary, loads, outdir):
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt

    colors = {"std": "#6b7280", "rt": "#2563eb", "xeno": "#d97706"}
    styles = {"iso": "-", "noiso": "--"}
    markers = {"iso": "o", "noiso": "s"}

    def has_value(value):
        return value is not None and not math.isnan(value) and value > 0

    def line_plot(column, ylabel, filename, log):
        series = []
        for kernel, iso in configurations(summary):
            pts = [(n, summary[(kernel, iso, n)].get(column)) for n in loads
                   if has_value(summary.get((kernel, iso, n), {}).get(column))]
            if pts:
                series.append((kernel, iso, [p[0] for p in pts], [p[1] for p in pts]))
        if not series:
            return
        fig, ax = plt.subplots(figsize=(6.4, 4.0))
        for kernel, iso, xs, ys in series:
            ax.plot(xs, ys, styles[iso], marker=markers[iso], color=colors[kernel],
                    label=label(kernel, iso))
        ax.set_xlabel("stress-ng --memrate workers")
        ax.set_xticks(loads)
        ax.set_ylabel(ylabel)
        if log:
            ax.set_yscale("log")
        ax.grid(True, which="both", alpha=0.3)
        ax.legend(fontsize=8)
        fig.tight_layout()
        for ext in ("svg", "png"):
            fig.savefig(outdir / f"{filename}.{ext}", dpi=150)
        plt.close(fig)

    line_plot("lat_max_us", "maximum latency [µs]", "fig_lat_max", log=True)
    line_plot("lat_p9999_us", "99.99 % latency [µs]", "fig_lat_p9999", log=True)
    line_plot("l2_refill_per_wakeup", "L2 refills per wake-up (measured CPU)", "fig_l2_refills", log=True)
    line_plot("l2_miss_rate", "L2 miss rate [%]", "fig_l2_miss_rate", log=False)

    scatter = []
    for kernel, iso in configurations(summary):
        pts = [(summary[(kernel, iso, n)].get("l2_refill_per_wakeup"),
                summary[(kernel, iso, n)].get("lat_max_us"))
               for n in loads if (kernel, iso, n) in summary]
        pts = [p for p in pts if has_value(p[0]) and has_value(p[1])]
        if pts:
            scatter.append((kernel, iso, pts))
    if not scatter:
        return
    fig, ax = plt.subplots(figsize=(6.4, 4.0))
    for kernel, iso, pts in scatter:
        ax.scatter([p[0] for p in pts], [p[1] for p in pts], color=colors[kernel],
                   marker=markers[iso], label=label(kernel, iso))
    ax.set_xlabel("L2 refills per wake-up (measured CPU)")
    ax.set_ylabel("maximum latency [µs]")
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(fontsize=8)
    fig.tight_layout()
    for ext in ("svg", "png"):
        fig.savefig(outdir / f"fig_lat_vs_l2.{ext}", dpi=150)
    plt.close(fig)


def plot_histograms(rows, outdir):
    """One latency histogram per measurement (1 µs buckets, all wake-ups),
    and per kernel/isolation all load levels in one plot.

    The main panel covers up to 3 x the 99.99 % percentile. Rare wake-ups far
    beyond that (e.g. single ms-long stalls) would squeeze the distribution
    into a few pixels, so they are drawn in a second panel behind an axis
    break."""
    import matplotlib

    matplotlib.use("Agg")
    import matplotlib.pyplot as plt
    from matplotlib.ticker import MaxNLocator

    def name(row):
        return label(row["kernel"], row["isolation"])

    def last_bucket(counts):
        return max((i for i, c in enumerate(counts) if c > 0), default=0)

    def cut_off(row):
        counts = row["_counts"]
        p = percentile(counts, 0.9999)
        return min(last_bucket(counts), max(int(3 * p), 20))

    def far_points(row, cut):
        """(latency in µs, count) beyond cut. The last bucket also holds the
        histogram overflows, whose only known value is the maximum."""
        counts = row["_counts"]
        points = []
        for bucket in range(cut + 1, len(counts)):
            if counts[bucket]:
                if bucket == len(counts) - 1 and not math.isnan(row.get("lat_max_us", math.nan)):
                    points.append((row["lat_max_us"], counts[bucket]))
                else:
                    points.append((bucket + 0.5, counts[bucket]))
        return points

    def new_figure(broken):
        if broken:
            fig, (ax, ax2) = plt.subplots(1, 2, sharey=True, figsize=(6.4, 3.6),
                                          gridspec_kw={"width_ratios": [4, 1]})
        else:
            fig, ax = plt.subplots(figsize=(6.4, 3.6))
            ax2 = None
        fig.subplots_adjust(left=0.11, right=0.97, bottom=0.14, top=0.88, wspace=0.06)
        return fig, ax, ax2

    def style_main(ax, top):
        ax.set_yscale("log")
        ax.set_ylim(bottom=0.5)
        ax.set_xlim(0, top + 2)
        ax.xaxis.set_major_locator(MaxNLocator(integer=True))
        ax.set_axisbelow(True)
        ax.set_xlabel("latency [µs] (1 µs buckets)")
        ax.set_ylabel("number of wake-ups")
        ax.grid(True, axis="y", which="both", alpha=0.3)

    def far_panel(ax, ax2, series):
        """series: list of (points, color)"""
        xs = [x for points, _ in series for x, _ in points]
        lo, hi = min(xs), max(xs)
        pad = max(0.15 * (hi - lo), 50)
        for points, color in series:
            for x, count in points:
                ax2.vlines(x, 0.5, count, color=color, linewidth=2)
                ax2.plot([x], [count], marker="o", color=color, markersize=4)
        ax2.set_xlim(lo - pad, hi + pad)
        ax2.xaxis.set_major_locator(MaxNLocator(nbins=2, integer=True))
        ax2.tick_params(axis="x", labelsize=8)
        ax2.tick_params(axis="y", which="both", left=False)
        ax2.grid(True, axis="y", which="both", alpha=0.3)
        ax2.set_axisbelow(True)
        ax.spines["right"].set_visible(False)
        ax2.spines["left"].set_visible(False)
        brk = dict(marker=[(-1, -1.5), (1, 1.5)], markersize=10, linestyle="none",
                   color="k", mec="k", mew=1, clip_on=False)
        ax.plot([1, 1], [0, 1], transform=ax.transAxes, **brk)
        ax2.plot([0, 0], [0, 1], transform=ax2.transAxes, **brk)

    def save(fig, stem):
        for ext in ("svg", "png"):
            fig.savefig(outdir / f"{stem}.{ext}", dpi=150)
        plt.close(fig)

    with_hist = [r for r in rows if sum(r.get("_counts") or []) > 0]
    for row in with_hist:
        counts = row["_counts"]
        top = cut_off(row)
        far = far_points(row, top)
        fig, ax, ax2 = new_figure(bool(far))
        ax.bar(range(top + 1), counts[:top + 1], width=1.0, align="edge", color="#2563eb")
        style_main(ax, top)
        lat_max = row.get("lat_max_us", math.nan)
        if not math.isnan(lat_max) and lat_max <= top + 1:
            ax.axvline(lat_max, color="#b45309", linestyle="--", linewidth=1, label=f"max {lat_max:.0f} µs")
            ax.legend(fontsize=8)
        if far:
            far_panel(ax, ax2, [(far, "#2563eb")])
            if not math.isnan(lat_max):
                ax2.set_title(f"max {lat_max:.0f} µs", fontsize=8, color="#b45309")
        run = f", run {row['rep']}" if row.get("rep", 1) > 1 else ""
        fig.suptitle(f"{name(row)}, memrate {row['load']}{run}: {sum(counts):,} wake-ups", fontsize=10)
        suffix = f"_rep{row['rep']}" if row.get("rep", 1) > 1 else ""
        save(fig, f"fig_hist_{row['kernel']}_{row['isolation']}_m{row['load']}{suffix}")

    shades = ["#60a5fa", "#16a34a", "#d97706", "#b91c1c"]
    for kernel, iso in [(k, i) for k in KERNEL_ORDER for i in ISOLATION_ORDER]:
        group = sorted((r for r in with_hist if r["kernel"] == kernel and r["isolation"] == iso),
                       key=lambda r: (r["load"], r.get("rep", 1)))
        if not group:
            continue
        repeated = {r["load"] for r in group if r.get("rep", 1) > 1}
        top = max(cut_off(r) for r in group)
        series = []
        for r in group:
            points = far_points(r, top)
            if points:
                series.append((points, shades[min(r["load"], len(shades) - 1)]))
        fig, ax, ax2 = new_figure(bool(series))
        for r in group:
            counts = r["_counts"][:top + 2]
            rep_no = r.get("rep", 1)
            text = f"memrate {r['load']}" + (f", run {rep_no}" if r["load"] in repeated else "")
            ax.step(range(len(counts)), counts, where="post", linestyle="-" if rep_no == 1 else "--",
                    color=shades[min(r["load"], len(shades) - 1)], label=text)
        style_main(ax, top)
        ax.legend(fontsize=8)
        if series:
            far_panel(ax, ax2, series)
        fig.suptitle(name(group[0]), fontsize=10)
        save(fig, f"fig_hist_{kernel}_{iso}")


def write_typst_hist(outdir, path):
    figs = []
    for kernel in KERNEL_ORDER:
        for iso in ISOLATION_ORDER:
            if (outdir / f"fig_hist_{kernel}_{iso}.svg").exists():
                caption = (f"Latency histogram, {label(kernel, iso)}: "
                           "number of timer wake-ups per 1 µs bucket over the whole measurement, "
                           "one line per memory load level. Single wake-ups far beyond the "
                           "distribution are shown to the right of the axis break.")
                figs.append(f'(file: "fig_hist_{kernel}_{iso}.svg", label: "fig:hist-{kernel}", caption: [{caption}]),')
    out = ["", "// Histogram figures that exist (file names relative to this directory)",
           "#let hist_figs = (" + " ".join(figs) + ")" if figs else "#let hist_figs = ()"]
    with path.open("a") as f:
        f.write("\n".join(out) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dirs", nargs="*", type=Path, help="maby-bench result directories")
    parser.add_argument("-o", "--output", type=Path, default=Path("bench-report"), help="output directory")
    parser.add_argument("--empty", action="store_true", help="write empty tables only")
    parser.add_argument("--csv", type=Path, help="hand-collected results instead of result directories")
    parser.add_argument("--hist-dir", type=Path, help="histogram files for --csv (default: hist/ next to the CSV)")
    args = parser.parse_args()

    global SHOW_ISOLATION
    if args.empty:
        SHOW_ISOLATION = False
        loads = [0, 1, 2, 3]
        summary = {(k, "iso", n): {} for k in KERNEL_ORDER for n in loads}
        args.output.mkdir(parents=True, exist_ok=True)
        write_markdown(summary, loads, args.output / "results.md")
        write_typst(summary, loads, args.output / "results_tables.typ")
        write_typst_raw([], args.output / "results_tables.typ")
        write_typst_hist(args.output, args.output / "results_tables.typ")
        print(f"empty tables -> {args.output}")
        return
    if args.csv:
        rows = rows_from_csv(args.csv, args.hist_dir or args.csv.parent / "hist")
    elif args.dirs:
        runs = sorted({meta.parent for d in args.dirs for meta in d.rglob("meta.txt")})
        if not runs:
            parser.error("no runs (directories with meta.txt) found")
        rows = [parse_run(run) for run in runs]
    else:
        parser.error("give result directories, --csv or --empty")
    if not rows:
        parser.error("no measurements found")
    rows.sort(key=lambda r: (KERNEL_ORDER.index(r["kernel"]), ISOLATION_ORDER.index(r["isolation"]), r["load"], r["rep"]))

    args.output.mkdir(parents=True, exist_ok=True)
    summary = summarize(rows)
    # all kernels and load levels, so missing measurements show as "–";
    # the isolation setting only appears if both settings were measured
    isolations = {r["isolation"] for r in rows}
    SHOW_ISOLATION = len(isolations) > 1
    loads = sorted({r["load"] for r in rows} | {0, 1, 2, 3})
    for key in [(k, i, n) for k in KERNEL_ORDER for i in isolations for n in loads]:
        summary.setdefault(key, {})
    write_csv(rows, args.output / "results.csv")
    write_markdown(summary, loads, args.output / "results.md")
    write_typst(summary, loads, args.output / "results_tables.typ")
    write_typst_raw(rows, args.output / "results_tables.typ")
    plot(summary, loads, args.output)
    plot_histograms(rows, args.output)
    write_typst_hist(args.output, args.output / "results_tables.typ")
    print(f"{len(rows)} runs, {len(summary)} configurations -> {args.output}")


if __name__ == "__main__":
    main()
