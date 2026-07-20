#!/usr/bin/env python3
"""Plots false-positive rate across every calibration setting in the sweep,
highlighting the naive baseline and the best tuned setting so the
before/after improvement is visible at a glance."""

import matplotlib.pyplot as plt
import pandas as pd
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
RESULTS_CSV = PROJECT_ROOT / "results" / "sweep_results.csv"
OUTPUT_PNG = PROJECT_ROOT / "results" / "fp_rate_comparison.png"

# Same baseline and true-positive-rate floor as analyze.py, kept in sync
# manually since these two scripts are meant to be run and read independently.
BASELINE = {"gain": 1.0, "offset": 15.0, "blurSigma": 1.5, "threshold": 20.0}
MIN_TRUE_POSITIVE_RATE = 0.90


def load_results():
    df = pd.read_csv(RESULTS_CSV)
    df["true_positive_rate"] = df["TP"] / (df["TP"] + df["FN"])
    denominator = df["FP"] + df["TP"]
    df["false_positive_rate"] = (df["FP"] / denominator).fillna(0.0)
    return df


def main():
    df = load_results()

    baseline_row = df[
        (df["gain"] == BASELINE["gain"])
        & (df["offset"] == BASELINE["offset"])
        & (df["blurSigma"] == BASELINE["blurSigma"])
        & (df["threshold"] == BASELINE["threshold"])
    ].iloc[0]

    candidates = df[df["true_positive_rate"] >= MIN_TRUE_POSITIVE_RATE]
    best_row = candidates.sort_values("false_positive_rate").iloc[0]

    fig, ax = plt.subplots(figsize=(8, 5))

    # Every run in the sweep, plotted as threshold vs. false-positive rate.
    # Points naturally overlap since many (gain, offset, blurSigma)
    # combinations share the same threshold -- that's expected here.
    ax.scatter(
        df["threshold"], df["false_positive_rate"],
        color="steelblue", alpha=0.4, label="All sweep runs",
    )

    ax.scatter(
        baseline_row["threshold"], baseline_row["false_positive_rate"],
        color="red", s=150, marker="X", zorder=5,
        label="Naive baseline (unmeasured drift)",
    )
    ax.scatter(
        best_row["threshold"], best_row["false_positive_rate"],
        color="green", s=150, marker="*", zorder=5,
        label="Best tuned setting",
    )

    ax.set_xlabel("Detection threshold")
    ax.set_ylabel("False-positive rate")
    ax.set_title("False-Positive Rate vs. Detection Threshold Across Calibration Sweep")
    ax.legend()
    fig.tight_layout()
    fig.savefig(OUTPUT_PNG, dpi=150)
    print(f"Saved plot to {OUTPUT_PNG}")


if __name__ == "__main__":
    main()
