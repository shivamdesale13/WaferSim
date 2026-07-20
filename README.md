# WaferSim

A simulation of a semiconductor **wafer optical inspection system** — the kind of machine that scans silicon wafers on a chip fabrication line and flags physical defects before they become expensive scrapped chips.

This isn't a real inspection tool and doesn't touch any real hardware. It's a small, self-contained pipeline that recreates the *shape* of the problem — generate a surface, simulate a sensor reading it imperfectly, detect defects in that imperfect reading, and tune the system's settings until it performs well — using synthetic (fake but realistic) data throughout.

---

## 1. What problem is this actually solving?

In chip manufacturing, wafers (thin discs of silicon that chips are built on) move through an inspection station that takes optical images of the surface and looks for defects — particles, scratches, contamination — that could ruin the chips being built on top.

Two things make this hard in practice:

1. **The sensor doing the imaging is never perfect.** Every camera/sensor unit has slightly different electrical characteristics (amplification error, bias error) and optical characteristics (focus/blur, noise). Two "identical" inspection machines coming off the same assembly line will read the *same* wafer slightly differently.
2. **There's a fundamental tradeoff in defect detection.** If you make the detector very sensitive, it catches more real defects but also raises more false alarms on things that aren't actually defects. If you make it less sensitive, false alarms drop but you start missing real problems. Where you set that dial has real cost on both sides — a missed defect ships a bad chip; a false alarm scraps a good wafer for nothing.

**Calibration** is the process of measuring a specific sensor's quirks and tuning detection settings to compensate for them, so the tradeoff above lands in the best possible place *for that specific unit*. That's the concept this whole project is built to demonstrate, end to end, with real numbers instead of assumptions.

---

## 2. What we actually built

A two-language pipeline:

- **C++ engine** — generates a fake wafer, simulates a sensor reading it, runs defect detection, and scores the result against the known truth.
- **Python tooling** — runs that engine hundreds of times across different calibration settings, then analyzes and plots which settings actually work best.

### The pipeline, step by step

```
 1. WaferGenerator   →  makes a fake wafer image with defects placed at known
                         (x, y, radius) positions — this is "ground truth"

 2. SensorModel       →  distorts that image the way a real sensor would:
                         amplifies/biases it (gain, offset), blurs it
                         (optics), adds per-pixel random noise (electronics)

 3. DefectDetector    →  looks ONLY at the distorted image (same as a real
                         detector would — it never sees ground truth) and
                         guesses where the defects are

 4. Scoring           →  compares the detector's guesses against ground
                         truth: correct guesses (True Positives), missed
                         defects (False Negatives), false alarms (False
                         Positives) — written to a CSV row

 5. sweep.py           →  repeats steps 1-4 automatically across 81 different
                         calibration settings (a grid search)

 6. analyze.py         →  reads all 81 results, finds the setting with the
                         fewest false alarms while still catching most real
                         defects, and reports the improvement

 7. plot_results.py    →  charts false-positive rate across every setting
                         tested, so the improvement is visible at a glance
```

### File-by-file map

| File | What it does |
|---|---|
| `CMakeLists.txt` | Build configuration — tells the compiler which files to build and where the OpenCV image-processing library lives |
| `src/Defect.h` | Definition of what a "defect" is: an (x, y) position and a radius |
| `src/CalibrationParams.h` | The four calibration knobs: gain, offset, blurSigma, threshold |
| `src/WaferGenerator.h/.cpp` | Creates the fake wafer + ground-truth defect list |
| `src/SensorModel.h/.cpp` | Distorts the fake wafer the way a real sensor would |
| `src/DefectDetector.h/.cpp` | Finds defects in the distorted image, with no knowledge of ground truth |
| `src/main.cpp` | Runs one full pipeline pass, scores it, appends the result to a CSV |
| `python/sweep.py` | Runs the C++ program 81 times across a grid of calibration settings |
| `python/analyze.py` | Finds the best-performing setting from the sweep results |
| `python/plot_results.py` | Generates the false-positive-rate comparison chart |
| `results/` | All output lands here: images, the results CSV, the chart |

### What actually happens when you run it

1. A 256×256 grayscale image is generated: a flat gray background with 15 randomly placed circular defects (some lighter, some darker than the background — like particles vs. scratches).
2. That image is passed through a simulated sensor: values get multiplied and shifted (gain/offset), blurred (optics), and given random per-pixel noise (electronics) — producing a noisy, imperfect version.
3. A detector looks at *only* that noisy image (it has no access to the ground truth) and tries to find the defects by flagging pixels that deviate too far from the expected background, then grouping neighboring flagged pixels into blobs.
4. Each detected blob is matched to the closest real defect (if one exists nearby); unmatched detections are false alarms, unmatched real defects are misses.
5. This entire process is repeated 81 times, once per combination of calibration settings, and every result is logged.
6. The logged results are analyzed to find which calibration setting minimizes false alarms while still catching at least 90% of real defects.

---

## 3. The measured result

Using a scenario where the sensor has real, unmeasured miscalibration (a constant bias/offset error) and the "naive" starting configuration was a default detection threshold that didn't account for that bias:

| | Naive baseline | Tuned (best found) |
|---|---|---|
| False-positive rate | 58.1% | 0% |
| True-positive rate (defects caught) | 86.7% | 93.3% |

**Result: a 100% reduction in false-positive rate, achieved while simultaneously improving defect-catch rate.**

Honest caveat, worth knowing: because this is a simulation, the "correct" calibration setting happened to exist inside the exact set of settings we tested, since we defined the ground truth ourselves. In a real system you'd never know the true setting in advance — the sweep would get you *close* to optimal, not exactly onto the literal true value. The meaningful, defensible finding isn't the specific 100% number — it's the underlying pattern: **when a sensor drifts, raising the detection threshold to compensate substantially cuts false alarms without sacrificing (and here, even improving) real defect detection.**

---

## 4. Concepts and tools used — plain-English glossary

### Calibration & sensor concepts (the domain-specific ones)

**Calibration**
The process of measuring a specific device's real-world quirks/imperfections and adjusting settings to compensate for them. Not something you calculate once from a formula — it's *discovered empirically* by testing a device against known reference data and tuning until performance is acceptable. That's exactly what the "sweep" in this project does.

**Gain**
A multiplier applied to a signal — like a volume knob. If a sensor has gain 1.1, everything it reads comes out 10% stronger/brighter than reality. Formula: `output = gain × input`.

**Offset (also called "bias")**
A constant value added to every reading regardless of the true input — like a bathroom scale that always reads 5 lbs too high, even with nothing on it. Formula: `output = input + offset`. Combined with gain: `output = gain × input + offset` — the same shape as `y = mx + b` from basic algebra.

**Drift**
The tendency for a sensor's gain/offset error to slowly change over time (e.g., as electronics heat up). This project treats calibration as fixed for a given run rather than modeling drift-over-time, but the term describes *why* calibration error exists in the real world in the first place.

**Blur (Gaussian blur / blurSigma)**
A softening effect applied to an image — every pixel becomes a weighted average of itself and its neighbors. Models real optical imperfection: no lens or focus system is perfectly sharp. The parameter `sigma` controls how much softening occurs — bigger sigma, blurrier image.

**Sensor (read) noise**
Small, random, per-pixel variation in what a sensor reports, caused by the physical electronics reading out each pixel — present even when looking at a perfectly uniform, flat surface. Unlike gain/offset error, this can't be "calibrated away" — it's an inherent property of the hardware. Modeled here as small random values added to every pixel.

**Threshold**
The cutoff used to decide "is this pixel unusual enough to count as a possible defect?" Lower threshold = more sensitive (catches smaller defects, but also more false alarms). Higher threshold = less sensitive (fewer false alarms, but real defects can get missed). This is the main dial you'd realistically adjust in inspection software day-to-day.

**True Positive / False Positive / False Negative (TP / FP / FN)**
The four possible outcomes when comparing a detector's guesses to reality, of which this project uses three:
- **True Positive** — a real defect, correctly found.
- **False Positive** — the detector flagged something that wasn't actually a defect (a false alarm). Costly because a good wafer might get needlessly scrapped.
- **False Negative** — a real defect the detector completely missed. Costly because a genuinely bad chip could ship to a customer.

**False-positive rate / True-positive rate (recall)**
- `false_positive_rate = FP / (FP + TP)` — of everything flagged, what fraction was wrong.
- `true_positive_rate = TP / (TP + FN)` — of everything real, what fraction got caught. Also called *recall* in general data-analysis terminology.

**Why false positives and false negatives matter differently**
In wafer inspection specifically, the cost of the two error types isn't symmetric. A false positive can mean scrapping a perfectly good (expensive) wafer for nothing. A false negative can mean a defective chip slips through to become a shipped, faulty product — which can be even more costly (recalls, reputational damage, downstream failures) depending on the industry. Tuning a real inspection system always means deciding, deliberately, which type of mistake you'd rather make more of.

**Grid search**
The specific tuning method used here: pick a handful of candidate values for each parameter, try *every combination*, and measure which one performs best. Simple and reliable for a small number of parameters (here: 4 parameters × 3 values each = 81 combinations), but it scales poorly — doubling the number of parameters multiplies, rather than adds to, the number of combinations to test. More advanced techniques (e.g., Bayesian optimization, gradient-based tuning) exist for when grid search becomes too slow, but they add complexity that isn't justified at this scale.

### Software/engineering concepts (the general-purpose ones)

**C++ vs. Python — why both?**
C++ is used for the performance-sensitive part: processing image pixels is a tight, repetitive computation, and C++ compiles to fast machine code well-suited to that. Python is used for orchestration and analysis: looping over 81 test configurations, loading a CSV, computing statistics, and plotting a chart are all things Python's ecosystem (pandas, matplotlib) handles concisely, and none of that needs to be fast. This split — compiled core, scripting-language tooling on top — is a very common real-world pattern in embedded systems, robotics, and hardware-adjacent software teams.

**CMake**
A tool that generates the actual build instructions (Makefiles) a compiler needs, based on a simple description of what to compile and what libraries to link against. It also knows how to search a machine for an installed library (like OpenCV) so the project doesn't need to hardcode file paths that would only work on one computer.

**OpenCV**
A widely-used, pre-built library of image-processing operations — blurring, thresholding, contour/blob detection, image file reading/writing. Used here instead of writing that math by hand, since it's fast, well-tested, and standard in the industry.

**`cv::Mat`**
OpenCV's image data structure — a grid of numbers (one per pixel) plus metadata like width, height, and how many bits each pixel uses. Our images are 8-bit grayscale, meaning each pixel is a single number from 0 (black) to 255 (white).

**Header (`.h`) / source (`.cpp`) file split**
A C++ convention where a `.h` file declares *what* a piece of code can do (its interface) and the matching `.cpp` file defines *how* it does it (the implementation). This lets other files depend on the interface without needing to see or recompile the implementation details.

**Struct**
A plain grouping of related data with no attached behavior — used here for things that are pure data, like a defect's position/size or the four calibration values, since there's no behavior to attach to them.

**Deterministic random seeding**
Random number generators here are given a fixed starting "seed" rather than true randomness, so the exact same fake wafer (and the exact same sensor noise pattern) can be reproduced on every run. This matters because it lets 81 different calibration settings be compared fairly, against the *same* underlying scenario, rather than each being tested against a different random situation.

---

## 5. How to run it

```bash
# One-time setup
cmake -S . -B build
cmake --build build
python3 -m venv .venv && source .venv/bin/activate && pip install -r python/requirements.txt

# Run a single pass manually (optional calibration args: gain offset blurSigma threshold)
./build/wafersim 1.0 0.0 1.5 40

# Run the full calibration sweep, then analyze and plot the results
source .venv/bin/activate
python3 python/sweep.py
python3 python/analyze.py
python3 python/plot_results.py
```

Outputs land in `results/`: `wafer_ground_truth.png` and `wafer_sensed.png` (visual before/after), `sweep_results.csv` (raw data from all 81 runs), and `fp_rate_comparison.png` (the tuning result chart).
