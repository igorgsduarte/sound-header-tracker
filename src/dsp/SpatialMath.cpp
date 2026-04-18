#include "dsp/SpatialMath.h"
#include <cmath>
#include <numbers>

namespace sht {

Eigen::Matrix3f rotationMatrix(float yaw, float pitch, float roll) noexcept {
    // ZYX Euler convention: Rz(yaw) * Ry(pitch) * Rx(roll)
    const float cy = std::cos(yaw),   sy = std::sin(yaw);
    const float cp = std::cos(pitch), sp = std::sin(pitch);
    const float cr = std::cos(roll),  sr = std::sin(roll);

    Eigen::Matrix3f m;
    m(0, 0) = cy * cp;
    m(0, 1) = cy * sp * sr - sy * cr;
    m(0, 2) = cy * sp * cr + sy * sr;

    m(1, 0) = sy * cp;
    m(1, 1) = sy * sp * sr + cy * cr;
    m(1, 2) = sy * sp * cr - cy * sr;

    m(2, 0) = -sp;
    m(2, 1) = cp * sr;
    m(2, 2) = cp * cr;

    return m;
}

Eigen::Matrix3f rotationMatrixFromOrientation(const Orientation& o) noexcept {
    constexpr float kDeg2Rad = std::numbers::pi_v<float> / 180.0f;
    return rotationMatrix(o.yaw   * kDeg2Rad,
                          o.pitch * kDeg2Rad,
                          o.roll  * kDeg2Rad);
}

Eigen::Vector3f rotateVector(const Eigen::Vector3f& v, const Orientation& o) noexcept {
    return rotationMatrixFromOrientation(o) * v;
}

void cartesianToSpherical(const Eigen::Vector3f& v,
                          float& azimuth, float& elevation) noexcept {
    // Assumes unit vector (x=right, y=up, z=front)
    float len = v.norm();
    if (len < 1e-6f) {
        azimuth = 0.0f;
        elevation = 0.0f;
        return;
    }
    Eigen::Vector3f u = v / len;
    elevation = std::asin(std::clamp(u.y(), -1.0f, 1.0f));
    azimuth   = std::atan2(u.x(), u.z());   // atan2(right, front)
}

Eigen::Matrix4f ambisonicsRotationMatrix(const Orientation& o) noexcept {
    // First-order B-format channels: W, X, Y, Z
    // W (omnidirectional) is unaffected by rotation.
    // X, Y, Z channels correspond to forward, left, up components and
    // rotate with the listener orientation.
    Eigen::Matrix3f R3 = rotationMatrixFromOrientation(o);

    Eigen::Matrix4f M = Eigen::Matrix4f::Zero();
    M(0, 0) = 1.0f;                        // W unchanged
    M.block<3, 3>(1, 1) = R3.transpose(); // inverse rotation: counter-rotates XYZ channels
                                           // to keep sound sources world-anchored as the
                                           // listener moves (R^-1 = R^T for orthogonal R)

    return M;
}

} // namespace sht
