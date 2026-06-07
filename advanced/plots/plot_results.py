"""
plot_results.py - 读取 bench 输出的 CSV, 绘制 4 张对比图

用法:
    python3 plots/plot_results.py results/results.csv [--outdir results]
"""
import csv
import sys
import os
import argparse
from collections import defaultdict

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import numpy as np


def load_csv(path):
    rows = []
    with open(path, "r", encoding="utf-8") as f:
        reader = csv.DictReader(f)
        for row in reader:
            for k in ("n_tasks", "total_time", "context_switches", "rt_jobs", "rt_missed"):
                row[k] = int(row[k])
            for k in ("avg_turnaround", "avg_wait", "avg_response",
                      "cpu_util", "throughput", "miss_rate", "jain"):
                row[k] = float(row[k])
            rows.append(row)
    return rows


def grouped_bar(rows, metric, title, ylabel, outpath, percent=False):
    workloads = sorted({r["workload"] for r in rows})
    algos     = sorted({r["algo"]     for r in rows})

    data = {a: [0.0] * len(workloads) for a in algos}
    for r in rows:
        i = workloads.index(r["workload"])
        v = r[metric] * (100 if percent else 1)
        data[r["algo"]][i] = v

    x = np.arange(len(workloads))
    width = 0.8 / len(algos)

    fig, ax = plt.subplots(figsize=(10, 5.5))
    colors = plt.get_cmap("tab10").colors
    for i, a in enumerate(algos):
        ax.bar(x + i * width - 0.4 + width / 2, data[a], width, label=a,
               color=colors[i % 10])
    ax.set_xticks(x)
    ax.set_xticklabels(workloads)
    ax.set_xlabel("Workload")
    ax.set_ylabel(ylabel)
    ax.set_title(title)
    ax.legend(loc="best")
    ax.grid(axis="y", linestyle="--", alpha=0.5)
    fig.tight_layout()
    fig.savefig(outpath, dpi=130)
    plt.close(fig)
    print(f"  -> {outpath}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("csv", help="bench 输出的 CSV 文件")
    ap.add_argument("--outdir", default=None, help="图表输出目录(默认与 CSV 同目录)")
    args = ap.parse_args()

    if not os.path.exists(args.csv):
        print(f"找不到 {args.csv}", file=sys.stderr)
        sys.exit(1)
    outdir = args.outdir or os.path.dirname(os.path.abspath(args.csv))
    os.makedirs(outdir, exist_ok=True)

    rows = load_csv(args.csv)
    print(f"加载 {len(rows)} 行")

    grouped_bar(rows, "avg_turnaround",
                "Average Turnaround Time (lower is better)", "Average turnaround time",
                os.path.join(outdir, "fig_turnaround.png"))
    grouped_bar(rows, "avg_wait",
                "Average Wait Time (lower is better)", "Average wait time",
                os.path.join(outdir, "fig_wait.png"))
    grouped_bar(rows, "avg_response",
                "Average Response Time (lower is better)", "Average response time",
                os.path.join(outdir, "fig_response.png"))
    grouped_bar(rows, "context_switches",
                "Context Switches", "Context switches",
                os.path.join(outdir, "fig_cs.png"))
    grouped_bar(rows, "cpu_util",
                "CPU Utilization", "CPU utilization (%)",
                os.path.join(outdir, "fig_util.png"), percent=True)
    grouped_bar(rows, "miss_rate",
                "Real-time Deadline Miss Rate", "Miss rate (%)",
                os.path.join(outdir, "fig_miss.png"), percent=True)
    grouped_bar(rows, "jain",
                "Jain's Fairness Index (closer to 1 = fairer)", "Jain's fairness index",
                os.path.join(outdir, "fig_jain.png"))

    print(f"\n所有图表生成于 {outdir}")


if __name__ == "__main__":
    main()
