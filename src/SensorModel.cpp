#include "SensorModel.h"

namespace {
    // Real sensors have per-pixel read noise -- small random variation in
    // every pixel's reported value, independent of what it's looking at.
    // Sigma is fixed (not a calibration parameter) because noise level is
    // a property of the physical sensor hardware, not something gain/offset
    // tuning can dial away. The seed is also fixed so every calibration
    // setting in a sweep is compared against the exact same noise
    // realization -- otherwise a change in FP/TP counts could be caused by
    // a different random noise pattern instead of the calibration change
    // we're actually testing.
    const double kNoiseSigma = 6.0;
    const int kNoiseSeed = 7;
}

SensorModel::SensorModel(const CalibrationParams& params) : params_(params) {
}

cv::Mat SensorModel::sense(const cv::Mat& trueWafer) const {
    cv::Mat calibrated;

    // convertTo(dst, type, alpha, beta) computes: dst = saturate_cast<type>(src * alpha + beta)
    // That's exactly "gain * input + offset", and "saturate_cast" clamps the
    // result into the valid 0-255 range for us -- the same clamping we did
    // by hand in WaferGenerator, but OpenCV does it in one call here.
    trueWafer.convertTo(calibrated, CV_8U, params_.gain, params_.offset);

    cv::Mat blurred = calibrated;
    // blurSigma <= 0 means "no blur" -- GaussianBlur doesn't accept a
    // non-positive sigma, so we skip it explicitly rather than passing 0.
    if (params_.blurSigma > 0.0) {
        // cv::Size(0, 0) tells OpenCV "pick a kernel size that's appropriate
        // for this sigma yourself" instead of us guessing a kernel dimension.
        cv::GaussianBlur(calibrated, blurred, cv::Size(0, 0), params_.blurSigma);
    }

    // Add per-pixel read noise. We work in a floating-point Mat first
    // because noise can be negative -- adding it directly to an 8-bit
    // (unsigned) image would wrap around instead of going negative.
    cv::Mat blurredFloat;
    blurred.convertTo(blurredFloat, CV_32F);

    cv::Mat noise(blurred.size(), CV_32F);
    cv::RNG rng(kNoiseSeed);
    rng.fill(noise, cv::RNG::NORMAL, 0.0, kNoiseSigma);
    blurredFloat += noise;

    cv::Mat result;
    // Converting back to 8-bit saturate_casts every pixel into [0, 255],
    // the same clamping behavior as the gain/offset step above.
    blurredFloat.convertTo(result, CV_8U);
    return result;
}
