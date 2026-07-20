#!/usr/bin/env python3
"""Loads the sweep results, scores every calibration setting by its
false-positive rate (while requiring true-positive rate stays acceptably
high), and reports how much a tuned setting improves on a naive baseline."""

import pandas as pd
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
RESULTS_CSV = PROJECT_ROOT / "results" / "sweep_results.csv"

# A "naive" baseline: this specific sensor unit has real offset drift
# (offset=15) that nobody has measured yet, combined with a default,
# out-of-the-box detection threshold (20) that assumes no drift at all.
# This is exactly the scenario calibration tuning exists to catch -- you
# don't know your hardware's exact drift in advance, which is the whole
# reason a sweep against known ground truth is useful.
BASELINE = {"gain": 1.0, "offset": 15.0, "blurSigma": 1.5, "threshold": 20.0}

# Minimum true-positive rate we're willing to accept. A calibration that
# "minimizes" false positives by simply missing every real defect is
# useless, so we only consider settings that still catch most defects.
MIN_TRUE_POSITIVE_RATE = 0.90


def load_results():
    df = pd.read_csv(RESULTS_CSV)
    df["true_positive_rate"] = df["TP"] / (df["TP"] + df["FN"])
    # Of everything the detector flagged, what fraction were wrong.
    # Guard against 0/0 (no detections at all) by treating that as 0.
    denominator = df["FP"] + df["TP"]
    df["false_positive_rate"] = (df["FP"] / denominator).fillna(0.0)
    return df


def find_baseline_row(df):
    match = df[
        (df["gain"] == BASELINE["gain"])
        & (df["offset"] == BASELINE["offset"])
        & (df["blurSigma"] == BASELINE["blurSigma"])
        & (df["threshold"] == BASELINE["threshold"])
    ]
    if match.empty:
        raise SystemExit(f"Baseline setting {BASELINE} not found in sweep results.")
    return match.iloc[0]


def find_best_row(df):
    candidates = df[df["true_positive_rate"] >= MIN_TRUE_POSITIVE_RATE]
    if candidates.empty:
        raise SystemExit(
            f"No calibration setting reached a true-positive rate >= {MIN_TRUE_POSITIVE_RATE}."
        )
    return candidates.sort_values("false_positive_rate").iloc[0]


def describe(label, row):
    print(f"{label}:")
    print(
        f"  gain={row['gain']} offset={row['offset']} "
        f"blurSigma={row['blurSigma']} threshold={row['threshold']}"
    )
    print(
        f"  TP={row['TP']} FP={row['FP']} FN={row['FN']} "
        f"-> FP rate={row['false_positive_rate']:.3f}, "
        f"TP rate={row['true_positive_rate']:.3f}"
    )


def main():
    df = load_results()

    baseline = find_baseline_row(df)
    best = find_best_row(df)

    reduction_pct = 0.0
    if baseline["false_positive_rate"] > 0:
        reduction_pct = (
            (baseline["false_positive_rate"] - best["false_positive_rate"])
            / baseline["false_positive_rate"]
            * 100
        )

    describe("Baseline calibration (naive guess)", baseline)
    print()
    describe(f"Best calibration (TP rate >= {MIN_TRUE_POSITIVE_RATE})", best)
    print()
    print(f"False-positive rate reduction vs. baseline: {reduction_pct:.1f}%")


if __name__ == "__main__":
    main()
