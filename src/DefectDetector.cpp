#include "DefectDetector.h"
// OpenCV 5 moved contourArea/minEnclosingCircle out of the general
// umbrella header into a separate "geometry" module -- needs its own include.
#include <opencv2/geometry/2d.hpp>
#include <cmath>

namespace {
    // The intensity a clean, defect-free wafer should read at. Must match
    // WaferGenerator's background level for the comparison to be meaningful.
    // In a real system this would come from a calibration reference target;
    // we hardcode it here because our simulated background is always uniform.
    const int kExpectedBackground = 128;

    // Blobs smaller than this many pixels are treated as noise rather than
    // real defects, regardless of how much they deviate in intensity.
    const double kMinBlobArea = 4.0;
}

DefectDetector::DefectDetector(const CalibrationParams& params) : params_(params) {
}

std::vector<Defect> DefectDetector::detect(const cv::Mat& sensedImage) const {
    // Real defects can be brighter OR darker than the background (a bright
    // particle vs. a dark scratch), so we threshold on how far each pixel
    // deviates from the expected background level in either direction,
    // rather than on raw brightness.
    cv::Mat deviation;
    cv::absdiff(sensedImage, cv::Scalar(kExpectedBackground), deviation);

    // Pixels deviating by more than `threshold` become white (255) in the
    // mask; everything else becomes black (0). This is the calibration
    // parameter that trades off catching real defects vs. false alarms.
    cv::Mat mask;
    cv::threshold(deviation, mask, params_.threshold, 255, cv::THRESH_BINARY);

    // findContours traces the boundary of each connected white region in
    // the mask -- each contour is one candidate defect blob.
    std::vector<std::vector<cv::Point>> contours;
    cv::findContours(mask, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

    std::vector<Defect> detected;
    for (const auto& contour : contours) {
        double area = cv::contourArea(contour);
        if (area < kMinBlobArea) {
            continue;  // too small to be a real defect -- likely noise
        }

        // Fit the smallest circle that fully encloses this blob's contour,
        // giving us a center point and radius comparable to our ground
        // truth's (x, y, radius) representation.
        cv::Point2f center;
        float radius = 0.0f;
        cv::minEnclosingCircle(contour, center, radius);

        detected.push_back(Defect{
            static_cast<int>(std::round(center.x)),
            static_cast<int>(std::round(center.y)),
            static_cast<int>(std::round(radius))
        });
    }

    return detected;
}
