#include "WaferGenerator.h"
#include <random>

namespace {
    // A "clean" wafer isn't pure black or white -- it reflects some baseline
    // amount of light. 128 (mid-gray) is an arbitrary but reasonable stand-in.
    const int kBackgroundIntensity = 128;

    // Defects are small relative to the wafer -- big enough to see, small
    // enough that "find small blobs" is a meaningful problem later.
    const int kMinRadius = 3;
    const int kMaxRadius = 10;

    // Some defects are brighter than the background (e.g. a particle
    // reflecting more light), others darker (e.g. a scratch). We pick an
    // intensity delta and add or subtract it randomly.
    const int kMinIntensityDelta = 60;
    const int kMaxIntensityDelta = 120;
}

WaferGenerator::WaferGenerator(int width, int height, int numDefects, unsigned int seed)
    : width_(width), height_(height), numDefects_(numDefects), seed_(seed) {
}

cv::Mat WaferGenerator::generate() {
    // Start with a uniform-gray background image. CV_8UC1 means "8-bit,
    // unsigned, 1 channel" -- a plain grayscale image, matching how a real
    // optical sensor would report a single intensity value per pixel.
    cv::Mat wafer(height_, width_, CV_8UC1, cv::Scalar(kBackgroundIntensity));

    groundTruth_.clear();

    // std::mt19937 is a standard, deterministic random number generator.
    // Seeding it ourselves (rather than using a random device) means the
    // same seed always reproduces the same wafer -- useful for debugging.
    std::mt19937 rng(seed_);

    // Radius is picked first because we use it to keep defects away from
    // the image edges (so we never draw a circle that gets clipped).
    std::uniform_int_distribution<int> radiusDist(kMinRadius, kMaxRadius);
    std::uniform_int_distribution<int> deltaDist(kMinIntensityDelta, kMaxIntensityDelta);
    std::uniform_int_distribution<int> signDist(0, 1);

    for (int i = 0; i < numDefects_; ++i) {
        int radius = radiusDist(rng);

        // Keep the center at least `radius` away from every edge so the
        // whole circle stays inside the image.
        std::uniform_int_distribution<int> xDist(radius, width_ - radius - 1);
        std::uniform_int_distribution<int> yDist(radius, height_ - radius - 1);
        int x = xDist(rng);
        int y = yDist(rng);

        int delta = deltaDist(rng);
        bool brighter = signDist(rng) == 1;
        int intensity = kBackgroundIntensity + (brighter ? delta : -delta);
        // Clamp to the valid 8-bit range so we never wrap around.
        intensity = std::min(255, std::max(0, intensity));

        cv::circle(wafer, cv::Point(x, y), radius, cv::Scalar(intensity), cv::FILLED);

        groundTruth_.push_back(Defect{x, y, radius});
    }

    return wafer;
}

const std::vector<Defect>& WaferGenerator::getGroundTruth() const {
    return groundTruth_;
}
