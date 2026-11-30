"""Draw charts from the matrix runner's two summary CSVs."""

from collections import defaultdict
import csv
from pathlib import Path

import matplotlib

matplotlib.use("Agg")  # Save images without needing a desktop display.
import matplotlib.pyplot as plt


def plot_summary(summary, output, metrics, divisor, ylabel):
    """Save one chart per configuration, comparing its queues."""
    configurations = defaultdict(list)
    with summary.open(newline="") as stream:
        for row in csv.DictReader(stream):
            configurations[row["source"]].append(row)

    for source, rows in configurations.items():
        queues = [row["queue"] for row in rows]
        figure, axis = plt.subplots(figsize=(8, 5))
        width = 0.8 / len(metrics)

        for index, (metric, label) in enumerate(metrics):
            medians = [float(row[f"{metric}_median"]) / divisor for row in rows]
            minimums = [float(row[f"{metric}_min"]) / divisor for row in rows]
            maximums = [float(row[f"{metric}_max"]) / divisor for row in rows]
            errors = [
                [median - minimum for median, minimum in zip(medians, minimums)],
                [maximum - median for maximum, median in zip(maximums, medians)],
            ]
            offset = (index - (len(metrics) - 1) / 2) * width
            positions = [position + offset for position in range(len(queues))]
            axis.bar(positions, medians, width, yerr=errors, capsize=3, label=label)

        first = rows[0]
        axis.set_title(
            f"{first['workload']} · {first['mode']} · {first['affinity']}\n"
            f"Requested capacity: {first['requested_capacity']}"
        )
        axis.set_xticks(range(len(queues)), queues)
        axis.set_ylabel(ylabel)
        axis.set_ylim(bottom=0)
        axis.grid(axis="y", alpha=0.2)
        axis.set_axisbelow(True)
        if len(metrics) > 1:
            axis.legend()
        figure.text(0.5, 0.02, "Median across repetitions; error bars show observed min–max.", ha="center")
        figure.tight_layout(rect=(0, 0.05, 1, 1))
        figure.savefig(output / f"{Path(source).stem}.png", dpi=150)
        plt.close(figure)


def plot_results(output):
    """Read this matrix's summaries and save PNGs in its plots directory."""
    plots = output / "plots"
    plots.mkdir(exist_ok=True)
    plot_summary(
        output / "throughput_summary.csv", plots,
        [("items_per_second", "Throughput")], 1_000_000, "Throughput (million items/s)",
    )
    plot_summary(
        output / "latency_summary.csv", plots,
        [("p50_ns", "p50"), ("p99_ns", "p99"), ("p999_ns", "p99.9")], 1_000,
        "Transfer latency (µs)",
    )
    print(f"Charts: {plots}")
