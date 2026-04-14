#pragma once
#include "util/Orientation.h"
#include <chrono>

namespace usa {

// Estimates angular velocity and predicts future orientation to compensate
// for audio pipeline latency.
class MotionPredictor {
public:
    // predictionHorizonMs: how far ahead to predict (e.g. 5–10 ms)
    explicit MotionPredictor(double predictionHorizonMs = 7.0);

    // Feed a new measured orientation (degrees) and get the predicted one.
    [[nodiscard]] Orientation update(const Orientation& measured);

    // Update the prediction horizon at runtime.
    void setPredictionHorizon(double ms) noexcept { horizonSec_ = ms / 1000.0; }

    [[nodiscard]] double predictionHorizonMs() const noexcept { return horizonSec_ * 1000.0; }

private:
    using Clock     = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    double      horizonSec_;
    Orientation prev_;
    Orientation velocity_;  // degrees per second
    TimePoint   prevTime_;
    bool        hasPrev_{false};
};

} // namespace usa
