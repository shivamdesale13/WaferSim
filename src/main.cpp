#include "WaferGenerator.h"
#include "SensorModel.h"
#include "DefectDetector.h"
#include <iostream>
#include <fstream>
#include <cmath>
#include <cstdlib>

namespace {
    // Two defect centers within this many pixels of each other are
    // considered "the same defect" for scoring purposes. Kept simple
    // (a single fixed radius) rather than something fancier, since our
    // defects are all roughly this size.
    const double kMaxMatchDistance = 10.0;

    // Result of comparing detected defects against ground truth.
    struct MatchResult {
        int truePositives;
        int falsePositives;
        int falseNegatives;
    };

    // Greedy nearest-neighbor matching: for each ground-truth defect, claim
    // the closest not-yet-claimed detection within kMaxMatchDistance. Any
    // ground-truth defect left unclaimed is a miss (FN); any detection left
    // unclaimed is a false alarm (FP). This isn't the theoretically optimal
    // matching (that would be the Hungarian algorithm), but at this defect
    // density it's simple, easy to reason about, and good enough.
    MatchResult matchDefects(const std::vector<Defect>& groundTruth,
                              const std::vector<Defect>& detected) {
        std::vector<bool> claimed(detected.size(), false);
        int truePositives = 0;

        for (const Defect& gt : groundTruth) {
            int bestIndex = -1;
            double bestDistance = kMaxMatchDistance;

            for (size_t i = 0; i < detected.size(); ++i) {
                if (claimed[i]) {
                    continue;
                }
                double dx = gt.x - detected[i].x;
                double dy = gt.y - detected[i].y;
                double distance = std::sqrt(dx * dx + dy * dy);
                if (distance <= bestDistance) {
                    bestDistance = distance;
                    bestIndex = static_cast<int>(i);
                }
            }

            if (bestIndex >= 0) {
                claimed[bestIndex] = true;
                ++truePositives;
            }
        }

        int falseNegatives = static_cast<int>(groundTruth.size()) - truePositives;
        int falsePositives = static_cast<int>(detected.size()) - truePositives;
        return MatchResult{truePositives, falsePositives, falseNegatives};
    }

    // Appends one row to the results CSV, writing the header first if the
    // file doesn't exist yet. Appending (rather than overwriting) is what
    // lets the Python sweep script call this binary many times and collect
    // every run's row into one file.
    void appendResultToCsv(const std::string& path,
                            const CalibrationParams& params,
                            const MatchResult& result) {
        bool fileExists = std::ifstream(path).good();

        std::ofstream file(path, std::ios::app);
        if (!fileExists) {
            file << "gain,offset,blurSigma,threshold,TP,FP,FN\n";
        }
        file << params.gain << "," << params.offset << "," << params.blurSigma << ","
             << params.threshold << "," << result.truePositives << ","
             << result.falsePositives << "," << result.falseNegatives << "\n";
    }
}

// Calibration values can be passed as CLI args: gain offset blurSigma threshold.
// Falling back to defaults when omitted keeps `./wafersim` runnable on its
// own for manual checks, while still letting sweep.py drive it with args.
int main(int argc, char** argv) {
    CalibrationParams params;
    params.gain = argc > 1 ? std::atof(argv[1]) : 1.0;
    params.offset = argc > 2 ? std::atof(argv[2]) : 0.0;
    params.blurSigma = argc > 3 ? std::atof(argv[3]) : 1.5;
    params.threshold = argc > 4 ? std::atof(argv[4]) : 40.0;

    int width = 256;
    int height = 256;
    int numDefects = 15;
    // Fixed seed: every calibration setting must be tested against the
    // *same* wafer, otherwise differences in TP/FP/FN would be caused by
    // comparing different wafers instead of by the calibration itself.
    unsigned int seed = 42;

    WaferGenerator generator(width, height, numDefects, seed);
    cv::Mat wafer = generator.generate();
    cv::imwrite("results/wafer_ground_truth.png", wafer);

    SensorModel sensor(params);
    cv::Mat sensed = sensor.sense(wafer);
    cv::imwrite("results/wafer_sensed.png", sensed);

    DefectDetector detector(params);
    std::vector<Defect> detected = detector.detect(sensed);

    MatchResult result = matchDefects(generator.getGroundTruth(), detected);
    appendResultToCsv("results/sweep_results.csv", params, result);

    std::cout << "gain=" << params.gain << " offset=" << params.offset
              << " blurSigma=" << params.blurSigma << " threshold=" << params.threshold
              << " -> TP=" << result.truePositives
              << " FP=" << result.falsePositives
              << " FN=" << result.falseNegatives << "\n";

    return 0;
}
