#!/usr/bin/env python3
"""Plot latest throughput row per mode from docs/results/throughput.csv."""
from __future__ import annotations

import csv
import sys
from pathlib import Path


def main() -> int:
    root = Path(__file__).resolve().parents[2]
    csv_path = root / "docs" / "results" / "throughput.csv"
    if not csv_path.is_file():
        print(f"missing {csv_path}; run scripts/bench/run_throughput.sh first", file=sys.stderr)
        return 1

    try:
        import matplotlib.pyplot as plt
    except ImportError:
        print("matplotlib is required (python3-matplotlib)", file=sys.stderr)
        return 1

    latest: dict[str, dict[str, str]] = {}
    with csv_path.open(newline="", encoding="utf-8") as handle:
        for row in csv.DictReader(handle):
            latest[row["mode"]] = row

    if not latest:
        print("no benchmark rows in csv", file=sys.stderr)
        return 1

    modes = sorted(latest.keys())
    rps = [float(latest[m]["requests_per_sec"]) for m in modes]

    out_dir = root / "docs" / "results" / "charts"
    out_dir.mkdir(parents=True, exist_ok=True)
    out_png = out_dir / "throughput_modes.png"

    fig, axis = plt.subplots(figsize=(6, 4))
    axis.bar(modes, rps, color=["#2c6fbb", "#1a9c5c"][: len(modes)])
    axis.set_ylabel("Requests / sec (wrk)")
    axis.set_title("osweb loopback throughput (latest run per mode)")
    axis.grid(axis="y", linestyle="--", alpha=0.4)
    for idx, value in enumerate(rps):
        axis.text(idx, value, f"{value:,.0f}", ha="center", va="bottom", fontsize=9)
    fig.tight_layout()
    fig.savefig(out_png, dpi=120)
    plt.close(fig)
    print(f"wrote {out_png}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())