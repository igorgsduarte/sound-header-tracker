#include "tracking/MotionPredictor.h"
#include <algorithm>
#include <cmath>

namespace usa {

MotionPredictor::MotionPredictor(double predictionHorizonMs)
    : horizonSec_(predictionHorizonMs / 1000.0) {}

Orientation MotionPredictor::update(const Orientation& measured) {
    auto now = Clock::now();

    if (!hasPrev_) {
        prev_     = measured;
        prevTime_ = now;
        velocity_ = {};
        hasPrev_  = true;
        return measured;
    }

    // Compute deltaTime in seconds
    double dt = std::chrono::duration<double>(now - prevTime_).count();

    if (dt > 0.0) {
        // velocity = (current - previous) / deltaTime
        auto diff = measured - prev_;
        velocity_.yaw   = static_cast<float>(diff.yaw   / dt);
        velocity_.pitch = static_cast<float>(diff.pitch / dt);
        velocity_.roll  = static_cast<float>(diff.roll  / dt);
    }

    prev_     = measured;
    prevTime_ = now;

    // predicted = current + velocity * predictionHorizon
    float h = static_cast<float>(horizonSec_);
    return measured + (velocity_ * h);
}

} // namespace usa
