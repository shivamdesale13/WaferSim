#pragma once

#include "Defect.h"
#include <opencv2/opencv.hpp>
#include <vector>

class WaferGenerator {
public:
    // width/height: size of the wafer image to generate
    // numDefects: how many defects to scatter on it
    // seed: random seed, so a run can be reproduced exactly if needed
    WaferGenerator(int width, int height, int numDefects, unsigned int seed);

    // Generates the wafer image and returns it. After calling this,
    // getGroundTruth() will return the defects that were placed.
    cv::Mat generate();

    // The ground-truth defect list from the most recent call to generate().
    const std::vector<Defect>& getGroundTruth() const;

private:
    int width_;
    int height_;
    int numDefects_;
    unsigned int seed_;
    std::vector<Defect> groundTruth_;
};
