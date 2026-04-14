#pragma once
#include <chrono>
#include <cstdint>
#include <functional>

namespace sht {

// High-resolution timer utility for measuring latency and DSP performance.
class Timer {
public:
    using Clock     = std::chrono::steady_clock;
    using TimePoint = Clock::time_point;

    Timer() : start_(Clock::now()) {}

    void reset() noexcept { start_ = Clock::now(); }

    [[nodiscard]] double elapsedMs() const noexcept {
        auto now = Clock::now();
        return std::chrono::duration<double, std::milli>(now - start_).count();
    }

    [[nodiscard]] double elapsedUs() const noexcept {
        auto now = Clock::now();
        return std::chrono::duration<double, std::micro>(now - start_).count();
    }

    [[nodiscard]] int64_t elapsedNs() const noexcept {
        auto now = Clock::now();
        return std::chrono::duration_cast<std::chrono::nanoseconds>(now - start_).count();
    }

private:
    TimePoint start_;
};

// RAII scope timer: calls callback with elapsed ms on destruction.
class ScopeTimer {
public:
    explicit ScopeTimer(std::function<void(double)> cb) : cb_(std::move(cb)) {}
    ~ScopeTimer() { if (cb_) cb_(t_.elapsedMs()); }
    ScopeTimer(const ScopeTimer&) = delete;
    ScopeTimer& operator=(const ScopeTimer&) = delete;
private:
    Timer t_;
    std::function<void(double)> cb_;
};

} // namespace sht
