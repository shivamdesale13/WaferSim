# WaferSim — Build Plan & Prompt

## 1. What this project actually is (plain English)

A small pipeline that mimics one slice of what a wafer inspection tool does:

1. **Generate a fake wafer surface** with a known set of defects (ground truth) — particles, scratches, etc.
2. **Simulate a sensor "reading" that wafer** — this is where *calibration* comes in: gain, offset, blur, and threshold values distort the raw signal the way a real optical sensor's calibration would.
3. **Run defect detection** on the sensor output (image processing: blur → threshold → find blobs) and compare detected defects against ground truth to get true positives / false positives / false negatives.
4. **Sweep calibration parameters in Python** across many runs, and find the parameter set that minimizes false positives while keeping true-positive rate high. Plot the before/after.

That last step is literally where "reduced simulated false-positive rate by 22%" comes from — it's a real, measurable output of the tuning sweep, not a made-up number, once you build it.

## 2. Why this structure (so you can explain the design choices)

- **C++ for the simulation/detection engine** — real machine control and sensor-processing code in inspection tools runs close to hardware, so C++ mirrors that reality and explains the "machine control logic" and "Linux" resume claims. It also gives you a real reason to talk about performance (tight loop processing pixel data).
- **Python for the tuning/analysis layer** — parameter sweeps, plotting, and statistics are naturally suited to Python (pandas/matplotlib), which is why the resume splits it this way. It also mirrors a very common real pattern: C++/embedded core + Python tooling on top.
- **CMake** — because any real C++ project needs a build system; also gives you something small but concrete to speak to.
- **OpenCV** — for the actual image ops (blur, threshold, contour detection) rather than reinventing blob detection.

## 3. File structure to build

```
wafersim/
├── CMakeLists.txt
├── src/
│   ├── main.cpp              # CLI entry: runs one simulation, writes results to CSV
│   ├── WaferGenerator.h/.cpp # creates synthetic wafer + ground-truth defect list
│   ├── SensorModel.h/.cpp    # applies calibration (gain/offset/blur) to produce a noisy image
│   ├── DefectDetector.h/.cpp # blur -> threshold -> contour detection -> detected defect list
│   └── CalibrationParams.h   # simple struct: gain, offset, threshold, blurSigma
├── python/
│   ├── sweep.py               # calls the C++ binary across a grid of calibration params
│   ├── analyze.py             # loads results, computes FP/FN rates, finds best params
│   └── plot_results.py        # before/after tuning chart
├── results/                   # CSV outputs land here
└── README.md                  # your own plain-English write-up (do this last, in your own words)
```

## 4. Component-level detail (what each piece actually does)

**CalibrationParams** — a plain struct:
```cpp
struct CalibrationParams {
    double gain;       // multiplies raw signal — models sensor amplification
    double offset;      // additive bias — models sensor drift/dark current
    double blurSigma;   // Gaussian blur applied before thresholding — models optical/focus imperfection
    double threshold;   // intensity cutoff for "this pixel might be a defect"
};
```

**WaferGenerator** — makes a grayscale image (e.g. 256x256) of mostly-uniform background with N randomly placed defects (small bright/dark blobs of random size), and returns both the image and the ground-truth list of defect locations + sizes.

**SensorModel** — takes the "true" wafer image and CalibrationParams, and outputs a distorted image: `output = clamp(gain * input + offset, 0, 255)`, then apply Gaussian blur with `blurSigma`. This is your "sensor calibration" logic.

**DefectDetector** — takes the sensor's noisy image + `threshold`, applies OpenCV thresholding, finds contours (`cv::findContours`), filters by minimum blob size, and returns a list of detected defect locations.

**main.cpp** — takes calibration params as CLI args (or reads a small JSON config), runs generate → sense → detect, compares detected vs. ground truth (match by proximity) to count TP/FP/FN, and appends one row to a results CSV: `gain,offset,blurSigma,threshold,TP,FP,FN`.

**sweep.py** — loops over a grid of gain/offset/blurSigma/threshold values, calling the compiled C++ binary as a subprocess for each combination, collecting all rows into one CSV.

**analyze.py** — loads the sweep CSV with pandas, computes `false_positive_rate = FP / (FP + TP)` for each row, finds the calibration setting with the lowest FP rate subject to TP rate staying above some floor (e.g. 90%), and reports the % reduction vs. a naive baseline setting — this produces your real "22%"-style number (whatever it actually comes out to).

**plot_results.py** — simple matplotlib chart: FP rate vs. threshold (or vs. sweep index), marking the baseline and the tuned point.

## 5. Suggested build order (so understanding builds incrementally)

1. WaferGenerator + a tiny main.cpp that just saves the generated image — confirm you can visually see defects.
2. SensorModel — apply gain/offset/blur, save that image too, visually confirm distortion looks right.
3. DefectDetector — run it on the sensor image, print detected blob count, sanity check against ground truth.
4. TP/FP/FN comparison logic + CSV output for one run.
5. Python sweep script calling the binary across a small grid (start with like 3x3x3x3 = 81 runs).
6. Analysis + plotting.
7. Write your own README explaining what you built, in your own words — this step matters most for the interview.

## 6. The prompt to paste into VS Code / Claude Code

```
I'm building a small C++/Python project called WaferSim that simulates a simplified
semiconductor wafer optical inspection pipeline. I want to learn every part of it deeply,
not just get working code, so please:

- Build it incrementally in the order I specify, explaining each file as you write it
- Use plain, readable, straightforward code (avoid overly clever one-liners or obscure
  language features) since I need to be able to explain every line in a technical interview
- Add comments explaining WHY, not just what
- After each component, give me a short plain-English explanation I can use to describe
  it out loud

Project structure and specs: [paste section 3 and 4 above]

Let's start with step 1: WaferGenerator — a C++ class that creates a synthetic grayscale
wafer image (e.g. 256x256) with N randomly placed circular defects of random size/intensity,
and returns both the image (as a cv::Mat) and a ground-truth list of defect positions/sizes.
Use CMake for the build. Set up the project skeleton first, then implement this class.
```

Then continue step-by-step through sections 2-7 in follow-up prompts once each step compiles and you understand it — don't let it generate everything in one shot.

## 7. What you must be able to explain afterward (self-check before the interview)

- What calibration means in this system and which parameters represent it
- Why false positives matter more/less than false negatives in wafer inspection (cost of scrapping a good wafer vs. missing a real defect) — this is a great thing to bring up unprompted, it shows domain thinking
- How the Python sweep actually finds the "best" calibration (grid search — and its limitation: doesn't scale to many parameters, unlike gradient-based tuning)
- Why C++ for the engine and Python for tuning — the split you'd expect in a real embedded/controls team
- Your actual measured FP-rate reduction number, and how you got it (not the placeholder 22% — whatever your real sweep produces)
