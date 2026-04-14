#pragma once
#include <Eigen/Dense>
#include "util/Orientation.h"

namespace usa {

// ─────────────────────────────────────────────────────────────────────────────
// Spatial math helpers built on Eigen.
// Low-level yaw/pitch/roll functions use radians; Orientation uses degrees.
// ─────────────────────────────────────────────────────────────────────────────

// Build a rotation matrix from yaw / pitch / roll (ZYX convention).
Eigen::Matrix3f rotationMatrix(float yaw, float pitch, float roll) noexcept;

// Build a rotation matrix from an Orientation (values are in DEGREES).
Eigen::Matrix3f rotationMatrixFromOrientation(const Orientation& o) noexcept;

// Rotate a 3-D vector by the listener orientation.
Eigen::Vector3f rotateVector(const Eigen::Vector3f& v, const Orientation& o) noexcept;

// Convert a Cartesian unit vector to azimuth (horizontal) and elevation.
// azimuth: 0 = front, positive = left (radians, [-π, π])
// elevation: 0 = horizontal, positive = up (radians, [-π/2, π/2])
void cartesianToSpherical(const Eigen::Vector3f& v,
                          float& azimuth, float& elevation) noexcept;

// Construct a 4×4 B-format (first-order ambisonics) rotation matrix for the
// given listener orientation.  The returned matrix operates on the W/X/Y/Z
// channels in that order.
Eigen::Matrix4f ambisonicsRotationMatrix(const Orientation& o) noexcept;

} // namespace usa
