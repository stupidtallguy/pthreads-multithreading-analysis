#!/usr/bin/env python3
"""
Run pi_pthread_opt with different samples/threads, collect perf + gprof
metrics into CSVs, then read those CSVs and generate plots.

Prereqs:
  gcc -O2   -o pi_pthread_opt       pi_pthread_opt.c -lpthread -lm
  gcc -O2 -pg -o pi_pthread_opt_gprof pi_pthread_opt.c -lpthread -lm
"""

import csv
import os
import re
import subprocess
from collections import defaultdict
from typing import Any, Dict


import matplotlib.pyplot as plt

# --------------------------------------------------------------------
# CONFIG
# --------------------------------------------------------------------
SAMPLES = [1_000_000, 50_000_000, 1_000_000_000]
THREADS = [1, 2, 4, 8, 16]

metrics: dict[str, Any] = {"samples": SAMPLES , "threads": THREADS}
BINARY_PERF = "./pi_pthread_opt"
BINARY_GPROF = "./pi_pthread_opt_gprof"

PERF_CSV = "perf_results.csv"
GPROF_CSV = "gprof_results.csv"

# Choose some perf metrics to plot later (must match perf's metric column)
PLOT_PERF_METRICS = [
    "task-clock",      # ms
    "cycles",
    "instructions",
    "branches",
    "branch-misses",
    "seconds_time_elapsed",
]

# --------------------------------------------------------------------
# PERF HELPERS
# --------------------------------------------------------------------

def run_perf(samples: int, threads: int) -> dict:
    """
    Run 'perf stat' on BINARY_PERF and return a dict with
    samples, threads and perf metrics.
    """
    # -x,  => comma-separated machine-readable output
    perf_tmp = "perf_tmp.txt"
    cmd = [
        "perf", "stat", "-x,", "-o", perf_tmp,
        BINARY_PERF, str(samples), str(threads)
    ]
    print("Running perf:", " ".join(cmd))
    subprocess.run(cmd, check=True)

    metrics = {
        "samples": samples,
        "threads": threads,
    }

    with open(perf_tmp, "r") as f:
        for line in f:
            line = line.strip()
            if not line or line.startswith("#"):
                continue
            parts = line.split(",")
            if len(parts) < 4:
                continue

            value, unit, metric, desc = parts[:4]
            value = value.strip()
            metric = metric.strip()

            if not value or value == "<not supported>":
                continue

            # perf uses "seconds time elapsed" as metric string
            metric = metric.replace(" ", "_")  # nicer column name
            # e.g. task-clock, cycles, instructions, seconds_time_elapsed
            try:
                metrics[metric] = float(value)
            except ValueError:
                # sometimes it's a string like "<not counted>"
                pass

    os.remove(perf_tmp)
    return metrics

# --------------------------------------------------------------------
# GPROF HELPERS
# --------------------------------------------------------------------

def run_gprof(samples: int, threads: int) -> dict:
    """
    Run gprof on BINARY_GPROF and return metrics for estimate_pi_thread.
    """
    print(f"Running gprof for samples={samples}, threads={threads}")

    # Running the program creates gmon.out
    subprocess.run([BINARY_GPROF, str(samples), str(threads)], check=True)

    # Now run gprof and capture output
    result = subprocess.run(
        ["gprof", BINARY_GPROF, "gmon.out"],
        text=True,
        capture_output=True,
        check=True,
    )
    out = result.stdout

    metrics = {"samples": samples, "threads": threads}

    # Parse the "Flat profile" section for function estimate_pi_thread
    in_flat = False
    for line in out.splitlines():
        if line.startswith("Flat profile:"):
            in_flat = True
            continue
        if in_flat:
            # header line
            if line.strip().startswith("time"):
                continue
            if not line.strip():
                # end of flat profile
                break

            parts = line.split()
            if len(parts) < 7:
                continue

            pct, self_sec, cum_sec, calls, self_per_call, total_per_call = parts[:6]
            name = parts[6]

            if name == "estimate_pi_thread":
                try:
                    metrics["pct_time_estimate_pi_thread"] = float(pct)
                    metrics["self_seconds_estimate_pi_thread"] = float(self_sec)
                    metrics["cum_seconds_estimate_pi_thread"] = float(cum_sec)
                    metrics["calls_estimate_pi_thread"] = int(calls) if calls != "-" else 0
                    metrics["self_per_call_estimate_pi_thread"] = float(self_per_call) if self_per_call != "-" else 0.0
                    metrics["total_per_call_estimate_pi_thread"] = float(total_per_call) if total_per_call != "-" else 0.0
                except ValueError:
                    pass
                break  # we found the function we care about

    # clean gmon.out so each run is fresh
    if os.path.exists("gmon.out"):
        os.remove("gmon.out")

    return metrics

# --------------------------------------------------------------------
# CSV WRITING
# --------------------------------------------------------------------

def write_csv(rows, filename):
    """
    rows: list[dict]
    Writes union of all keys as header.
    """
    all_keys = set()
    for r in rows:
        all_keys.update(r.keys())
    # enforce a nice order
    base_cols = ["samples", "threads"]
    other_cols = sorted(k for k in all_keys if k not in base_cols)
    fieldnames = base_cols + other_cols

    with open(filename, "w", newline="") as f:
        writer = csv.DictWriter(f, fieldnames=fieldnames)
        writer.writeheader()
        for r in rows:
            writer.writerow(r)
    print(f"Wrote {filename} with {len(rows)} rows.")

# --------------------------------------------------------------------
# RUN ALL EXPERIMENTS
# --------------------------------------------------------------------

def run_all_experiments():
    perf_rows = []
    gprof_rows = []

    for samples in SAMPLES:
        for threads in THREADS:
            perf_rows.append(run_perf(samples, threads))
            gprof_rows.append(run_gprof(samples, threads))

    write_csv(perf_rows, PERF_CSV)
    write_csv(gprof_rows, GPROF_CSV)

# --------------------------------------------------------------------
# PLOTTING
# --------------------------------------------------------------------

def read_csv(filename):
    rows = []
    with open(filename, "r") as f:
        reader = csv.DictReader(f)
        for row in reader:
            # convert numeric fields
            clean = {}
            for k, v in row.items():
                if v is None or v == "":
                    continue
                if k in ("samples", "threads"):
                    clean[k] = int(float(v))
                else:
                    try:
                        clean[k] = float(v)
                    except ValueError:
                        clean[k] = v
            rows.append(clean)
    return rows

def plot_perf_metrics():
    rows = read_csv(PERF_CSV)

    # organize by samples
    by_samples = defaultdict(list)
    for r in rows:
        by_samples[r["samples"]].append(r)

    for metric in PLOT_PERF_METRICS:
        plt.figure(figsize=(7,5))
        for samples, lst in sorted(by_samples.items()):
            # sort by thread count
            lst = sorted(lst, key=lambda x: x["threads"])
            xs = [r["threads"] for r in lst]
            ys = [r.get(metric, 0.0) for r in lst]
            plt.plot(xs, ys, marker="o", label=f"samples={samples}")

        plt.title(f"perf: {metric} vs threads")
        plt.xlabel("Threads")
        plt.ylabel(metric.replace("_", " "))
        plt.grid(True)
        plt.legend()
        plt.tight_layout()
        plt.savefig(f"perf_{metric}.png")
        # plt.show()  # enable if you want interactive viewing

def plot_gprof_metrics():
    rows = read_csv(GPROF_CSV)
    by_samples = defaultdict(list)
    for r in rows:
        by_samples[r["samples"]].append(r)

    metrics_to_plot = [
        "self_seconds_estimate_pi_thread",
        "pct_time_estimate_pi_thread",
        "self_per_call_estimate_pi_thread",
        "total_per_call_estimate_pi_thread",
    ]

    for metric in metrics_to_plot:
        plt.figure(figsize=(7,5))
        for samples, lst in sorted(by_samples.items()):
            lst = sorted(lst, key=lambda x: x["threads"])
            xs = [r["threads"] for r in lst]
            ys = [r.get(metric, 0.0) for r in lst]
            plt.plot(xs, ys, marker="o", label=f"samples={samples}")

        plt.title(f"gprof: {metric} vs threads")
        plt.xlabel("Threads")
        plt.ylabel(metric.replace("_", " "))
        plt.grid(True)
        plt.legend()
        plt.tight_layout()
        plt.savefig(f"gprof_{metric}.png")
        # plt.show()

# --------------------------------------------------------------------
# MAIN
# --------------------------------------------------------------------

if __name__ == "__main__":
    # 1) run experiments + generate CSVs
    run_all_experiments()

    # 2) read CSVs and generate plots
    plot_perf_metrics()
    plot_gprof_metrics()

    print("Done. CSVs written and plots saved as PNG files.")
