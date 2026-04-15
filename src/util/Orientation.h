#pragma once
#include <numbers>

namespace sht {

// Listener orientation represented as Euler angles in degrees.
struct Orientation {
    float yaw   = 0.0f;  // rotation around vertical axis (Y), degrees
    float pitch = 0.0f;  // rotation around lateral axis (X), degrees
    float roll  = 0.0f;  // rotation around forward axis (Z), degrees

    Orientation() = default;
    Orientation(float y, float p, float r) : yaw(y), pitch(p), roll(r) {}

    // Convert degrees to radians. Returns an Orientation where the values
    // are in radians. Use this when you need radians for trigonometric functions.
    // NOTE: The returned Orientation has radian values, not degrees!
    [[nodiscard]] static Orientation degreesToRadians(float yawDeg, float pitchDeg, float rollDeg) noexcept {
        constexpr float kDeg2Rad = std::numbers::pi_v<float> / 180.0f;
        return {yawDeg * kDeg2Rad, pitchDeg * kDeg2Rad, rollDeg * kDeg2Rad};
    }

    // DEPRECATED: Use degreesToRadians() instead. This function name is misleading
    // because while it indicates input is in degrees, it doesn't clearly communicate
    // that the output is in radians.
    [[nodiscard]] [[deprecated("Use degreesToRadians() instead for clarity")]]
    static Orientation fromDegrees(float yawDeg, float pitchDeg, float rollDeg) noexcept {
        return degreesToRadians(yawDeg, pitchDeg, rollDeg);
    }

    [[nodiscard]] Orientation operator+(const Orientation& o) const noexcept {
        return {yaw + o.yaw, pitch + o.pitch, roll + o.roll};
    }

    [[nodiscard]] Orientation operator-(const Orientation& o) const noexcept {
        return {yaw - o.yaw, pitch - o.pitch, roll - o.roll};
    }

    [[nodiscard]] Orientation operator*(float s) const noexcept {
        return {yaw * s, pitch * s, roll * s};
    }

    bool operator==(const Orientation&) const = default;
};

} // namespace sht
