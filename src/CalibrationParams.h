#pragma once

// The knobs that control how the simulated sensor and detector behave.
// Grouped into one struct because the Python sweep script varies all four
// together and writes them out as one row per run.
struct CalibrationParams {
    double gain;       // multiplies raw signal -- models sensor amplification
    double offset;     // additive bias -- models sensor drift/dark current
    double blurSigma;  // Gaussian blur applied before thresholding -- models optical/focus imperfection
    double threshold;  // intensity cutoff for "this pixel might be a defect" (used by DefectDetector)
};
