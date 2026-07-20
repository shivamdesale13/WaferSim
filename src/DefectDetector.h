#pragma once

#include "CalibrationParams.h"
#include "Defect.h"
#include <opencv2/opencv.hpp>
#include <vector>

// Looks at a sensor's noisy image and tries to find the defects in it,
// without knowing where they actually are. Its output (detected defects)
// gets compared against WaferGenerator's ground truth to score TP/FP/FN.
class DefectDetector {
public:
    explicit DefectDetector(const CalibrationParams& params);

    // Thresholds the image and finds blob-shaped regions, returning each
    // one's approximate center and radius.
    std::vector<Defect> detect(const cv::Mat& sensedImage) const;

private:
    CalibrationParams params_;
};
