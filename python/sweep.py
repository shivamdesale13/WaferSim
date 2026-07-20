#!/usr/bin/env python3
"""Sweeps calibration parameters across a grid, calling the compiled C++
wafersim binary once per combination. Each call appends one row to
results/sweep_results.csv (the C++ side owns the CSV writing -- this script
just triggers every run)."""

import itertools
import subprocess
import sys
from pathlib import Path

PROJECT_ROOT = Path(__file__).resolve().parent.parent
BINARY = PROJECT_ROOT / "build" / "wafersim"
RESULTS_CSV = PROJECT_ROOT / "results" / "sweep_results.csv"

# Small grids per parameter -- 3^4 = 81 runs total, matching the build
# plan's suggested starting point. Each list spans "too little / about
# right / too much" for that calibration knob, so the sweep covers both
# well-calibrated and poorly-calibrated sensor behavior.
GAIN_VALUES = [0.8, 1.0, 1.2]
OFFSET_VALUES = [-15.0, 0.0, 15.0]
BLUR_SIGMA_VALUES = [0.5, 1.5, 3.0]
THRESHOLD_VALUES = [20.0, 40.0, 60.0]


def main():
    if not BINARY.exists():
        sys.exit(f"Binary not found at {BINARY}. Build it first with: cmake --build build")

    # Start from a clean CSV so this sweep's rows aren't mixed in with
    # leftover rows from earlier manual test runs.
    if RESULTS_CSV.exists():
        RESULTS_CSV.unlink()

    combinations = list(itertools.product(
        GAIN_VALUES, OFFSET_VALUES, BLUR_SIGMA_VALUES, THRESHOLD_VALUES
    ))
    print(f"Running {len(combinations)} calibration combinations...")

    for i, (gain, offset, blur_sigma, threshold) in enumerate(combinations, start=1):
        args = [str(BINARY), str(gain), str(offset), str(blur_sigma), str(threshold)]

        # cwd=PROJECT_ROOT so the binary's relative "results/..." paths
        # resolve the same way regardless of where sweep.py is invoked from.
        result = subprocess.run(args, cwd=PROJECT_ROOT, capture_output=True, text=True)

        if result.returncode != 0:
            print(f"  [{i}/{len(combinations)}] FAILED: {args}\n{result.stderr}")
            continue

        if i % 10 == 0 or i == len(combinations):
            print(f"  [{i}/{len(combinations)}] done")

    print(f"Sweep complete. Results written to {RESULTS_CSV}")


if __name__ == "__main__":
    main()
